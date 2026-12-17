"""
Python protokol testleri (ika_protokol).

Çalıştırma (depo kökünden):
    python -m unittest discover -s protokol/testler -v

Sınananlar:
    - CRC "123456789" = 0x29B1, COBS örnekleri
    - her mesaj test vektörüyle aynı baytları üretiyor ve çözüyor
    - bozuk CRC, kısa paket, yanlış uzunluk, bilinmeyen tip, tanımsız enum, tanımsız bit reddediliyor
    - üretilen dosyalar yaml'ın güncel hâliyle aynı (elle düzenlenmemiş)
"""

import json
import struct
import sys
import unittest
from pathlib import Path

KOK = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(KOK / "protokol" / "uretilen" / "python"))
sys.path.insert(0, str(KOK / "protokol" / "uretici"))

import ika_protokol as ip  # noqa: E402

VEKTOR_KLASOR = KOK / "protokol" / "test_vektorleri"


def vektorleri_oku():
    """Mesaj vektörlerini (ad alanı olanları) döndürür."""
    sonuc = []
    for yol in sorted(VEKTOR_KLASOR.glob("*.json")):
        v = json.loads(yol.read_text(encoding="utf-8"))
        if "ad" in v:
            sonuc.append(v)
    return sonuc


def cerceve_yap(tip: int, sira: int, veri: bytes) -> bytes:
    """CRC'si doğru bir çerçeve kurar (kötü durum testleri için)."""
    govde = struct.pack("<BH", tip, sira) + veri
    return govde + struct.pack("<H", ip.crc16(govde))


class CrcVeCobs(unittest.TestCase):
    def test_crc_kontrol_degeri(self):
        self.assertEqual(ip.crc16(b"123456789"), 0x29B1)

    def test_ortak_vektorler(self):
        ortak = json.loads((VEKTOR_KLASOR / "_ortak.json").read_text(encoding="utf-8"))
        for ornek in ortak["crc16"]:
            self.assertEqual(ip.crc16(bytes.fromhex(ornek["veri_hex"])), ornek["crc"])
        for ornek in ortak["cobs"]:
            veri = bytes.fromhex(ornek["veri_hex"])
            kodlu = bytes.fromhex(ornek["cobs_hex"])
            with self.subTest(veri=ornek["veri_hex"][:16]):
                self.assertEqual(ip.cobs_kodla(veri), kodlu)
                self.assertNotIn(0, kodlu)
                self.assertEqual(ip.cobs_coz(kodlu), veri)

    def test_bozuk_cobs_reddedilir(self):
        with self.assertRaises(ValueError):
            ip.cobs_coz(b"\x05\x11\x22")  # blok eksik
        with self.assertRaises(ValueError):
            ip.cobs_coz(b"\x03\x11\x00")  # içinde 0x00


class MesajVektorleri(unittest.TestCase):
    def test_vektor_sayisi(self):
        self.assertEqual(len(vektorleri_oku()), len(ip.TIPTEN_SINIF))

    def test_paketle_ve_coz(self):
        for v in vektorleri_oku():
            with self.subTest(mesaj=v["ad"]):
                sinif = ip.ADDAN_SINIF[v["ad"]]
                mesaj = sinif(**v["alanlar"])
                paket = ip.paketle(mesaj, v["sira"])
                self.assertEqual(paket.hex(), v["cerceve_hex"])
                self.assertEqual((ip.cobs_kodla(paket) + b"\x00").hex(), v["cobs_hex"])

                sira, cozulen = ip.coz(bytes.fromhex(v["cerceve_hex"]))
                self.assertEqual(sira, v["sira"])
                self.assertEqual(cozulen, mesaj)


class KotuPaketler(unittest.TestCase):
    def setUp(self):
        self.iyi = ip.paketle(ip.Heartbeat(ip.PROTOKOL_SURUM, ip.Dugum.T3, ip.SistemDurumu.MANUEL, 1234), 7)

    def red_nedeni(self, paket: bytes) -> str:
        with self.assertRaises(ip.CozHatasi) as baglam:
            ip.coz(paket)
        return baglam.exception.neden

    def test_iyi_paket_kabul(self):
        sira, m = ip.coz(self.iyi)
        self.assertEqual(sira, 7)
        self.assertEqual(m.calisma_suresi_ms, 1234)

    def test_bozuk_crc(self):
        bozuk = bytearray(self.iyi)
        bozuk[-1] ^= 0x01
        self.assertEqual(self.red_nedeni(bytes(bozuk)), "CRC")

    def test_bozuk_veri_bayti(self):
        bozuk = bytearray(self.iyi)
        bozuk[4] ^= 0x80
        self.assertEqual(self.red_nedeni(bytes(bozuk)), "CRC")

    def test_kisa_paket(self):
        for boy in range(5):
            with self.subTest(boy=boy):
                self.assertEqual(self.red_nedeni(self.iyi[:boy]), "KISA")

    def test_yanlis_uzunluk(self):
        veri = self.iyi[3:-2]
        self.assertEqual(self.red_nedeni(cerceve_yap(ip.Heartbeat.TIP, 1, veri[:-1])), "UZUNLUK")
        self.assertEqual(self.red_nedeni(cerceve_yap(ip.Heartbeat.TIP, 1, veri + b"\x00")), "UZUNLUK")

    def test_bilinmeyen_tip(self):
        self.assertNotIn(0xEE, ip.TIPTEN_SINIF)
        self.assertEqual(self.red_nedeni(cerceve_yap(0xEE, 1, b"\x01\x02")), "TIP")

    def test_tanimsiz_enum(self):
        # LAZER_KOMUT: adim (u8 enum lazer_adim, 0..2), sure_ms (u16). adim = 7 tanımsız.
        paket = cerceve_yap(ip.LazerKomut.TIP, 1, struct.pack("<BH", 7, 1000))
        self.assertEqual(self.red_nedeni(paket), "ENUM")

    def test_tanimsiz_bit(self):
        # YUK_KOMUT: yukler (u8 bit alanı). Bit 7 tanımsız.
        self.assertFalse(ip.YUK_BAYRAKLARI_MASKE & 0x80)
        paket = cerceve_yap(ip.YukKomut.TIP, 1, bytes([0x80]))
        self.assertEqual(self.red_nedeni(paket), "BIT")

    def test_tanimsiz_bit_u16(self):
        # YKI_GUVENLIK.neden: acil_dur_nedeni u16, bit 12 tanımsız.
        self.assertFalse(ip.ACIL_DUR_NEDENI_MASKE & (1 << 12))
        m = ip.YkiGuvenlik(acil_dur=0, neden=0, yol=ip.BaglantiYolu.WIFI, yki_zaman_ms=1)
        iyi = ip.paketle(m, 1)
        veri = bytearray(iyi[3:-2])
        struct.pack_into("<H", veri, 1, 1 << 12)
        self.assertEqual(self.red_nedeni(cerceve_yap(ip.YkiGuvenlik.TIP, 1, bytes(veri))), "BIT")

    def test_paketle_gecersiz_degeri_reddeder(self):
        with self.assertRaises(ValueError):
            ip.paketle(ip.LazerKomut(adim=7, sure_ms=1000), 1)  # tanımsız enum
        with self.assertRaises(ValueError):
            ip.paketle(ip.YukKomut(yukler=0x80), 1)  # tanımsız bit
        with self.assertRaises(ValueError):
            ip.paketle(ip.TaretEveGit(eksen_maskesi=256), 1)  # u8 aralığı dışı


class UretilenDosyalarGuncel(unittest.TestCase):
    """Üretilen dosyalar elle değiştirildiyse veya yaml değişip üretici çalıştırılmadıysa yakalar."""

    def test_guncel(self):
        import uret

        p = uret.yaml_oku(uret.YAML_YOLU)
        beklenen = {
            uret.C_CIKTI: uret.c_uret(p),
            uret.TS_CIKTI: uret.ts_uret(p),
            uret.PY_KLASOR / "mesajlar.py": uret.python_uret(p),
            uret.C_VEKTOR_CIKTI: uret.c_vektor_uret(p, uret.vektor_uret(p)),
        }
        for yol, icerik in beklenen.items():
            with self.subTest(dosya=yol.name):
                # git, Windows'ta satır sonlarını CRLF yapabilir; karşılaştırmada önemsiz.
                mevcut = yol.read_text(encoding="utf-8").replace("\r\n", "\n")
                self.assertEqual(mevcut, icerik, f"{yol.name} güncel değil: python protokol/uretici/uret.py")


if __name__ == "__main__":
    unittest.main()

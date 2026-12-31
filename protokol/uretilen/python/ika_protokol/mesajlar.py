# OTOMATİK ÜRETİLDİ. ELLE DÜZENLEMEYİN.
# Kaynak: protokol/mesajlar.yaml (surum 0.3)
# Üretici: protokol/uretici/uret.py
"""Minval İKA protokolü: sabitler, enum'lar, mesaj sınıfları, paketle/coz, CRC ve COBS."""

from __future__ import annotations

import struct
from dataclasses import dataclass
from enum import IntEnum, IntFlag
from typing import ClassVar

# ---------------------------------------------------------------------------
# Sabitler
# ---------------------------------------------------------------------------
PROTOKOL_SURUM = 3  # "surum" 0.3. surum her artınca bu da artar
YKI_SURUS_PERIYOT_MS = 50  # VARSAYIM
YKI_T3_ZAMAN_ASIMI_MS = 500  # VARSAYIM
YKI_GE_PERIYOT_MS = 50  # VARSAYIM
YKI_GE_ZAMAN_ASIMI_MS = 1000  # VARSAYIM (GE'de YKI_GUVENLIK zaman aşımı; Wi-Fi/LTE geçişinden uzun olmalı)
TARET_PERIYOT_MS = 50  # VARSAYIM
T3_KE_HEARTBEAT_MS = 200  # KARAR (15.10.2026)
T3_KE_ZAMAN_ASIMI_MS = 600  # VARSAYIM (3 heartbeat)
KE_GE_PERIYOT_MS = 50  # VARSAYIM
KE_GE_ZAMAN_ASIMI_MS = 300  # VARSAYIM
VESC_KOMUT_PERIYOT_MS = 20  # VARSAYIM
GE_DONGU_MS = 10  # öneri
HIZ_SINIRI_MM_S = 3000  # takım onayı 29.12.2026 (~11 km/h motor hızına göre). Kontrol ESP'de sabit üst sınır
ACISAL_HIZ_SINIRI_MRAD_S = 2000  # takım onayı 29.12.2026 (2 rad/s)
IVME_SINIRI_MM_S2 = 1500  # takım onayı 29.12.2026
TEKER_YARICAPI_MM = 203  # takım onayı 29.12.2026 (8 inç)
IZ_GENISLIGI_MM = 800  # VARSAYIM (sol-sağ teker merkezleri arası, mekanikten alınacak)
ARAC_DURDU_RPM_ESIGI = 0  # takım onayı 29.12.2026. |rpm| <= eşik ise araç durmuş sayılır
LAZER_MIN_SURE_MS = 1000
LAZER_MAX_DENEME = 3
LAZER_MAX_SURE_MS = 3000  # VARSAYIM (üst sınır; KE süreyi bununla kırpar)
ACIL_DUR_SIFIRLA_KODU = 0xA55A  # yanlışlıkla sıfırlamayı önlemek için sabit kod
VBAT_UYARI_MV = 48000  # VARSAYIM
VBAT_KESME_MV = 44500  # VARSAYIM (VESC LVC 44 V'un biraz üstü)
VBAT_HISTEREZIS_MV = 1000  # VARSAYIM (kesmeden sonra bu kadar yükselmeden sıfırlama kabul edilmez)
VBAT_OLCUM_UST_MV = 65000  # VARSAYIM (bunun üstü ölçüm hatası sayılır; tam dolu batarya 58,4 V)
ON_SARJ_SURE_MS = 1000  # GEÇİCİ (takım, 29.12.2026). Tezgâhta ölçülüp değiştirilecek
KONTAKTOR_SURE_MS = 200  # kontaktörün çekme/bırakma için tanınan süre (GE-07)
WDI_PERIYOT_MS = 160  # TPS3430 penceresi 113-225 ms
KUTUP_CIFTI = 15  # VARSAYIM! Motor etiketinden/VESC Tool'dan alınacak; yanlışsa hız yanlış olur
MOTOR_YON_SOL_ON = 1  # VARSAYIM (1 = düz, 0 = ters)
MOTOR_YON_SOL_ARKA = 1  # VARSAYIM
MOTOR_YON_SAG_ON = 0  # VARSAYIM
MOTOR_YON_SAG_ARKA = 0  # VARSAYIM
FREN_BIRAKMA_GECIKME_MS = 150  # VARSAYIM (fren açılmadan motor döndürülmez)
FREN_SIKMA_GECIKME_MS = 200  # VARSAYIM (araç durduktan sonra)
VESC_CEVAP_ZAMAN_ASIMI_MS = 500  # VARSAYIM (5 cevapsız telemetri isteği)
STEP_TUR_DARBE = 3200  # 1/16 mikroadım
TARET_DISLI_ORANI = 1  # VARSAYIM (mekanikten alınacak)
TARET_HIZ_SINIRI_CDEG_S = 3000  # VARSAYIM
TARET_EV_HIZI_CDEG_S = 500  # VARSAYIM
TARET_EV_MAX_CDEG = 36000  # VARSAYIM (ev sensörü bu açı içinde bulunmazsa hata)
TARET_YATAY_SINIR_CDEG = 17000  # VARSAYIM (kablo sarılması, +/-)
TARET_DIKEY_SINIR_CDEG = 4500  # VARSAYIM (+/-)
SERVO_SINIR_CDEG = 4500  # VARSAYIM (+/-; 1000-2000 us)
SERVO_HIZ_CDEG_S = 9000  # VARSAYIM
DEVRILME_SINIR_DERECE = 45  # gereksinim KE-18
CARPMA_SINIR_MG = 4000  # VARSAYIM
SICAKLIK_UYARI_C = 70  # VARSAYIM
SU_ESIGI_MV = 2000  # VARSAYIM (kuru ~3300 mV, ıslanınca düşer)
SONT_MIKROOHM = 500  # VARSAYIM (PDB'deki INA238 şöntü, Enes'ten alınacak)
HAT_YKI_T3_PORT_T3 = 47000  # portlar VARSAYIM
HAT_YKI_T3_PORT_YKI = 47001  # portlar VARSAYIM
HAT_T3_KE_BAUD = 230400
HAT_KE_GE_BAUD = 115200  # baud VARSAYIM

# ---------------------------------------------------------------------------
# Enum'lar (mesaj alanlarında düz int olarak tutulur)
# ---------------------------------------------------------------------------


class Dugum(IntEnum):
    """dugum"""

    YKI_PC = 1
    ISTASYON_ESP = 2
    T3 = 3
    KONTROL_ESP = 4
    GUVENLIK_ESP = 5
    SIMULATOR = 6


class SistemDurumu(IntEnum):
    """sistem_durumu: ORT-04 ortak durum makinesi"""

    ACILIS = 0
    BEKLEME = 1  # motorlar enerjisiz veya hız 0, komut bekleniyor
    MANUEL = 2  # YKİ'den sürülüyor
    OTONOM = 3
    ACIL_DUR = 4  # kilitli, yalnızca ACIL_DUR_SIFIRLA ile çıkılır
    HATA = 5


class GuvenlikDurumu(IntEnum):
    """guvenlik_durumu: Güvenlik ESP'sinin kendi durum makinesi"""

    ACILIS = 0
    BEKLEME = 1  # ONAY yok, sıfırlama bekleniyor
    ON_SARJ = 2  # ON_SARJ açık, DC bara doluyor
    HAZIR = 3  # ONAY verildi, kontaktör kapalı
    ACIL_DUR = 4
    HATA = 5  # ör. kontaktör yapışması


class ModIstek(IntEnum):
    """mod_istek"""

    BEKLEME = 1
    MANUEL = 2
    OTONOM = 3


class BaglantiYolu(IntEnum):
    """baglanti_yolu"""

    YOK = 0
    WIFI = 1
    LTE = 2


class LazerAdim(IntEnum):
    """lazer_adim"""

    IPTAL = 0
    HAZIRLA = 1  # araç durdurulur, sürüş kilitlenir, nişan alınır (lazer kapalı)
    ATES = 2  # lazer sure_ms boyunca açılır (en az LAZER_MIN_SURE_MS)


class TaretCikis(IntEnum):
    """taret_cikis: VARSAYIM: nişan için hangisi kullanılacak kesin değil"""

    STEP = 0
    SERVO = 1


class TaretKontrol(IntEnum):
    """taret_kontrol"""

    HIZ = 0  # yatay/dikey = hız (santiderece/s)
    KONUM = 1  # yatay/dikey = mutlak açı (santiderece)


class KosuIslem(IntEnum):
    """kosu_islem"""

    KAYIT_BASLA = 1
    KAYIT_DUR = 2
    PAS_HAKKI = 3
    OTONOM_BASLA = 4
    OTONOM_DUR = 5


class OlaySeviye(IntEnum):
    """olay_seviye"""

    BILGI = 0
    UYARI = 1
    HATA = 2


class OlayKod(IntEnum):
    """olay_kod: OLAY.kod (u16) için. KURAL: verilen numara ASLA değişmez, yeni kod sona eklenir."""

    TANIMSIZ = 0
    SURUM_UYUSMAZ = 1  # deger = karşı tarafın protokol_surum'u
    LAZER_RED_ARAC_HAREKETLI = 2  # deger = en büyük |rpm|
    LAZER_RED_DENEME_BITTI = 3  # deger = deneme sayısı
    LAZER_RED_HAZIRLA_YOK = 4  # ATES geldi ama önce HAZIRLA gelmedi
    TARET_RED_LAZER_KILIDI = 5
    SURUS_RED_LAZER_KILIDI = 6
    PAKET_REDDEDILDI = 7  # deger = mesaj tipi (sayaç zaten telemetride; bu yalnızca ilk red için)
    DURUM_DEGISTI = 8  # deger = yeni durum (sistem_durumu veya guvenlik_durumu, kaynağa göre)
    ACIL_DUR_GIRILDI = 9  # deger = acil_dur_nedeni bitleri
    SIFIRLAMA_REDDEDILDI = 10  # deger = engel olan acil_dur_nedeni bitleri
    KOMUT_REDDEDILDI = 11  # deger = mesaj tipi (durum izin vermiyor)
    VBAT_UYARI = 12  # deger = mV
    KONTAKTOR_YAPISIK = 13
    KONTAKTOR_CEKMEDI = 14
    VBAT_OLCUM_HATASI = 15  # deger = mV
    VESC_CEVAP_YOK = 16  # deger = motor
    VESC_HATA_KODU = 17  # deger = motor * 256 + mc_fault_code
    I2C_CIHAZ_YOK = 18  # deger = I2C adresi
    I2C_HAT_KURTARILDI = 19
    DEVRILME = 20  # deger = açı (derece)
    CARPMA = 21  # deger = ivme (mg)
    SU_ALGILANDI = 22  # deger = mV
    SICAKLIK_YUKSEK = 23  # deger = 0,1 C
    TARET_EV_YOK = 24  # konum komutu eve gitmeden geldi (deger = eksen)
    TARET_EV_BULUNAMADI = 25  # deger = eksen
    ACILIS_RESET_NEDENI = 26  # deger = esp_reset_reason()
    T3_ZAMAN_ASIMI = 27  # KE: T3 heartbeat gelmiyor (deger = gecen ms)
    GE_ZAMAN_ASIMI = 28  # KE: GUVENLIK_DURUM gelmiyor
    GE_DURUM_DEGISTI = 29  # deger = guvenlik_durumu
    T3_CRC_HATA = 30  # deger = toplam bozuk paket
    T3_KAYIP_PAKET = 31  # deger = toplam kayip
    VESC_ENERJISIZ = 32  # deger = motor (kontaktor acik, hata degil)
    I2C_ZAMAN_ASIMI = 33  # deger = I2C adresi
    TARET_SINIR = 34  # yazilim aci sinirina dayandi (deger = eksen)
    PDB_YOK = 35  # PDB_OK = 0, yalnizca USB beslemesi
    LAZER_ACILDI = 36  # deger = deneme sayisi
    LAZER_KAPANDI = 37  # deger = 0 sure doldu, 1 kosul bozuldu
    ACILIS = 38  # yazilim basladi


class Motor(IntEnum):
    """motor: VESC sırası (SC16IS752 #1 = M1,M2; #2 = M3,M4)"""

    SOL_ON = 0
    SOL_ARKA = 1
    SAG_ON = 2
    SAG_ARKA = 3

# ---------------------------------------------------------------------------
# Bit alanları. MASKE dışındaki bitler 0 olmalı.
# ---------------------------------------------------------------------------


class AcilDurNedeni(IntFlag):
    """acil_dur_nedeni: u16, birden fazla bit aynı anda 1 olabilir"""

    YKI_ESTOP = 1 << 0  # istasyondaki mantar buton
    ARAC_ESTOP = 1 << 1  # araç üstündeki E-STOP (ESTOP_DURUM)
    YKI_BAGLANTI_YOK = 1 << 2
    T3_BAGLANTI_YOK = 1 << 3
    KE_BAGLANTI_YOK = 1 << 4
    GE_BAGLANTI_YOK = 1 << 5
    VBAT_DUSUK = 1 << 6
    KONTAKTOR_HATASI = 1 << 7
    WATCHDOG_RESET = 1 << 8
    VESC_HATASI = 1 << 9
    ISTASYON_USB_YOK = 1 << 10  # PC istasyon ESP'sini göremiyor
    YAZILIM = 1 << 15


ACIL_DUR_NEDENI_MASKE = 0x87FF


class YukBayraklari(IntFlag):
    """yuk_bayraklari: u8"""

    FAR = 1 << 0
    STOP = 1 << 1  # elle stop lambası (frenlemede ayrıca otomatik yanar)
    IKAZ = 1 << 2
    BUZZER = 1 << 3
    SINYAL_SAG = 1 << 4  # kontrol ESP IO3
    SINYAL_SOL = 1 << 5  # kontrol ESP IO13


YUK_BAYRAKLARI_MASKE = 0x003F


class IstasyonButonlari(IntFlag):
    """istasyon_butonlari: u16 (istasyon pin haritası: docs/donanim.md, sayılar VARSAYIM)"""

    BTN1 = 1 << 0
    BTN2 = 1 << 1
    BTN3 = 1 << 2
    BTN4 = 1 << 3
    BTN5 = 1 << 4
    BTN6 = 1 << 5
    TETIK = 1 << 6
    KIRMIZI = 1 << 7
    TARET_SW = 1 << 8


ISTASYON_BUTONLARI_MASKE = 0x01FF


class IstasyonAnahtarlari(IntFlag):
    """istasyon_anahtarlari: u8"""

    MOD_OTONOM = 1 << 0  # 0 = manuel, 1 = otonom
    FAR = 1 << 1
    LAZER_KAPAK = 1 << 2  # kapaklı lazer anahtarı


ISTASYON_ANAHTARLARI_MASKE = 0x0007


# ---------------------------------------------------------------------------
# Çerçeve: [tip u8][sira u16][veri][crc16 u16], hepsi little-endian.
# ---------------------------------------------------------------------------
CERCEVE_EK = 5  # tip + sira + crc

_TIP_ARALIGI = {
    "u8": (0, 0xFF),
    "i8": (-0x80, 0x7F),
    "u16": (0, 0xFFFF),
    "i16": (-0x8000, 0x7FFF),
    "u32": (0, 0xFFFFFFFF),
    "i32": (-0x80000000, 0x7FFFFFFF),
}


class CozHatasi(Exception):
    """Paket reddedildi. neden: KISA, CRC, TIP, UZUNLUK, ENUM veya BIT (C ve TS ile aynı adlar)."""

    def __init__(self, neden: str):
        super().__init__(neden)
        self.neden = neden


def crc16(veri: bytes) -> int:
    """CRC-16/CCITT-FALSE. b"123456789" -> 0x29B1."""
    crc = 0xFFFF
    for bayt in veri:
        crc ^= bayt << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def cobs_kodla(veri: bytes) -> bytes:
    """COBS kodlama. Sondaki 0x00 ayırıcıyı EKLEMEZ."""
    cikis = bytearray([0])
    kod_yeri = 0
    kod = 1
    for bayt in veri:
        if bayt == 0:
            cikis[kod_yeri] = kod
            kod_yeri = len(cikis)
            cikis.append(0)
            kod = 1
        else:
            cikis.append(bayt)
            kod += 1
            if kod == 0xFF:
                cikis[kod_yeri] = kod
                kod_yeri = len(cikis)
                cikis.append(0)
                kod = 1
    cikis[kod_yeri] = kod
    return bytes(cikis)


def cobs_coz(veri: bytes) -> bytes:
    """COBS çözme. Girişte ayırıcı olmamalı. Bozuksa ValueError."""
    cikis = bytearray()
    i = 0
    while i < len(veri):
        kod = veri[i]
        i += 1
        if kod == 0:
            raise ValueError("COBS: veride 0x00 var")
        for _ in range(kod - 1):
            if i >= len(veri) or veri[i] == 0:
                raise ValueError("COBS: blok eksik")
            cikis.append(veri[i])
            i += 1
        if kod != 0xFF and i < len(veri):
            cikis.append(0)
    return bytes(cikis)


def _alan_hatasi(tip: str, gecerli, maske, deger) -> str | None:
    en_az, en_cok = _TIP_ARALIGI[tip]
    if not isinstance(deger, int) or not en_az <= deger <= en_cok:
        return "ARALIK"
    if gecerli is not None and deger not in gecerli:
        return "ENUM"
    if maske is not None and deger & ~maske:
        return "BIT"
    return None


def paketle(mesaj, sira: int) -> bytes:
    """Mesajı çerçeveler (COBS'suz). Hatalı alan değerinde ValueError."""
    degerler = []
    for ad, tip, gecerli, maske in mesaj._ALANLAR:
        deger = getattr(mesaj, ad)
        sorun = _alan_hatasi(tip, gecerli, maske, deger)
        if sorun:
            raise ValueError(f"{mesaj.AD}.{ad} = {deger}: {sorun}")
        degerler.append(int(deger))
    govde = struct.pack("<BH", mesaj.TIP, sira & 0xFFFF) + struct.pack(mesaj._BICIM, *degerler)
    return govde + struct.pack("<H", crc16(govde))


def coz(paket: bytes):
    """Çerçeveyi (COBS'suz) denetler ve çözer. (sira, mesaj) döndürür; reddederse CozHatasi."""
    if len(paket) < CERCEVE_EK:
        raise CozHatasi("KISA")
    if crc16(paket[:-2]) != struct.unpack_from("<H", paket, len(paket) - 2)[0]:
        raise CozHatasi("CRC")
    sinif = TIPTEN_SINIF.get(paket[0])
    if sinif is None:
        raise CozHatasi("TIP")
    if len(paket) != sinif.VERI_BOYU + CERCEVE_EK:
        raise CozHatasi("UZUNLUK")
    sira = struct.unpack_from("<H", paket, 1)[0]
    degerler = struct.unpack_from(sinif._BICIM, paket, 3)
    for (ad, tip, gecerli, maske), deger in zip(sinif._ALANLAR, degerler):
        sorun = _alan_hatasi(tip, gecerli, maske, deger)
        if sorun in ("ENUM", "BIT"):
            raise CozHatasi(sorun)
    return sira, sinif(*degerler)


# ---------------------------------------------------------------------------
# Mesajlar (alan adları yaml ile aynı)
# ---------------------------------------------------------------------------


@dataclass
class Heartbeat:
    """HEARTBEAT (0x01): T3 -> Kontrol ESP canlılık sinyali. Gelmezse KE motorları durdurur.

    Hatlar: T3_KE T3->KE (T3_KE_HEARTBEAT_MS)"""

    TIP: ClassVar[int] = 0x01
    AD: ClassVar[str] = "HEARTBEAT"
    VERI_BOYU: ClassVar[int] = 8
    _BICIM: ClassVar[str] = "<HBBI"
    _ALANLAR: ClassVar[tuple] = (
        ("protokol_surum", "u16", None, None),
        ("kaynak", "u8", frozenset({1, 2, 3, 4, 5, 6}), None),
        ("durum", "u8", frozenset({0, 1, 2, 3, 4, 5}), None),
        ("calisma_suresi_ms", "u32", None, None),
    )

    protokol_surum: int = 0  # PROTOKOL_SURUM; uyuşmazsa KE motor komutu 0 gönderir
    kaynak: int = 0  # enum dugum
    durum: int = 0  # enum sistem_durumu
    calisma_suresi_ms: int = 0


@dataclass
class Olay:
    """OLAY (0x02): Hata/uyarı/bilgi olayı. Kayıt (ORT-07) ve arayüzdeki olay listesi için. Kodlar enumlar.olay_kod'da.

    Hatlar: T3_KE KE->T3 (olay), KE_GE GE->KE (olay), YKI_T3 T3->YKI (olay)"""

    TIP: ClassVar[int] = 0x02
    AD: ClassVar[str] = "OLAY"
    VERI_BOYU: ClassVar[int] = 12
    _BICIM: ClassVar[str] = "<BBHiI"
    _ALANLAR: ClassVar[tuple] = (
        ("kaynak", "u8", frozenset({1, 2, 3, 4, 5, 6}), None),
        ("seviye", "u8", frozenset({0, 1, 2}), None),
        ("kod", "u16", None, None),
        ("deger", "i32", None, None),
        ("zaman_ms", "u32", None, None),
    )

    kaynak: int = 0  # enum dugum
    seviye: int = 0  # enum olay_seviye
    kod: int = 0  # enumlar.olay_kod. Serbest u16: bilinmeyen kod paketi reddettirmez
    deger: int = 0
    zaman_ms: int = 0  # kaynağın açılıştan beri saati


@dataclass
class Ping:
    """PING (0x03): Gecikme ölçümü (Wi-Fi/LTE geçiş kararı için). Alan PONG ile aynen geri döner.

    Hatlar: YKI_T3 YKI->T3 (1000)"""

    TIP: ClassVar[int] = 0x03
    AD: ClassVar[str] = "PING"
    VERI_BOYU: ClassVar[int] = 7
    _BICIM: ClassVar[str] = "<HIB"
    _ALANLAR: ClassVar[tuple] = (
        ("protokol_surum", "u16", None, None),
        ("yki_zaman_ms", "u32", None, None),
        ("yol", "u8", frozenset({0, 1, 2}), None),
    )

    protokol_surum: int = 0
    yki_zaman_ms: int = 0
    yol: int = 0  # enum baglanti_yolu


@dataclass
class Pong:
    """PONG (0x04): 

    Hatlar: YKI_T3 T3->YKI (olay)"""

    TIP: ClassVar[int] = 0x04
    AD: ClassVar[str] = "PONG"
    VERI_BOYU: ClassVar[int] = 8
    _BICIM: ClassVar[str] = "<HIBB"
    _ALANLAR: ClassVar[tuple] = (
        ("protokol_surum", "u16", None, None),
        ("yki_zaman_ms", "u32", None, None),
        ("cevaplayan", "u8", frozenset({1, 2, 3, 4, 5, 6}), None),
        ("yol", "u8", frozenset({0, 1, 2}), None),
    )

    protokol_surum: int = 0  # cevaplayanın kendi PROTOKOL_SURUM'u (PING'den kopyalanmaz)
    yki_zaman_ms: int = 0  # PING'den aynen kopyalanır
    cevaplayan: int = 0  # enum dugum
    yol: int = 0  # enum baglanti_yolu


@dataclass
class YkiSurus:
    """YKI_SURUS (0x10): Operatörün sürüş komutu. Aynı zamanda YKİ -> T3 heartbeat'idir: gelmezse T3 sıfır hız gönderir.

    Hatlar: YKI_T3 YKI->T3 (YKI_SURUS_PERIYOT_MS)"""

    TIP: ClassVar[int] = 0x10
    AD: ClassVar[str] = "YKI_SURUS"
    VERI_BOYU: ClassVar[int] = 13
    _BICIM: ClassVar[str] = "<hhBBHBI"
    _ALANLAR: ClassVar[tuple] = (
        ("dogrusal_hiz", "i16", None, None),
        ("acisal_hiz", "i16", None, None),
        ("hiz_siniri", "u8", None, None),
        ("acil_dur", "u8", None, None),
        ("neden", "u16", None, ACIL_DUR_NEDENI_MASKE),
        ("yol", "u8", frozenset({0, 1, 2}), None),
        ("yki_zaman_ms", "u32", None, None),
    )

    dogrusal_hiz: int = 0  # [mm/s]
    acisal_hiz: int = 0  # [mrad/s] pozitif = sola dönüş
    hiz_siniri: int = 0  # [%] istasyon POT1, 0-100
    acil_dur: int = 0  # 1 = istasyon E-STOP basılı veya istasyon USB kopuk (YKI_GUVENLIK ile aynı anlam)
    neden: int = 0  # bit alanı acil_dur_nedeni
    yol: int = 0  # enum baglanti_yolu
    yki_zaman_ms: int = 0


@dataclass
class YkiGuvenlik:
    """YKI_GUVENLIK (0x11): YKİ'den güvenlik ESP'sine heartbeat + E-STOP. Yol: YKİ -> T3 -> KE -> GE (karar 25.12.2026). T3 ve KE aynen aktarır, kendileri üretmez. Gelmezse GE ONAY'ı keser.

    Hatlar: YKI_T3 YKI->T3 (YKI_GE_PERIYOT_MS), T3_KE T3->KE (YKI_GE_PERIYOT_MS), KE_GE KE->GE (YKI_GE_PERIYOT_MS)"""

    TIP: ClassVar[int] = 0x11
    AD: ClassVar[str] = "YKI_GUVENLIK"
    VERI_BOYU: ClassVar[int] = 8
    _BICIM: ClassVar[str] = "<BHBI"
    _ALANLAR: ClassVar[tuple] = (
        ("acil_dur", "u8", None, None),
        ("neden", "u16", None, ACIL_DUR_NEDENI_MASKE),
        ("yol", "u8", frozenset({0, 1, 2}), None),
        ("yki_zaman_ms", "u32", None, None),
    )

    acil_dur: int = 0  # 1 = istasyon E-STOP basılı veya istasyon USB kopuk
    neden: int = 0  # bit alanı acil_dur_nedeni
    yol: int = 0  # enum baglanti_yolu
    yki_zaman_ms: int = 0


@dataclass
class AcilDurSifirla:
    """ACIL_DUR_SIFIRLA (0x12): Operatörün elle sıfırlama isteği. Yalnızca E-STOP bırakılmış ve bütün heartbeat'ler geliyorsa kabul edilir.

    Hatlar: YKI_T3 YKI->T3 (olay), T3_KE T3->KE (olay), KE_GE KE->GE (olay)"""

    TIP: ClassVar[int] = 0x12
    AD: ClassVar[str] = "ACIL_DUR_SIFIRLA"
    VERI_BOYU: ClassVar[int] = 2
    _BICIM: ClassVar[str] = "<H"
    _ALANLAR: ClassVar[tuple] = (
        ("kod", "u16", None, None),
    )

    kod: int = 0  # ACIL_DUR_SIFIRLA_KODU olmalı


@dataclass
class ModKomut:
    """MOD_KOMUT (0x13): 

    Hatlar: YKI_T3 YKI->T3 (olay), T3_KE T3->KE (olay)"""

    TIP: ClassVar[int] = 0x13
    AD: ClassVar[str] = "MOD_KOMUT"
    VERI_BOYU: ClassVar[int] = 1
    _BICIM: ClassVar[str] = "<B"
    _ALANLAR: ClassVar[tuple] = (
        ("istek", "u8", frozenset({1, 2, 3}), None),
    )

    istek: int = 0  # enum mod_istek


@dataclass
class YukKomut:
    """YUK_KOMUT (0x14): Far, stop, ikaz, buzzer, sağ ve sol sinyal lambaları. Lazer ayrı mesajdadır. Kayıp ihtimaline karşı 1 s'de bir tekrar edilir.

    Hatlar: YKI_T3 YKI->T3 (1000), T3_KE T3->KE (1000)"""

    TIP: ClassVar[int] = 0x14
    AD: ClassVar[str] = "YUK_KOMUT"
    VERI_BOYU: ClassVar[int] = 1
    _BICIM: ClassVar[str] = "<B"
    _ALANLAR: ClassVar[tuple] = (
        ("yukler", "u8", None, YUK_BAYRAKLARI_MASKE),
    )

    yukler: int = 0  # bit alanı yuk_bayraklari


@dataclass
class TaretKomut:
    """TARET_KOMUT (0x15): Taret yatay/dikey. Lazer HAZIRLA veya ATES adımındayken KE reddeder (lazer kilidi).

    Hatlar: YKI_T3 YKI->T3 (TARET_PERIYOT_MS), T3_KE T3->KE (TARET_PERIYOT_MS)"""

    TIP: ClassVar[int] = 0x15
    AD: ClassVar[str] = "TARET_KOMUT"
    VERI_BOYU: ClassVar[int] = 6
    _BICIM: ClassVar[str] = "<BBhh"
    _ALANLAR: ClassVar[tuple] = (
        ("cikis", "u8", frozenset({0, 1}), None),
        ("kontrol", "u8", frozenset({0, 1}), None),
        ("yatay", "i16", None, None),
        ("dikey", "i16", None, None),
    )

    cikis: int = 0  # enum taret_cikis
    kontrol: int = 0  # enum taret_kontrol
    yatay: int = 0  # [cdeg veya cdeg/s]
    dikey: int = 0  # [cdeg veya cdeg/s]


@dataclass
class TaretEveGit:
    """TARET_EVE_GIT (0x16): Step eksenleri ev anahtarlarına göre sıfırlanır.

    Hatlar: YKI_T3 YKI->T3 (olay), T3_KE T3->KE (olay)"""

    TIP: ClassVar[int] = 0x16
    AD: ClassVar[str] = "TARET_EVE_GIT"
    VERI_BOYU: ClassVar[int] = 1
    _BICIM: ClassVar[str] = "<B"
    _ALANLAR: ClassVar[tuple] = (
        ("eksen_maskesi", "u8", None, None),
    )

    eksen_maskesi: int = 0  # bit0 yatay, bit1 dikey


@dataclass
class LazerKomut:
    """LAZER_KOMUT (0x17): İki adımlı atış. KE yalnızca araç durmuşsa (tüm |rpm| <= ARAC_DURDU_RPM_ESIGI) ATES'i kabul eder.

    Hatlar: YKI_T3 YKI->T3 (olay), T3_KE T3->KE (olay)"""

    TIP: ClassVar[int] = 0x17
    AD: ClassVar[str] = "LAZER_KOMUT"
    VERI_BOYU: ClassVar[int] = 3
    _BICIM: ClassVar[str] = "<BH"
    _ALANLAR: ClassVar[tuple] = (
        ("adim", "u8", frozenset({0, 1, 2}), None),
        ("sure_ms", "u16", None, None),
    )

    adim: int = 0  # enum lazer_adim
    sure_ms: int = 0  # ATES için. KE gerçek süreyi şöyle alır: sure_ms'i LAZER_MIN_SURE_MS..LAZER_MAX_SURE_MS aralığına kırpar


@dataclass
class KosuKomut:
    """KOSU_KOMUT (0x18): Kayıt başlat/durdur, pas hakkı, otonom başlat/durdur. T3'te işlenir.

    Hatlar: YKI_T3 YKI->T3 (olay)"""

    TIP: ClassVar[int] = 0x18
    AD: ClassVar[str] = "KOSU_KOMUT"
    VERI_BOYU: ClassVar[int] = 3
    _BICIM: ClassVar[str] = "<BH"
    _ALANLAR: ClassVar[tuple] = (
        ("islem", "u8", frozenset({1, 2, 3, 4, 5}), None),
        ("deger", "u16", None, None),
    )

    islem: int = 0  # enum kosu_islem
    deger: int = 0  # ör. pas hakkı için aşama no


@dataclass
class SurusKomut:
    """SURUS_KOMUT (0x20): T3'ün KE'ye ilettiği son hız komutu (manuelde YKİ'den, otonomda planlayıcıdan). KE ayrıca HIZ_SINIRI_MM_S ile sınırlar ve rampalar.

    Hatlar: T3_KE T3->KE (50)"""

    TIP: ClassVar[int] = 0x20
    AD: ClassVar[str] = "SURUS_KOMUT"
    VERI_BOYU: ClassVar[int] = 5
    _BICIM: ClassVar[str] = "<hhB"
    _ALANLAR: ClassVar[tuple] = (
        ("dogrusal_hiz", "i16", None, None),
        ("acisal_hiz", "i16", None, None),
        ("hiz_siniri", "u8", None, None),
    )

    dogrusal_hiz: int = 0  # [mm/s]
    acisal_hiz: int = 0  # [mrad/s]
    hiz_siniri: int = 0  # [%]


@dataclass
class KontrolDurum:
    """KONTROL_DURUM (0x30): KE -> GE. Aynı zamanda KE heartbeat'idir.

    Hatlar: KE_GE KE->GE (KE_GE_PERIYOT_MS)"""

    TIP: ClassVar[int] = 0x30
    AD: ClassVar[str] = "KONTROL_DURUM"
    VERI_BOYU: ClassVar[int] = 9
    _BICIM: ClassVar[str] = "<HBBBBBH"
    _ALANLAR: ClassVar[tuple] = (
        ("protokol_surum", "u16", None, None),
        ("durum", "u8", frozenset({0, 1, 2, 3, 4, 5}), None),
        ("t3_baglanti", "u8", None, None),
        ("arac_hareketli", "u8", None, None),
        ("fren_istek", "u8", None, None),
        ("lazer_acik", "u8", None, None),
        ("hata_kodu", "u16", None, None),
    )

    protokol_surum: int = 0  # uyuşmazsa GE ONAY vermez
    durum: int = 0  # enum sistem_durumu
    t3_baglanti: int = 0  # 1 = T3 heartbeat geliyor
    arac_hareketli: int = 0  # 1 = herhangi bir |rpm| eşik üstünde
    fren_istek: int = 0
    lazer_acik: int = 0
    hata_kodu: int = 0  # KE'nin kendi acil durdurma nedenleri (acil_dur_nedeni bitleri). 0 değilse GE ACIL_DUR'a geçer


@dataclass
class GuvenlikDurum:
    """GUVENLIK_DURUM (0x31): Güvenlik ESP'sinin durumu. GE -> KE heartbeat'idir. KE bunu T3'e, T3 YKİ'ye iletir (GE'nin ağ bağlantısı yok).

    Hatlar: KE_GE GE->KE (KE_GE_PERIYOT_MS), T3_KE KE->T3 (100), YKI_T3 T3->YKI (100)"""

    TIP: ClassVar[int] = 0x31
    AD: ClassVar[str] = "GUVENLIK_DURUM"
    VERI_BOYU: ClassVar[int] = 15
    _BICIM: ClassVar[str] = "<BHBBBBBHHBH"
    _ALANLAR: ClassVar[tuple] = (
        ("durum", "u8", frozenset({0, 1, 2, 3, 4, 5}), None),
        ("neden", "u16", None, ACIL_DUR_NEDENI_MASKE),
        ("onay", "u8", None, None),
        ("kontaktor_fb", "u8", None, None),
        ("fren_izin", "u8", None, None),
        ("on_sarj", "u8", None, None),
        ("estop_basili", "u8", None, None),
        ("vbat_mv", "u16", None, None),
        ("yki_son_ms", "u16", None, None),
        ("reset_nedeni", "u8", None, None),
        ("reddedilen_paket", "u16", None, None),
    )

    durum: int = 0  # enum guvenlik_durumu
    neden: int = 0  # bit alanı acil_dur_nedeni
    onay: int = 0  # ONAY_ESP çıkışı
    kontaktor_fb: int = 0  # KONT_FB okuması, 1 = kapalı
    fren_izin: int = 0
    on_sarj: int = 0
    estop_basili: int = 0  # ESTOP_DURUM, 1 = basılı veya kablo kopuk
    vbat_mv: int = 0  # [mV]
    yki_son_ms: int = 0  # [ms] son YKI_GUVENLIK paketinden beri geçen süre (65535 = hiç)
    reset_nedeni: int = 0  # esp_reset_reason() değeri
    reddedilen_paket: int = 0  # GE'nin açılıştan beri reddettiği paket sayısı (bütün hatlar)


@dataclass
class VescTelemetri:
    """VESC_TELEMETRI (0x40): Her motor için ayrı mesaj, motor başına 10 Hz. VESC COMM_GET_VALUES'tan çevrilir.

    Hatlar: T3_KE KE->T3 (100), YKI_T3 T3->YKI (100)"""

    TIP: ClassVar[int] = 0x40
    AD: ClassVar[str] = "VESC_TELEMETRI"
    VERI_BOYU: ClassVar[int] = 23
    _BICIM: ClassVar[str] = "<BBihhHhhhiB"
    _ALANLAR: ClassVar[tuple] = (
        ("motor", "u8", frozenset({0, 1, 2, 3}), None),
        ("baglanti", "u8", None, None),
        ("rpm", "i32", None, None),
        ("akim_motor", "i16", None, None),
        ("akim_giris", "i16", None, None),
        ("gerilim_giris", "u16", None, None),
        ("sicaklik_fet", "i16", None, None),
        ("sicaklik_motor", "i16", None, None),
        ("duty", "i16", None, None),
        ("takometre", "i32", None, None),
        ("hata", "u8", None, None),
    )

    motor: int = 0  # enum motor
    baglanti: int = 0  # 1 = VESC cevap veriyor
    rpm: int = 0  # [rpm] mekanik rpm (ERPM / kutup çifti, VARSAYIM: kutup çifti sayısı motordan alınacak)
    akim_motor: int = 0  # [0.01 A]
    akim_giris: int = 0  # [0.01 A]
    gerilim_giris: int = 0  # [0.01 V]
    sicaklik_fet: int = 0  # [0.1 C]
    sicaklik_motor: int = 0  # [0.1 C]
    duty: int = 0  # [0.1 %]
    takometre: int = 0  # VESC tachometer (odometri için)
    hata: int = 0  # VESC mc_fault_code


@dataclass
class IkartDurum:
    """IKART_DURUM (0x41): Kontrol ESP'nin genel durumu, 10 Hz. KE -> T3 yönünde heartbeat yerine de geçer.

    Hatlar: T3_KE KE->T3 (100), YKI_T3 T3->YKI (100)"""

    TIP: ClassVar[int] = 0x41
    AD: ClassVar[str] = "IKART_DURUM"
    VERI_BOYU: ClassVar[int] = 31
    _BICIM: ClassVar[str] = "<BHBHHBBBBBhhBhhhBHHH"
    _ALANLAR: ClassVar[tuple] = (
        ("durum", "u8", frozenset({0, 1, 2, 3, 4, 5}), None),
        ("neden", "u16", None, ACIL_DUR_NEDENI_MASKE),
        ("pdb_ok", "u8", None, None),
        ("v12_mv", "u16", None, None),
        ("vsys_mv", "u16", None, None),
        ("yukler", "u8", None, YUK_BAYRAKLARI_MASKE),
        ("lazer_acik", "u8", None, None),
        ("lazer_deneme", "u8", None, None),
        ("fren_istek", "u8", None, None),
        ("step_istek", "u8", None, None),
        ("taret_yatay", "i16", None, None),
        ("taret_dikey", "i16", None, None),
        ("taret_ev_tamam", "u8", None, None),
        ("sicaklik_kart", "i16", None, None),
        ("sicaklik_ntc1", "i16", None, None),
        ("sicaklik_ntc2", "i16", None, None),
        ("su_algilandi", "u8", None, None),
        ("t3_kayip_paket", "u16", None, None),
        ("reddedilen_paket", "u16", None, None),
        ("hata_kodu", "u16", None, None),
    )

    durum: int = 0  # enum sistem_durumu
    neden: int = 0  # bit alanı acil_dur_nedeni
    pdb_ok: int = 0
    v12_mv: int = 0  # [mV]
    vsys_mv: int = 0  # [mV] ADS1115 AIN3 (VSYS/2)
    yukler: int = 0  # bit alanı yuk_bayraklari gerçek çıkış durumu
    lazer_acik: int = 0
    lazer_deneme: int = 0
    fren_istek: int = 0
    step_istek: int = 0
    taret_yatay: int = 0  # [cdeg]
    taret_dikey: int = 0  # [cdeg]
    taret_ev_tamam: int = 0  # bit0 yatay, bit1 dikey
    sicaklik_kart: int = 0  # [0.1 C] LM75BD
    sicaklik_ntc1: int = 0  # [0.1 C]
    sicaklik_ntc2: int = 0  # [0.1 C]
    su_algilandi: int = 0
    t3_kayip_paket: int = 0
    reddedilen_paket: int = 0  # KE'nin açılıştan beri reddettiği paket sayısı (bütün hatlar)
    hata_kodu: int = 0


@dataclass
class GucTelemetri:
    """GUC_TELEMETRI (0x42): PDB üzerindeki INA238 (J17 üzerinden KE'nin I2C hattında), 5 Hz.

    Hatlar: T3_KE KE->T3 (200), YKI_T3 T3->YKI (200)"""

    TIP: ClassVar[int] = 0x42
    AD: ClassVar[str] = "GUC_TELEMETRI"
    VERI_BOYU: ClassVar[int] = 10
    _BICIM: ClassVar[str] = "<HhHI"
    _ALANLAR: ClassVar[tuple] = (
        ("gerilim", "u16", None, None),
        ("akim", "i16", None, None),
        ("guc", "u16", None, None),
        ("tuketilen_mah", "u32", None, None),
    )

    gerilim: int = 0  # [0.01 V]
    akim: int = 0  # [0.1 A]
    guc: int = 0  # [W]
    tuketilen_mah: int = 0  # [mAh]


@dataclass
class IkartImu:
    """IKART_IMU (0x43): ikart üzerindeki MPU-6050. Ana IMU T3'tedir; bu yedek/kutu titreşimi için.

    Hatlar: T3_KE KE->T3 (50), YKI_T3 T3->YKI (200)"""

    TIP: ClassVar[int] = 0x43
    AD: ClassVar[str] = "IKART_IMU"
    VERI_BOYU: ClassVar[int] = 12
    _BICIM: ClassVar[str] = "<hhhhhh"
    _ALANLAR: ClassVar[tuple] = (
        ("ivme_x", "i16", None, None),
        ("ivme_y", "i16", None, None),
        ("ivme_z", "i16", None, None),
        ("gyro_x", "i16", None, None),
        ("gyro_y", "i16", None, None),
        ("gyro_z", "i16", None, None),
    )

    ivme_x: int = 0  # [mg]
    ivme_y: int = 0  # [mg]
    ivme_z: int = 0  # [mg]
    gyro_x: int = 0  # [0.1 deg/s]
    gyro_y: int = 0  # [0.1 deg/s]
    gyro_z: int = 0  # [0.1 deg/s]


@dataclass
class T3Durum:
    """T3_DURUM (0x50): 

    Hatlar: YKI_T3 T3->YKI (1000)"""

    TIP: ClassVar[int] = 0x50
    AD: ClassVar[str] = "T3_DURUM"
    VERI_BOYU: ClassVar[int] = 12
    _BICIM: ClassVar[str] = "<BhBBHBBBH"
    _ALANLAR: ClassVar[tuple] = (
        ("durum", "u8", frozenset({0, 1, 2, 3, 4, 5}), None),
        ("cpu_sicaklik", "i16", None, None),
        ("disk_doluluk", "u8", None, None),
        ("kayit_aktif", "u8", None, None),
        ("kosu_suresi_s", "u16", None, None),
        ("otonom_asama", "u8", None, None),
        ("ikart_baglanti", "u8", None, None),
        ("yki_kayip_yuzde", "u8", None, None),
        ("reddedilen_paket", "u16", None, None),
    )

    durum: int = 0  # enum sistem_durumu
    cpu_sicaklik: int = 0  # [0.1 C]
    disk_doluluk: int = 0  # [%]
    kayit_aktif: int = 0
    kosu_suresi_s: int = 0  # [s] 15 dk koşu sayacı
    otonom_asama: int = 0  # 0 = yok; aşama listesi T3'te tanımlanacak
    ikart_baglanti: int = 0
    yki_kayip_yuzde: int = 0  # [%]
    reddedilen_paket: int = 0  # T3'ün açılıştan beri reddettiği paket sayısı (bütün hatlar)


@dataclass
class IstasyonGiris:
    """ISTASYON_GIRIS (0x60): İstasyon kartındaki bütün girişler, 50 Hz. USB koparsa PC bunu acil durdurma sayar.

    Hatlar: IST_PC ESP->PC (20)"""

    TIP: ClassVar[int] = 0x60
    AD: ClassVar[str] = "ISTASYON_GIRIS"
    VERI_BOYU: ClassVar[int] = 24
    _BICIM: ClassVar[str] = "<HhhhhHHHHHBBH"
    _ALANLAR: ClassVar[tuple] = (
        ("protokol_surum", "u16", None, None),
        ("surus_x", "i16", None, None),
        ("surus_y", "i16", None, None),
        ("taret_x", "i16", None, None),
        ("taret_y", "i16", None, None),
        ("pot1", "u16", None, None),
        ("pot2", "u16", None, None),
        ("pot3", "u16", None, None),
        ("yedek_analog", "u16", None, None),
        ("butonlar", "u16", None, ISTASYON_BUTONLARI_MASKE),
        ("anahtarlar", "u8", None, ISTASYON_ANAHTARLARI_MASKE),
        ("estop", "u8", None, None),
        ("reddedilen_paket", "u16", None, None),
    )

    protokol_surum: int = 0  # uyuşmazsa PC E-STOP gibi davranır ve kırmızı uyarı gösterir
    surus_x: int = 0  # -1000..1000, kalibre edilmiş, ölü bölge uygulanmış
    surus_y: int = 0
    taret_x: int = 0
    taret_y: int = 0
    pot1: int = 0  # 0..1000 (hız sınırı)
    pot2: int = 0
    pot3: int = 0
    yedek_analog: int = 0
    butonlar: int = 0  # bit alanı istasyon_butonlari
    anahtarlar: int = 0  # bit alanı istasyon_anahtarlari
    estop: int = 0  # 1 = basılı veya kablo kopuk (NC kontak)
    reddedilen_paket: int = 0  # istasyon ESP'nin reddettiği ISTASYON_CIKIS sayısı


@dataclass
class IstasyonCikis:
    """ISTASYON_CIKIS (0x61): PC'den istasyon kartına: gösterge, LED, buzzer. Olayda ve 2 Hz tekrar.

    Hatlar: IST_PC PC->ESP (500)"""

    TIP: ClassVar[int] = 0x61
    AD: ClassVar[str] = "ISTASYON_CIKIS"
    VERI_BOYU: ClassVar[int] = 6
    _BICIM: ClassVar[str] = "<hBBBB"
    _ALANLAR: ClassVar[tuple] = (
        ("gosterge", "i16", None, None),
        ("gosterge_modu", "u8", None, None),
        ("led_baglanti", "u8", None, None),
        ("led_estop", "u8", None, None),
        ("buzzer", "u8", None, None),
    )

    gosterge: int = 0  # TM1637'de gösterilecek sayı
    gosterge_modu: int = 0  # 0 sayı, 1 süre mm:ss, 2 kapalı
    led_baglanti: int = 0  # 0 kapalı, 1 yanık, 2 yavaş yanıp söner, 3 hızlı
    led_estop: int = 0
    buzzer: int = 0  # 0 kapalı, 1 kısa bip, 2 sürekli


# Tip numarasından ve addan sınıf.
TIPTEN_SINIF = {
    0x01: Heartbeat,
    0x02: Olay,
    0x03: Ping,
    0x04: Pong,
    0x10: YkiSurus,
    0x11: YkiGuvenlik,
    0x12: AcilDurSifirla,
    0x13: ModKomut,
    0x14: YukKomut,
    0x15: TaretKomut,
    0x16: TaretEveGit,
    0x17: LazerKomut,
    0x18: KosuKomut,
    0x20: SurusKomut,
    0x30: KontrolDurum,
    0x31: GuvenlikDurum,
    0x40: VescTelemetri,
    0x41: IkartDurum,
    0x42: GucTelemetri,
    0x43: IkartImu,
    0x50: T3Durum,
    0x60: IstasyonGiris,
    0x61: IstasyonCikis,
}
ADDAN_SINIF = {sinif.AD: sinif for sinif in TIPTEN_SINIF.values()}

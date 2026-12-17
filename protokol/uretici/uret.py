#!/usr/bin/env python3
"""
Protokol üreticisi: protokol/mesajlar.yaml -> C, TypeScript, Python ve test vektörleri.

Çalıştırma (depo kökünden):
    python protokol/uretici/uret.py

Gereken: Python 3.10+, PyYAML (pip install pyyaml).

Çıktılar (hepsi ÜRETİLİR, elle düzenlenmez):
    firmware/ortak/include/ika_mesajlar.h
    protokol/uretilen/ts/mesajlar.ts
    protokol/uretilen/python/ika_protokol/__init__.py ve mesajlar.py
    protokol/test_vektorleri/*.json ve ika_vektorler.h (C testi için)

Dosya düzeni:
    1. yaml'ı oku ve denetle       -> Protokol nesnesi
    2. her dil için metin üret     -> c_uret, ts_uret, python_uret
    3. test vektörlerini hesapla   -> vektor_uret (struct modülüyle, üretilen koddan bağımsız)
"""

from __future__ import annotations

import json
import re
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path

import yaml

# ---------------------------------------------------------------------------
# Yollar
# ---------------------------------------------------------------------------
KOK = Path(__file__).resolve().parents[2]
YAML_YOLU = KOK / "protokol" / "mesajlar.yaml"
C_CIKTI = KOK / "firmware" / "ortak" / "include" / "ika_mesajlar.h"
TS_CIKTI = KOK / "protokol" / "uretilen" / "ts" / "mesajlar.ts"
PY_KLASOR = KOK / "protokol" / "uretilen" / "python" / "ika_protokol"
VEKTOR_KLASOR = KOK / "protokol" / "test_vektorleri"
C_VEKTOR_CIKTI = VEKTOR_KLASOR / "ika_vektorler.h"

# ---------------------------------------------------------------------------
# Temel tipler
# ---------------------------------------------------------------------------
TIP_BOYU = {"u8": 1, "i8": 1, "u16": 2, "i16": 2, "u32": 4, "i32": 4}
TIP_ARALIGI = {
    "u8": (0, 0xFF),
    "i8": (-0x80, 0x7F),
    "u16": (0, 0xFFFF),
    "i16": (-0x8000, 0x7FFF),
    "u32": (0, 0xFFFFFFFF),
    "i32": (-0x80000000, 0x7FFFFFFF),
}
STRUCT_HARFI = {"u8": "B", "i8": "b", "u16": "H", "i16": "h", "u32": "I", "i32": "i"}
C_TIPI = {
    "u8": "uint8_t",
    "i8": "int8_t",
    "u16": "uint16_t",
    "i16": "int16_t",
    "u32": "uint32_t",
    "i32": "int32_t",
}
CERCEVE_EK = 5  # tip(1) + sira(2) + crc(2)

URETILDI_UYARISI = "OTOMATİK ÜRETİLDİ. ELLE DÜZENLEMEYİN."


# ---------------------------------------------------------------------------
# Veri modeli
# ---------------------------------------------------------------------------
@dataclass
class EnumDegeri:
    ad: str
    deger: int
    yorum: str


@dataclass
class Enum:
    ad: str  # yaml'daki ad, ör. "sistem_durumu"
    degerler: list[EnumDegeri]
    yorum: str


@dataclass
class BitAlani:
    ad: str
    boyut: str  # u8 veya u16
    bitler: list[EnumDegeri]  # deger = bit numarası
    yorum: str

    @property
    def maske(self) -> int:
        m = 0
        for b in self.bitler:
            m |= 1 << b.deger
        return m


@dataclass
class Sabit:
    ad: str
    deger: int
    yazilis: str  # yaml'da nasıl yazıldıysa (ör. 0xA55A)
    yorum: str


@dataclass
class Alan:
    ad: str
    tip: str  # temel tip: u8, i16 ...
    tur: str  # "sayi", "enum" veya "bit"
    kaynak: str | None  # enum veya bit alanının adı
    aciklama: str
    birim: str


@dataclass
class Mesaj:
    tip: int
    ad: str
    aciklama: str
    alanlar: list[Alan]
    hatlar: list[dict]

    @property
    def veri_boyu(self) -> int:
        return sum(TIP_BOYU[a.tip] for a in self.alanlar)


@dataclass
class Protokol:
    surum: str
    protokol_surum: int
    sabitler: list[Sabit] = field(default_factory=list)
    enumlar: dict[str, Enum] = field(default_factory=dict)
    bitalanlari: dict[str, BitAlani] = field(default_factory=dict)
    mesajlar: list[Mesaj] = field(default_factory=list)


# ---------------------------------------------------------------------------
# İsim dönüşümleri
# ---------------------------------------------------------------------------
def pascal(ad: str) -> str:
    """'sistem_durumu' veya 'YKI_SURUS' -> 'SistemDurumu' / 'YkiSurus'."""
    return "".join(parca.capitalize() for parca in ad.lower().split("_"))


def buyuk(ad: str) -> str:
    return ad.upper()


def kucuk(ad: str) -> str:
    return ad.lower()


def c_yorum(metin: str) -> str:
    """C yorumunu bozacak '*/' dizisini temizler."""
    return metin.replace("*/", "* /")


# ---------------------------------------------------------------------------
# 1. yaml okuma
# ---------------------------------------------------------------------------
def yorum_ayir(satir: str) -> tuple[str, str]:
    """Satırı 'gövde' ve '# yorum' olarak ayırır. Tırnak içindeki # yorum sayılmaz."""
    tirnak = None
    for i, ch in enumerate(satir):
        if tirnak:
            if ch == tirnak:
                tirnak = None
        elif ch in "\"'":
            tirnak = ch
        elif ch == "#" and (i == 0 or satir[i - 1] in " \t"):
            return satir[:i], satir[i + 1 :].strip()
    return satir, ""


def yorumlari_oku(metin: str) -> dict[tuple[str, ...], tuple[str, str]]:
    """
    PyYAML yorumları atar. "VARSAYIM" notlarını koda taşımak için satır sonu yorumlarını
    burada ayrıca okuyoruz. Sonuç: (üst anahtar, alt anahtar, ...) -> (yazılış, yorum)
    """
    sonuc: dict[tuple[str, ...], tuple[str, str]] = {}
    yigin: list[tuple[int, str]] = []
    for satir in metin.splitlines():
        govde, yorum = yorum_ayir(satir)
        m = re.match(r"^(\s*)([A-Za-z0-9_]+):\s*(.*?)\s*$", govde)
        if not m:
            continue
        girinti = len(m.group(1))
        while yigin and yigin[-1][0] >= girinti:
            yigin.pop()
        yigin.append((girinti, m.group(2)))
        sonuc[tuple(k for _, k in yigin)] = (m.group(3), yorum)
    return sonuc


def hata(mesaj: str) -> None:
    print(f"HATA (mesajlar.yaml): {mesaj}", file=sys.stderr)
    sys.exit(1)


def yaml_oku(yol: Path) -> Protokol:
    metin = yol.read_text(encoding="utf-8")
    ham = yaml.safe_load(metin)
    yorumlar = yorumlari_oku(metin)

    def yorum(*anahtarlar: str) -> str:
        return yorumlar.get(anahtarlar, ("", ""))[1]

    surum = str(ham["surum"])
    sabit_ham = ham["sabitler"]
    if "PROTOKOL_SURUM" not in sabit_ham:
        hata("sabitler.PROTOKOL_SURUM yok")
    protokol_surum = int(sabit_ham["PROTOKOL_SURUM"])
    if round(float(surum) * 10) != protokol_surum:
        hata(f"surum {surum} ile PROTOKOL_SURUM {protokol_surum} uyuşmuyor (0.2 -> 2 olmalı)")

    p = Protokol(surum=surum, protokol_surum=protokol_surum)

    # Sabitler
    for ad, deger in sabit_ham.items():
        if not isinstance(deger, int):
            hata(f"sabit {ad} tam sayı değil")
        yazilis = yorumlar.get(("sabitler", ad), ("", ""))[0]
        if not yazilis.lower().startswith("0x"):
            yazilis = str(deger)
        p.sabitler.append(Sabit(ad, deger, yazilis, yorum("sabitler", ad)))

    # Hatlardaki sayısal ayarlar (port, baud) da sabit olur: HAT_YKI_T3_PORT_T3 gibi.
    for hat_adi, ayar in ham["hatlar"].items():
        for anahtar, deger in ayar.items():
            if isinstance(deger, int):
                ad = f"HAT_{buyuk(hat_adi)}_{buyuk(anahtar)}"
                p.sabitler.append(Sabit(ad, deger, str(deger), yorum("hatlar", hat_adi)))

    # Enum'lar
    for enum_adi, degerler in ham["enumlar"].items():
        liste = []
        for ad, deger in degerler.items():
            if not isinstance(deger, int) or not 0 <= deger <= 0xFF:
                hata(f"enum {enum_adi}.{ad} 0..255 aralığında değil")
            liste.append(EnumDegeri(ad, deger, yorum("enumlar", enum_adi, ad)))
        if len({d.deger for d in liste}) != len(liste):
            hata(f"enum {enum_adi} içinde aynı değer iki kez var")
        p.enumlar[enum_adi] = Enum(enum_adi, liste, yorum("enumlar", enum_adi))

    # Bit alanları
    for bit_adi, tanim in ham["bitalanlari"].items():
        boyut = tanim["boyut"]
        if boyut not in ("u8", "u16"):
            hata(f"bit alanı {bit_adi}: boyut u8 veya u16 olmalı")
        bitler = []
        for ad, bit in tanim["bitler"].items():
            if not 0 <= bit < TIP_BOYU[boyut] * 8:
                hata(f"bit alanı {bit_adi}.{ad}: bit {bit} sığmıyor")
            bitler.append(EnumDegeri(ad, bit, yorum("bitalanlari", bit_adi, "bitler", ad)))
        if len({b.deger for b in bitler}) != len(bitler):
            hata(f"bit alanı {bit_adi} içinde aynı bit iki kez var")
        p.bitalanlari[bit_adi] = BitAlani(bit_adi, boyut, bitler, yorum("bitalanlari", bit_adi))

    # Mesajlar
    sabit_adlari = {s.ad for s in p.sabitler}
    for m in ham["mesajlar"]:
        ad = m["ad"]
        tip = m["id"]
        if not 0 < tip <= 0xFF:
            hata(f"{ad}: id 1..255 olmalı")
        for h in m["hatlar"]:
            if h["hat"] not in ham["hatlar"]:
                hata(f"{ad}: bilinmeyen hat {h['hat']}")
            periyot = h["periyot"]
            if not (isinstance(periyot, int) or periyot == "olay" or periyot in sabit_adlari):
                hata(f"{ad}: periyot '{periyot}' sayı, 'olay' veya sabit adı olmalı")
        alanlar = []
        for a in m["alanlar"]:
            tip_metni = a["tip"]
            if tip_metni.startswith("enum:"):
                kaynak = tip_metni[5:]
                if kaynak not in p.enumlar:
                    hata(f"{ad}.{a['ad']}: bilinmeyen enum {kaynak}")
                alan = Alan(a["ad"], "u8", "enum", kaynak, a.get("aciklama", ""), a.get("birim", ""))
            elif tip_metni.startswith("bit:"):
                kaynak = tip_metni[4:]
                if kaynak not in p.bitalanlari:
                    hata(f"{ad}.{a['ad']}: bilinmeyen bit alanı {kaynak}")
                boyut = p.bitalanlari[kaynak].boyut
                alan = Alan(a["ad"], boyut, "bit", kaynak, a.get("aciklama", ""), a.get("birim", ""))
            elif tip_metni in TIP_BOYU:
                alan = Alan(a["ad"], tip_metni, "sayi", None, a.get("aciklama", ""), a.get("birim", ""))
            else:
                hata(f"{ad}.{a['ad']}: bilinmeyen tip {tip_metni}")
            alanlar.append(alan)
        if len({a.ad for a in alanlar}) != len(alanlar):
            hata(f"{ad}: aynı alan adı iki kez var")
        p.mesajlar.append(Mesaj(tip, ad, m.get("aciklama", ""), alanlar, m["hatlar"]))

    if len({m.tip for m in p.mesajlar}) != len(p.mesajlar):
        hata("aynı mesaj id'si iki kez var")
    if len({m.ad for m in p.mesajlar}) != len(p.mesajlar):
        hata("aynı mesaj adı iki kez var")

    # TS ve Python'da aynı ada sahip iki üst düzey isim olmasın.
    isimler = [pascal(e) for e in p.enumlar] + [pascal(b) for b in p.bitalanlari]
    isimler += [pascal(m.ad) for m in p.mesajlar]
    isimler += [s.ad for s in p.sabitler] + [f"{buyuk(b)}_MASKE" for b in p.bitalanlari]
    tekrar = {i for i in isimler if isimler.count(i) > 1}
    if tekrar:
        hata(f"üretilen isimler çakışıyor: {sorted(tekrar)}")

    return p


def hat_ozeti(m: Mesaj) -> str:
    return ", ".join(f"{h['hat']} {h['yon']} ({h['periyot']})" for h in m.hatlar)


def alan_notu(a: Alan) -> str:
    """Alanın yanına yazılacak kısa açıklama."""
    parcalar = []
    if a.tur == "enum":
        parcalar.append(f"enum {a.kaynak}")
    if a.tur == "bit":
        parcalar.append(f"bit alanı {a.kaynak}")
    if a.birim:
        parcalar.append(f"[{a.birim}]")
    if a.aciklama:
        parcalar.append(a.aciklama)
    return " ".join(parcalar)


# ---------------------------------------------------------------------------
# 2a. C üretimi
# ---------------------------------------------------------------------------
C_YARDIMCILAR = r"""
/* ---------------------------------------------------------------------------
 * Çerçeve: [tip u8][sira u16][veri][crc16 u16], hepsi little-endian.
 * ------------------------------------------------------------------------- */
#define IKA_CERCEVE_EK 5 /* tip + sira + crc */

/* Çözme sonucu. TS ve Python'daki hata adlarıyla aynı. */
typedef enum {
    IKA_COZ_TAMAM = 0,
    IKA_COZ_KISA,    /* 5 bayttan kısa */
    IKA_COZ_CRC,     /* CRC tutmuyor */
    IKA_COZ_TIP,     /* bilinmeyen veya beklenmeyen tip */
    IKA_COZ_UZUNLUK, /* uzunluk tipe uymuyor */
    IKA_COZ_ENUM,    /* enum alanında tanımsız değer */
    IKA_COZ_BIT      /* bit alanında tanımsız bit 1 */
} ika_coz_sonuc_t;

static inline const char *ika_coz_sonuc_adi(ika_coz_sonuc_t s)
{
    switch (s) {
    case IKA_COZ_TAMAM: return "TAMAM";
    case IKA_COZ_KISA: return "KISA";
    case IKA_COZ_CRC: return "CRC";
    case IKA_COZ_TIP: return "TIP";
    case IKA_COZ_UZUNLUK: return "UZUNLUK";
    case IKA_COZ_ENUM: return "ENUM";
    case IKA_COZ_BIT: return "BIT";
    }
    return "?";
}

/* Bayt yazma/okuma yardımcıları (little-endian). Yazanlar ilerlemiş işaretçiyi döndürür. */
static inline uint8_t *ika_ic_yaz_u8(uint8_t *p, uint8_t v) { p[0] = v; return p + 1; }
static inline uint8_t *ika_ic_yaz_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)(v >> 8);
    return p + 2;
}
static inline uint8_t *ika_ic_yaz_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)((v >> 8) & 0xFF);
    p[2] = (uint8_t)((v >> 16) & 0xFF);
    p[3] = (uint8_t)(v >> 24);
    return p + 4;
}
static inline uint8_t ika_ic_oku_u8(const uint8_t *p) { return p[0]; }
static inline uint16_t ika_ic_oku_u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}
static inline uint32_t ika_ic_oku_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* Başlığı (tip + sira) yazar, veri kısmının başını döndürür. */
static inline uint8_t *ika_ic_baslik_yaz(uint8_t *tampon, uint8_t tip, uint16_t sira)
{
    tampon[0] = tip;
    return ika_ic_yaz_u16(tampon + 1, sira);
}

/* Verinin arkasına CRC ekler, toplam çerçeve boyunu döndürür. */
static inline size_t ika_ic_crc_ekle(uint8_t *tampon, size_t veri_boyu)
{
    uint16_t crc = ika_crc16(tampon, 3 + veri_boyu);
    ika_ic_yaz_u16(tampon + 3 + veri_boyu, crc);
    return veri_boyu + IKA_CERCEVE_EK;
}

/* Paketin CRC'sini kontrol eder (paketin tipini bilmeden). */
static inline bool ika_ic_crc_dogru(const uint8_t *paket, size_t boy)
{
    return ika_crc16(paket, boy - 2) == ika_ic_oku_u16(paket + boy - 2);
}
"""


def c_uret(p: Protokol) -> str:
    s: list[str] = []
    yaz = s.append

    yaz(f"/* {URETILDI_UYARISI}")
    yaz(" * Kaynak: protokol/mesajlar.yaml (surum " + p.surum + ")")
    yaz(" * Üretici: protokol/uretici/uret.py")
    yaz(" * Değişiklik gerekiyorsa yaml'ı düzenleyip üreticiyi yeniden çalıştırın. */")
    yaz("#ifndef IKA_MESAJLAR_H")
    yaz("#define IKA_MESAJLAR_H")
    yaz("")
    yaz("#include <stdbool.h>")
    yaz("#include <stddef.h>")
    yaz("#include <stdint.h>")
    yaz("")
    yaz('#include "ika_crc16.h"')
    yaz("")
    yaz("#ifdef __cplusplus")
    yaz('extern "C" {')
    yaz("#endif")

    # Sabitler
    yaz("")
    yaz("/* ---------------------------------------------------------------------------")
    yaz(" * Sabitler")
    yaz(" * ------------------------------------------------------------------------- */")
    for sb in p.sabitler:
        not_ = f" /* {c_yorum(sb.yorum)} */" if sb.yorum else ""
        yaz(f"#define IKA_{sb.ad} {sb.yazilis}{not_}")

    # Enum'lar
    yaz("")
    yaz("/* ---------------------------------------------------------------------------")
    yaz(" * Enum'lar. Pakette u8 olarak gider. ika_X_gecerli() tanımsız değeri yakalar.")
    yaz(" * ------------------------------------------------------------------------- */")
    for e in p.enumlar.values():
        yaz("")
        if e.yorum:
            yaz(f"/* {e.ad}: {c_yorum(e.yorum)} */")
        yaz("typedef enum {")
        for d in e.degerler:
            not_ = f" /* {c_yorum(d.yorum)} */" if d.yorum else ""
            yaz(f"    IKA_{buyuk(e.ad)}_{d.ad} = {d.deger},{not_}")
        yaz(f"}} ika_{e.ad}_t;")
        yaz(f"static inline bool ika_{e.ad}_gecerli(uint8_t deger)")
        yaz("{")
        yaz("    switch (deger) {")
        for d in e.degerler:
            yaz(f"    case {d.deger}:")
        yaz("        return true;")
        yaz("    default:")
        yaz("        return false;")
        yaz("    }")
        yaz("}")

    # Bit alanları
    yaz("")
    yaz("/* ---------------------------------------------------------------------------")
    yaz(" * Bit alanları. MASKE dışındaki bitler her zaman 0 olmalı.")
    yaz(" * ------------------------------------------------------------------------- */")
    for b in p.bitalanlari.values():
        yaz("")
        if b.yorum:
            yaz(f"/* {b.ad}: {c_yorum(b.yorum)} */")
        for bit in b.bitler:
            not_ = f" /* {c_yorum(bit.yorum)} */" if bit.yorum else ""
            yaz(f"#define IKA_{buyuk(b.ad)}_{bit.ad} (1u << {bit.deger}){not_}")
        yaz(f"#define IKA_{buyuk(b.ad)}_MASKE 0x{b.maske:04X}u")

    yaz(C_YARDIMCILAR)

    # Mesajlar
    yaz("/* ---------------------------------------------------------------------------")
    yaz(" * Mesajlar")
    yaz(" *   ika_X_paketle(): çerçeveyi yazar, boyunu döndürür. Tampon yetmezse veya")
    yaz(" *                    enum/bit alanı geçersizse 0 döndürür.")
    yaz(" *   ika_X_coz():     çerçeveyi denetler ve çözer. IKA_COZ_TAMAM değilse paket atılır.")
    yaz(" * ------------------------------------------------------------------------- */")
    maks_veri = 0
    for m in p.mesajlar:
        maks_veri = max(maks_veri, m.veri_boyu)
        A = buyuk(m.ad)
        a = kucuk(m.ad)
        yaz("")
        yaz(f"/* {m.ad} (0x{m.tip:02X}): {c_yorum(m.aciklama)}")
        yaz(f" * Hatlar: {c_yorum(hat_ozeti(m))} */")
        yaz(f"#define IKA_{A}_TIP 0x{m.tip:02X}")
        yaz(f"#define IKA_{A}_VERI_BOYU {m.veri_boyu}")
        yaz("typedef struct {")
        for al in m.alanlar:
            not_ = alan_notu(al)
            not_ = f" /* {c_yorum(not_)} */" if not_ else ""
            yaz(f"    {C_TIPI[al.tip]} {al.ad};{not_}")
        yaz(f"}} ika_{a}_t;")

        # paketle
        yaz("")
        yaz(f"static inline size_t ika_{a}_paketle(const ika_{a}_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)")
        yaz("{")
        yaz(f"    if (tampon_boyu < IKA_{A}_VERI_BOYU + IKA_CERCEVE_EK) return 0;")
        for al in m.alanlar:
            if al.tur == "enum":
                yaz(f"    if (!ika_{al.kaynak}_gecerli(m->{al.ad})) return 0;")
            if al.tur == "bit":
                yaz(f"    if (m->{al.ad} & ~IKA_{buyuk(al.kaynak)}_MASKE) return 0;")
        yaz(f"    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_{A}_TIP, sira);")
        for al in m.alanlar:
            bit = TIP_BOYU[al.tip] * 8
            yaz(f"    p = ika_ic_yaz_u{bit}(p, (uint{bit}_t)m->{al.ad});")
        if not m.alanlar:
            yaz("    (void)p;")
        yaz(f"    return ika_ic_crc_ekle(tampon, IKA_{A}_VERI_BOYU);")
        yaz("}")

        # coz
        yaz("")
        yaz(f"static inline ika_coz_sonuc_t ika_{a}_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_{a}_t *m)")
        yaz("{")
        yaz("    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;")
        yaz("    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;")
        yaz(f"    if (paket[0] != IKA_{A}_TIP) return IKA_COZ_TIP;")
        yaz(f"    if (boy != IKA_{A}_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;")
        yaz("    *sira = ika_ic_oku_u16(paket + 1);")
        yaz("    const uint8_t *p = paket + 3;")
        for al in m.alanlar:
            bit = TIP_BOYU[al.tip] * 8
            yaz(f"    m->{al.ad} = ({C_TIPI[al.tip]})ika_ic_oku_u{bit}(p);")
            yaz(f"    p += {TIP_BOYU[al.tip]};")
        if not m.alanlar:
            yaz("    (void)p;")
        for al in m.alanlar:
            if al.tur == "enum":
                yaz(f"    if (!ika_{al.kaynak}_gecerli(m->{al.ad})) return IKA_COZ_ENUM;")
            if al.tur == "bit":
                yaz(f"    if (m->{al.ad} & ~IKA_{buyuk(al.kaynak)}_MASKE) return IKA_COZ_BIT;")
        yaz("    return IKA_COZ_TAMAM;")
        yaz("}")

    # Genel yardımcılar
    yaz("")
    yaz("/* ---------------------------------------------------------------------------")
    yaz(" * Genel: tipi bilinmeyen bir paketi önce bununla denetleyip sonra")
    yaz(" * tipine göre ika_X_coz() çağrılır.")
    yaz(" * ------------------------------------------------------------------------- */")
    yaz(f"#define IKA_MAKS_VERI_BOYU {maks_veri}")
    yaz("#define IKA_MAKS_CERCEVE_BOYU (IKA_MAKS_VERI_BOYU + IKA_CERCEVE_EK)")
    yaz("")
    yaz("/* Tipin veri boyu; bilinmeyen tip için -1. */")
    yaz("static inline int ika_veri_boyu(uint8_t tip)")
    yaz("{")
    yaz("    switch (tip) {")
    for m in p.mesajlar:
        yaz(f"    case IKA_{buyuk(m.ad)}_TIP: return IKA_{buyuk(m.ad)}_VERI_BOYU;")
    yaz("    default: return -1;")
    yaz("    }")
    yaz("}")
    yaz("")
    yaz("/* Kayıt ve hata ayıklama için mesaj adı. */")
    yaz("static inline const char *ika_mesaj_adi(uint8_t tip)")
    yaz("{")
    yaz("    switch (tip) {")
    for m in p.mesajlar:
        yaz(f'    case IKA_{buyuk(m.ad)}_TIP: return "{m.ad}";')
    yaz('    default: return "?";')
    yaz("    }")
    yaz("}")
    yaz("")
    yaz("/* Uzunluk, CRC ve tipi denetler; tip ve sırayı verir. Alanları çözmez. */")
    yaz("static inline ika_coz_sonuc_t ika_cerceve_denetle(const uint8_t *paket, size_t boy, uint8_t *tip, uint16_t *sira)")
    yaz("{")
    yaz("    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;")
    yaz("    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;")
    yaz("    int veri_boyu = ika_veri_boyu(paket[0]);")
    yaz("    if (veri_boyu < 0) return IKA_COZ_TIP;")
    yaz("    if (boy != (size_t)veri_boyu + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;")
    yaz("    *tip = paket[0];")
    yaz("    *sira = ika_ic_oku_u16(paket + 1);")
    yaz("    return IKA_COZ_TAMAM;")
    yaz("}")
    yaz("")
    yaz("#ifdef __cplusplus")
    yaz("}")
    yaz("#endif")
    yaz("")
    yaz("#endif /* IKA_MESAJLAR_H */")
    return "\n".join(s) + "\n"


# ---------------------------------------------------------------------------
# 2b. TypeScript üretimi
# ---------------------------------------------------------------------------
TS_CALISMA_ZAMANI = r"""
// ---------------------------------------------------------------------------
// Çerçeve: [tip u8][sira u16][veri][crc16 u16], hepsi little-endian.
// ---------------------------------------------------------------------------
export const CERCEVE_EK = 5; // tip + sira + crc

export type TemelTip = 'u8' | 'i8' | 'u16' | 'i16' | 'u32' | 'i32';

export interface AlanTanimi {
  ad: string;
  tip: TemelTip;
  enumDegerleri?: readonly number[]; // varsa değer bunlardan biri olmalı
  bitMaskesi?: number; // varsa maske dışındaki bitler 0 olmalı
}

export interface MesajTanimi {
  tip: number;
  veriBoyu: number;
  alanlar: readonly AlanTanimi[];
}

// Çözme hatası adları. C (IKA_COZ_*) ve Python (CozHatasi.neden) ile aynı.
export type CozHatasi = 'KISA' | 'CRC' | 'TIP' | 'UZUNLUK' | 'ENUM' | 'BIT';

const TIP_BOYU: Record<TemelTip, number> = { u8: 1, i8: 1, u16: 2, i16: 2, u32: 4, i32: 4 };
const TIP_ARALIGI: Record<TemelTip, [number, number]> = {
  u8: [0, 0xff],
  i8: [-0x80, 0x7f],
  u16: [0, 0xffff],
  i16: [-0x8000, 0x7fff],
  u32: [0, 0xffffffff],
  i32: [-0x80000000, 0x7fffffff],
};

// CRC-16/CCITT-FALSE. "123456789" -> 0x29B1.
export function crc16(veri: Uint8Array): number {
  let crc = 0xffff;
  for (const bayt of veri) {
    crc ^= bayt << 8;
    for (let bit = 0; bit < 8; bit++) {
      crc = crc & 0x8000 ? ((crc << 1) ^ 0x1021) & 0xffff : (crc << 1) & 0xffff;
    }
  }
  return crc;
}

// COBS kodlama. Sondaki 0x00 ayırıcıyı EKLEMEZ.
export function cobsKodla(veri: Uint8Array): Uint8Array {
  const cikis: number[] = [0];
  let kodYeri = 0;
  let kod = 1;
  for (const bayt of veri) {
    if (bayt === 0) {
      cikis[kodYeri] = kod;
      kodYeri = cikis.length;
      cikis.push(0);
      kod = 1;
    } else {
      cikis.push(bayt);
      kod++;
      if (kod === 0xff) {
        cikis[kodYeri] = kod;
        kodYeri = cikis.length;
        cikis.push(0);
        kod = 1;
      }
    }
  }
  cikis[kodYeri] = kod;
  return Uint8Array.from(cikis);
}

// COBS çözme. Girişte ayırıcı (0x00) olmamalı. Bozuksa null döndürür.
export function cobsCoz(veri: Uint8Array): Uint8Array | null {
  const cikis: number[] = [];
  let i = 0;
  while (i < veri.length) {
    const kod = veri[i++];
    if (kod === 0) return null;
    for (let k = 1; k < kod; k++) {
      if (i >= veri.length || veri[i] === 0) return null;
      cikis.push(veri[i++]);
    }
    if (kod !== 0xff && i < veri.length) cikis.push(0);
  }
  return Uint8Array.from(cikis);
}

function degerYaz(dv: DataView, yer: number, tip: TemelTip, deger: number): void {
  switch (tip) {
    case 'u8': dv.setUint8(yer, deger); break;
    case 'i8': dv.setInt8(yer, deger); break;
    case 'u16': dv.setUint16(yer, deger, true); break;
    case 'i16': dv.setInt16(yer, deger, true); break;
    case 'u32': dv.setUint32(yer, deger, true); break;
    case 'i32': dv.setInt32(yer, deger, true); break;
  }
}

function degerOku(dv: DataView, yer: number, tip: TemelTip): number {
  switch (tip) {
    case 'u8': return dv.getUint8(yer);
    case 'i8': return dv.getInt8(yer);
    case 'u16': return dv.getUint16(yer, true);
    case 'i16': return dv.getInt16(yer, true);
    case 'u32': return dv.getUint32(yer, true);
    case 'i32': return dv.getInt32(yer, true);
  }
}

// Alan değeri gönderilebilir mi? Değilse hata adını, uygunsa null döndürür.
function alanHatasi(alan: AlanTanimi, deger: number): CozHatasi | 'ARALIK' | null {
  const [enAz, enCok] = TIP_ARALIGI[alan.tip];
  if (!Number.isInteger(deger) || deger < enAz || deger > enCok) return 'ARALIK';
  if (alan.enumDegerleri && !alan.enumDegerleri.includes(deger)) return 'ENUM';
  if (alan.bitMaskesi !== undefined && (deger & ~alan.bitMaskesi) !== 0) return 'BIT';
  return null;
}

// Mesajı çerçeveler (COBS'suz). Hatalı alan değerinde RangeError fırlatır.
export function paketle<A extends MesajAdi>(ad: A, mesaj: MesajTipleri[A], sira: number): Uint8Array {
  const tanim = MESAJ_TANIMLARI[ad];
  const paket = new Uint8Array(tanim.veriBoyu + CERCEVE_EK);
  const dv = new DataView(paket.buffer);
  dv.setUint8(0, tanim.tip);
  dv.setUint16(1, sira & 0xffff, true);
  const degerler = mesaj as unknown as Record<string, number>;
  let yer = 3;
  for (const alan of tanim.alanlar) {
    const deger = degerler[alan.ad];
    const sorun = alanHatasi(alan, deger);
    if (sorun) throw new RangeError(`${ad}.${alan.ad} = ${deger}: ${sorun}`);
    degerYaz(dv, yer, alan.tip, deger);
    yer += TIP_BOYU[alan.tip];
  }
  dv.setUint16(yer, crc16(paket.subarray(0, yer)), true);
  return paket;
}

export type CozSonucu =
  | { [A in MesajAdi]: { tamam: true; ad: A; tip: number; sira: number; mesaj: MesajTipleri[A] } }[MesajAdi]
  | { tamam: false; hata: CozHatasi };

// Çerçeveyi (COBS'suz) denetler ve çözer.
export function coz(paket: Uint8Array): CozSonucu {
  if (paket.length < CERCEVE_EK) return { tamam: false, hata: 'KISA' };
  const dv = new DataView(paket.buffer, paket.byteOffset, paket.byteLength);
  const crcYeri = paket.length - 2;
  if (crc16(paket.subarray(0, crcYeri)) !== dv.getUint16(crcYeri, true)) return { tamam: false, hata: 'CRC' };
  const ad = TIPTEN_AD.get(paket[0]);
  if (ad === undefined) return { tamam: false, hata: 'TIP' };
  const tanim = MESAJ_TANIMLARI[ad];
  if (paket.length !== tanim.veriBoyu + CERCEVE_EK) return { tamam: false, hata: 'UZUNLUK' };
  const mesaj: Record<string, number> = {};
  let yer = 3;
  for (const alan of tanim.alanlar) {
    mesaj[alan.ad] = degerOku(dv, yer, alan.tip);
    yer += TIP_BOYU[alan.tip];
  }
  for (const alan of tanim.alanlar) {
    const sorun = alanHatasi(alan, mesaj[alan.ad]);
    if (sorun === 'ENUM' || sorun === 'BIT') return { tamam: false, hata: sorun };
  }
  // Alanlar tanım tablosundan okunduğu için mesaj, ad'a ait arayüze uyar.
  return { tamam: true, ad, tip: tanim.tip, sira: dv.getUint16(1, true), mesaj } as unknown as CozSonucu;
}
"""


def ts_uret(p: Protokol) -> str:
    s: list[str] = []
    yaz = s.append
    yaz(f"// {URETILDI_UYARISI}")
    yaz(f"// Kaynak: protokol/mesajlar.yaml (surum {p.surum})")
    yaz("// Üretici: protokol/uretici/uret.py")
    yaz("/* eslint-disable */")

    yaz("")
    yaz("// ---------------------------------------------------------------------------")
    yaz("// Sabitler")
    yaz("// ---------------------------------------------------------------------------")
    for sb in p.sabitler:
        not_ = f" // {sb.yorum}" if sb.yorum else ""
        yaz(f"export const {sb.ad} = {sb.yazilis};{not_}")

    yaz("")
    yaz("// ---------------------------------------------------------------------------")
    yaz("// Enum'lar")
    yaz("// ---------------------------------------------------------------------------")
    for e in p.enumlar.values():
        T = pascal(e.ad)
        yaz("")
        if e.yorum:
            yaz(f"// {e.ad}: {e.yorum}")
        yaz(f"export const {T} = {{")
        for d in e.degerler:
            not_ = f" // {d.yorum}" if d.yorum else ""
            yaz(f"  {d.ad}: {d.deger},{not_}")
        yaz("} as const;")
        yaz(f"export type {T} = (typeof {T})[keyof typeof {T}];")

    yaz("")
    yaz("// ---------------------------------------------------------------------------")
    yaz("// Bit alanları (değerler maskedir). MASKE dışındaki bitler 0 olmalı.")
    yaz("// ---------------------------------------------------------------------------")
    for b in p.bitalanlari.values():
        T = pascal(b.ad)
        yaz("")
        if b.yorum:
            yaz(f"// {b.ad}: {b.yorum}")
        yaz(f"export const {T} = {{")
        for bit in b.bitler:
            not_ = f" // {bit.yorum}" if bit.yorum else ""
            yaz(f"  {bit.ad}: 0x{1 << bit.deger:04x},{not_}")
        yaz("} as const;")
        yaz(f"export const {buyuk(b.ad)}_MASKE = 0x{b.maske:04x};")

    yaz("")
    yaz("// ---------------------------------------------------------------------------")
    yaz("// Mesajlar (alan adları yaml ile aynı; WebSocket JSON'u da bu adları kullanır)")
    yaz("// ---------------------------------------------------------------------------")
    for m in p.mesajlar:
        yaz("")
        yaz(f"/** {m.ad} (0x{m.tip:02X}): {m.aciklama}")
        yaz(f" *  Hatlar: {hat_ozeti(m)} */")
        yaz(f"export interface {pascal(m.ad)} {{")
        for al in m.alanlar:
            tip = pascal(al.kaynak) if al.tur == "enum" else "number"
            not_ = alan_notu(al)
            not_ = f" // {not_}" if not_ else ""
            yaz(f"  {al.ad}: {tip};{not_}")
        yaz("}")

    yaz("")
    yaz("export interface MesajTipleri {")
    for m in p.mesajlar:
        yaz(f"  {m.ad}: {pascal(m.ad)};")
    yaz("}")
    yaz("export type MesajAdi = keyof MesajTipleri;")
    yaz("")
    yaz("export const MESAJ_TANIMLARI: Record<MesajAdi, MesajTanimi> = {")
    for m in p.mesajlar:
        yaz(f"  {m.ad}: {{")
        yaz(f"    tip: 0x{m.tip:02x},")
        yaz(f"    veriBoyu: {m.veri_boyu},")
        yaz("    alanlar: [")
        for al in m.alanlar:
            ek = ""
            if al.tur == "enum":
                degerler = ", ".join(str(d.deger) for d in p.enumlar[al.kaynak].degerler)
                ek = f", enumDegerleri: [{degerler}]"
            if al.tur == "bit":
                ek = f", bitMaskesi: {buyuk(al.kaynak)}_MASKE"
            yaz(f"      {{ ad: '{al.ad}', tip: '{al.tip}'{ek} }},")
        yaz("    ],")
        yaz("  },")
    yaz("};")
    yaz("")
    yaz("// Tip numarasından mesaj adı.")
    yaz("export const TIPTEN_AD = new Map<number, MesajAdi>(")
    yaz("  (Object.keys(MESAJ_TANIMLARI) as MesajAdi[]).map((ad) => [MESAJ_TANIMLARI[ad].tip, ad]),")
    yaz(");")
    yaz(TS_CALISMA_ZAMANI)
    return "\n".join(s).rstrip() + "\n"


# ---------------------------------------------------------------------------
# 2c. Python üretimi
# ---------------------------------------------------------------------------
PY_CALISMA_ZAMANI = r'''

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
'''


def python_uret(p: Protokol) -> str:
    s: list[str] = []
    yaz = s.append
    yaz(f"# {URETILDI_UYARISI}")
    yaz(f"# Kaynak: protokol/mesajlar.yaml (surum {p.surum})")
    yaz("# Üretici: protokol/uretici/uret.py")
    yaz('"""Minval İKA protokolü: sabitler, enum\'lar, mesaj sınıfları, paketle/coz, CRC ve COBS."""')
    yaz("")
    yaz("from __future__ import annotations")
    yaz("")
    yaz("import struct")
    yaz("from dataclasses import dataclass")
    yaz("from enum import IntEnum, IntFlag")
    yaz("from typing import ClassVar")
    yaz("")
    yaz("# ---------------------------------------------------------------------------")
    yaz("# Sabitler")
    yaz("# ---------------------------------------------------------------------------")
    for sb in p.sabitler:
        not_ = f"  # {sb.yorum}" if sb.yorum else ""
        yaz(f"{sb.ad} = {sb.yazilis}{not_}")

    yaz("")
    yaz("# ---------------------------------------------------------------------------")
    yaz("# Enum'lar (mesaj alanlarında düz int olarak tutulur)")
    yaz("# ---------------------------------------------------------------------------")
    for e in p.enumlar.values():
        yaz("")
        yaz("")
        yaz(f"class {pascal(e.ad)}(IntEnum):")
        yaz(f'    """{e.ad}{": " + e.yorum if e.yorum else ""}"""')
        yaz("")
        for d in e.degerler:
            not_ = f"  # {d.yorum}" if d.yorum else ""
            yaz(f"    {d.ad} = {d.deger}{not_}")

    yaz("")
    yaz("# ---------------------------------------------------------------------------")
    yaz("# Bit alanları. MASKE dışındaki bitler 0 olmalı.")
    yaz("# ---------------------------------------------------------------------------")
    for b in p.bitalanlari.values():
        yaz("")
        yaz("")
        yaz(f"class {pascal(b.ad)}(IntFlag):")
        yaz(f'    """{b.ad}{": " + b.yorum if b.yorum else ""}"""')
        yaz("")
        for bit in b.bitler:
            not_ = f"  # {bit.yorum}" if bit.yorum else ""
            yaz(f"    {bit.ad} = 1 << {bit.deger}{not_}")
        yaz("")
        yaz("")
        yaz(f"{buyuk(b.ad)}_MASKE = 0x{b.maske:04X}")

    yaz(PY_CALISMA_ZAMANI.rstrip())

    yaz("")
    yaz("")
    yaz("# ---------------------------------------------------------------------------")
    yaz("# Mesajlar (alan adları yaml ile aynı)")
    yaz("# ---------------------------------------------------------------------------")
    for m in p.mesajlar:
        yaz("")
        yaz("")
        yaz("@dataclass")
        yaz(f"class {pascal(m.ad)}:")
        yaz(f'    """{m.ad} (0x{m.tip:02X}): {m.aciklama}')
        yaz("")
        yaz(f'    Hatlar: {hat_ozeti(m)}"""')
        yaz("")
        yaz(f"    TIP: ClassVar[int] = 0x{m.tip:02X}")
        yaz(f'    AD: ClassVar[str] = "{m.ad}"')
        yaz(f"    VERI_BOYU: ClassVar[int] = {m.veri_boyu}")
        bicim = "<" + "".join(STRUCT_HARFI[a.tip] for a in m.alanlar)
        yaz(f'    _BICIM: ClassVar[str] = "{bicim}"')
        yaz("    _ALANLAR: ClassVar[tuple] = (")
        for al in m.alanlar:
            gecerli = "None"
            maske = "None"
            if al.tur == "enum":
                gecerli = "frozenset({" + ", ".join(str(d.deger) for d in p.enumlar[al.kaynak].degerler) + "})"
            if al.tur == "bit":
                maske = f"{buyuk(al.kaynak)}_MASKE"
            yaz(f'        ("{al.ad}", "{al.tip}", {gecerli}, {maske}),')
        yaz("    )")
        yaz("")
        for al in m.alanlar:
            not_ = alan_notu(al)
            not_ = f"  # {not_}" if not_ else ""
            yaz(f"    {al.ad}: int = 0{not_}")

    yaz("")
    yaz("")
    yaz("# Tip numarasından ve addan sınıf.")
    yaz("TIPTEN_SINIF = {")
    for m in p.mesajlar:
        yaz(f"    0x{m.tip:02X}: {pascal(m.ad)},")
    yaz("}")
    yaz("ADDAN_SINIF = {sinif.AD: sinif for sinif in TIPTEN_SINIF.values()}")
    return "\n".join(s) + "\n"


PY_INIT = f'''# {URETILDI_UYARISI}
"""Minval İKA protokolü. Kullanım: from ika_protokol import paketle, coz, YkiSurus ..."""

from .mesajlar import *  # noqa: F401,F403
'''


# ---------------------------------------------------------------------------
# 3. Test vektörleri
# Üretilen koddan BAĞIMSIZ olarak struct modülüyle hesaplanır. Böylece testler
# üretilen kodu (3 dilde) gerçekten bir dış kaynağa karşı doğrular.
# ---------------------------------------------------------------------------
def ref_crc16(veri: bytes) -> int:
    crc = 0xFFFF
    for bayt in veri:
        crc ^= bayt << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def ref_cobs(veri: bytes) -> bytes:
    cikis = bytearray([0])
    kod_yeri, kod = 0, 1
    for bayt in veri:
        if bayt == 0:
            cikis[kod_yeri] = kod
            kod_yeri, kod = len(cikis), 1
            cikis.append(0)
        else:
            cikis.append(bayt)
            kod += 1
            if kod == 0xFF:
                cikis[kod_yeri] = kod
                kod_yeri, kod = len(cikis), 1
                cikis.append(0)
    cikis[kod_yeri] = kod
    return bytes(cikis)


def ornek_deger(p: Protokol, m: Mesaj, sira_no: int, al: Alan) -> int:
    """Her alan için belirleyici (her çalıştırmada aynı) ama çeşitli bir örnek değer."""
    if al.ad == "protokol_surum":
        return p.protokol_surum
    if al.tur == "enum":
        degerler = [d.deger for d in p.enumlar[al.kaynak].degerler]
        return degerler[(m.tip + sira_no) % len(degerler)]
    if al.tur == "bit":
        bitler = [b.deger for b in p.bitalanlari[al.kaynak].bitler]
        secilen = [b for k, b in enumerate(bitler) if (k + m.tip + sira_no) % 2 == 0]
        return sum(1 << b for b in secilen)
    en_az, en_cok = TIP_ARALIGI[al.tip]
    aralik = en_cok - en_az + 1
    karisik = ((m.tip * 7919 + sira_no * 104729 + 12345) * 2654435761) % aralik
    return en_az + karisik


def vektor_uret(p: Protokol) -> dict[str, dict]:
    dosyalar: dict[str, dict] = {}
    for m in p.mesajlar:
        alanlar = {al.ad: ornek_deger(p, m, i, al) for i, al in enumerate(m.alanlar)}
        sira = m.tip << 8  # alt bayt 0: COBS'un sıfır işlemesini de dener
        bicim = "<BH" + "".join(STRUCT_HARFI[a.tip] for a in m.alanlar)
        govde = struct.pack(bicim, m.tip, sira, *alanlar.values())
        cerceve = govde + struct.pack("<H", ref_crc16(govde))
        dosyalar[f"{kucuk(m.ad)}.json"] = {
            "ad": m.ad,
            "tip": m.tip,
            "sira": sira,
            "alanlar": alanlar,
            "cerceve_hex": cerceve.hex(),
            "cobs_hex": (ref_cobs(cerceve) + b"\x00").hex(),
        }

    # Mesajdan bağımsız CRC ve COBS örnekleri
    cobs_ornekleri = [b"", b"\x00", b"\x00\x00", b"\x11\x22\x00\x33", b"\x11\x00\x00\x00",
                      bytes(range(1, 255)), bytes(range(1, 256)), bytes(range(0, 256))]
    dosyalar["_ortak.json"] = {
        "aciklama": "CRC ve COBS örnekleri. cobs_hex sondaki 0x00 ayırıcıyı İÇERMEZ.",
        "crc16": [
            {"veri_hex": b"123456789".hex(), "crc": 0x29B1},
            {"veri_hex": "", "crc": ref_crc16(b"")},
        ],
        "cobs": [{"veri_hex": v.hex(), "cobs_hex": ref_cobs(v).hex()} for v in cobs_ornekleri],
    }
    return dosyalar


def c_sayi(deger: int, tip: str) -> str:
    """C kaynağında tam sayı yazar (int32 en küçük değeri ve u32 için güvenli biçim)."""
    if tip == "i32" and deger == -0x80000000:
        return "(-2147483647 - 1)"
    if tip == "u32":
        return f"{deger}u"
    return str(deger)


def c_bayt_dizisi(veri: bytes) -> str:
    return ", ".join(f"0x{b:02X}" for b in veri) if veri else "0x00"


def c_vektor_uret(p: Protokol, vektorler: dict[str, dict]) -> str:
    """C testi için vektörler: her mesaj için paketle/coz deneyen bir fonksiyon + COBS örnekleri."""
    s: list[str] = []
    yaz = s.append
    yaz(f"/* {URETILDI_UYARISI}")
    yaz(" * C test vektörleri. Kaynak: protokol/test_vektorleri/*.json (uret.py ile aynı anda üretilir).")
    yaz(" * Yalnızca firmware/ortak/test/test_protokol.c içinden kullanılır. */")
    yaz("#ifndef IKA_VEKTORLER_H")
    yaz("#define IKA_VEKTORLER_H")
    yaz("")
    yaz("#include <string.h>")
    yaz('#include "ika_mesajlar.h"')
    yaz("")
    yaz("/* Her fonksiyon 0 döndürürse geçti; değilse hangi adımda takıldığını döndürür:")
    yaz(" * 1 paketle boyu/baytları, 2 coz sonucu, 3 sira, 4+ alan sırası. */")
    for m in p.mesajlar:
        v = vektorler[f"{kucuk(m.ad)}.json"]
        a = kucuk(m.ad)
        cerceve = bytes.fromhex(v["cerceve_hex"])
        yaz("")
        yaz(f"static int ika_vektor_{a}(void)")
        yaz("{")
        yaz(f"    static const uint8_t beklenen[] = {{{c_bayt_dizisi(cerceve)}}};")
        yaz(f"    ika_{a}_t m;")
        yaz("    memset(&m, 0, sizeof m);")
        for al in m.alanlar:
            yaz(f"    m.{al.ad} = ({C_TIPI[al.tip]}){c_sayi(v['alanlar'][al.ad], al.tip)};")
        yaz("    uint8_t tampon[IKA_MAKS_CERCEVE_BOYU];")
        yaz(f"    size_t boy = ika_{a}_paketle(&m, {v['sira']}u, tampon, sizeof tampon);")
        yaz("    if (boy != sizeof beklenen || memcmp(tampon, beklenen, boy) != 0) return 1;")
        yaz(f"    ika_{a}_t c;")
        yaz("    uint16_t sira = 0;")
        yaz(f"    if (ika_{a}_coz(beklenen, sizeof beklenen, &sira, &c) != IKA_COZ_TAMAM) return 2;")
        yaz(f"    if (sira != {v['sira']}u) return 3;")
        for i, al in enumerate(m.alanlar):
            yaz(f"    if (c.{al.ad} != m.{al.ad}) return {4 + i};")
        yaz("    return 0;")
        yaz("}")

    yaz("")
    yaz("typedef struct {")
    yaz("    const char *ad;")
    yaz("    int (*dene)(void);")
    yaz("} ika_vektor_testi_t;")
    yaz("")
    yaz("static const ika_vektor_testi_t IKA_VEKTOR_TESTLERI[] = {")
    for m in p.mesajlar:
        yaz(f'    {{"{m.ad}", ika_vektor_{kucuk(m.ad)}}},')
    yaz("};")
    yaz(f"#define IKA_VEKTOR_TESTI_SAYISI {len(p.mesajlar)}")

    ortak = vektorler["_ortak.json"]
    yaz("")
    yaz("/* COBS örnekleri (_ortak.json). kodlu: ayırıcı 0x00 hariç. */")
    for i, o in enumerate(ortak["cobs"]):
        veri = bytes.fromhex(o["veri_hex"])
        kodlu = bytes.fromhex(o["cobs_hex"])
        yaz(f"static const uint8_t ika_cobs_veri_{i}[] = {{{c_bayt_dizisi(veri)}}};")
        yaz(f"static const uint8_t ika_cobs_kodlu_{i}[] = {{{c_bayt_dizisi(kodlu)}}};")
    yaz("")
    yaz("typedef struct {")
    yaz("    const uint8_t *veri;")
    yaz("    size_t veri_boyu;")
    yaz("    const uint8_t *kodlu;")
    yaz("    size_t kodlu_boyu;")
    yaz("} ika_cobs_ornegi_t;")
    yaz("")
    yaz("static const ika_cobs_ornegi_t IKA_COBS_ORNEKLERI[] = {")
    for i, o in enumerate(ortak["cobs"]):
        veri_boyu = len(o["veri_hex"]) // 2
        kodlu_boyu = len(o["cobs_hex"]) // 2
        yaz(f"    {{ika_cobs_veri_{i}, {veri_boyu}, ika_cobs_kodlu_{i}, {kodlu_boyu}}},")
    yaz("};")
    yaz(f"#define IKA_COBS_ORNEGI_SAYISI {len(ortak['cobs'])}")
    yaz("")
    yaz("#endif /* IKA_VEKTORLER_H */")
    return "\n".join(s) + "\n"


# ---------------------------------------------------------------------------
# Ana akış
# ---------------------------------------------------------------------------
def dosya_yaz(yol: Path, icerik: str) -> None:
    yol.parent.mkdir(parents=True, exist_ok=True)
    with open(yol, "w", encoding="utf-8", newline="\n") as f:
        f.write(icerik)
    print(f"  yazıldı: {yol.relative_to(KOK).as_posix()}")


def main() -> None:
    p = yaml_oku(YAML_YOLU)
    assert ref_crc16(b"123456789") == 0x29B1, "referans CRC bozuk"
    print(f"mesajlar.yaml okundu: surum {p.surum}, {len(p.mesajlar)} mesaj")

    dosya_yaz(C_CIKTI, c_uret(p))
    dosya_yaz(TS_CIKTI, ts_uret(p))
    dosya_yaz(PY_KLASOR / "mesajlar.py", python_uret(p))
    dosya_yaz(PY_KLASOR / "__init__.py", PY_INIT)

    # Eski vektörler kalmasın (silinen mesajın dosyası gibi).
    if VEKTOR_KLASOR.exists():
        for eski in VEKTOR_KLASOR.glob("*.json"):
            eski.unlink()
    vektorler = vektor_uret(p)
    for ad, icerik in vektorler.items():
        yol = VEKTOR_KLASOR / ad
        yol.parent.mkdir(parents=True, exist_ok=True)
        with open(yol, "w", encoding="utf-8", newline="\n") as f:
            json.dump(icerik, f, ensure_ascii=False, indent=2)
            f.write("\n")
    print(f"  yazıldı: {len(vektorler)} test vektörü dosyası -> protokol/test_vektorleri/")
    dosya_yaz(C_VEKTOR_CIKTI, c_vektor_uret(p, vektorler))
    print("Tamam.")


if __name__ == "__main__":
    main()

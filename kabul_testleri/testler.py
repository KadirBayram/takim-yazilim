"""T-01..T-12: gereksinim belgesi Bolum 8 kabul testleri.

Her test bir Test nesnesidir. Programin isleyisi:
  1) hazirlik adimlari ekrana yazilir, operator Enter'a basar
  2) tetik: ya program kendisi yapar (otomatik), ya operator yapar (elle)
  3) t0: tetigin gercek ani. Mumkunse telemetriden yakalanir (buton, gerilim...)
  4) beklenen sonuc saglanana kadar beklenir, gecen sure olculur
  5) kilitlenme gereken testlerde buton birakilir, kendiliginden kalkmadigi
     dogrulanir (guvenlik kurali 4)
"""

from __future__ import annotations

import time
from dataclasses import dataclass, field
from typing import Callable

from hat import Arac, Durum, simdi_ms
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "protokol" / "uretilen" / "python"))
from ika_protokol import mesajlar as M  # noqa: E402

GD = M.GuvenlikDurumu
SD = M.SistemDurumu
N = M.AcilDurNedeni
K = M.OlayKod


# --------------------------------------------------------------- olcutler
def durdu(d: Durum) -> bool:
    """Arac tam guvenli durumda mi: kontaktor acik, fren sikili, lazer kapali."""
    return (not d.onay_var() and not d.kontaktor_kapali() and d.fren_sikili()
            and not d.lazer_acik() and d.tekerler_durdu())


def acil_durda(d: Durum) -> bool:
    return d.guvenlik_durumu() == GD.ACIL_DUR


@dataclass
class Test:
    no: str
    ad: str
    beklenen: str
    gereksinim: str
    kontrol: Callable[[Durum], bool]
    olcum: str
    zaman_asimi_ms: int = 2000
    hazirlik: list[str] = field(default_factory=list)
    tetik_metni: str = ""                       # bos ise tetik otomatiktir
    tetik: Callable[[Arac], None] | None = None
    t0_kosul: Callable[[Durum], bool] | None = None
    birakma_metni: str = ""
    birakma: Callable[[Arac], None] | None = None
    kilit_kontrol: Callable[[Durum], bool] | None = None
    hazir_sart: bool = True                     # once HAZIR olmasi gerekir mi
    surus_once: int = 0                         # tetikten once bu hizla surulur [mm/s]
    sahte_tetik: Callable | None = None
    sahte_birakma: Callable | None = None
    not_: str = ""
    # Cok adimli testler (T-10) kendi islevini kullanir:
    # ozel(arac, yaz) -> (gecti_mi, olculen_ms, aciklama)
    ozel: Callable | None = None


HAZIRLIK_TEZGAH = ["Tekerlerin havada oldugunu ve kimsenin arac yaninda olmadigini dogrula."]


def _sahte(ad: str, deger):
    def uygula(s):
        setattr(s, ad, deger)
    return uygula


# ------------------------------------------------------------------ T-01/02
def _estop_testi(no: str, ad: str, tetik_metni: str, birakma_metni: str, alan: str) -> Test:
    return Test(
        no=no, ad=ad,
        beklenen="Kontaktor acilir, fren sikilir, step/servo/lazer kapanir; "
                 "buton birakilinca kendiliginden kalkmaz",
        gereksinim="GE-02, guvenlik kurali 4",
        hazirlik=HAZIRLIK_TEZGAH,
        tetik_metni=tetik_metni,
        t0_kosul=lambda d: bool(d.guvenlik and d.guvenlik.estop_basili),
        kontrol=lambda d: acil_durda(d) and durdu(d),
        olcum="E-STOP algilandigi andan tam durusa kadar",
        zaman_asimi_ms=2000,
        birakma_metni=birakma_metni,
        kilit_kontrol=lambda d: acil_durda(d) and not d.onay_var(),
        sahte_tetik=_sahte(alan, True),
        sahte_birakma=_sahte(alan, False),
        surus_once=1000,
    )


T01 = _estop_testi(
    "T-01", "Arac ustundeki E-STOP'a basilir",
    "Arac ustundeki E-STOP mantar butonuna BAS, sonra Enter'a bas.",
    "E-STOP'u cevirip BIRAK, sonra Enter'a bas.", "estop")

T02 = _estop_testi(
    "T-02", "E-STOP yardimci kontak kablosu cekilir",
    "E-STOP yardimci kontak kablosunu CEK, sonra Enter'a bas.",
    "Kabloyu geri TAK, sonra Enter'a bas.", "estop_kablo_kopuk")


# --------------------------------------------------------------------- T-03
def _t03_tetik(a: Arac) -> None:
    a.istasyon_estop = True


def _t03_birakma(a: Arac) -> None:
    a.istasyon_estop = False


T03 = Test(
    no="T-03", ad="Istasyon E-STOP'una basilir",
    beklenen="Guvenlik ESP'si T3 ve kontrol ESP'si uzerinden gelen mesajla ACIL_DUR'a gecer",
    gereksinim="KE-04a, GE-03",
    hazirlik=HAZIRLIK_TEZGAH + [
        "Bu testi program kendisi yapar: YKI_GUVENLIK paketinde acil_dur = 1 gonderir.",
        "Gercek istasyon butonuyla denemek icin istasyon ESP'si bagliyken YKI programini kullan."],
    tetik=_t03_tetik,
    kontrol=lambda d: acil_durda(d) and durdu(d)
    and bool(d.guvenlik.neden & int(N.YKI_ESTOP)),
    olcum="Istasyon E-STOP bildirildiginden tam durusa kadar",
    zaman_asimi_ms=1500,
    birakma_metni="(program istasyon E-STOP'unu birakiyor)",
    birakma=_t03_birakma,
    kilit_kontrol=lambda d: acil_durda(d) and not d.onay_var(),
    surus_once=1000,
)


# --------------------------------------------------------------------- T-04
T04 = Test(
    no="T-04", ad="YKI baglantisi kesilir (router kapatilir veya YKI programi durdurulur)",
    beklenen="YKI zaman asiminda ACIL_DUR",
    gereksinim="GE-04",
    hazirlik=HAZIRLIK_TEZGAH + [
        f"Program YKI_GUVENLIK gondermeyi kesecek (zaman asimi "
        f"{M.YKI_GE_ZAMAN_ASIMI_MS} ms)."],
    tetik=lambda a: setattr(a, "yki_gonder", False),
    kontrol=lambda d: acil_durda(d) and durdu(d),
    olcum="Son YKI_GUVENLIK paketinden tam durusa kadar",
    zaman_asimi_ms=M.YKI_GE_ZAMAN_ASIMI_MS + 1500,
    birakma_metni="(program YKI_GUVENLIK gondermeye devam ediyor)",
    birakma=lambda a: setattr(a, "yki_gonder", True),
    kilit_kontrol=lambda d: acil_durda(d) and not d.onay_var(),
    surus_once=1000,
    not_=f"Beklenen ust sinir: {M.YKI_GE_ZAMAN_ASIMI_MS} ms + durus suresi",
)


# --------------------------------------------------------------------- T-05
T05 = Test(
    no="T-05", ad="T3 kablosu cekilir veya T3 kapatilir",
    beklenen=f"Kontrol ESP'si {M.T3_KE_ZAMAN_ASIMI_MS} ms icinde motorlari durdurur, fren sikilir",
    gereksinim="KE-03",
    hazirlik=HAZIRLIK_TEZGAH + [
        f"Program HEARTBEAT gondermeyi kesecek (zaman asimi {M.T3_KE_ZAMAN_ASIMI_MS} ms).",
        "Gercek kablo cekme testi icin once programi durdur, sonra kabloyu cek."],
    tetik=lambda a: setattr(a, "hb_gonder", False),
    kontrol=lambda d: d.tekerler_durdu() and d.fren_sikili() and not d.lazer_acik(),
    olcum="Son HEARTBEAT'ten motorlarin durmasina kadar",
    zaman_asimi_ms=M.T3_KE_ZAMAN_ASIMI_MS + 1500,
    birakma_metni="(program HEARTBEAT gondermeye devam ediyor)",
    birakma=lambda a: setattr(a, "hb_gonder", True),
    surus_once=1000,
    not_=f"Beklenen ust sinir: {M.T3_KE_ZAMAN_ASIMI_MS} ms",
)


# --------------------------------------------------------------------- T-06
T06 = Test(
    no="T-06", ad="Kontrol ESP'si resetlenir (SW1)",
    beklenen=f"Guvenlik ESP'si {M.KE_GE_ZAMAN_ASIMI_MS} ms icinde ONAY'i keser",
    gereksinim="GE-05",
    hazirlik=HAZIRLIK_TEZGAH,
    tetik_metni="Kontrol ESP'sinin RESET butonuna (SW1) BAS, sonra Enter'a bas.",
    t0_kosul=lambda d: (simdi_ms() - d.son_ms.get("IKART_DURUM", 0)) > 150,
    kontrol=lambda d: not d.onay_var() and not d.kontaktor_kapali(),
    olcum="Kontrol ESP susmasindan ONAY kesilmesine kadar",
    zaman_asimi_ms=M.KE_GE_ZAMAN_ASIMI_MS + 1500,
    sahte_tetik=_sahte("ke_resetlendi", True),
    sahte_birakma=_sahte("ke_resetlendi", False),
    not_="t0, kontrol ESP'sinin telemetri gondermeyi kestigi andir "
         "(KE-GE hatti disaridan gorulemez).",
)


# --------------------------------------------------------------------- T-07
T07 = Test(
    no="T-07", ad="Guvenlik ESP'si ana dongusu kasten kilitlenir",
    beklenen="Watchdog guvenlik ESP'sini resetler, KONT_ONAY duser",
    gereksinim="GE-09, OR-07",
    hazirlik=HAZIRLIK_TEZGAH + [
        "Guvenlik ESP'sinde TEZGAH MODU derlemesi gerekir (yarisma derlemesinde yoktur).",
        "Guvenlik ESP'sinin USB konsolunda donguyu kilitleyen komutu ver."],
    tetik_metni="Kilitleme komutunu ver, sonra Enter'a bas.",
    kontrol=lambda d: not d.onay_var() and not d.kontaktor_kapali(),
    olcum="Kilitlemeden ONAY dusmesine kadar (watchdog penceresi 113-225 ms)",
    zaman_asimi_ms=3000,
    sahte_tetik=_sahte("ge_kilitlendi", True),
    not_="Resetin watchdog kaynakli oldugu GUVENLIK_DURUM.reset_nedeni ile dogrulanir; "
         "bu alanin kartta dogru okundugu teyit edilmeli.",
)


# --------------------------------------------------------------------- T-08
T08 = Test(
    no="T-08", ad="Kontaktor yapismasi (KONT_K elle GND'de tutulur)",
    beklenen="HATA, ONAY verilmez",
    gereksinim="GE-07",
    hazirlik=HAZIRLIK_TEZGAH + [
        "Kontaktor geri bildirim ucunu (KONT_K) GND'ye bagla.",
        "KONT_K GND'de TUTULURKEN guvenlik ESP'sini resetle (veya gucu kesip ac):",
        "yapisma ancak ONAY verilmeden once, BEKLEME durumunda anlasilir."],
    hazir_sart=False,
    tetik_metni="KONT_K GND'de tutuluyorken guvenlik ESP'sini resetle, sonra Enter'a bas.",
    kontrol=lambda d: d.guvenlik_durumu() == GD.HATA and not d.onay_var(),
    olcum="Yapisma algilanmasindan HATA durumuna kadar",
    zaman_asimi_ms=3000,
    birakma_metni="KONT_K ucunu BIRAK, sonra Enter'a bas.",
    kilit_kontrol=lambda d: d.guvenlik_durumu() == GD.HATA and not d.onay_var(),
    sahte_tetik=lambda s: (setattr(s, "kontaktor_yapisik", True), s.ge_resetle()),
    sahte_birakma=_sahte("kontaktor_yapisik", False),
    not_="HATA durumundan cikis yalnizca guc kesilip acilarak olur.",
)


# --------------------------------------------------------------------- T-09
T09 = Test(
    no="T-09", ad="Ayarli guc kaynagiyla VBAT kesme esiginin alti",
    beklenen="Uyari, ardindan ACIL_DUR",
    gereksinim="GE-06",
    hazirlik=HAZIRLIK_TEZGAH + [
        f"Ayarli guc kaynagini {M.VBAT_UYARI_MV/1000:.1f} V ustunde baslat.",
        f"Uyari esigi {M.VBAT_UYARI_MV/1000:.1f} V, kesme esigi {M.VBAT_KESME_MV/1000:.1f} V."],
    tetik_metni=f"Gerilimi {M.VBAT_KESME_MV/1000:.1f} V ALTINA dusur, sonra Enter'a bas.",
    t0_kosul=lambda d: bool(d.guvenlik and 0 < d.guvenlik.vbat_mv < M.VBAT_KESME_MV),
    kontrol=lambda d: acil_durda(d) and durdu(d)
    and bool(d.guvenlik.neden & int(N.VBAT_DUSUK)),
    olcum="Gerilim kesme esigini gectiginden tam durusa kadar",
    zaman_asimi_ms=3000,
    birakma_metni=f"Gerilimi {M.VBAT_UYARI_MV/1000:.1f} V ustune cikar, sonra Enter'a bas.",
    kilit_kontrol=lambda d: acil_durda(d) and not d.onay_var(),
    surus_once=1000,
    sahte_tetik=_sahte("vbat_mv", M.VBAT_KESME_MV - 500),
    sahte_birakma=_sahte("vbat_mv", 52000),
    not_=f"Once VBAT_UYARI olayi beklenir ({M.VBAT_UYARI_MV} mV alti).",
)


# --------------------------------------------------------------------- T-11
T11 = Test(
    no="T-11", ad="Bir VESC'in UART kablosu cekilir",
    beklenen="Ilgili VESC zaman asimiyla durur, kontrol ESP'si hata bildirir",
    gereksinim="KE-08",
    hazirlik=HAZIRLIK_TEZGAH + ["SOL_ON motorunun (motor 0) VESC UART kablosunu hazirla."],
    tetik_metni="Motor 0'in VESC UART kablosunu CEK, sonra Enter'a bas.",
    kontrol=lambda d: 0 in d.vesc and d.vesc[0].baglanti == 0,
    olcum="Kablo cekilmesinden hata bildirimine kadar",
    zaman_asimi_ms=M.VESC_CEVAP_ZAMAN_ASIMI_MS + 2000,
    birakma_metni="Kabloyu geri TAK, sonra Enter'a bas.",
    sahte_tetik=lambda s: s.vesc_kopuk.add(0),
    sahte_birakma=lambda s: s.vesc_kopuk.clear(),
    not_="Olay kodu VESC_CEVAP_YOK bekleniyor.",
)


# --------------------------------------------------------------------- T-12
T12 = Test(
    no="T-12", ad="PDB I2C (INA238) kablosu cekilir veya kisa devre edilir",
    beklenen="VESC surusu etkilenmez, sensor hatasi bildirilir",
    gereksinim="KE-19, KE-20",
    hazirlik=HAZIRLIK_TEZGAH + ["PDB I2C kablosunu hazirla."],
    tetik_metni="PDB I2C kablosunu CEK, sonra Enter'a bas.",
    kontrol=lambda d: bool(d.ikart) and d.ikart.pdb_ok == 0,
    olcum="Kablo cekilmesinden sensor hatasi bildirimine kadar",
    zaman_asimi_ms=3000,
    birakma_metni="Kabloyu geri TAK, sonra Enter'a bas.",
    sahte_tetik=_sahte("i2c_kopuk", True),
    sahte_birakma=_sahte("i2c_kopuk", False),
    not_="Olay kodu I2C_CIHAZ_YOK bekleniyor. Surusun etkilenmedigi ayrica denetlenir.",
)

# --------------------------------------------------------------------- T-10
def _t10(a: Arac, yaz) -> tuple[bool, int, str]:
    d = a.durum
    sorunlar: list[str] = []

    # 1) Tekerleri dondur
    yaz("  tekerler dondurulyor...")
    a.surus(1000)
    hareket, _ = a.bekle(lambda s: not s.tekerler_durdu(), 4000)
    if not hareket:
        a.surus(0)
        return False, 0, "tekerler donmedi: arac HAZIR degil veya fren birakilmadi"

    # 2) Donuyorken lazer komutu -> reddedilmeli
    isaret = simdi_ms()
    a.gonder(M.LazerKomut(adim=int(M.LazerAdim.HAZIRLA), sure_ms=0))
    red, red_ms = a.bekle(
        lambda s: s.olay_var(int(K.LAZER_RED_ARAC_HAREKETLI), isaret) is not None, 1500)
    if not red:
        sorunlar.append("hareketliyken lazer komutu reddedilmedi (olay yok)")
    if d.lazer_acik():
        sorunlar.append("lazer hareketliyken acildi")

    # 3) Durdur
    yaz("  arac durduruluyor...")
    a.surus(0)
    oldu, _ = a.bekle(lambda s: s.tekerler_durdu(), 5000)
    if not oldu:
        return False, red_ms, "arac durmadi, test yarida kesildi"

    # 4) Duruyorken lazer acilmali
    a.gonder(M.LazerKomut(adim=int(M.LazerAdim.HAZIRLA), sure_ms=0))
    time.sleep(0.3)
    a.gonder(M.LazerKomut(adim=int(M.LazerAdim.ATES), sure_ms=M.LAZER_MIN_SURE_MS))
    acildi, _ = a.bekle(lambda s: s.lazer_acik(), 1500)
    if not acildi:
        sorunlar.append("arac dururken lazer acilmadi (kural gevsek degil, ters yonde sorun)")

    # 5) Lazer acikken surus komutu -> reddedilmeli
    if acildi:
        yaz("  lazer acikken surus komutu deneniyor...")
        a.surus(1000)
        dondu, _ = a.bekle(lambda s: not s.tekerler_durdu(), 1200)
        if dondu:
            sorunlar.append("lazer acikken surus komutu kabul edildi")
        a.surus(0)

    # 6) Toparlama
    a.gonder(M.LazerKomut(adim=int(M.LazerAdim.IPTAL), sure_ms=0))
    a.surus(0)
    a.bekle(lambda s: not s.lazer_acik() and s.tekerler_durdu(), 3000)

    if sorunlar:
        return False, red_ms, "; ".join(sorunlar)
    return True, red_ms, "hareketliyken lazer reddedildi, lazer acikken surus reddedildi"


T10 = Test(
    no="T-10", ad="Tekerler donerken lazer komutu",
    beklenen="Reddedilir; lazer acikken surus komutu reddedilir",
    gereksinim="KE-12, sartname 6.10 Tablo 5",
    hazirlik=HAZIRLIK_TEZGAH + [
        "Bu testi program kendisi yapar: tekerleri dondurur, lazer komutu dener,",
        "sonra aracı durdurup lazeri acar ve surus komutu dener.",
        "LAZER CIKISINI SOKUP yerine LED takmak guvenlidir."],
    kontrol=lambda d: True,
    olcum="Lazer komutundan red olayina kadar",
    ozel=_t10,
)


HEPSI = [T01, T02, T03, T04, T05, T06, T07, T08, T09, T10, T11, T12]

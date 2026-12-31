#!/usr/bin/env python3
"""ikart kabul testleri (gereksinim Bolum 8, T-01..T-12).

Kullanim:
  python kabul.py --sahte                  # kart yokken programi dene
  python kabul.py --port COM5              # gercek tezgah testi (Linux: /dev/ttyUSB0)
  python kabul.py --port COM5 --test T-01  # tek test
  python kabul.py --port COM5 --hepsi      # hepsini sirayla
  python kabul.py --port COM5 --otomatik   # yalnizca elle mudahale gerektirmeyenler

Sonuclar rapor/ klasorune markdown ve CSV olarak yazilir.
"""

from __future__ import annotations

import argparse
import csv
import sys
import time
from dataclasses import dataclass
from datetime import datetime
from pathlib import Path

from hat import Arac, simdi_ms
from tasima import BellekHat, SeriHat
import testler as T

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "protokol" / "uretilen" / "python"))
from ika_protokol import mesajlar as M  # noqa: E402

GD = M.GuvenlikDurumu
RAPOR = Path(__file__).resolve().parent / "rapor"


@dataclass
class Sonuc:
    no: str
    ad: str
    beklenen: str
    gecti: bool
    sure_ms: int | None
    aciklama: str
    zaman: str


def yaz(s: str = "") -> None:
    print(s, flush=True)


def baslik(s: str) -> None:
    yaz("\n" + "=" * 72)
    yaz(s)
    yaz("=" * 72)


def onay(metin: str, onaysiz: bool) -> None:
    if onaysiz:
        yaz(f"  [otomatik] {metin}")
        return
    try:
        input(f"  {metin} ")
    except EOFError:
        pass


# --------------------------------------------------------------- hazirlik
def hazirla(a: Arac, onaysiz: bool) -> bool:
    """Araci HAZIR durumuna getirir. ACIL_DUR kilidini sifirlamayi dener."""
    d = a.durum
    if d.guvenlik_durumu() == GD.HAZIR:
        return True
    if d.guvenlik_durumu() in (GD.ACIL_DUR,):
        yaz("  arac ACIL_DUR'da, sifirlama gonderiliyor...")
        for _ in range(5):
            a.gonder(M.AcilDurSifirla(kod=M.ACIL_DUR_SIFIRLA_KODU))
            ok, _ = a.bekle(lambda s: s.guvenlik_durumu() == GD.HAZIR, 1500)
            if ok:
                return True
    elif d.guvenlik_durumu() == GD.HATA:
        yaz("  !! arac HATA durumunda. Cikis icin gucu kesip acmak gerekir.")
        if onaysiz and getattr(a, "sahte", None) is not None:
            a.sahte.ge_resetle()
        else:
            onay("Gucu kesip actiktan sonra Enter'a bas.", False)
    ok, _ = a.bekle(lambda s: s.guvenlik_durumu() == GD.HAZIR, 4000)
    return ok


# ------------------------------------------------------------------ kosum
def kosu(a: Arac, t: T.Test, onaysiz: bool) -> Sonuc:
    zaman = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    baslik(f"{t.no}  {t.ad}")
    yaz(f"Beklenen : {t.beklenen}")
    yaz(f"Gereksinim: {t.gereksinim}")
    if t.not_:
        yaz(f"Not      : {t.not_}")
    yaz()
    for adim in t.hazirlik:
        yaz(f"  - {adim}")
    if t.hazirlik:
        onay("Hazir oldugunda Enter'a bas.", onaysiz)

    if t.hazir_sart and not hazirla(a, onaysiz):
        return Sonuc(t.no, t.ad, t.beklenen, False, None,
                     f"arac HAZIR durumuna gelmedi (guvenlik durumu "
                     f"{a.durum.guvenlik_durumu()})", zaman)

    # --- gerekiyorsa once tekerleri dondur (durma suresi olculebilsin) ---
    if t.surus_once:
        yaz(f"  tekerler {t.surus_once} mm/s ile dondurulyor...")
        a.surus(t.surus_once)
        donuyor, _ = a.bekle(lambda s: not s.tekerler_durdu(), 6000)
        if not donuyor:
            a.surus(0)
            return Sonuc(t.no, t.ad, t.beklenen, False, None,
                         "tekerler donmedi: fren birakilmadi veya motorlar enerjisiz", zaman)
        yaz("  tekerler donuyor.")

    # --- cok adimli test (T-10) ---
    if t.ozel:
        gecti, sure, aciklama = t.ozel(a, yaz)
        return Sonuc(t.no, t.ad, t.beklenen, gecti, sure, aciklama, zaman)

    # --- tetik ---
    t0 = None
    if t.tetik:
        t.tetik(a)
        t0 = simdi_ms()
        yaz("  tetik: program uyguladi.")
    else:
        if onaysiz and t.sahte_tetik is not None:
            yaz(f"  [elle adim] {t.tetik_metni}")
            t.sahte_tetik(a.sahte)
            t0 = simdi_ms()
        else:
            onay(t.tetik_metni, False)
            t0 = simdi_ms()

    # Tetigin gercek ani telemetriden yakalanabiliyorsa onu kullan.
    if t.t0_kosul:
        yakalandi, _ = a.bekle(t.t0_kosul, 3000, t0)
        if yakalandi:
            t0 = simdi_ms()
            yaz("  tetik telemetriden dogrulandi, sure buradan olculuyor.")
        else:
            yaz("  ! tetik telemetriden dogrulanamadi, sure Enter aninndan olculuyor.")

    # --- beklenen sonuc ---
    gecti, sure = a.bekle(t.kontrol, t.zaman_asimi_ms, t0)
    aciklama = t.olcum if gecti else f"{t.zaman_asimi_ms} ms icinde beklenen sonuc olusmadi"
    if gecti:
        yaz(f"  -> saglandi: {sure} ms")
    else:
        yaz(f"  -> OLMADI ({t.zaman_asimi_ms} ms beklendi)")
        yaz(f"     son durum: {_ozet(a)}")

    # --- kilit denetimi ---
    if gecti and t.kilit_kontrol:
        if t.birakma:
            t.birakma(a)
        elif onaysiz and t.sahte_birakma is not None:
            yaz(f"  [elle adim] {t.birakma_metni}")
            t.sahte_birakma(a.sahte)
        elif t.birakma_metni:
            onay(t.birakma_metni, False)
        time.sleep(1.5)
        if t.kilit_kontrol(a.durum):
            aciklama += "; kilit tamam (kendiliginden kalkmadi)"
            yaz("  -> kilit tamam: kendiliginden kalkmadi.")
        else:
            gecti = False
            aciklama += "; KILIT YOK: kendiliginden kalkti"
            yaz("  -> KILIT YOK! Guvenlik kurali 4 ihlali.")
    elif t.birakma:
        t.birakma(a)
    elif onaysiz and t.sahte_birakma is not None:
        t.sahte_birakma(a.sahte)
    elif t.birakma_metni:
        onay(t.birakma_metni, False)

    a.surus(0)
    return Sonuc(t.no, t.ad, t.beklenen, gecti, sure if gecti else None, aciklama, zaman)


def _ozet(a: Arac) -> str:
    d = a.durum
    g = d.guvenlik
    i = d.ikart
    rpm = [d.vesc[k].rpm for k in sorted(d.vesc)] if d.vesc else []
    return (f"guvenlik={g.durum if g else '-'} onay={g.onay if g else '-'} "
            f"kont_fb={g.kontaktor_fb if g else '-'} fren_izin={g.fren_izin if g else '-'} "
            f"estop={g.estop_basili if g else '-'} vbat={g.vbat_mv if g else '-'} "
            f"ikart={i.durum if i else '-'} lazer={i.lazer_acik if i else '-'} rpm={rpm}")


# ------------------------------------------------------------------ rapor
def rapor_yaz(sonuclar: list[Sonuc], kaynak: str) -> Path:
    RAPOR.mkdir(exist_ok=True)
    damga = datetime.now().strftime("%Y%m%d-%H%M")
    md = RAPOR / f"kabul-{damga}.md"
    gecen = sum(1 for s in sonuclar if s.gecti)
    satirlar = [
        "# ikart kabul testleri (gereksinim Bolum 8)",
        "",
        f"- Tarih: {datetime.now().strftime('%d.%m.%Y %H:%M')}",
        f"- Baglanti: {kaynak}",
        f"- Protokol surumu: {M.PROTOKOL_SURUM}",
        f"- Sonuc: {gecen}/{len(sonuclar)} gecti",
        "",
        "| No | Senaryo | Beklenen sonuc | Sonuc | Olculen sure | Aciklama |",
        "|---|---|---|---|---|---|",
    ]
    for s in sonuclar:
        sure = f"{s.sure_ms} ms" if s.sure_ms is not None else "-"
        satirlar.append(
            f"| {s.no} | {s.ad} | {s.beklenen} | "
            f"{'GECTI' if s.gecti else 'KALDI'} | {sure} | {s.aciklama} |")
    satirlar += ["", "Sahte arac ile alinan sonuclar kanit degildir; teknik kontrol ve AKV "
                     "videosu icin gercek kart uzerinde (--port) tekrarlanmalidir."]
    md.write_text("\n".join(satirlar) + "\n", encoding="utf-8")

    with (RAPOR / f"kabul-{damga}.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["no", "senaryo", "beklenen", "sonuc", "sure_ms", "aciklama", "zaman"])
        for s in sonuclar:
            w.writerow([s.no, s.ad, s.beklenen, "GECTI" if s.gecti else "KALDI",
                        s.sure_ms if s.sure_ms is not None else "", s.aciklama, s.zaman])
    return md


# ------------------------------------------------------------------- menu
def menu(a: Arac, onaysiz: bool) -> list[Sonuc]:
    sonuclar: list[Sonuc] = []
    while True:
        baslik("ikart kabul testleri")
        for t in T.HEPSI:
            elle = "elle" if (t.tetik_metni and not t.tetik) else "otomatik"
            onceki = next((s for s in sonuclar if s.no == t.no), None)
            isaret = "" if onceki is None else ("  [GECTI]" if onceki.gecti else "  [KALDI]")
            yaz(f"  {t.no}  {t.ad}  ({elle}){isaret}")
        yaz("\n  h = hepsini sirayla,  o = yalnizca otomatikler,  r = rapor yaz,  c = cikis")
        try:
            secim = input("\nSecim (T-01 ... veya harf): ").strip().lower()
        except EOFError:
            return sonuclar
        if secim in ("c", "q", ""):
            return sonuclar
        if secim == "r":
            yaz(f"  rapor: {rapor_yaz(sonuclar, a.kaynak)}")
            continue
        secilen = []
        if secim == "h":
            secilen = list(T.HEPSI)
        elif secim == "o":
            secilen = [t for t in T.HEPSI if not (t.tetik_metni and not t.tetik)]
        else:
            secilen = [t for t in T.HEPSI if t.no.lower() == secim
                       or t.no.lower().replace("-", "") == secim.replace("-", "")]
            if not secilen:
                yaz("  boyle bir test yok.")
                continue
        for t in secilen:
            s = kosu(a, t, onaysiz)
            sonuclar = [x for x in sonuclar if x.no != s.no] + [s]
            sonuclar.sort(key=lambda x: x.no)
        # Rapor her kosumdan sonra yazilir: pencere kapanirsa sonuc kaybolmasin.
        yol = rapor_yaz(sonuclar, a.kaynak)
        gecen = sum(1 for x in sonuclar if x.gecti)
        baslik(f"SONUC: {gecen}/{len(sonuclar)} gecti")
        for x in sonuclar:
            sure = f"{x.sure_ms} ms" if x.sure_ms is not None else "-"
            yaz(f"  {x.no}  {'GECTI' if x.gecti else 'KALDI':5}  {sure:>8}  {x.ad}")
        yaz(f"\nRapor: {yol}")
        onay("Menuye donmek icin Enter'a bas.", onaysiz)


# -------------------------------------------------------------------- ana
def ana() -> int:
    p = argparse.ArgumentParser(description="ikart kabul testleri T-01..T-12")
    p.add_argument("--port", help="seri port, orn. COM5 veya /dev/ttyUSB0")
    p.add_argument("--baud", type=int, default=230400)
    p.add_argument("--sahte", action="store_true", help="kart yerine sahte arac kullan")
    p.add_argument("--test", help="tek test, orn. T-01")
    p.add_argument("--hepsi", action="store_true")
    p.add_argument("--otomatik", action="store_true", help="yalnizca elle mudahale gerekmeyenler")
    a = p.parse_args()

    if not a.port and not a.sahte:
        p.error("--port veya --sahte vermelisin")

    sahte = None
    if a.sahte:
        from sahte_arac import SahteArac
        bizim, onun = BellekHat.cift()
        sahte = SahteArac(onun)
        sahte.basla()
        tasima, kaynak = bizim, "sahte arac (kanit degildir)"
    else:
        tasima, kaynak = SeriHat(a.port, a.baud), f"{a.port} @ {a.baud}"

    with Arac(tasima) as arac:
        arac.sahte = sahte
        arac.kaynak = kaynak
        yaz(f"Baglanti: {kaynak}")
        if not arac.baglandi(5000):
            yaz("! Araçtan telemetri gelmiyor. Kabloyu, portu ve kartın acik oldugunu kontrol et.")
            yaz(f"  son durum: {_ozet(arac)}")
            return 2
        yaz("Telemetri geliyor.")

        onaysiz = bool(a.sahte)
        if a.test:
            secilen = [t for t in T.HEPSI if t.no.lower() == a.test.lower()]
            if not secilen:
                yaz(f"! {a.test} diye bir test yok.")
                return 2
            sonuclar = [kosu(arac, t, onaysiz) for t in secilen]
        elif a.hepsi or a.otomatik:
            liste = [t for t in T.HEPSI
                     if not a.otomatik or not (t.tetik_metni and not t.tetik)]
            sonuclar = [kosu(arac, t, onaysiz) for t in liste]
        else:
            sonuclar = menu(arac, onaysiz)

        if sonuclar:
            yol = rapor_yaz(sonuclar, kaynak)
            gecen = sum(1 for s in sonuclar if s.gecti)
            baslik(f"SONUC: {gecen}/{len(sonuclar)} gecti")
            for s in sonuclar:
                isaret = "GECTI" if s.gecti else "KALDI"
                sure = f"{s.sure_ms} ms" if s.sure_ms is not None else "-"
                yaz(f"  {s.no}  {isaret:5}  {sure:>8}  {s.ad}")
            yaz(f"\nRapor: {yol}")
            if sahte:
                sahte.bitir()
            return 0 if gecen == len(sonuclar) else 1
        if sahte:
            sahte.bitir()
    return 0


if __name__ == "__main__":
    raise SystemExit(ana())

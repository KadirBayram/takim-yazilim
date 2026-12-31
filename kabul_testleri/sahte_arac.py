"""Sahte arac: kart yokken kabul testi programini denemek icin.

Gercek ikart yazilimini TAKLIT eder, yerine gecmez. Gecen bir test gercek
donanimin gectigi anlamina gelmez; yalnizca test programinin ve protokolun
dogru calistigini gosterir. Gercek kanit icin --port ile tezgah testi yapilir.
"""

from __future__ import annotations

import sys
import threading
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "protokol" / "uretilen" / "python"))

from ika_protokol import mesajlar as M  # noqa: E402

GD = M.GuvenlikDurumu
SD = M.SistemDurumu
N = M.AcilDurNedeni


def _ms() -> int:
    return int(time.monotonic() * 1000)


class SahteArac:
    """Tek is parcacigi, 10 ms dongu. Ariza bayraklari disaridan degistirilir."""

    def __init__(self, hat) -> None:
        self._h = hat
        self._dur = threading.Event()
        self._sira = 0
        self._tampon = bytearray()

        # --- ariza enjeksiyonu (testler bunlari degistirir) ---
        self.estop = False                 # T-01: arac ustundeki buton
        self.estop_kablo_kopuk = False      # T-02: yardimci kontak kablosu
        self.ke_resetlendi = False          # T-06
        self.ge_kilitlendi = False          # T-07
        self.kontaktor_yapisik = False      # T-08
        self.vbat_mv = 52000                # T-09
        self.vesc_kopuk: set[int] = set()   # T-11
        self.i2c_kopuk = False              # T-12

        # --- ic durum ---
        self.gd = GD.ACILIS
        self.sd = SD.ACILIS
        self.neden = 0
        self.onay = 0
        self.kont_fb = 0
        self.fren_izin = 0
        self.on_sarj = 0
        self.fren_istek = 0
        self.lazer = 0
        self.lazer_deneme = 0
        self.lazer_hazir = False
        self.rpm = [0, 0, 0, 0]
        self.hedef_v = 0
        self.reset_nedeni = 1
        self.reddedilen = 0
        self._t3_ms = 0
        self._yki_ms = 0
        self._yki_estop = False
        self._sifirla = False
        self._durum_ms = 0
        self._bekleme_ms = 0
        self._wd_ms = 0
        self._olay_kuyruk: list[tuple[int, int, int]] = []
        self._bildirilen_vesc: set[int] = set()
        self._bildirilen_i2c = False
        self._vbat_uyarildi = False
        self._is = threading.Thread(target=self._dongu, daemon=True)

    def basla(self) -> None:
        self._is.start()

    def bitir(self) -> None:
        self._dur.set()

    def olay(self, seviye: int, kod: int, deger: int = 0) -> None:
        self._olay_kuyruk.append((seviye, int(kod), deger))

    # ------------------------------------------------------------------ dongu
    def _dongu(self) -> None:
        self._bekleme_ms = _ms()
        son_telem = 0
        while not self._dur.is_set():
            t = _ms()
            self._oku()
            if self.ge_kilitlendi:
                # Harici watchdog: WDI darbesi kesilince ~200 ms'de reset atar.
                if self._wd_ms == 0:
                    self._wd_ms = t
                elif t - self._wd_ms > 200:
                    self._reset_ge(t)
                self._yolla_telemetri(t)     # KE hala konusuyor
                time.sleep(0.01)
                continue
            self._wd_ms = 0
            self._guvenlik(t)
            self._kontrol(t)
            if t - son_telem >= 50:
                son_telem = t
                self._yolla_telemetri(t)
            time.sleep(0.01)

    def _reset_ge(self, t: int) -> None:
        self.gd = GD.ACILIS
        self.onay = self.fren_izin = self.on_sarj = 0
        self.kont_fb = 0
        self.neden = int(N.WATCHDOG_RESET)
        self.reset_nedeni = 9                      # ESP_RST_WDT
        self.ge_kilitlendi = False
        self._wd_ms = 0
        self._bekleme_ms = t
        self.olay(int(M.OlaySeviye.HATA), int(M.OlayKod.ACILIS_RESET_NEDENI), 9)

    # -------------------------------------------------------------- guvenlik
    def _guvenlik(self, t: int) -> None:
        estop = self.estop or self.estop_kablo_kopuk
        if not self._t3_ms or not self._yki_ms:
            # Acilista: henuz hic paket gelmedi, BEKLEME'de kal (ACIL_DUR degil).
            self.onay = self.fren_izin = self.on_sarj = 0
            self.kont_fb = 1 if self.kontaktor_yapisik else 0
            if self.gd == GD.ACILIS:
                self.gd = GD.BEKLEME
                self._bekleme_ms = t
            return
        ke_var = not self.ke_resetlendi and (t - self._t3_ms) < M.KE_GE_ZAMAN_ASIMI_MS
        # KE, T3'u goremezse bunu KONTROL_DURUM.hata_kodu ile bildirir (KE-03).
        ke_t3_var = (t - self._t3_ms) < M.T3_KE_ZAMAN_ASIMI_MS
        yki_var = (t - self._yki_ms) < M.YKI_GE_ZAMAN_ASIMI_MS and not self._yki_estop

        bozuk = 0
        if estop:
            bozuk |= int(N.ARAC_ESTOP)
        if not ke_var:
            bozuk |= int(N.KE_BAGLANTI_YOK)
        if not ke_t3_var:
            bozuk |= int(N.YKI_BAGLANTI_YOK)
        if not yki_var:
            bozuk |= int(N.YKI_ESTOP) if self._yki_estop else int(N.YKI_BAGLANTI_YOK)
        if self.vbat_mv < M.VBAT_KESME_MV:
            bozuk |= int(N.VBAT_DUSUK)

        if self.gd == GD.HATA:
            self.onay = self.fren_izin = self.on_sarj = 0
            return

        if bozuk and self.gd != GD.ACIL_DUR:
            self.gd = GD.ACIL_DUR
            self.neden = bozuk
            self.onay = self.fren_izin = self.on_sarj = 0
            self.olay(int(M.OlaySeviye.HATA), int(M.OlayKod.ACIL_DUR_GIRILDI), bozuk)
        elif self.gd == GD.ACIL_DUR:
            self.neden |= bozuk
            if not bozuk and self._sifirla:           # kilit: yalnizca sifirlama ile
                self._sifirla = False
                self.gd = GD.BEKLEME
                self.neden = 0
                self._bekleme_ms = t
            self._sifirla = False
        elif self.gd == GD.ACILIS:
            self.gd = GD.BEKLEME
            self._bekleme_ms = t
        elif self.gd == GD.BEKLEME:
            if t - self._bekleme_ms > 300:
                self.gd = GD.ON_SARJ
                self.on_sarj = 1
                self._durum_ms = t
        elif self.gd == GD.ON_SARJ:
            if t - self._durum_ms >= M.ON_SARJ_SURE_MS:
                self.gd = GD.HAZIR
                self.onay = 1
                self.fren_izin = 1
                self.on_sarj = 0
                self._durum_ms = t
        elif self.gd == GD.HAZIR:
            pass

        # Kontaktor geri bildirimi (T-08: yapisik kalirsa HATA)
        if self.kontaktor_yapisik:
            self.kont_fb = 1
            if not self.onay and self.gd != GD.HATA:
                self.gd = GD.HATA
                self.neden |= int(N.KONTAKTOR_HATASI)
                self.onay = self.fren_izin = 0
                self.olay(int(M.OlaySeviye.HATA), int(M.OlayKod.KONTAKTOR_YAPISIK), 0)
        else:
            self.kont_fb = 1 if self.onay else 0

        dusuk = self.vbat_mv < M.VBAT_UYARI_MV
        if dusuk and not self._vbat_uyarildi:
            self.olay(int(M.OlaySeviye.UYARI), int(M.OlayKod.VBAT_UYARI), self.vbat_mv)
        self._vbat_uyarildi = dusuk

    # --------------------------------------------------------------- kontrol
    def _kontrol(self, t: int) -> None:
        t3_var = (t - self._t3_ms) < M.T3_KE_ZAMAN_ASIMI_MS
        hazir = self.gd == GD.HAZIR and self.onay == 1
        if not t3_var or not hazir:
            if self.sd != SD.ACIL_DUR and not t3_var:
                self.sd = SD.ACIL_DUR
                self.olay(int(M.OlaySeviye.HATA), int(M.OlayKod.T3_ZAMAN_ASIMI), 0)
            elif not hazir and self.sd not in (SD.ACIL_DUR,):
                self.sd = SD.BEKLEME
            self.hedef_v = 0
            self.fren_istek = 0
            self.lazer = 0
            self.lazer_hazir = False
        else:
            if self.sd in (SD.ACILIS, SD.BEKLEME):
                self.sd = SD.MANUEL
            self.fren_istek = 1 if self.hedef_v else 0

        # Tekerler: fren birakilmissa hedefe dogru, degilse hizla durur.
        fren_birakti = self.fren_izin and self.fren_istek
        hedef = self.hedef_v if (fren_birakti and not self.lazer_hazir) else 0
        for i in range(4):
            if i in self.vesc_kopuk:
                self.rpm[i] = 0
                continue
            fark = hedef - self.rpm[i]
            adim = 40 if hedef else 120            # durus daha hizli (fren)
            self.rpm[i] += max(-adim, min(adim, fark))

        # T-11/T-12: olay yalnizca durum degisince bir kez bildirilir
        for m in sorted(self.vesc_kopuk - self._bildirilen_vesc):
            self.olay(int(M.OlaySeviye.HATA), int(M.OlayKod.VESC_CEVAP_YOK), m)
        self._bildirilen_vesc = set(self.vesc_kopuk)
        if self.i2c_kopuk and not self._bildirilen_i2c:
            self.olay(int(M.OlaySeviye.HATA), int(M.OlayKod.I2C_CIHAZ_YOK), 0x40)
        self._bildirilen_i2c = self.i2c_kopuk

    # ---------------------------------------------------------------- hat IO
    def _oku(self) -> None:
        veri = self._h.oku(256)
        if not veri:
            return
        for b in veri:
            if b == 0:
                self._cerceve(bytes(self._tampon))
                self._tampon.clear()
            else:
                self._tampon.append(b)

    def _cerceve(self, kodlu: bytes) -> None:
        if not kodlu:
            return
        try:
            _, m = M.coz(M.cobs_coz(kodlu))
        except Exception:
            self.reddedilen += 1
            return
        t = _ms()
        if isinstance(m, M.Heartbeat):
            if m.protokol_surum == M.PROTOKOL_SURUM:
                self._t3_ms = t
        elif isinstance(m, M.YkiGuvenlik):
            self._yki_ms = t
            self._yki_estop = bool(m.acil_dur)
        elif isinstance(m, M.AcilDurSifirla):
            if m.kod == M.ACIL_DUR_SIFIRLA_KODU:
                self._sifirla = True
        elif isinstance(m, M.SurusKomut):
            sinir = min(abs(m.dogrusal_hiz), M.HIZ_SINIRI_MM_S)
            self.hedef_v = int(sinir * (1 if m.dogrusal_hiz >= 0 else -1) / 8)
        elif isinstance(m, M.LazerKomut):
            self._lazer_komut(m)

    def _lazer_komut(self, m: M.LazerKomut) -> None:
        durdu = all(abs(r) <= M.ARAC_DURDU_RPM_ESIGI for r in self.rpm)
        if m.adim == M.LazerAdim.IPTAL:
            self.lazer = 0
            self.lazer_hazir = False
        elif m.adim == M.LazerAdim.HAZIRLA:
            if not durdu:
                self.olay(int(M.OlaySeviye.UYARI),
                          int(M.OlayKod.LAZER_RED_ARAC_HAREKETLI), 0)
                return
            self.lazer_hazir = True
        elif m.adim == M.LazerAdim.ATES:
            if not self.lazer_hazir:
                self.olay(int(M.OlaySeviye.UYARI),
                          int(M.OlayKod.LAZER_RED_HAZIRLA_YOK), 0)
            elif not durdu:
                self.olay(int(M.OlaySeviye.UYARI),
                          int(M.OlayKod.LAZER_RED_ARAC_HAREKETLI), 0)
            elif self.lazer_deneme >= M.LAZER_MAX_DENEME:
                self.olay(int(M.OlaySeviye.UYARI),
                          int(M.OlayKod.LAZER_RED_DENEME_BITTI), self.lazer_deneme)
            else:
                self.lazer_deneme += 1
                self.lazer = 1
                self.olay(int(M.OlaySeviye.BILGI), int(M.OlayKod.LAZER_ACILDI),
                          self.lazer_deneme)

    def _yolla(self, mesaj) -> None:
        self._sira = (self._sira + 1) & 0xFFFF
        self._h.yaz(M.cobs_kodla(M.paketle(mesaj, self._sira)) + b"\x00")

    def ge_resetle(self) -> None:
        """Guvenlik ESP'sine reset atar (gucu kesip acmanin karsiligi)."""
        self.gd = GD.ACILIS
        self.onay = self.fren_izin = self.on_sarj = 0
        self.neden = 0
        self.reset_nedeni = 1
        self._sifirla = False

    def _yolla_telemetri(self, t: int) -> None:
        yki_son = max(0, min(65535, t - self._yki_ms)) if self._yki_ms else 65535
        self._yolla(M.GuvenlikDurum(
            durum=int(self.gd), neden=self.neden & 0xFFFF, onay=self.onay,
            kontaktor_fb=self.kont_fb, fren_izin=self.fren_izin, on_sarj=self.on_sarj,
            estop_basili=1 if (self.estop or self.estop_kablo_kopuk) else 0,
            vbat_mv=self.vbat_mv, yki_son_ms=yki_son,
            reset_nedeni=self.reset_nedeni,
            reddedilen_paket=self.reddedilen))
        if self.ke_resetlendi:
            return            # kontrol ESP reset halinde: T3 hattinda ses yok
        self._yolla(M.IkartDurum(
            durum=int(self.sd), neden=self.neden & 0xFFFF,
            pdb_ok=0 if self.i2c_kopuk else 1, v12_mv=12000, vsys_mv=5000,
            yukler=0, lazer_acik=self.lazer, lazer_deneme=self.lazer_deneme,
            fren_istek=self.fren_istek, step_istek=0,
            taret_yatay=0, taret_dikey=0, taret_ev_tamam=0,
            sicaklik_kart=350, sicaklik_ntc1=300, sicaklik_ntc2=300,
            su_algilandi=0, t3_kayip_paket=0, reddedilen_paket=self.reddedilen,
            hata_kodu=0))
        for i in range(4):
            self._yolla(M.VescTelemetri(
                motor=i, baglanti=0 if i in self.vesc_kopuk else 1,
                rpm=self.rpm[i], akim_motor=0, akim_giris=0,
                gerilim_giris=self.vbat_mv // 100, sicaklik_fet=300,
                sicaklik_motor=300, duty=0, takometre=0, hata=0))
        for seviye, kod, deger in self._olay_kuyruk[:8]:
            self._yolla(M.Olay(kaynak=int(M.Dugum.KONTROL_ESP), seviye=seviye,
                               kod=kod, deger=deger, zaman_ms=t))
        self._olay_kuyruk.clear()

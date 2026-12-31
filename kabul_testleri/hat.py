"""Araca baglanti: seri port, cerceveleme ve canli durum.

Bu program tezgah testinde T3'un yerine gecer: kontrol ESP'sinin T3 UART'ina
baglanir, HEARTBEAT ve YKI_GUVENLIK yollar, gelen telemetriyi biriktirir.
Mesaj tanimlari protokol/uretilen/python'dan gelir; burada mesaj yapisi yazilmaz.
"""

from __future__ import annotations

import sys
import threading
import time
from pathlib import Path

KOK = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(KOK / "protokol" / "uretilen" / "python"))

from ika_protokol import mesajlar as M  # noqa: E402


def simdi_ms() -> int:
    return int(time.monotonic() * 1000)


class Durum:
    """Araçtan gelen son telemetri. Alanlar mesaj geldikce guncellenir."""

    def __init__(self) -> None:
        self.kontrol: M.KontrolDurum | None = None
        self.guvenlik: M.GuvenlikDurum | None = None
        self.ikart: M.IkartDurum | None = None
        self.vesc: dict[int, M.VescTelemetri] = {}
        self.olaylar: list[tuple[int, M.Olay]] = []
        self.son_ms: dict[str, int] = {}
        self.reddedilen = 0
        self.alinan = 0

    def yaz(self, mesaj) -> None:
        t = simdi_ms()
        self.alinan += 1
        self.son_ms[mesaj.AD] = t
        if isinstance(mesaj, M.KontrolDurum):
            self.kontrol = mesaj
        elif isinstance(mesaj, M.GuvenlikDurum):
            self.guvenlik = mesaj
        elif isinstance(mesaj, M.IkartDurum):
            self.ikart = mesaj
        elif isinstance(mesaj, M.VescTelemetri):
            self.vesc[mesaj.motor] = mesaj
        elif isinstance(mesaj, M.Olay):
            self.olaylar.append((t, mesaj))

    # -- testlerin sordugu sorular -------------------------------------------
    def guvenlik_durumu(self) -> int | None:
        return self.guvenlik.durum if self.guvenlik else None

    def onay_var(self) -> bool:
        return bool(self.guvenlik and self.guvenlik.onay)

    def kontaktor_kapali(self) -> bool:
        return bool(self.guvenlik and self.guvenlik.kontaktor_fb)

    def fren_sikili(self) -> bool:
        """Fren yayli: izin veya istek yoksa sikilidir."""
        if not self.guvenlik:
            return False
        istek = self.ikart.fren_istek if self.ikart else 0
        return not (self.guvenlik.fren_izin and istek)

    def lazer_acik(self) -> bool:
        if self.ikart:
            return bool(self.ikart.lazer_acik)
        return bool(self.kontrol and self.kontrol.lazer_acik)

    def tekerler_durdu(self) -> bool:
        if len(self.vesc) < 4:
            return False
        return all(abs(t.rpm) <= M.ARAC_DURDU_RPM_ESIGI for t in self.vesc.values())

    def olay_var(self, kod: int, sonra_ms: int) -> M.Olay | None:
        for t, o in self.olaylar:
            if t >= sonra_ms and o.kod == kod:
                return o
        return None


class Arac:
    """Seri hat + T3 taklidi. with blogu icinde kullanilir."""

    def __init__(self, tasima, yki_gonder: bool = True) -> None:
        self._t = tasima
        self.durum = Durum()
        self.sahte = None                     # --sahte modunda SahteArac
        self.kaynak = ""                      # rapora yazilan baglanti adi
        self.yki_gonder = yki_gonder          # T-04'te kapatilir
        self.hb_gonder = True                 # T-05'te kapatilir
        self.istasyon_estop = False           # T-03'te 1 yapilir
        self._sira = {"hb": 0, "yki": 0, "komut": 0}
        self._dur = threading.Event()
        self._kilit = threading.Lock()
        self._surus = (0, 0, 0)
        self._okuyucu = threading.Thread(target=self._oku_dongu, daemon=True)
        self._yazici = threading.Thread(target=self._yaz_dongu, daemon=True)

    def __enter__(self) -> "Arac":
        self._okuyucu.start()
        self._yazici.start()
        return self

    def __exit__(self, *_) -> None:
        self._dur.set()
        time.sleep(0.05)
        self._t.kapat()

    # -- gonderme -------------------------------------------------------------
    def gonder(self, mesaj, anahtar: str = "komut") -> None:
        self._sira[anahtar] = (self._sira.get(anahtar, 0) + 1) & 0xFFFF
        cerceve = M.paketle(mesaj, self._sira[anahtar])
        with self._kilit:
            self._t.yaz(M.cobs_kodla(cerceve) + b"\x00")

    def surus(self, mm_s: int, mrad_s: int = 0, yuzde: int = 100) -> None:
        self._surus = (mm_s, mrad_s, yuzde)

    def _yaz_dongu(self) -> None:
        son_hb = son_yki = son_surus = 0
        while not self._dur.is_set():
            t = simdi_ms()
            if self.hb_gonder and t - son_hb >= M.T3_KE_HEARTBEAT_MS:
                son_hb = t
                self.gonder(M.Heartbeat(protokol_surum=M.PROTOKOL_SURUM,
                                        kaynak=int(M.Dugum.T3),
                                        durum=int(M.SistemDurumu.MANUEL),
                                        calisma_suresi_ms=t), "hb")
            if self.yki_gonder and t - son_yki >= M.YKI_GE_PERIYOT_MS:
                son_yki = t
                self.gonder(M.YkiGuvenlik(acil_dur=1 if self.istasyon_estop else 0,
                                          neden=0, yol=int(M.BaglantiYolu.WIFI),
                                          yki_zaman_ms=t & 0xFFFFFFFF), "yki")
            if t - son_surus >= M.YKI_SURUS_PERIYOT_MS:
                son_surus = t
                v, w, p = self._surus
                self.gonder(M.SurusKomut(dogrusal_hiz=v, acisal_hiz=w, hiz_siniri=p))
            time.sleep(0.005)

    # -- okuma ---------------------------------------------------------------
    def _oku_dongu(self) -> None:
        tampon = bytearray()
        while not self._dur.is_set():
            veri = self._t.oku(256)
            if not veri:
                time.sleep(0.002)
                continue
            for b in veri:
                if b == 0:
                    self._cerceve(bytes(tampon))
                    tampon.clear()
                else:
                    tampon.append(b)
                    if len(tampon) > 200:
                        tampon.clear()
                        self.durum.reddedilen += 1

    def _cerceve(self, kodlu: bytes) -> None:
        if not kodlu:
            return
        try:
            _, mesaj = M.coz(M.cobs_coz(kodlu))
        except Exception:
            self.durum.reddedilen += 1
            return
        self.durum.yaz(mesaj)

    # -- yardimcilar ----------------------------------------------------------
    def bekle(self, kosul, zaman_asimi_ms: int, baslangic_ms: int | None = None):
        """Kosul saglanana kadar bekler. (saglandi_mi, gecen_ms) dondurur."""
        t0 = baslangic_ms if baslangic_ms is not None else simdi_ms()
        while simdi_ms() - t0 < zaman_asimi_ms:
            if kosul(self.durum):
                return True, simdi_ms() - t0
            time.sleep(0.002)
        return False, simdi_ms() - t0

    def baglandi(self, zaman_asimi_ms: int = 3000) -> bool:
        ok, _ = self.bekle(lambda d: d.guvenlik is not None and d.ikart is not None
                           and len(d.vesc) >= 4,
                           zaman_asimi_ms)
        return ok

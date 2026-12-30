"""
donusum.py testleri. ROS gerekmez.
Çalıştırma (depo kökünden): python -m unittest discover -s t3/src/ika_ardupilot/test -v
"""

import sys
import unittest
from pathlib import Path

KOK = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(KOK / "protokol" / "uretilen" / "python"))
sys.path.insert(0, str(KOK / "t3" / "src" / "ika_ardupilot"))

import ika_protokol as ip  # noqa: E402
from ika_ardupilot.donusum import Ayarlar, Kopru, pwm_oran, sol_sag_surus  # noqa: E402

AYAR = Ayarlar(ip.HIZ_SINIRI_MM_S, ip.IZ_GENISLIGI_MM, ip.ACISAL_HIZ_SINIRI_MRAD_S, 500)


class PwmOran(unittest.TestCase):
    def test_noktalar(self):
        self.assertEqual(pwm_oran(1500), 0.0)
        self.assertEqual(pwm_oran(2000), 1.0)
        self.assertEqual(pwm_oran(1000), -1.0)
        self.assertEqual(pwm_oran(1750), 0.5)

    def test_tasan_sinirlanir(self):
        self.assertEqual(pwm_oran(2100), 1.0)
        self.assertEqual(pwm_oran(900), -1.0)

    def test_gecersiz_sifir(self):
        self.assertEqual(pwm_oran(0), 0.0)
        self.assertEqual(pwm_oran(65535), 0.0)


class SolSag(unittest.TestCase):
    def ceviri(self, sol, sag):
        return sol_sag_surus(sol, sag, AYAR.hiz_siniri_mm_s, AYAR.iz_genisligi_mm, AYAR.acisal_siniri_mrad_s)

    def test_duz_ileri(self):
        self.assertEqual(self.ceviri(0.5, 0.5), (ip.HIZ_SINIRI_MM_S // 2, 0))

    def test_yerinde_sola_donus(self):
        d, a = self.ceviri(-0.1, 0.1)
        self.assertEqual(d, 0)
        self.assertGreater(a, 0)  # sağ teker ileri = sola (pozitif) dönüş
        beklenen = round(0.2 * ip.HIZ_SINIRI_MM_S / ip.IZ_GENISLIGI_MM * 1000)
        self.assertEqual(a, min(beklenen, ip.ACISAL_HIZ_SINIRI_MRAD_S))

    def test_acisal_sinir(self):
        _, a = self.ceviri(-1.0, 1.0)
        self.assertEqual(a, ip.ACISAL_HIZ_SINIRI_MRAD_S)


class KopruGuvenlik(unittest.TestCase):
    def test_baslangicta_sifir(self):
        k = Kopru(AYAR)
        self.assertEqual(k.komut(0), (0, 0))
        self.assertFalse(k.hazir_mi(0))

    def test_silahli_degilse_sifir(self):
        k = Kopru(AYAR)
        k.heartbeat_geldi(False)
        k.servo_geldi(2000, 2000, 100)
        self.assertEqual(k.komut(120), (0, 0))

    def test_silahli_ve_taze(self):
        k = Kopru(AYAR)
        k.heartbeat_geldi(True)
        k.servo_geldi(2000, 2000, 100)
        self.assertEqual(k.komut(150), (ip.HIZ_SINIRI_MM_S, 0))

    def test_zaman_asimi_sifir(self):
        k = Kopru(AYAR)
        k.heartbeat_geldi(True)
        k.servo_geldi(2000, 2000, 100)
        self.assertEqual(k.komut(600), (ip.HIZ_SINIRI_MM_S, 0))
        self.assertEqual(k.komut(601), (0, 0))

    def test_silah_cozulunce_sifir(self):
        k = Kopru(AYAR)
        k.heartbeat_geldi(True)
        k.servo_geldi(1800, 1800, 100)
        k.heartbeat_geldi(False)
        self.assertEqual(k.komut(110), (0, 0))


if __name__ == "__main__":
    unittest.main()

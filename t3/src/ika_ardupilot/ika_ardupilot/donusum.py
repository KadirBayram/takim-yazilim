"""
ArduRover skid steer çıkışı -> SURUS_KOMUT alanları (dogrusal_hiz mm/s, acisal_hiz mrad/s).

ROS ve MAVLink içermez, bilgisayarda test edilir. Zaman parametre olarak gelir (now_ms).

ArduRover'da SERVO1 = sol gaz (73), SERVO3 = sağ gaz (74). Çıkış PWM (µs):
MIN = tam geri, TRIM = dur, MAX = tam ileri. Tam gaz = hiz_siniri_mm_s kabul edilir.
"""

from dataclasses import dataclass

I16_ALT = -32768
I16_UST = 32767

# Bu aralığın dışındaki PWM (ör. 0 = çıkış yok) geçersiz sayılır ve 0 hız verir.
GECERLI_PWM_ALT = 800
GECERLI_PWM_UST = 2200


def _sinirla(deger, alt, ust):
    return max(alt, min(ust, deger))


def pwm_oran(pwm, pwm_min=1000, pwm_trim=1500, pwm_max=2000):
    """PWM'i -1..+1 gaz oranına çevirir. Geçersiz PWM -> 0."""
    if pwm < GECERLI_PWM_ALT or pwm > GECERLI_PWM_UST:
        return 0.0
    if pwm >= pwm_trim:
        oran = (pwm - pwm_trim) / (pwm_max - pwm_trim)
    else:
        oran = (pwm - pwm_trim) / (pwm_trim - pwm_min)
    return _sinirla(oran, -1.0, 1.0)


def sol_sag_surus(sol_oran, sag_oran, hiz_siniri_mm_s, iz_genisligi_mm, acisal_siniri_mrad_s):
    """Sol/sağ gaz oranından (dogrusal_hiz mm/s, acisal_hiz mrad/s) tamsayı çifti üretir."""
    v_sol = sol_oran * hiz_siniri_mm_s
    v_sag = sag_oran * hiz_siniri_mm_s
    dogrusal = (v_sol + v_sag) / 2.0
    acisal = (v_sag - v_sol) / iz_genisligi_mm * 1000.0  # rad/s -> mrad/s
    dogrusal = _sinirla(round(dogrusal), -hiz_siniri_mm_s, hiz_siniri_mm_s)
    acisal = _sinirla(round(acisal), -acisal_siniri_mrad_s, acisal_siniri_mrad_s)
    return int(_sinirla(dogrusal, I16_ALT, I16_UST)), int(_sinirla(acisal, I16_ALT, I16_UST))


@dataclass
class Ayarlar:
    hiz_siniri_mm_s: int
    iz_genisligi_mm: int
    acisal_siniri_mrad_s: int
    zaman_asimi_ms: int = 500  # VARSAYIM: SERVO_OUTPUT_RAW bu süre gelmezse 0 hız


class Kopru:
    """Son ArduPilot durumunu tutar, istenince güvenli sürüş komutunu verir."""

    def __init__(self, ayarlar):
        self.ayarlar = ayarlar
        self.silahli = False
        self.sol_pwm = 0
        self.sag_pwm = 0
        self.son_servo_ms = None

    def heartbeat_geldi(self, silahli):
        self.silahli = bool(silahli)

    def servo_geldi(self, sol_pwm, sag_pwm, now_ms):
        self.sol_pwm = sol_pwm
        self.sag_pwm = sag_pwm
        self.son_servo_ms = now_ms

    def taze_mi(self, now_ms):
        if self.son_servo_ms is None:
            return False
        return now_ms - self.son_servo_ms <= self.ayarlar.zaman_asimi_ms

    def hazir_mi(self, now_ms):
        """ArduPilot silahlı ve çıkış taze ise True."""
        return self.silahli and self.taze_mi(now_ms)

    def komut(self, now_ms):
        """(dogrusal_hiz mm/s, acisal_hiz mrad/s). Hazır değilse (0, 0)."""
        if not self.hazir_mi(now_ms):
            return 0, 0
        a = self.ayarlar
        return sol_sag_surus(
            pwm_oran(self.sol_pwm),
            pwm_oran(self.sag_pwm),
            a.hiz_siniri_mm_s,
            a.iz_genisligi_mm,
            a.acisal_siniri_mrad_s,
        )

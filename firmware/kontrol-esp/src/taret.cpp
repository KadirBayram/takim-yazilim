// taret.cpp -- bkz. taret.h
// Step darbeleri FastAccelStepper ile donanim zamanlayicisindan uretilir (KE-14);
// dongu icinde yazilimla darbe uretilmez.
#include <Arduino.h>
#include <FastAccelStepper.h>

#include "taret.h"
#include "ayarlar.h"
#include "ika_mesajlar.h"
#include "olay.h"
#include "pinler.h"

static FastAccelStepperEngine s_motor_motoru = FastAccelStepperEngine();
static FastAccelStepper *s_yatay = nullptr;
static FastAccelStepper *s_dikey = nullptr;

static bool s_konum_gecerli[2] = {false, false};     // 0 yatay, 1 dikey
static uint8_t s_ev_tamam = 0;
static bool s_step_istek = false;
static bool s_onceki_onay = false;

// Eve gitme durumu
static bool s_eve_gidiyor[2] = {false, false};
static uint8_t s_home_sayac[2] = {0, 0};
static int32_t s_eve_baslangic[2] = {0, 0};

// Servo (LEDC)
#define SERVO1_KANAL 0
#define SERVO2_KANAL 1
#define SERVO_FREKANS 50
#define SERVO_COZUNURLUK 16
static uint16_t s_servo_us[2] = {AYAR_SERVO_BASLANGIC_US, AYAR_SERVO_BASLANGIC_US};
static uint16_t s_servo_hedef_us[2] = {AYAR_SERVO_BASLANGIC_US, AYAR_SERVO_BASLANGIC_US};
static uint32_t s_servo_son_ms = 0;

static int32_t cdeg_adim(int32_t cdeg, float disli) {
    // adim = cdeg / 36000 * 3200 * disli
    return (int32_t)((float)cdeg / 36000.0f * (float)AYAR_STEP_TUR_DARBE * disli);
}
static int32_t adim_cdeg(int32_t adim, float disli) {
    return (int32_t)((float)adim * 36000.0f / ((float)AYAR_STEP_TUR_DARBE * disli));
}

static void servo_yaz(uint8_t no, uint16_t us) {
    if (us < AYAR_SERVO_ASGARI_US) us = AYAR_SERVO_ASGARI_US;
    if (us > AYAR_SERVO_AZAMI_US) us = AYAR_SERVO_AZAMI_US;
    s_servo_us[no] = us;
    uint32_t azami = (1UL << SERVO_COZUNURLUK) - 1;
    uint32_t gorev = (uint32_t)((uint64_t)us * SERVO_FREKANS * azami / 1000000ULL);
    ledcWrite(no == 0 ? SERVO1_KANAL : SERVO2_KANAL, gorev);
}

void taret_baslat() {
    pinMode(PIN_STEP_ISTEK, OUTPUT);
    digitalWrite(PIN_STEP_ISTEK, LOW);              // OR-04
    pinMode(PIN_HOME_YATAY, INPUT_PULLUP);
    pinMode(PIN_HOME_DIKEY, INPUT_PULLUP);

    s_motor_motoru.init();
    s_yatay = s_motor_motoru.stepperConnectToPin(PIN_STEP_YATAY);
    if (s_yatay) {
        s_yatay->setDirectionPin(PIN_DIR_YATAY);
        s_yatay->setAutoEnable(false);
        s_yatay->setSpeedInHz((uint32_t)cdeg_adim(AYAR_TARET_AZAMI_HIZ_CDEG_S, AYAR_DISLI_ORANI_YATAY));
        s_yatay->setAcceleration((uint32_t)cdeg_adim(AYAR_TARET_IVME_CDEG_S2, AYAR_DISLI_ORANI_YATAY));
        s_yatay->setCurrentPosition(0);
    }
    s_dikey = s_motor_motoru.stepperConnectToPin(PIN_STEP_DIKEY);
    if (s_dikey) {
        s_dikey->setDirectionPin(PIN_DIR_DIKEY);
        s_dikey->setAutoEnable(false);
        s_dikey->setSpeedInHz((uint32_t)cdeg_adim(AYAR_TARET_AZAMI_HIZ_CDEG_S, AYAR_DISLI_ORANI_DIKEY));
        s_dikey->setAcceleration((uint32_t)cdeg_adim(AYAR_TARET_IVME_CDEG_S2, AYAR_DISLI_ORANI_DIKEY));
        s_dikey->setCurrentPosition(0);
    }

    ledcSetup(SERVO1_KANAL, SERVO_FREKANS, SERVO_COZUNURLUK);
    ledcAttachPin(PIN_SERVO1_PWM, SERVO1_KANAL);
    ledcSetup(SERVO2_KANAL, SERVO_FREKANS, SERVO_COZUNURLUK);
    ledcAttachPin(PIN_SERVO2_PWM, SERVO2_KANAL);
    servo_yaz(0, AYAR_SERVO_BASLANGIC_US);          // KE-17: sabit baslangic konumu
    servo_yaz(1, AYAR_SERVO_BASLANGIC_US);
    s_servo_hedef_us[0] = s_servo_hedef_us[1] = AYAR_SERVO_BASLANGIC_US;
}

int16_t taret_yatay_cdeg() {
    if (!s_yatay) return 0;
    return (int16_t)adim_cdeg(s_yatay->getCurrentPosition(), AYAR_DISLI_ORANI_YATAY);
}
int16_t taret_dikey_cdeg() {
    if (!s_dikey) return 0;
    return (int16_t)adim_cdeg(s_dikey->getCurrentPosition(), AYAR_DISLI_ORANI_DIKEY);
}
uint8_t taret_ev_tamam() { return s_ev_tamam; }
bool taret_step_istek() { return s_step_istek; }

void taret_durdur() {
    if (s_yatay) s_yatay->stopMove();
    if (s_dikey) s_dikey->stopMove();
    s_eve_gidiyor[0] = s_eve_gidiyor[1] = false;
}

static uint16_t cdeg_servo_us(uint8_t no, int32_t cdeg) {
    int32_t alt = (no == 0) ? AYAR_SERVO1_ASGARI_CDEG : AYAR_SERVO2_ASGARI_CDEG;
    int32_t ust = (no == 0) ? AYAR_SERVO1_AZAMI_CDEG : AYAR_SERVO2_AZAMI_CDEG;
    if (cdeg < alt) cdeg = alt;
    if (cdeg > ust) cdeg = ust;
    // alt..ust araligini 1000..2000 us'e esle
    int32_t aralik = ust - alt;
    if (aralik <= 0) return AYAR_SERVO_BASLANGIC_US;
    return (uint16_t)(AYAR_SERVO_ASGARI_US +
                      (int32_t)((int64_t)(cdeg - alt) *
                                (AYAR_SERVO_AZAMI_US - AYAR_SERVO_ASGARI_US) / aralik));
}

bool taret_komut(uint8_t cikis, uint8_t kontrol, int16_t yatay, int16_t dikey,
                 bool taret_serbest) {
    if (!taret_serbest) {
        olay_bildir(IKA_OLAY_SEVIYE_UYARI, OLAY_KOMUT_REDDEDILDI, IKA_TARET_KOMUT_TIP);
        return false;
    }

    if (cikis == IKA_TARET_CIKIS_SERVO) {
        s_servo_hedef_us[0] = cdeg_servo_us(0, yatay);
        s_servo_hedef_us[1] = cdeg_servo_us(1, dikey);
        return true;
    }

    // STEP
    if (!s_yatay || !s_dikey) return false;
    s_step_istek = true;
    digitalWrite(PIN_STEP_ISTEK, HIGH);             // KE-15

    if (kontrol == IKA_TARET_KONTROL_KONUM) {
        // KE-15: eve gitme yapilmadan konum komutu kabul edilmez.
        if (!s_konum_gecerli[0] || !s_konum_gecerli[1]) {
            olay_bildir(IKA_OLAY_SEVIYE_UYARI, OLAY_TARET_KONUM_GECERSIZ, 0);
            return false;
        }
        int32_t y = yatay;
        if (y > AYAR_YATAY_ACI_SINIRI_CDEG) y = AYAR_YATAY_ACI_SINIRI_CDEG;     // KE-16
        if (y < -AYAR_YATAY_ACI_SINIRI_CDEG) y = -AYAR_YATAY_ACI_SINIRI_CDEG;
        int32_t d = dikey;
        if (d > AYAR_DIKEY_UST_SINIR_CDEG) d = AYAR_DIKEY_UST_SINIR_CDEG;
        if (d < AYAR_DIKEY_ALT_SINIR_CDEG) d = AYAR_DIKEY_ALT_SINIR_CDEG;
        s_yatay->moveTo(cdeg_adim(y, AYAR_DISLI_ORANI_YATAY));
        s_dikey->moveTo(cdeg_adim(d, AYAR_DISLI_ORANI_DIKEY));
        return true;
    }

    // HIZ kontrolu: yazilim aci siniri icinde serbest donus
    int32_t hy = cdeg_adim(yatay, AYAR_DISLI_ORANI_YATAY);
    int32_t hd = cdeg_adim(dikey, AYAR_DISLI_ORANI_DIKEY);
    int16_t simdi_y = taret_yatay_cdeg();
    if ((simdi_y >= AYAR_YATAY_ACI_SINIRI_CDEG && yatay > 0) ||
        (simdi_y <= -AYAR_YATAY_ACI_SINIRI_CDEG && yatay < 0)) {
        hy = 0;
        olay_bildir(IKA_OLAY_SEVIYE_UYARI, OLAY_TARET_SINIR, simdi_y);
    }
    int16_t simdi_d = taret_dikey_cdeg();
    if ((simdi_d >= AYAR_DIKEY_UST_SINIR_CDEG && dikey > 0) ||
        (simdi_d <= AYAR_DIKEY_ALT_SINIR_CDEG && dikey < 0)) {
        hd = 0;
    }
    if (hy == 0) s_yatay->stopMove();
    else { s_yatay->setSpeedInHz((uint32_t)(hy < 0 ? -hy : hy));
           if (hy > 0) s_yatay->runForward(); else s_yatay->runBackward(); }
    if (hd == 0) s_dikey->stopMove();
    else { s_dikey->setSpeedInHz((uint32_t)(hd < 0 ? -hd : hd));
           if (hd > 0) s_dikey->runForward(); else s_dikey->runBackward(); }
    return true;
}

bool taret_eve_git(uint8_t eksen_maskesi, bool taret_serbest) {
    if (!taret_serbest) return false;
    s_step_istek = true;
    digitalWrite(PIN_STEP_ISTEK, HIGH);
    if (eksen_maskesi & 0x01) {
        s_eve_gidiyor[0] = true;
        s_ev_tamam &= (uint8_t)~0x01;
        s_konum_gecerli[0] = false;
        s_home_sayac[0] = 0;
        if (s_yatay) {
            s_eve_baslangic[0] = s_yatay->getCurrentPosition();
            s_yatay->setSpeedInHz((uint32_t)cdeg_adim(AYAR_EVE_GIT_HIZ_CDEG_S, AYAR_DISLI_ORANI_YATAY));
            s_yatay->runBackward();
        }
    }
    if (eksen_maskesi & 0x02) {
        s_eve_gidiyor[1] = true;
        s_ev_tamam &= (uint8_t)~0x02;
        s_konum_gecerli[1] = false;
        s_home_sayac[1] = 0;
        if (s_dikey) {
            s_eve_baslangic[1] = s_dikey->getCurrentPosition();
            s_dikey->setSpeedInHz((uint32_t)cdeg_adim(AYAR_EVE_GIT_HIZ_CDEG_S, AYAR_DISLI_ORANI_DIKEY));
            s_dikey->runBackward();
        }
    }
    return true;
}

// Ev sensoru filtresi: en az AYAR_HOME_FILTRE_ORNEK ardisik 0 (KE-16).
static bool home_okundu(uint8_t eksen) {
    int pin = (eksen == 0) ? PIN_HOME_YATAY : PIN_HOME_DIKEY;
    if (digitalRead(pin) == LOW) {
        if (s_home_sayac[eksen] < 255) s_home_sayac[eksen]++;
    } else {
        s_home_sayac[eksen] = 0;
    }
    return s_home_sayac[eksen] >= AYAR_HOME_FILTRE_ORNEK;
}

static void eve_git_dongu(uint8_t eksen, FastAccelStepper *m, float disli) {
    if (!s_eve_gidiyor[eksen] || !m) return;
    if (home_okundu(eksen)) {
        m->forceStopAndNewPosition(0);
        s_eve_gidiyor[eksen] = false;
        s_konum_gecerli[eksen] = true;
        s_ev_tamam |= (uint8_t)(1u << eksen);
        m->setSpeedInHz((uint32_t)cdeg_adim(AYAR_TARET_AZAMI_HIZ_CDEG_S, disli));
        return;
    }
    // Belirli bir aci icinde bulunamazsa dur ve hata bildir (KE-16).
    int32_t gidilen = m->getCurrentPosition() - s_eve_baslangic[eksen];
    if (gidilen < 0) gidilen = -gidilen;
    if (adim_cdeg(gidilen, disli) > AYAR_EVE_GIT_AZAMI_ACI_CDEG) {
        m->forceStop();
        s_eve_gidiyor[eksen] = false;
        s_konum_gecerli[eksen] = false;
        olay_bildir(IKA_OLAY_SEVIYE_HATA, OLAY_TARET_EV_HATA, eksen);
        m->setSpeedInHz((uint32_t)cdeg_adim(AYAR_TARET_AZAMI_HIZ_CDEG_S, disli));
    }
}

void taret_dongu(uint32_t simdi_ms, bool taret_serbest, bool kont_onay) {
    // KE-15: KONT_ONAY kesilirse suruculer donanimla kapanir; konum gecersiz sayilir.
    if (s_onceki_onay && !kont_onay) {
        taret_durdur();
        s_konum_gecerli[0] = s_konum_gecerli[1] = false;
        s_ev_tamam = 0;
        s_step_istek = false;
        digitalWrite(PIN_STEP_ISTEK, LOW);
        olay_bildir(IKA_OLAY_SEVIYE_UYARI, OLAY_TARET_KONUM_GECERSIZ, 1);
    }
    s_onceki_onay = kont_onay;

    if (!taret_serbest || !kont_onay) {
        if (s_step_istek) {
            taret_durdur();
            s_step_istek = false;
            digitalWrite(PIN_STEP_ISTEK, LOW);     // KE-15: yalnizca kullanilacakken 1
        }
        return;
    }

    eve_git_dongu(0, s_yatay, AYAR_DISLI_ORANI_YATAY);
    eve_git_dongu(1, s_dikey, AYAR_DISLI_ORANI_DIKEY);

    // Servo hiz siniri (KE-17)
    if (s_servo_son_ms == 0) s_servo_son_ms = simdi_ms;
    uint32_t dt = simdi_ms - s_servo_son_ms;
    if (dt >= 20) {
        s_servo_son_ms = simdi_ms;
        uint32_t adim = (AYAR_SERVO_AZAMI_HIZ_US_S * dt) / 1000;
        if (adim == 0) adim = 1;
        for (uint8_t i = 0; i < 2; i++) {
            int32_t fark = (int32_t)s_servo_hedef_us[i] - (int32_t)s_servo_us[i];
            if (fark == 0) continue;
            int32_t d = (fark > 0) ? (int32_t)adim : -(int32_t)adim;
            if ((fark > 0 && d > fark) || (fark < 0 && d < fark)) d = fark;
            servo_yaz(i, (uint16_t)((int32_t)s_servo_us[i] + d));
        }
    }
}



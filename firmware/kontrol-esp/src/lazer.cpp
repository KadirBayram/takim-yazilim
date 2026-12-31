// lazer.cpp -- bkz. lazer.h
#include <Arduino.h>

#include "lazer.h"
#include "ayarlar.h"
#include "ika_mesajlar.h"
#include "olay.h"
#include "pinler.h"

static lazer_asama_t s_asama = LAZER_BOS;
static bool s_acik = false;
static uint32_t s_acilma_ms = 0;
static uint32_t s_asama_ms = 0;
static uint16_t s_sure_ms = AYAR_LAZER_MIN_SURE_MS;
static uint8_t s_deneme = 0;

static void cikis(bool a) {
    s_acik = a;
    digitalWrite(PIN_LAZER_EN, a ? HIGH : LOW);
}

void lazer_baslat() {
    pinMode(PIN_LAZER_EN, OUTPUT);
    digitalWrite(PIN_LAZER_EN, LOW);          // OR-04
    s_asama = LAZER_BOS;
    s_acik = false;
    s_deneme = 0;
}

bool lazer_acik() { return s_acik; }
uint8_t lazer_deneme() { return s_deneme; }
lazer_asama_t lazer_asama() { return s_asama; }
bool lazer_surus_kilitli() { return s_asama == LAZER_HAZIR || s_asama == LAZER_ATES; }

bool lazer_komut(uint8_t adim, uint16_t sure_ms, bool lazer_serbest, bool ge_hazir,
                 bool arac_durdu, uint32_t simdi_ms) {
    if (adim == IKA_LAZER_ADIM_IPTAL) {
        if (s_acik && (simdi_ms - s_acilma_ms) < AYAR_LAZER_MIN_SURE_MS) {
            // En az sure dolmadan kapatma istegi: sure dolunca kapanacak.
            s_asama = LAZER_ATES;
            return true;
        }
        cikis(false);
        s_asama = LAZER_BOS;
        return true;
    }

    if (!lazer_serbest || !ge_hazir) {
        olay_bildir(IKA_OLAY_SEVIYE_UYARI, OLAY_KOMUT_REDDEDILDI, IKA_LAZER_KOMUT_TIP);
        return false;
    }

    if (adim == IKA_LAZER_ADIM_HAZIRLA) {
        s_asama = LAZER_HAZIR;                 // arac durdurulur, surus kilitlenir
        s_asama_ms = simdi_ms;
        return true;
    }

    if (adim == IKA_LAZER_ADIM_ATES) {
        // KE-12: yalnizca arac durmusken ve HAZIRLA yapilmisken
        if (s_asama != LAZER_HAZIR) {
            olay_bildir(IKA_OLAY_SEVIYE_UYARI, IKA_OLAY_KOD_LAZER_RED_HAZIRLA_YOK, 0);
            return false;
        }
        if (!arac_durdu) {
            olay_bildir(IKA_OLAY_SEVIYE_UYARI, IKA_OLAY_KOD_LAZER_RED_ARAC_HAREKETLI, 0);
            return false;
        }
        if (s_deneme >= AYAR_LAZER_MAX_DENEME) {
            olay_bildir(IKA_OLAY_SEVIYE_UYARI, IKA_OLAY_KOD_LAZER_RED_DENEME_BITTI, s_deneme);
            return false;
        }
        uint16_t sure = sure_ms;
        if (sure < AYAR_LAZER_MIN_SURE_MS) sure = AYAR_LAZER_MIN_SURE_MS;
        if (sure > IKA_LAZER_MAX_SURE_MS) sure = AYAR_LAZER_AZAMI_SURE_MS;
        s_sure_ms = sure;
        s_acilma_ms = simdi_ms;
        s_asama = LAZER_ATES;
        s_asama_ms = simdi_ms;
        s_deneme++;
        cikis(true);
        olay_bildir(IKA_OLAY_SEVIYE_BILGI, OLAY_LAZER_ACILDI, s_deneme);
        return true;
    }
    return false;
}

void lazer_dongu(uint32_t simdi_ms, bool lazer_serbest, bool ge_hazir, bool arac_durdu) {
    // Herhangi bir zaman asiminda / kosul bozulmasinda lazer HEMEN kapatilir (KE-12).
    if (s_acik && (!lazer_serbest || !ge_hazir || !arac_durdu)) {
        cikis(false);
        s_asama = LAZER_BOS;
        olay_bildir(IKA_OLAY_SEVIYE_UYARI, OLAY_LAZER_KAPANDI, 1);
        return;
    }
    if (!lazer_serbest || !ge_hazir) {
        if (s_asama == LAZER_HAZIR) s_asama = LAZER_BOS;
        return;
    }

    if (s_asama == LAZER_ATES && s_acik) {
        if (simdi_ms - s_acilma_ms >= s_sure_ms) {
            cikis(false);
            s_asama = LAZER_SOGUMA;
            s_asama_ms = simdi_ms;
            olay_bildir(IKA_OLAY_SEVIYE_BILGI, OLAY_LAZER_KAPANDI, 0);
        }
    } else if (s_asama == LAZER_HAZIR) {
        if (simdi_ms - s_asama_ms > AYAR_LAZER_HAZIRLA_ZAMAN_ASIMI_MS) {
            s_asama = LAZER_BOS;               // nisan cok uzadi, kilidi birak
        }
    } else if (s_asama == LAZER_SOGUMA) {
        s_asama = LAZER_BOS;
    }
}



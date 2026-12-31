// yukler.cpp -- bkz. yukler.h
#include <Arduino.h>

#include "yukler.h"
#include "ayarlar.h"
#include "ika_mesajlar.h"
#include "pinler.h"

static uint8_t s_istek = 0;
static uint8_t s_gercek = 0;
static bool s_fren_istek = false;
static uint32_t s_surus_basladi_ms = 0;
static uint32_t s_surus_bitti_ms = 0;
static bool s_onceki_surus = false;

// Bit -> pin eslemesi (yuk_bayraklari, mesajlar.yaml)
static int pin_of(uint8_t bit_maskesi) {
    switch (bit_maskesi) {
        case IKA_YUK_BAYRAKLARI_FAR:        return PIN_FAR_EN;
        case IKA_YUK_BAYRAKLARI_STOP:       return PIN_STOP_EN;
        case IKA_YUK_BAYRAKLARI_IKAZ:       return PIN_IKAZ_EN;
        case IKA_YUK_BAYRAKLARI_BUZZER:     return PIN_BUZZER_EN;
        case IKA_YUK_BAYRAKLARI_SINYAL_SAG: return PIN_SINYAL_SAG_EN;
        case IKA_YUK_BAYRAKLARI_SINYAL_SOL: return PIN_SINYAL_SOL_EN;
        default: return -1;
    }
}

static const uint8_t TUM_BITLER[] = {
    IKA_YUK_BAYRAKLARI_FAR, IKA_YUK_BAYRAKLARI_STOP, IKA_YUK_BAYRAKLARI_IKAZ,
    IKA_YUK_BAYRAKLARI_BUZZER, IKA_YUK_BAYRAKLARI_SINYAL_SAG, IKA_YUK_BAYRAKLARI_SINYAL_SOL};

static void uygula(uint8_t bayraklar) {
    for (uint8_t i = 0; i < sizeof(TUM_BITLER); i++) {
        int p = pin_of(TUM_BITLER[i]);
        if (p >= 0) digitalWrite(p, (bayraklar & TUM_BITLER[i]) ? HIGH : LOW);
    }
    s_gercek = bayraklar;
}

void yukler_baslat() {
    for (uint8_t i = 0; i < sizeof(TUM_BITLER); i++) {
        int p = pin_of(TUM_BITLER[i]);
        if (p >= 0) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }
    }
    s_istek = 0;
    uygula(0);
}

void yukler_komut(uint8_t bayraklar) { s_istek = bayraklar; }
uint8_t yukler_istek() { return s_istek; }
uint8_t yukler_gercek() { return s_gercek; }

void yukler_dongu(bool yuk_serbest, bool ikaz_zorunlu, bool buzzer_zorunlu,
                  bool ge_hazir, bool yavasliyor, bool t3_baglanti) {
    uint8_t c = yuk_serbest ? s_istek : 0;

    // KE-11: heartbeat kaybinda far disindaki yukler kapatilir.
    if (!t3_baglanti) c &= IKA_YUK_BAYRAKLARI_FAR;

    // Stop lambasi yavaslamada/frenlemede otomatik yanar.
    if (yavasliyor) c |= IKA_YUK_BAYRAKLARI_STOP;

    // Ikaz lambasi motor gucu acikken (guvenlik durumu HAZIR) yanar.
    if (ge_hazir || ikaz_zorunlu) c |= IKA_YUK_BAYRAKLARI_IKAZ;
    if (buzzer_zorunlu) c |= IKA_YUK_BAYRAKLARI_BUZZER;

    uygula(c);
}

void yukler_tezgah_yaz(uint8_t bit, bool deger) {
    int p = pin_of(bit);
    if (p >= 0) digitalWrite(p, deger ? HIGH : LOW);
}

// ----------------------------------------------------------------- Fren
void fren_baslat() {
    pinMode(PIN_FREN_ISTEK, OUTPUT);
    digitalWrite(PIN_FREN_ISTEK, LOW);        // 0 = fren sikili (guvenli)
    s_fren_istek = false;
}

bool fren_istek() { return s_fren_istek; }

void fren_dongu(uint32_t simdi_ms, bool surus_var, bool ge_hazir, bool fren_serbest,
                bool rampa_bekleme) {
    if (surus_var && !s_onceki_surus) s_surus_basladi_ms = simdi_ms;
    if (!surus_var && s_onceki_surus) s_surus_bitti_ms = simdi_ms;
    s_onceki_surus = surus_var;

    bool istek = false;
    // KE-13: FREN_ISTEK = 1 yalnizca sifirdan farkli surus komutu varken
    // ve guvenlik durumu HAZIR iken.
    if (fren_serbest && ge_hazir && surus_var && !rampa_bekleme) {
        istek = (simdi_ms - s_surus_basladi_ms) >= AYAR_FREN_BIRAK_GECIKME_MS;
    } else if (s_fren_istek && !surus_var) {
        // Sikma gecikmesi: arac tam durana kadar freni hemen kilitleme.
        istek = (simdi_ms - s_surus_bitti_ms) < AYAR_FREN_SIKMA_GECIKME_MS;
        if (!fren_serbest || !ge_hazir) istek = false;   // izin yoksa hemen sik
    }

    s_fren_istek = istek;
    digitalWrite(PIN_FREN_ISTEK, istek ? HIGH : LOW);
}



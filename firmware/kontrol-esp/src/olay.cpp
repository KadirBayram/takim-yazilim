// olay.cpp -- bkz. olay.h (OR-07)
#include <Arduino.h>
#include <Preferences.h>

#include "olay.h"
#include "ayarlar.h"
#include "hat.h"

#define OLAY_HALKA 16

typedef struct {
    uint8_t seviye;
    uint16_t kod;
    int32_t deger;
    uint32_t zaman_ms;
} kayit_t;

static kayit_t s_halka[OLAY_HALKA];
static uint8_t s_bas = 0;
static uint8_t s_sayi = 0;
static Preferences s_nvs;
static bool s_nvs_acik = false;
static uint32_t s_son_yazma_ms = 0;

void olay_baslat() {
    s_nvs_acik = s_nvs.begin("ikart-olay", false);
    // OR-07: reset nedeni okunur ve bildirilir.
    esp_reset_reason_t neden = esp_reset_reason();
    olay_bildir(neden == ESP_RST_PANIC || neden == ESP_RST_TASK_WDT ||
                        neden == ESP_RST_INT_WDT || neden == ESP_RST_WDT
                    ? IKA_OLAY_SEVIYE_HATA
                    : IKA_OLAY_SEVIYE_BILGI,
                OLAY_RESET_NEDENI, (int32_t)neden);
    olay_nvs_yaz();
}

void olay_bildir(uint8_t seviye, uint16_t kod, int32_t deger) {
    uint32_t t = millis();
    uint8_t yer = (uint8_t)((s_bas + s_sayi) % OLAY_HALKA);
    if (s_sayi == OLAY_HALKA) {
        yer = s_bas;
        s_bas = (uint8_t)((s_bas + 1) % OLAY_HALKA);
    } else {
        s_sayi++;
    }
    s_halka[yer].seviye = seviye;
    s_halka[yer].kod = kod;
    s_halka[yer].deger = deger;
    s_halka[yer].zaman_ms = t;

    // T3'e OLAY mesaji
    ika_olay_t m;
    m.kaynak = IKA_DUGUM_KONTROL_ESP;
    m.seviye = (ika_olay_seviye_t)seviye;
    m.kod = kod;
    m.deger = deger;
    m.zaman_ms = t;
    uint8_t c[IKA_CERCEVE_MAKS];
    hat_t3_yaz(c, ika_olay_paketle(&m, hat_t3_sira_al(), c, sizeof(c)));

    Serial.printf("[OLAY] s=%u kod=%u deger=%ld t=%lu\n", seviye, kod, (long)deger,
                  (unsigned long)t);

    // Hata seviyesindeki olaylar hemen NVS'e yazilir (en fazla 2 s'de bir).
    if (seviye == IKA_OLAY_SEVIYE_HATA && t - s_son_yazma_ms > 2000) olay_nvs_yaz();
}

void olay_nvs_yaz() {
    if (!s_nvs_acik) return;
    s_son_yazma_ms = millis();
    s_nvs.putBytes("halka", s_halka, sizeof(s_halka));
    s_nvs.putUChar("bas", s_bas);
    s_nvs.putUChar("sayi", s_sayi);
}

void olay_son_listele() {
    kayit_t eski[OLAY_HALKA];
    uint8_t eski_sayi = 0;
    if (s_nvs_acik) {
        eski_sayi = s_nvs.getUChar("sayi", 0);
        s_nvs.getBytes("halka", eski, sizeof(eski));
    }
    Serial.println("--- NVS'teki onceki olaylar ---");
    for (uint8_t i = 0; i < eski_sayi && i < OLAY_HALKA; i++) {
        Serial.printf("  s=%u kod=%u deger=%ld t=%lu\n", eski[i].seviye, eski[i].kod,
                      (long)eski[i].deger, (unsigned long)eski[i].zaman_ms);
    }
    Serial.println("--- bu acilistaki olaylar ---");
    for (uint8_t i = 0; i < s_sayi; i++) {
        kayit_t *k = &s_halka[(s_bas + i) % OLAY_HALKA];
        Serial.printf("  s=%u kod=%u deger=%ld t=%lu\n", k->seviye, k->kod, (long)k->deger,
                      (unsigned long)k->zaman_ms);
    }
}



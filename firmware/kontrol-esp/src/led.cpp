// led.cpp -- bkz. led.h (KE-25)
#include <Arduino.h>

#include "led.h"
#include "ayarlar.h"
#include "ika_mesajlar.h"
#include "pinler.h"

// Her durum icin 10 adimlik desen (adim = AYAR_LED_ADIM_MS = 100 ms, bir cevrim 1 s).
static const uint16_t DESEN[] = {
    0b0000000001,   // ACILIS   : cok kisa tek cakma
    0b0000011111,   // BEKLEME  : yavas yanip sonme (500 ms / 500 ms)
    0b1111111111,   // MANUEL   : surekli yanik
    0b1010101010,   // OTONOM   : hizli yanip sonme
    0b1100110011,   // ACIL_DUR : cift cakma
    0b1110111000,   // HATA     : duzensiz uzun-kisa
};

static uint32_t s_son_ms = 0;
static uint8_t s_adim = 0;

void led_baslat() {
    pinMode(PIN_LED_CTRL, OUTPUT);
    digitalWrite(PIN_LED_CTRL, LOW);
}

void led_dongu(uint32_t simdi_ms, uint8_t sistem_durumu) {
    if (simdi_ms - s_son_ms < AYAR_LED_ADIM_MS) return;
    s_son_ms = simdi_ms;
    s_adim = (uint8_t)((s_adim + 1) % 10);
    uint8_t d = (sistem_durumu < (sizeof(DESEN) / sizeof(DESEN[0]))) ? sistem_durumu : 0;
    digitalWrite(PIN_LED_CTRL, (DESEN[d] >> s_adim) & 1 ? HIGH : LOW);
}



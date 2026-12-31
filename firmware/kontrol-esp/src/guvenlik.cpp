// guvenlik.cpp -- bkz. guvenlik.h
#include "guvenlik.h"
#include "ayarlar.h"
#include <string.h>

static ika_guvenlik_durum_t s_son;
static uint32_t s_son_ms = 0;
static bool s_geldi = false;

void guvenlik_sifirla() {
    memset(&s_son, 0, sizeof(s_son));
    s_son.durum = IKA_GUVENLIK_DURUMU_ACILIS;
    s_son_ms = 0;
    s_geldi = false;
}

void guvenlik_guncelle(const ika_guvenlik_durum_t *g, uint32_t simdi_ms) {
    s_son = *g;
    s_son_ms = simdi_ms;
    s_geldi = true;
}

const ika_guvenlik_durum_t *guvenlik_son() { return &s_son; }
bool guvenlik_hazir() { return s_geldi && s_son.durum == IKA_GUVENLIK_DURUMU_HAZIR; }
bool guvenlik_acil() {
    return s_geldi && (s_son.durum == IKA_GUVENLIK_DURUMU_ACIL_DUR ||
                       s_son.durum == IKA_GUVENLIK_DURUMU_HATA);
}
bool guvenlik_baglanti(uint32_t simdi_ms) {
    return s_geldi && (simdi_ms - s_son_ms) <= AYAR_GE_ZAMAN_ASIMI_MS;
}



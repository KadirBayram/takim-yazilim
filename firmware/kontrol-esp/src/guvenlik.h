// guvenlik.h -- Guvenlik ESP'sinden gelen son GUVENLIK_DURUM (KE-04).
#ifndef GUVENLIK_H
#define GUVENLIK_H

#include <stdint.h>
#include <stdbool.h>
#include "ika_mesajlar.h"

void guvenlik_sifirla();
void guvenlik_guncelle(const ika_guvenlik_durum_t *g, uint32_t simdi_ms);
const ika_guvenlik_durum_t *guvenlik_son();
bool guvenlik_hazir();          // durum == HAZIR
bool guvenlik_acil();           // durum == ACIL_DUR veya HATA
bool guvenlik_baglanti(uint32_t simdi_ms);

#endif



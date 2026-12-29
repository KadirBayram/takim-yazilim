// Güvenlik ESP donanım katmanı: pin, ADC, UART, NVS. Karar vermez.
#pragma once
#include <Arduino.h>
#include "guvenlik_mantik.h"

void donanim_cikislari_sifirla(); // setup()'ın ilk satırı
void donanim_baslat();
GuvenlikGiris donanim_giris_oku();
void donanim_cikis_yaz(const GuvenlikCikis &c);
void donanim_wdi_yaz(bool seviye);
void donanim_led(ika_guvenlik_durumu_t durum, uint32_t now_ms);
void uart_gonder(const uint8_t *veri, size_t boy);
int uart_oku(); // yoksa -1

// Son olaylar NVS'te halka hâlinde tutulur (GE-10).
void kayit_baslat();
void kayit_ekle(const Olay &o);
void kayit_yazdir();

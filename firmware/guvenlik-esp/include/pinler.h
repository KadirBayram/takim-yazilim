// Güvenlik ESP pinleri (ikart GPIO Pin Raporu, Bölüm 5). Pinler YALNIZCA burada tanımlanır.
#pragma once
#include <stdint.h>

static const uint8_t VBAT_SNS = 4;     // ADC, V_BAT = V_ADC x 21
static const uint8_t ESTOP_DURUM = 5;  // 0 = normal, 1 = basılı veya kablo kopuk
static const uint8_t KONT_FB = 6;      // 0 = kontaktör kapalı, 1 = açık
static const uint8_t ONAY_ESP = 7;     // 1 = kontaktörü kapat
static const uint8_t WDI = 8;          // TPS3430 besleme darbesi
static const uint8_t WD_EN = 9;        // 1 = harici watchdog etkin
static const uint8_t ON_SARJ = 10;     // 1 = ön şarj rölesi açık
static const uint8_t FREN_IZIN = 11;   // 1 = fren bırakılabilir
static const uint8_t LED_SAFE = 12;    // sarı durum LED'i
static const uint8_t CTRL_TX = 17;     // kontrol ESP'ye
static const uint8_t CTRL_RX = 18;     // kontrol ESP'den

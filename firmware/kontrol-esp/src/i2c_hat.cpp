// i2c_hat.cpp -- bkz. i2c_hat.h
#include <Arduino.h>
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "i2c_hat.h"
#include "ayarlar.h"
#include "olay.h"
#include "pinler.h"

static SemaphoreHandle_t s_kilit = nullptr;
static uint32_t s_hata = 0;

// KE-01'de taranacak adresler
static const uint8_t ADRESLER[] = {ADR_INA238, ADR_SC_KOPRU1, ADR_SC_KOPRU2,
                                   ADR_ADS1115, ADR_LM75BD, ADR_MPU6050};

void i2c_baslat() {
    if (!s_kilit) s_kilit = xSemaphoreCreateMutex();
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, AYAR_I2C_HIZ_HZ);
    Wire.setTimeOut(AYAR_I2C_ZAMAN_ASIMI_MS);     // KE-22: her islemde zaman asimi
}

bool i2c_kilit_al(uint32_t bekle_ms) {
    if (!s_kilit) return true;
    return xSemaphoreTake(s_kilit, pdMS_TO_TICKS(bekle_ms)) == pdTRUE;
}

void i2c_kilit_birak() {
    if (s_kilit) xSemaphoreGive(s_kilit);
}

uint32_t i2c_hata_sayaci() { return s_hata; }

bool i2c_yaz(uint8_t adres, const uint8_t *v, uint16_t n) {
    if (!i2c_kilit_al(AYAR_I2C_ZAMAN_ASIMI_MS * 3)) { s_hata++; return false; }
    Wire.beginTransmission(adres);
    Wire.write(v, n);
    bool ok = (Wire.endTransmission() == 0);
    i2c_kilit_birak();
    if (!ok) s_hata++;
    return ok;
}

bool i2c_oku(uint8_t adres, uint8_t *v, uint16_t n) {
    if (!i2c_kilit_al(AYAR_I2C_ZAMAN_ASIMI_MS * 3)) { s_hata++; return false; }
    size_t geldi = Wire.requestFrom((int)adres, (int)n);
    for (uint16_t i = 0; i < n && Wire.available(); i++) v[i] = Wire.read();
    i2c_kilit_birak();
    if (geldi != n) { s_hata++; return false; }
    return true;
}

bool i2c_yaz_oku(uint8_t adres, const uint8_t *yaz, uint16_t yaz_n, uint8_t *oku, uint16_t oku_n) {
    if (!i2c_kilit_al(AYAR_I2C_ZAMAN_ASIMI_MS * 3)) { s_hata++; return false; }
    Wire.beginTransmission(adres);
    Wire.write(yaz, yaz_n);
    bool ok = (Wire.endTransmission(false) == 0);
    if (ok) {
        size_t geldi = Wire.requestFrom((int)adres, (int)oku_n);
        for (uint16_t i = 0; i < oku_n && Wire.available(); i++) oku[i] = Wire.read();
        ok = (geldi == oku_n);
    }
    i2c_kilit_birak();
    if (!ok) s_hata++;
    return ok;
}

bool i2c_var_mi(uint8_t adres) {
    if (!i2c_kilit_al(AYAR_I2C_ZAMAN_ASIMI_MS * 3)) return false;
    Wire.beginTransmission(adres);
    bool ok = (Wire.endTransmission() == 0);
    i2c_kilit_birak();
    return ok;
}

bool i2c_reg_yaz8(uint8_t adres, uint8_t reg, uint8_t deger) {
    uint8_t v[2] = {reg, deger};
    return i2c_yaz(adres, v, 2);
}

bool i2c_reg_oku(uint8_t adres, uint8_t reg, uint8_t *v, uint16_t n) {
    return i2c_yaz_oku(adres, &reg, 1, v, n);
}

void i2c_tara() {
    for (uint8_t i = 0; i < sizeof(ADRESLER); i++) {
        if (!i2c_var_mi(ADRESLER[i])) {
            // Eksik cihaz bildirilir, yazilim calismaya devam eder (KE-01).
            olay_bildir(IKA_OLAY_SEVIYE_UYARI, OLAY_I2C_CIHAZ_YOK, ADRESLER[i]);
        }
    }
}

void i2c_kurtar() {
    // SDA surekli 0 ise SCL'ye 9 darbe verip hatti serbest birak (KE-22).
    Wire.end();
    pinMode(PIN_I2C_SCL, OUTPUT_OPEN_DRAIN);
    pinMode(PIN_I2C_SDA, INPUT_PULLUP);
    for (int i = 0; i < AYAR_I2C_KURTARMA_DARBE; i++) {
        digitalWrite(PIN_I2C_SCL, LOW);
        delayMicroseconds(5);
        digitalWrite(PIN_I2C_SCL, HIGH);
        delayMicroseconds(5);
    }
    // STOP kosulu
    pinMode(PIN_I2C_SDA, OUTPUT_OPEN_DRAIN);
    digitalWrite(PIN_I2C_SDA, LOW);
    delayMicroseconds(5);
    digitalWrite(PIN_I2C_SCL, HIGH);
    delayMicroseconds(5);
    digitalWrite(PIN_I2C_SDA, HIGH);
    delayMicroseconds(5);
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, AYAR_I2C_HIZ_HZ);
    Wire.setTimeOut(AYAR_I2C_ZAMAN_ASIMI_MS);
    olay_bildir(IKA_OLAY_SEVIYE_UYARI, OLAY_I2C_KURTARMA, (int32_t)s_hata);
}



// i2c_hat.h -- Tek kilitli (mutex) I2C erisimi ve hat kurtarma (KE-06, KE-22).
#ifndef I2C_HAT_H
#define I2C_HAT_H

#include <stdint.h>
#include <stdbool.h>

void i2c_baslat();
bool i2c_kilit_al(uint32_t bekle_ms);
void i2c_kilit_birak();

// Kilidi kendi iclerinde alirlar.
bool i2c_yaz(uint8_t adres, const uint8_t *v, uint16_t n);
bool i2c_oku(uint8_t adres, uint8_t *v, uint16_t n);
bool i2c_yaz_oku(uint8_t adres, const uint8_t *yaz, uint16_t yaz_n, uint8_t *oku, uint16_t oku_n);
bool i2c_var_mi(uint8_t adres);

// Yazmac yardimcilari
bool i2c_reg_yaz8(uint8_t adres, uint8_t reg, uint8_t deger);
bool i2c_reg_oku(uint8_t adres, uint8_t reg, uint8_t *v, uint16_t n);

void i2c_tara();                  // KE-01: adres taramasi, eksikleri OLAY ile bildirir
void i2c_kurtar();                // KE-22: SCL'ye 9 darbe
uint32_t i2c_hata_sayaci();

#endif // I2C_HAT_H



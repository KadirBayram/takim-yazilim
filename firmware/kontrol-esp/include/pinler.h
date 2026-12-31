// pinler.h -- Kontrol ESP pin tanimlari (OR-03).
// Kaynak: ikart GPIO Pin Baglanti Raporu + kart v3-6 degisikligi (31.12.2026):
//   YEDEK_EN kaldirildi; yerine sinyal lambalari geldi.
//   IO3  = SINYAL_SAG_EN
//   IO13 = SINYAL_SOL_EN
// Kaynak kodda bu dosya disinda GPIO numarasi gecmez.
#ifndef PINLER_H
#define PINLER_H

// ----------------------------------------------------------- Haberlesme
#define PIN_T3_TX         17    // UART1 TX -> T3 Gemstone, 230400 8N1
#define PIN_T3_RX         18    // UART1 RX <- T3 Gemstone
#define PIN_SAFE_TX       15    // UART2 TX -> Guvenlik ESP, 115200 8N1
#define PIN_SAFE_RX       16    // UART2 RX <- Guvenlik ESP
#define PIN_I2C_SDA       41
#define PIN_I2C_SCL       42
#define PIN_SC_RESET      38    // SC16IS752 reset, 0 = resette
#define PIN_SC_IRQ        39    // iki koprunun ortak kesmesi, aktif dusuk
// IO19 / IO20 = USB D- / D+ (USB CDC, yazilimda kullanilmaz)

// --------------------------------------------------------- Yukler, lazer
#define PIN_FAR_EN         8
#define PIN_STOP_EN        9
#define PIN_IKAZ_EN       10
#define PIN_BUZZER_EN     11
#define PIN_SINYAL_SAG_EN  3    // kart v3-6: eski YEDEK_EN yerine. DIKKAT: strapping pin,
                                // acilista 0 kalmali (setup() basinda 0 yazilir, OR-04).
#define PIN_SINYAL_SOL_EN 13    // kart v3-6: eski YEDEK_EN (IO13) sinyal sol oldu
#define PIN_LAZER_EN       7

// ----------------------------------------------------------------- Fren
#define PIN_FREN_ISTEK    47    // 1 = freni birak istegi, 0 = fren sikili

// ---------------------------------------------------------------- Taret
#define PIN_STEP_YATAY     1
#define PIN_DIR_YATAY      2
#define PIN_STEP_DIKEY    12
#define PIN_DIR_DIKEY     40
#define PIN_STEP_ISTEK     5    // 1 = iki step surucusu etkin
#define PIN_HOME_YATAY    44    // 0 = yatay eksen evde  (UART0 bu yuzden acilmaz, OR-02)
#define PIN_HOME_DIKEY    43    // 0 = dikey eksen evde
#define PIN_SERVO1_PWM    14
#define PIN_SERVO2_PWM    21

// ------------------------------------------------------- Olcum ve durum
#define PIN_PDB_OK         4    // 1 = PDB'den besleniyor
#define PIN_V12_SNS        6    // ADC, V12 = Vadc * 5.545, 11 dB
#define PIN_LED_CTRL      48    // mavi durum LED'i

// ------------------------------------------------- I2C cihaz adresleri
#define ADR_INA238      0x40
#define ADR_SC_KOPRU1   0x48    // M1 sol on (A), M2 sol arka (B)
#define ADR_SC_KOPRU2   0x49    // M3 sag on (A), M4 sag arka (B)
#define ADR_ADS1115     0x4B
#define ADR_LM75BD      0x4F
#define ADR_MPU6050     0x68

// KULLANILMAZ: IO0 (BOOT), IO45, IO46 (strapping), IO35-IO37 (PSRAM),
//              IO26-IO34 (flash/PSRAM). IO3 yalnizca v3-6 kartta sinyal icindir.
#endif // PINLER_H



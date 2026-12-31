// sensorler.cpp -- bkz. sensorler.h
#include <Arduino.h>
#include <math.h>

#include "sensorler.h"
#include "ayarlar.h"
#include "i2c_hat.h"
#include "ika_mesajlar.h"
#include "olay.h"
#include "pinler.h"

static sensor_veri_t s_v;
static uint32_t s_imu_ms = 0, s_ads_ms = 0, s_ina_ms = 0, s_lm75_ms = 0, s_v12_ms = 0;
static uint8_t s_ads_kanal = 0;
static int16_t s_ivme_onceki = 0;
static uint32_t s_mah_son_ms = 0;
static bool s_devrilme_bildirildi = false, s_su_bildirildi = false, s_sicak_bildirildi = false;

// --------------------------------------------------------------- MPU-6050
#define MPU_PWR_MGMT_1 0x6B
#define MPU_ACCEL_XOUT 0x3B

static void mpu_baslat() {
    s_v.imu_var = i2c_var_mi(ADR_MPU6050);
    if (!s_v.imu_var) return;
    i2c_reg_yaz8(ADR_MPU6050, MPU_PWR_MGMT_1, 0x01);   // uyandir, gyro X saat kaynagi
    i2c_reg_yaz8(ADR_MPU6050, 0x1A, 0x03);             // DLPF 44 Hz
    i2c_reg_yaz8(ADR_MPU6050, 0x1B, 0x08);             // gyro +-500 dps
    i2c_reg_yaz8(ADR_MPU6050, 0x1C, 0x10);             // ivme +-8 g
}

static void mpu_oku(uint32_t dt_ms) {
    if (!s_v.imu_var) return;
    uint8_t h[14];
    if (!i2c_reg_oku(ADR_MPU6050, MPU_ACCEL_XOUT, h, sizeof(h))) return;
    int16_t ax = (int16_t)((h[0] << 8) | h[1]);
    int16_t ay = (int16_t)((h[2] << 8) | h[3]);
    int16_t az = (int16_t)((h[4] << 8) | h[5]);
    int16_t gx = (int16_t)((h[8] << 8) | h[9]);
    int16_t gy = (int16_t)((h[10] << 8) | h[11]);
    int16_t gz = (int16_t)((h[12] << 8) | h[13]);

    // +-8 g -> 4096 LSB/g -> mg
    s_v.ivme_mg[0] = (int16_t)((int32_t)ax * 1000 / 4096);
    s_v.ivme_mg[1] = (int16_t)((int32_t)ay * 1000 / 4096);
    s_v.ivme_mg[2] = (int16_t)((int32_t)az * 1000 / 4096);
    // +-500 dps -> 65.5 LSB/dps -> 0.1 dps
    s_v.gyro_dps10[0] = (int16_t)((int32_t)gx * 10 / 65);
    s_v.gyro_dps10[1] = (int16_t)((int32_t)gy * 10 / 65);
    s_v.gyro_dps10[2] = (int16_t)((int32_t)gz * 10 / 65);

    float fx = s_v.ivme_mg[0] / 1000.0f, fy = s_v.ivme_mg[1] / 1000.0f,
          fz = s_v.ivme_mg[2] / 1000.0f;
    float ivme_pitch = atan2f(-fx, sqrtf(fy * fy + fz * fz)) * 57.2958f;
    float ivme_roll = atan2f(fy, fz) * 57.2958f;
    float dt = dt_ms / 1000.0f;
    // Tamamlayici suzgec
    s_v.pitch_deg = (1.0f - AYAR_IMU_SUZGEC_ALFA) *
                        (s_v.pitch_deg + s_v.gyro_dps10[1] / 10.0f * dt) +
                    AYAR_IMU_SUZGEC_ALFA * ivme_pitch;
    s_v.roll_deg = (1.0f - AYAR_IMU_SUZGEC_ALFA) *
                       (s_v.roll_deg + s_v.gyro_dps10[0] / 10.0f * dt) +
                   AYAR_IMU_SUZGEC_ALFA * ivme_roll;

    s_v.devrilme = (fabsf(s_v.pitch_deg) > AYAR_DEVRILME_SINIRI_DEG) ||
                   (fabsf(s_v.roll_deg) > AYAR_DEVRILME_SINIRI_DEG);
    if (s_v.devrilme && !s_devrilme_bildirildi) {
        olay_bildir(IKA_OLAY_SEVIYE_HATA, OLAY_DEVRILME, (int32_t)s_v.pitch_deg);
        s_devrilme_bildirildi = true;
    } else if (!s_v.devrilme) {
        s_devrilme_bildirildi = false;
    }

    // Ani ivme (carpma)
    int32_t buyukluk = (int32_t)sqrtf((float)s_v.ivme_mg[0] * s_v.ivme_mg[0] +
                                      (float)s_v.ivme_mg[1] * s_v.ivme_mg[1] +
                                      (float)s_v.ivme_mg[2] * s_v.ivme_mg[2]);
    int32_t degisim = buyukluk - s_ivme_onceki;
    if (degisim < 0) degisim = -degisim;
    s_ivme_onceki = (int16_t)buyukluk;
    if (degisim > AYAR_CARPMA_IVME_MG) {
        s_v.carpma = true;
        olay_bildir(IKA_OLAY_SEVIYE_HATA, OLAY_CARPMA, degisim);
    }
}

// --------------------------------------------------------------- ADS1115
#define ADS_CONV 0x00
#define ADS_CONFIG 0x01

static void ads_kanal_baslat(uint8_t kanal) {
    // OS=1, MUX=AINx-GND, PGA=+-4.096V (001), MODE=tek atis, DR=128 SPS
    uint16_t cfg = 0x8000 | (uint16_t)((0x04 | (kanal & 0x03)) << 12) | (0x01 << 9) |
                   0x0100 | (0x04 << 5) | 0x0003;
    uint8_t v[3] = {ADS_CONFIG, (uint8_t)(cfg >> 8), (uint8_t)(cfg & 0xFF)};
    i2c_yaz(ADR_ADS1115, v, 3);
}

static bool ads_oku_mv(int32_t *mv) {
    uint8_t h[2];
    if (!i2c_reg_oku(ADR_ADS1115, ADS_CONV, h, 2)) return false;
    int16_t ham = (int16_t)((h[0] << 8) | h[1]);
    *mv = (int32_t)((int64_t)ham * 4096 / 32768);     // +-4.096 V tam olcek
    return true;
}

static int16_t ntc_sicaklik_01c(int32_t mv) {
    // R_NTC = 10k * V / (3.3 - V)   (Pin Raporu Bolum 4)
    float v = mv / 1000.0f;
    if (v <= 0.0f || v >= AYAR_NTC_BESLEME_V) return -9990;
    float r = AYAR_NTC_BOLUCU_OHM * v / (AYAR_NTC_BESLEME_V - v);
    float t = 1.0f / (1.0f / 298.15f + logf(r / AYAR_NTC_R25_OHM) / AYAR_NTC_B) - 273.15f;
    return (int16_t)(t * 10.0f);
}

static void ads_dongu() {
    int32_t mv = 0;
    if (ads_oku_mv(&mv)) {
        switch (s_ads_kanal) {
            case 0: s_v.sicaklik_ntc1 = ntc_sicaklik_01c(mv); break;
            case 1: s_v.sicaklik_ntc2 = ntc_sicaklik_01c(mv); break;
            case 2: s_v.su_algilandi = (mv < AYAR_SU_ESIK_MV); break;
            case 3: s_v.vsys_mv = (uint16_t)(mv * AYAR_VSYS_CARPAN); break;
        }
    }
    s_ads_kanal = (uint8_t)((s_ads_kanal + 1) & 0x03);
    ads_kanal_baslat(s_ads_kanal);

    if (s_v.su_algilandi && !s_su_bildirildi) {
        olay_bildir(IKA_OLAY_SEVIYE_HATA, OLAY_SU_ALGILANDI, 0);
        s_su_bildirildi = true;
    } else if (!s_v.su_algilandi) {
        s_su_bildirildi = false;
    }

    float enyuksek = s_v.sicaklik_kart / 10.0f;
    if (s_v.sicaklik_ntc1 > -9990 && s_v.sicaklik_ntc1 / 10.0f > enyuksek)
        enyuksek = s_v.sicaklik_ntc1 / 10.0f;
    if (s_v.sicaklik_ntc2 > -9990 && s_v.sicaklik_ntc2 / 10.0f > enyuksek)
        enyuksek = s_v.sicaklik_ntc2 / 10.0f;
    s_v.asiri_sicaklik = (enyuksek > AYAR_SICAKLIK_DURDUR_C);
    if (enyuksek > AYAR_SICAKLIK_UYARI_C && !s_sicak_bildirildi) {
        olay_bildir(s_v.asiri_sicaklik ? IKA_OLAY_SEVIYE_HATA : IKA_OLAY_SEVIYE_UYARI,
                    OLAY_ASIRI_SICAKLIK, (int32_t)(enyuksek * 10));
        s_sicak_bildirildi = true;
    } else if (enyuksek < AYAR_SICAKLIK_UYARI_C - 5.0f) {
        s_sicak_bildirildi = false;
    }
}

// --------------------------------------------------------------- LM75BD
static void lm75_oku() {
    uint8_t h[2];
    if (!i2c_reg_oku(ADR_LM75BD, 0x00, h, 2)) return;
    int16_t ham = (int16_t)(((h[0] << 8) | h[1]) >> 5);
    if (ham & 0x0400) ham |= 0xF800;                 // 11 bit isaret genisletme
    s_v.sicaklik_kart = (int16_t)(ham * 125 / 100);  // 0.125 C -> 0.1 C
}

// --------------------------------------------------------------- INA238
#define INA_CONFIG 0x00
#define INA_ADC_CONFIG 0x01
#define INA_SHUNT_CAL 0x02
#define INA_VBUS 0x05
#define INA_CURRENT 0x07
#define INA_POWER 0x08

static float s_akim_lsb = 0.0f;

static void ina_baslat() {
    s_v.ina_var = i2c_var_mi(ADR_INA238);
    if (!s_v.ina_var) return;
    uint8_t sifirla[3] = {INA_CONFIG, 0x80, 0x00};
    i2c_yaz(ADR_INA238, sifirla, 3);
    delay(2);
    uint8_t adc[3] = {INA_ADC_CONFIG, 0xFB, 0x68};   // surekli, ortalama 16
    i2c_yaz(ADR_INA238, adc, 3);
    s_akim_lsb = AYAR_INA238_AZAMI_AKIM_A / 32768.0f;
    // SHUNT_CAL = 819.2e6 * CURRENT_LSB * R_shunt
    uint16_t cal = (uint16_t)(819.2e6f * s_akim_lsb * (AYAR_INA238_SONT_UOHM / 1e6f));
    uint8_t c[3] = {INA_SHUNT_CAL, (uint8_t)(cal >> 8), (uint8_t)(cal & 0xFF)};
    i2c_yaz(ADR_INA238, c, 3);
}

static void ina_oku(uint32_t simdi_ms) {
    if (!s_v.ina_var) return;
    uint8_t h[3];
    // Kablo kopuksa veya cihaz cevap vermiyorsa digerleri (VESC) engellenmez: KE-20.
    if (i2c_reg_oku(ADR_INA238, INA_VBUS, h, 2)) {
        int16_t ham = (int16_t)((h[0] << 8) | h[1]);
        s_v.guc_gerilim = (uint16_t)((int32_t)ham * 3125 / 1000 / 100);  // 3.125 mV/LSB -> 0.01 V
    }
    if (i2c_reg_oku(ADR_INA238, INA_CURRENT, h, 2)) {
        int16_t ham = (int16_t)((h[0] << 8) | h[1]);
        float a = ham * s_akim_lsb;
        s_v.guc_akim = (int16_t)(a * 10.0f);                             // 0.1 A
        if (s_mah_son_ms != 0) {
            uint32_t dt = simdi_ms - s_mah_son_ms;
            s_v.tuketilen_mah += (uint32_t)(fabsf(a) * 1000.0f * dt / 3600000.0f);
        }
        s_mah_son_ms = simdi_ms;
    }
    if (i2c_reg_oku(ADR_INA238, INA_POWER, h, 3)) {
        uint32_t ham = ((uint32_t)h[0] << 16) | ((uint32_t)h[1] << 8) | h[2];
        s_v.guc_watt = (uint16_t)(ham * 0.2f * s_akim_lsb);
    }
}

// ------------------------------------------------------------- Kart olcumu
static void kart_oku() {
    s_v.pdb_ok = (digitalRead(PIN_PDB_OK) == HIGH);
    uint32_t mv = analogReadMilliVolts(PIN_V12_SNS);
    s_v.v12_mv = (uint16_t)(mv * AYAR_V12_CARPAN);
}

void sensorler_baslat() {
    memset(&s_v, 0, sizeof(s_v));
    s_v.sicaklik_ntc1 = s_v.sicaklik_ntc2 = -9990;
    pinMode(PIN_PDB_OK, INPUT);
    pinMode(PIN_V12_SNS, INPUT);
    analogSetPinAttenuation(PIN_V12_SNS, ADC_11db);
    mpu_baslat();
    ads_kanal_baslat(0);
    ina_baslat();
    lm75_oku();
    kart_oku();
    if (!s_v.pdb_ok) olay_bildir(IKA_OLAY_SEVIYE_UYARI, OLAY_PDB_YOK, 0);
}

void sensorler_dongu(uint32_t simdi_ms) {
    if (simdi_ms - s_imu_ms >= AYAR_IMU_PERIYOT_MS) {
        uint32_t dt = simdi_ms - s_imu_ms;
        s_imu_ms = simdi_ms;
        mpu_oku(dt);
    }
    if (simdi_ms - s_ads_ms >= AYAR_ADS_PERIYOT_MS) {
        s_ads_ms = simdi_ms;
        ads_dongu();
    }
    if (simdi_ms - s_ina_ms >= AYAR_INA_PERIYOT_MS) {
        s_ina_ms = simdi_ms;
        ina_oku(simdi_ms);
    }
    if (simdi_ms - s_lm75_ms >= AYAR_LM75_PERIYOT_MS) {
        s_lm75_ms = simdi_ms;
        lm75_oku();
    }
    if (simdi_ms - s_v12_ms >= 200) {
        s_v12_ms = simdi_ms;
        kart_oku();
    }
}

const sensor_veri_t *sensorler_veri() { return &s_v; }



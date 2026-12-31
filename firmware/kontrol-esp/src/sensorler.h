// sensorler.h -- MPU-6050, ADS1115, LM75BD, INA238, PDB_OK, V12_SNS
// (KE-18, KE-19, KE-20, KE-21).
#ifndef SENSORLER_H
#define SENSORLER_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    // MPU-6050
    int16_t ivme_mg[3];
    int16_t gyro_dps10[3];        // 0.1 deg/s
    float pitch_deg;
    float roll_deg;
    bool devrilme;
    bool carpma;
    bool imu_var;
    // ADS1115 / LM75BD
    int16_t sicaklik_kart;        // 0.1 C (LM75BD)
    int16_t sicaklik_ntc1;        // 0.1 C (batarya)
    int16_t sicaklik_ntc2;        // 0.1 C (PDB)
    uint16_t vsys_mv;
    bool su_algilandi;
    bool asiri_sicaklik;
    // INA238 (PDB)
    bool ina_var;
    uint16_t guc_gerilim;         // 0.01 V
    int16_t guc_akim;             // 0.1 A
    uint16_t guc_watt;            // W
    uint32_t tuketilen_mah;
    // Kart
    bool pdb_ok;
    uint16_t v12_mv;
} sensor_veri_t;

void sensorler_baslat();
void sensorler_dongu(uint32_t simdi_ms);
const sensor_veri_t *sensorler_veri();

#endif // SENSORLER_H



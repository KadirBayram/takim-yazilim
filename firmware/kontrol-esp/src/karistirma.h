// karistirma.h -- Skid steer karistirma, sinirlama ve rampa (KE-09).
// Saf mantik: Arduino bagimliligi yok, bilgisayarda birim testle denenir (OR-08).
#ifndef KARISTIRMA_H
#define KARISTIRMA_H

#include <stdint.h>

#define KARISTIRMA_MOTOR_SAYISI 4   // SOL_ON, SOL_ARKA, SAG_ON, SAG_ARKA

typedef struct {
    int32_t hiz_siniri_mm_s;      // mutlak ust sinir (T3 asamaz)
    int32_t acisal_sinir_mrad_s;
    int32_t ivme_siniri_mm_s2;
    int32_t acisal_ivme_mrad_s2;
    int32_t iz_genisligi_mm;
    int32_t teker_yaricapi_mm;
} karistirma_ayar_t;

typedef struct {
    int32_t v_mm_s;               // rampadan gecmis dogrusal hiz
    int32_t w_mrad_s;             // rampadan gecmis acisal hiz
} karistirma_durum_t;

typedef struct {
    int32_t sol_mm_s;
    int32_t sag_mm_s;
    int32_t rpm[KARISTIRMA_MOTOR_SAYISI];   // mekanik rpm, motor yon isareti UYGULANMADAN
} karistirma_cikti_t;

#ifdef __cplusplus
extern "C" {
#endif

void karistirma_sifirla(karistirma_durum_t *d);

// Istenen hizi sinirlar, rampalar ve teker rpm'lerine cevirir.
// istek_v: mm/s, istek_w: mrad/s, hiz_yuzde: 0..100 (istasyon POT1), dt_ms: cevrim suresi.
void karistirma_hesapla(const karistirma_ayar_t *a, karistirma_durum_t *d,
                        int32_t istek_v, int32_t istek_w, uint8_t hiz_yuzde,
                        uint32_t dt_ms, karistirma_cikti_t *c);

// mm/s -> mekanik rpm  (rpm = v / (2*pi*r) * 60)
int32_t karistirma_mm_s_rpm(int32_t mm_s, int32_t teker_yaricapi_mm);

#ifdef __cplusplus
}
#endif
#endif // KARISTIRMA_H



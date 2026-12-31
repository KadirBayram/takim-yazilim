// karistirma.cpp -- bkz. karistirma.h (KE-09)
#include "karistirma.h"

static int32_t kirp(int32_t x, int32_t sinir) {
    if (sinir < 0) sinir = -sinir;
    if (x > sinir) return sinir;
    if (x < -sinir) return -sinir;
    return x;
}

// Hedefe en fazla "adim" kadar yaklasir (rampa).
static int32_t rampa(int32_t simdi, int32_t hedef, int32_t adim) {
    if (adim <= 0) return hedef;
    if (hedef > simdi) {
        int32_t f = hedef - simdi;
        return (f > adim) ? simdi + adim : hedef;
    }
    int32_t f = simdi - hedef;
    return (f > adim) ? simdi - adim : hedef;
}

void karistirma_sifirla(karistirma_durum_t *d) {
    d->v_mm_s = 0;
    d->w_mrad_s = 0;
}

int32_t karistirma_mm_s_rpm(int32_t mm_s, int32_t teker_yaricapi_mm) {
    if (teker_yaricapi_mm <= 0) return 0;
    // rpm = mm_s * 60 / (2*pi*r).  2*pi = 6.283185 -> 6283185/1000000
    // Tam sayi ile: rpm = mm_s * 60 * 1000000 / (6283185 * r)
    int64_t pay = (int64_t)mm_s * 60 * 1000000;
    int64_t payda = (int64_t)6283185 * teker_yaricapi_mm;
    int64_t r = (pay >= 0) ? (pay + payda / 2) / payda : (pay - payda / 2) / payda;
    return (int32_t)r;
}

void karistirma_hesapla(const karistirma_ayar_t *a, karistirma_durum_t *d,
                        int32_t istek_v, int32_t istek_w, uint8_t hiz_yuzde,
                        uint32_t dt_ms, karistirma_cikti_t *c) {
    if (hiz_yuzde > 100) hiz_yuzde = 100;

    // 1) Operator hiz siniri (POT1) ve kartin sabit ust siniri.
    //    T3 hatali komut gonderse bile asilamaz (KE-09).
    int32_t v_sinir = (a->hiz_siniri_mm_s * (int32_t)hiz_yuzde) / 100;
    int32_t w_sinir = (a->acisal_sinir_mrad_s * (int32_t)hiz_yuzde) / 100;
    int32_t hedef_v = kirp(istek_v, v_sinir);
    int32_t hedef_w = kirp(istek_w, w_sinir);

    // 2) Ivme siniri (rampa)
    int32_t adim_v = (int32_t)(((int64_t)a->ivme_siniri_mm_s2 * dt_ms) / 1000);
    int32_t adim_w = (int32_t)(((int64_t)a->acisal_ivme_mrad_s2 * dt_ms) / 1000);
    d->v_mm_s = rampa(d->v_mm_s, hedef_v, adim_v);
    d->w_mrad_s = rampa(d->w_mrad_s, hedef_w, adim_w);

    // 3) Skid steer karistirma: vsol = v - w*b/2, vsag = v + w*b/2
    //    w [mrad/s] * b [mm] / 2 / 1000 = mm/s
    int32_t fark = (int32_t)(((int64_t)d->w_mrad_s * a->iz_genisligi_mm) / 2000);
    int32_t sol = d->v_mm_s - fark;
    int32_t sag = d->v_mm_s + fark;

    // 4) Teker hizi mutlak siniri asarsa iki tarafi birlikte olcekle
    //    (donus orani bozulmasin diye).
    int32_t enbuyuk = (sol < 0 ? -sol : sol);
    int32_t s2 = (sag < 0 ? -sag : sag);
    if (s2 > enbuyuk) enbuyuk = s2;
    if (enbuyuk > a->hiz_siniri_mm_s && enbuyuk > 0) {
        sol = (int32_t)(((int64_t)sol * a->hiz_siniri_mm_s) / enbuyuk);
        sag = (int32_t)(((int64_t)sag * a->hiz_siniri_mm_s) / enbuyuk);
    }

    c->sol_mm_s = sol;
    c->sag_mm_s = sag;
    int32_t rpm_sol = karistirma_mm_s_rpm(sol, a->teker_yaricapi_mm);
    int32_t rpm_sag = karistirma_mm_s_rpm(sag, a->teker_yaricapi_mm);
    c->rpm[0] = rpm_sol;   // SOL_ON
    c->rpm[1] = rpm_sol;   // SOL_ARKA
    c->rpm[2] = rpm_sag;   // SAG_ON
    c->rpm[3] = rpm_sag;   // SAG_ARKA
}



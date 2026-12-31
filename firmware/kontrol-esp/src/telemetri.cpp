// telemetri.cpp -- bkz. telemetri.h (KE-10, KE-21)
#include <Arduino.h>

#include "telemetri.h"
#include "ayarlar.h"
#include "guvenlik.h"
#include "hat.h"
#include "i2c_hat.h"
#include "ika_mesajlar.h"
#include "lazer.h"
#include "sensorler.h"
#include "taret.h"
#include "vesc.h"
#include "yukler.h"

static uint32_t s_vesc_ms = 0, s_durum_ms = 0, s_guc_ms = 0, s_imu_ms = 0;
static uint8_t s_vesc_sira = 0;

static void vesc_telem_gonder(uint8_t motor) {
    const vesc_telemetri_t *t = vesc_telemetri(motor);
    ika_vesc_telemetri_t m;
    m.motor = (ika_motor_t)motor;
    m.baglanti = t->baglanti ? 1 : 0;
    m.rpm = t->rpm;
    m.akim_motor = t->akim_motor;
    m.akim_giris = t->akim_giris;
    m.gerilim_giris = t->gerilim_giris;
    m.sicaklik_fet = t->sicaklik_fet;
    m.sicaklik_motor = t->sicaklik_motor;
    m.duty = t->duty;
    m.takometre = t->takometre;
    m.hata = t->hata;
    uint8_t c[IKA_CERCEVE_MAKS];
    hat_t3_yaz(c, ika_vesc_telemetri_paketle(&m, hat_t3_sira_al(), c, sizeof(c)));
}

static void ikart_durum_gonder(const dm_t *dm) {
    const sensor_veri_t *s = sensorler_veri();
    ika_ikart_durum_t m;
    m.durum = (ika_sistem_durumu_t)dm->durum;
    m.neden = dm->neden;
    m.pdb_ok = s->pdb_ok ? 1 : 0;
    m.v12_mv = s->v12_mv;
    m.vsys_mv = s->vsys_mv;
    m.yukler = yukler_gercek();
    m.lazer_acik = lazer_acik() ? 1 : 0;
    m.lazer_deneme = lazer_deneme();
    m.fren_istek = fren_istek() ? 1 : 0;
    m.step_istek = taret_step_istek() ? 1 : 0;
    m.taret_yatay = taret_yatay_cdeg();
    m.taret_dikey = taret_dikey_cdeg();
    m.taret_ev_tamam = taret_ev_tamam();
    m.sicaklik_kart = s->sicaklik_kart;
    m.sicaklik_ntc1 = s->sicaklik_ntc1;
    m.sicaklik_ntc2 = s->sicaklik_ntc2;
    m.su_algilandi = s->su_algilandi ? 1 : 0;
    m.t3_kayip_paket = hat_t3_kayip_paket();
    m.reddedilen_paket = hat_reddedilen_paket();
    m.hata_kodu = dm->son_hata_kodu;
    uint8_t c[IKA_CERCEVE_MAKS];
    hat_t3_yaz(c, ika_ikart_durum_paketle(&m, hat_t3_sira_al(), c, sizeof(c)));
}

static void guc_telem_gonder() {
    const sensor_veri_t *s = sensorler_veri();
    ika_guc_telemetri_t m;
    m.gerilim = s->guc_gerilim;
    m.akim = s->guc_akim;
    m.guc = s->guc_watt;
    m.tuketilen_mah = s->tuketilen_mah;
    uint8_t c[IKA_CERCEVE_MAKS];
    hat_t3_yaz(c, ika_guc_telemetri_paketle(&m, hat_t3_sira_al(), c, sizeof(c)));
}

static void imu_telem_gonder() {
    const sensor_veri_t *s = sensorler_veri();
    ika_ikart_imu_t m;
    m.ivme_x = s->ivme_mg[0];
    m.ivme_y = s->ivme_mg[1];
    m.ivme_z = s->ivme_mg[2];
    m.gyro_x = s->gyro_dps10[0];
    m.gyro_y = s->gyro_dps10[1];
    m.gyro_z = s->gyro_dps10[2];
    uint8_t c[IKA_CERCEVE_MAKS];
    hat_t3_yaz(c, ika_ikart_imu_paketle(&m, hat_t3_sira_al(), c, sizeof(c)));
}

void telemetri_dongu(uint32_t simdi_ms, const dm_t *dm) {
    // Her motor icin 100 ms; dort mesaj hatta yayilsin diye sirayla.
    if (simdi_ms - s_vesc_ms >= AYAR_VESC_TELEM_PERIYOT_MS / VESC_SAYISI) {
        s_vesc_ms = simdi_ms;
        vesc_telem_gonder(s_vesc_sira);
        s_vesc_sira = (uint8_t)((s_vesc_sira + 1) % VESC_SAYISI);
    }
    if (simdi_ms - s_durum_ms >= AYAR_IKART_DURUM_PERIYOT_MS) {
        s_durum_ms = simdi_ms;
        ikart_durum_gonder(dm);
    }
    if (simdi_ms - s_guc_ms >= AYAR_GUC_TELEM_PERIYOT_MS) {
        s_guc_ms = simdi_ms;
        guc_telem_gonder();
    }
    if (simdi_ms - s_imu_ms >= AYAR_IMU_TELEM_PERIYOT_MS) {
        s_imu_ms = simdi_ms;
        imu_telem_gonder();
    }
}



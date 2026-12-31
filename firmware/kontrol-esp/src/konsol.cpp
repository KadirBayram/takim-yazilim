// konsol.cpp -- bkz. konsol.h (KE-26)
#include <Arduino.h>
#include <string.h>
#include <stdlib.h>

#include "konsol.h"
#include "ayarlar.h"
#include "durum_makinesi.h"
#include "guvenlik.h"
#include "hat.h"
#include "i2c_hat.h"
#include "ika_mesajlar.h"
#include "lazer.h"
#include "olay.h"
#include "sc16is752.h"
#include "sensorler.h"
#include "taret.h"
#include "vesc.h"
#include "yukler.h"

extern dm_t *kontrol_dm();
extern void kontrol_tezgah_surus(bool acik, uint8_t motor, int32_t rpm);

static char s_satir[96];
static uint8_t s_n = 0;

static void yardim() {
    Serial.println(F(
        "komutlar:\n"
        "  durum                 : sistem ve guvenlik durumu, sayaclar\n"
        "  olay                  : NVS'teki ve bu acilistaki son olaylar\n"
        "  sensor                : butun sensor okumalari\n"
        "  vesc                  : dort VESC telemetrisi\n"
        "  i2c                   : I2C adres taramasi\n"
#if AYAR_TEZGAH_MODU
        "  motor <0-3> <rpm>     : tek motor dondur (TEKERLER HAVADA)\n"
        "  motor dur             : tezgah surusunu kapat\n"
        "  yuk <ad> <0|1>        : far|stop|ikaz|buzzer|sag|sol\n"
        "  lazer <0|1>           : lazeri elle ac/kapa (kilitler gecerli)\n"
        "  servo <1|2> <cdeg>    : servo konumu\n"
        "  step <y|d> <cdeg>     : step eksenini konuma gotur\n"
        "  eve <maske>           : eve gitme (bit0 yatay, bit1 dikey)\n"
        "  ext <1-6> <0|1>       : yedek G/C cikisi\n"
#endif
        "  sayac sifirla         : haberlesme sayaclarini sifirla\n"
        "  yardim                : bu liste"));
}

static void durum_yaz() {
    dm_t *d = kontrol_dm();
    const ika_guvenlik_durum_t *g = guvenlik_son();
    Serial.printf("sistem: %s  neden=0x%04X  hata=%u\n", dm_durum_adi(d->durum), d->neden,
                  d->son_hata_kodu);
    Serial.printf("guvenlik: durum=%u onay=%u kont_fb=%u fren_izin=%u estop=%u vbat=%u mV yki_son=%u ms\n",
                  g->durum, g->onay, g->kontaktor_fb, g->fren_izin, g->estop_basili,
                  g->vbat_mv, g->yki_son_ms);
    Serial.printf("T3: son=%lu ms once  alinan=%lu  crc_hata=%lu  kayip=%u\n",
                  (unsigned long)(millis() - hat_t3_son_ms()),
                  (unsigned long)hat_t3_alinan(), (unsigned long)hat_t3_crc_hata(),
                  hat_t3_kayip_paket());
    Serial.printf("GE: son=%lu ms once  crc_hata=%lu\n",
                  (unsigned long)(millis() - hat_ge_son_ms()),
                  (unsigned long)hat_ge_crc_hata());
    Serial.printf("lazer=%u deneme=%u fren_istek=%u step_istek=%u taret=%d/%d ev=0x%02X\n",
                  lazer_acik(), lazer_deneme(), fren_istek(), taret_step_istek(),
                  taret_yatay_cdeg(), taret_dikey_cdeg(), taret_ev_tamam());
    Serial.printf("I2C hata=%lu  SC hata=%lu  VESC crc hata=%lu\n",
                  (unsigned long)i2c_hata_sayaci(), (unsigned long)sc_hata_sayaci(),
                  (unsigned long)vesc_hata_sayaci());
}

static void sensor_yaz() {
    const sensor_veri_t *s = sensorler_veri();
    Serial.printf("pitch=%.1f roll=%.1f ivme=[%d %d %d] mg gyro=[%d %d %d] 0.1dps\n",
                  s->pitch_deg, s->roll_deg, s->ivme_mg[0], s->ivme_mg[1], s->ivme_mg[2],
                  s->gyro_dps10[0], s->gyro_dps10[1], s->gyro_dps10[2]);
    Serial.printf("kart=%.1fC ntc1=%.1fC ntc2=%.1fC vsys=%u mV su=%u\n",
                  s->sicaklik_kart / 10.0f, s->sicaklik_ntc1 / 10.0f,
                  s->sicaklik_ntc2 / 10.0f, s->vsys_mv, s->su_algilandi);
    Serial.printf("pdb_ok=%u v12=%u mV | INA238: %.2f V %.1f A %u W %lu mAh\n", s->pdb_ok,
                  s->v12_mv, s->guc_gerilim / 100.0f, s->guc_akim / 10.0f, s->guc_watt,
                  (unsigned long)s->tuketilen_mah);
}

static void vesc_yaz() {
    static const char *AD[] = {"sol_on", "sol_arka", "sag_on", "sag_arka"};
    for (uint8_t m = 0; m < VESC_SAYISI; m++) {
        const vesc_telemetri_t *t = vesc_telemetri(m);
        Serial.printf("M%u %-9s bag=%u enerjisiz=%u rpm=%ld duty=%.1f%% Im=%.2fA Ig=%.2fA "
                      "V=%.2fV Tfet=%.1fC Tmot=%.1fC tako=%ld hata=%u\n",
                      m + 1, AD[m], t->baglanti, t->enerjisiz, (long)t->rpm,
                      t->duty / 10.0f, t->akim_motor / 100.0f, t->akim_giris / 100.0f,
                      t->gerilim_giris / 100.0f, t->sicaklik_fet / 10.0f,
                      t->sicaklik_motor / 10.0f, (long)t->takometre, t->hata);
    }
}

static void isle(char *s) {
    char *k = strtok(s, " ");
    if (!k) return;

    if (!strcmp(k, "yardim") || !strcmp(k, "?")) { yardim(); return; }
    if (!strcmp(k, "durum")) { durum_yaz(); return; }
    if (!strcmp(k, "olay")) { olay_son_listele(); return; }
    if (!strcmp(k, "sensor")) { sensor_yaz(); return; }
    if (!strcmp(k, "vesc")) { vesc_yaz(); return; }
    if (!strcmp(k, "i2c")) { i2c_tara(); Serial.println("tarama bitti"); return; }
    if (!strcmp(k, "sayac")) { hat_sayaclari_sifirla(); Serial.println("sayaclar sifirlandi"); return; }

#if AYAR_TEZGAH_MODU
    if (!strcmp(k, "motor")) {
        char *a = strtok(nullptr, " ");
        if (a && !strcmp(a, "dur")) { kontrol_tezgah_surus(false, 0, 0); Serial.println("tezgah surusu kapali"); return; }
        char *b = strtok(nullptr, " ");
        if (!a || !b) { Serial.println("kullanim: motor <0-3> <rpm>"); return; }
        uint8_t m = (uint8_t)atoi(a);
        int32_t rpm = atol(b);
        kontrol_tezgah_surus(true, m, rpm);
        Serial.printf("M%u hedef %ld rpm (TEKERLER HAVADA OLMALI)\n", m + 1, (long)rpm);
        return;
    }
    if (!strcmp(k, "yuk")) {
        char *a = strtok(nullptr, " "); char *b = strtok(nullptr, " ");
        if (!a || !b) { Serial.println("kullanim: yuk <far|stop|ikaz|buzzer|sag|sol> <0|1>"); return; }
        uint8_t bit = 0;
        if (!strcmp(a, "far")) bit = IKA_YUK_BAYRAKLARI_FAR;
        else if (!strcmp(a, "stop")) bit = IKA_YUK_BAYRAKLARI_STOP;
        else if (!strcmp(a, "ikaz")) bit = IKA_YUK_BAYRAKLARI_IKAZ;
        else if (!strcmp(a, "buzzer")) bit = IKA_YUK_BAYRAKLARI_BUZZER;
        else if (!strcmp(a, "sag")) bit = IKA_YUK_BAYRAKLARI_SINYAL_SAG;
        else if (!strcmp(a, "sol")) bit = IKA_YUK_BAYRAKLARI_SINYAL_SOL;
        else { Serial.println("bilinmeyen yuk"); return; }
        yukler_tezgah_yaz(bit, atoi(b) != 0);
        Serial.println("tamam");
        return;
    }
    if (!strcmp(k, "lazer")) {
        char *a = strtok(nullptr, " ");
        if (!a) { Serial.println("kullanim: lazer <0|1>"); return; }
        bool ac = atoi(a) != 0;
        bool ok = lazer_komut(ac ? IKA_LAZER_ADIM_HAZIRLA : IKA_LAZER_ADIM_IPTAL, 0, true,
                              guvenlik_hazir(), vesc_arac_durdu(AYAR_ARAC_DURDU_RPM_ESIGI),
                              millis());
        if (ac && ok)
            ok = lazer_komut(IKA_LAZER_ADIM_ATES, AYAR_LAZER_MIN_SURE_MS, true,
                             guvenlik_hazir(), vesc_arac_durdu(AYAR_ARAC_DURDU_RPM_ESIGI),
                             millis());
        Serial.println(ok ? "tamam" : "reddedildi (kilit)");
        return;
    }
    if (!strcmp(k, "servo")) {
        char *a = strtok(nullptr, " "); char *b = strtok(nullptr, " ");
        if (!a || !b) { Serial.println("kullanim: servo <1|2> <cdeg>"); return; }
        int no = atoi(a);
        int16_t cdeg = (int16_t)atoi(b);
        taret_komut(IKA_TARET_CIKIS_SERVO, IKA_TARET_KONTROL_KONUM,
                    no == 1 ? cdeg : 0, no == 2 ? cdeg : 0, true);
        Serial.println("tamam");
        return;
    }
    if (!strcmp(k, "step")) {
        char *a = strtok(nullptr, " "); char *b = strtok(nullptr, " ");
        if (!a || !b) { Serial.println("kullanim: step <y|d> <cdeg>"); return; }
        int16_t cdeg = (int16_t)atoi(b);
        bool ok = taret_komut(IKA_TARET_CIKIS_STEP, IKA_TARET_KONTROL_KONUM,
                              a[0] == 'y' ? cdeg : taret_yatay_cdeg(),
                              a[0] == 'd' ? cdeg : taret_dikey_cdeg(), true);
        Serial.println(ok ? "tamam" : "reddedildi (once eve git)");
        return;
    }
    if (!strcmp(k, "eve")) {
        char *a = strtok(nullptr, " ");
        taret_eve_git(a ? (uint8_t)atoi(a) : 0x03, true);
        Serial.println("eve gitme basladi");
        return;
    }
    if (!strcmp(k, "ext")) {
        char *a = strtok(nullptr, " "); char *b = strtok(nullptr, " ");
        if (!a || !b) { Serial.println("kullanim: ext <1-6> <0|1>"); return; }
        Serial.println(sc_ext_io_yaz((uint8_t)atoi(a), atoi(b) != 0) ? "tamam" : "hata");
        return;
    }
#endif
    Serial.println("bilinmeyen komut, 'yardim' yazin");
}

void konsol_baslat() {
    s_n = 0;
#if AYAR_TEZGAH_MODU
    Serial.println("tezgah modu ACIK -- 'yardim' yazin");
#else
    Serial.println("tezgah modu kapali (yarisma yazilimi)");
#endif
}

void konsol_dongu() {
    while (Serial.available()) {
        char c = (char)Serial.read();
        if (c == '\r') continue;
        if (c == '\n') {
            s_satir[s_n] = 0;
            if (s_n) isle(s_satir);
            s_n = 0;
            continue;
        }
        if (s_n < sizeof(s_satir) - 1) s_satir[s_n++] = c;
    }
}



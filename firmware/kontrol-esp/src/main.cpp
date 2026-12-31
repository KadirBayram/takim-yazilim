// main.cpp -- ikart Kontrol ESP ana programi.
// Gereksinimler: OR-01..OR-08, KE-01..KE-26 (ikart Gomulu Yazilim Gereksinimleri).
//
// Gorevler (OR-06: engelleyici bekleme yok, hepsi gorev watchdog'una kayitli):
//   gorev_aktarim  (oncelik 6, cekirdek 1) : T3 RX + YKI aktarimi  -> KE-04a
//   gorev_ge       (oncelik 5, cekirdek 1) : guvenlik ESP RX/TX    -> KE-04
//   gorev_kontrol  (oncelik 4, cekirdek 1) : durum makinesi, surus, fren, lazer, taret
//   gorev_vesc     (oncelik 3, cekirdek 0) : SC16IS752 + VESC      -> KE-06..KE-10
//   gorev_sensor   (oncelik 2, cekirdek 0) : I2C sensorler         -> KE-18..KE-21
//   gorev_telemetri(oncelik 2, cekirdek 0) : KE -> T3 telemetri
//   gorev_konsol   (oncelik 1, cekirdek 0) : USB tezgah komut satiri -> KE-26
#include <Arduino.h>
#include <esp_task_wdt.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "ayarlar.h"
#include "durum_makinesi.h"
#include "guvenlik.h"
#include "hat.h"
#include "i2c_hat.h"
#include "ika_mesajlar.h"
#include "karistirma.h"
#include "konsol.h"
#include "lazer.h"
#include "led.h"
#include "olay.h"
#include "pinler.h"
#include "sc16is752.h"
#include "sensorler.h"
#include "taret.h"
#include "telemetri.h"
#include "vesc.h"
#include "yukler.h"

// ----------------------------------------------------------- Paylasilan durum
static dm_t g_dm;
static karistirma_durum_t g_kar_durum;
static const karistirma_ayar_t g_kar_ayar = {
    AYAR_HIZ_SINIRI_MM_S, AYAR_ACISAL_SINIR_MRAD_S, AYAR_IVME_SINIRI_MM_S2,
    AYAR_ACISAL_IVME_MRAD_S2, AYAR_IZ_GENISLIGI_MM, AYAR_TEKER_YARICAPI_MM};

static portMUX_TYPE g_kilit = portMUX_INITIALIZER_UNLOCKED;
static volatile int16_t g_istek_v = 0;        // mm/s   (SURUS_KOMUT)
static volatile int16_t g_istek_w = 0;        // mrad/s
static volatile uint8_t g_istek_hiz_yuzde = 0;
static volatile uint32_t g_surus_komut_ms = 0;
static volatile uint8_t g_mod_istek = 0;
static volatile bool g_sifirla_istek = false;
static volatile bool g_heartbeat_geldi = false;
static volatile uint32_t g_heartbeat_ms = 0;
static volatile bool g_yavasliyor = false;

// Konsoldan gelen tezgah hizlari (KE-26)
static volatile bool g_tezgah_surus = false;
static volatile int32_t g_tezgah_rpm[VESC_SAYISI] = {0, 0, 0, 0};

dm_t *kontrol_dm() { return &g_dm; }

// ------------------------------------------------------- T3 mesaj isleyicisi
// Cerceve denetimi (CRC, uzunluk, tanimsiz enum/bit) ika_alici ve uretilen
// coz() islevlerinde yapilir; reddedilen paketler sayilir (OR-05).
#define COZ(tip_adi, m) (ika_##tip_adi##_coz(p, boy, &sira, &(m)) == IKA_COZ_TAMAM)

static volatile bool g_surum_uyusmaz = false;

static void t3_mesaj(const uint8_t *p, size_t boy, uint8_t tip, uint16_t sira) {
    uint32_t simdi = millis();
    switch (tip) {
        case IKA_HEARTBEAT_TIP: {
            ika_heartbeat_t m;
            if (!COZ(heartbeat, m)) { hat_icerik_reddi(); break; }
            // Protokol surumu tutmazsa arac surulmez (yaml, karar 17.12.2026).
            bool uyumsuz = (m.protokol_surum != IKA_PROTOKOL_SURUM);
            if (uyumsuz && !g_surum_uyusmaz) {
                olay_bildir(IKA_OLAY_SEVIYE_HATA, IKA_OLAY_KOD_SURUM_UYUSMAZ, m.protokol_surum);
            }
            g_surum_uyusmaz = uyumsuz;
            if (uyumsuz) break;              // heartbeat sayilmaz
            g_heartbeat_geldi = true;
            g_heartbeat_ms = simdi;
            break;
        }
        case IKA_YKI_GUVENLIK_TIP:
        case IKA_ACIL_DUR_SIFIRLA_TIP:
            // KE-04a: paket baytlari, sira numarasi ve YKI zaman damgasi
            // degistirilmeden, bekletilmeden guvenlik ESP'sine aktarilir.
            // Kontrol ESP'si bu mesajlari kendisi URETMEZ.
            hat_ge_yaz(p, boy);
            if (tip == IKA_ACIL_DUR_SIFIRLA_TIP) {
                ika_acil_dur_sifirla_t m;
                if (COZ(acil_dur_sifirla, m) && m.kod == IKA_ACIL_DUR_SIFIRLA_KODU) {
                    g_sifirla_istek = true;     // kendi durum makinemizi da sifirla
                }
            }
            break;

        case IKA_SURUS_KOMUT_TIP: {
            ika_surus_komut_t m;
            if (!COZ(surus_komut, m)) { hat_icerik_reddi(); break; }
            portENTER_CRITICAL(&g_kilit);
            g_istek_v = m.dogrusal_hiz;
            g_istek_w = m.acisal_hiz;
            g_istek_hiz_yuzde = m.hiz_siniri;
            g_surus_komut_ms = simdi;
            portEXIT_CRITICAL(&g_kilit);
            break;
        }
        case IKA_MOD_KOMUT_TIP: {
            ika_mod_komut_t m;
            if (!COZ(mod_komut, m)) { hat_icerik_reddi(); break; }
            g_mod_istek = m.istek;
            break;
        }
        case IKA_YUK_KOMUT_TIP: {
            ika_yuk_komut_t m;
            if (!COZ(yuk_komut, m)) { hat_icerik_reddi(); break; }
            dm_cikis_t ck; dm_cikis(&g_dm, &ck);
            if (!ck.yuk_serbest) { olay_bildir(IKA_OLAY_SEVIYE_UYARI, OLAY_KOMUT_REDDEDILDI,
                                               IKA_YUK_KOMUT_TIP); break; }
            yukler_komut(m.yukler);
            break;
        }
        case IKA_TARET_KOMUT_TIP: {
            ika_taret_komut_t m;
            if (!COZ(taret_komut, m)) { hat_icerik_reddi(); break; }
            dm_cikis_t ck; dm_cikis(&g_dm, &ck);
            // KE-12: lazer HAZIRLA/ATES adimindayken taret komutu reddedilir.
            bool serbest = ck.taret_serbest && !lazer_surus_kilitli();
            taret_komut(m.cikis, m.kontrol, m.yatay, m.dikey, serbest);
            break;
        }
        case IKA_TARET_EVE_GIT_TIP: {
            ika_taret_eve_git_t m;
            if (!COZ(taret_eve_git, m)) { hat_icerik_reddi(); break; }
            dm_cikis_t ck; dm_cikis(&g_dm, &ck);
            taret_eve_git(m.eksen_maskesi, ck.taret_serbest && !lazer_surus_kilitli());
            break;
        }
        case IKA_LAZER_KOMUT_TIP: {
            ika_lazer_komut_t m;
            if (!COZ(lazer_komut, m)) { hat_icerik_reddi(); break; }
            dm_cikis_t ck; dm_cikis(&g_dm, &ck);
            lazer_komut(m.adim, m.sure_ms, ck.lazer_serbest, guvenlik_hazir(),
                        vesc_arac_durdu(AYAR_ARAC_DURDU_RPM_ESIGI), simdi);
            break;
        }
        default:
            break;      // KE icin anlamsiz mesajlar sessizce atilir
    }
}

// ------------------------------------------------------- GE mesaj isleyicisi
static void ge_mesaj(const uint8_t *p, size_t boy, uint8_t tip, uint16_t sira) {
    uint32_t simdi = millis();
    switch (tip) {
        case IKA_GUVENLIK_DURUM_TIP: {
            ika_guvenlik_durum_t m;
            if (!COZ(guvenlik_durum, m)) { hat_icerik_reddi(); break; }
            uint8_t onceki = guvenlik_son()->durum;
            guvenlik_guncelle(&m, simdi);
            if (onceki != m.durum)
                olay_bildir(IKA_OLAY_SEVIYE_BILGI, OLAY_GE_DURUM_DEGISTI, m.durum);
            hat_t3_yaz(p, boy);     // KE-04a: oldugu gibi T3'e
            break;
        }
        case IKA_OLAY_TIP:
            hat_t3_yaz(p, boy);     // KE-04a
            break;
        default:
            break;
    }
}

// ------------------------------------------------------------------ Gorevler
static void gorev_aktarim(void *) {
    esp_task_wdt_add(nullptr);
    for (;;) {
        hat_t3_oku(t3_mesaj);
        esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(2));     // KE-04a: E-STOP mesaji 20 ms icinde GE'ye
    }
}

static void gorev_ge(void *) {
    esp_task_wdt_add(nullptr);
    TickType_t son = xTaskGetTickCount();
    uint32_t son_gonderme = 0;
    for (;;) {
        hat_ge_oku(ge_mesaj);
        uint32_t simdi = millis();
        if (simdi - son_gonderme >= AYAR_GE_PERIYOT_MS) {    // KE-04: 50 ms
            son_gonderme = simdi;
            ika_kontrol_durum_t m;
            m.protokol_surum = IKA_PROTOKOL_SURUM;
            m.durum = (ika_sistem_durumu_t)g_dm.durum;
            m.t3_baglanti = (g_heartbeat_geldi &&
                             (simdi - g_heartbeat_ms) <= AYAR_T3_ZAMAN_ASIMI_MS) ? 1 : 0;
            m.arac_hareketli = vesc_arac_hareketli(AYAR_HAREKET_RPM_ESIGI) ? 1 : 0;
            m.fren_istek = fren_istek() ? 1 : 0;
            m.lazer_acik = lazer_acik() ? 1 : 0;
            // KE-03: yalnizca KENDI acil durdurma nedenlerimiz GE'ye bildirilir.
            // GE'nin bildirdigi nedenler geri gonderilmez (sonsuz dongu olur).
            m.hata_kodu = dm_ge_bildirim_kodu(&g_dm);
            uint8_t c[IKA_CERCEVE_MAKS];
            hat_ge_yaz(c, ika_kontrol_durum_paketle(&m, hat_ge_sira_al(), c, sizeof(c)));
        }
        esp_task_wdt_reset();
        vTaskDelayUntil(&son, pdMS_TO_TICKS(5));
    }
}

static void gorev_kontrol(void *) {
    esp_task_wdt_add(nullptr);
    TickType_t son = xTaskGetTickCount();
    uint32_t onceki_ms = millis();
    uint8_t onceki_durum = g_dm.durum;
    bool t3_kayip_bildirildi = false, ge_kayip_bildirildi = false;
    int32_t onceki_v = 0;

    for (;;) {
        uint32_t simdi = millis();
        uint32_t dt = simdi - onceki_ms;
        if (dt == 0) dt = 1;
        onceki_ms = simdi;

        const sensor_veri_t *sv = sensorler_veri();

        // ---- Zaman asimlari (KE-03, KE-04)
        bool t3_baglanti = g_heartbeat_geldi &&
                           (simdi - g_heartbeat_ms) <= AYAR_T3_ZAMAN_ASIMI_MS;
        bool ge_baglanti = guvenlik_baglanti(simdi);
        if (!t3_baglanti && !t3_kayip_bildirildi) {
            olay_bildir(IKA_OLAY_SEVIYE_HATA, OLAY_T3_ZAMAN_ASIMI, (int32_t)(simdi - g_heartbeat_ms));
            t3_kayip_bildirildi = true;
        } else if (t3_baglanti) {
            t3_kayip_bildirildi = false;
        }
        if (!ge_baglanti && !ge_kayip_bildirildi) {
            olay_bildir(IKA_OLAY_SEVIYE_HATA, OLAY_GE_ZAMAN_ASIMI, 0);
            ge_kayip_bildirildi = true;
        } else if (ge_baglanti) {
            ge_kayip_bildirildi = false;
        }

        // ---- Durum makinesi (Bolum 6.2)
        dm_giris_t g;
        g.t3_baglanti = t3_baglanti;
        g.ge_baglanti = ge_baglanti;
        g.ge_hazir = guvenlik_hazir();
        g.ge_acil_dur = guvenlik_acil();
        g.ge_neden = guvenlik_son()->neden;
        g.devrilme = sv->devrilme;
        g.asiri_sicaklik = sv->asiri_sicaklik;
        g.su_algilandi = sv->su_algilandi;
        g.mod_istek = g_mod_istek;
        g.sifirla_istek = g_sifirla_istek;
        g.simdi_ms = simdi;
        if (dm_calistir(&g_dm, &g)) {
            olay_bildir(IKA_OLAY_SEVIYE_BILGI, OLAY_DURUM_DEGISTI, g_dm.durum);
        }
        g_mod_istek = 0;
        g_sifirla_istek = false;
        if (g_dm.durum != onceki_durum) { karistirma_sifirla(&g_kar_durum); onceki_durum = g_dm.durum; }

        dm_cikis_t ck;
        dm_cikis(&g_dm, &ck);
        bool ge_hazir = guvenlik_hazir();

        // ---- Surus komutu
        int32_t istek_v = 0, istek_w = 0;
        uint8_t hiz_yuzde = 0;
        portENTER_CRITICAL(&g_kilit);
        bool komut_taze = (simdi - g_surus_komut_ms) <= AYAR_T3_ZAMAN_ASIMI_MS;
        if (komut_taze) {
            istek_v = g_istek_v;
            istek_w = g_istek_w;
            hiz_yuzde = g_istek_hiz_yuzde;
        }
        portEXIT_CRITICAL(&g_kilit);

        // KE-03 / KE-04 / KE-12: surus kilitleri
        bool surus_izni = ck.surus_serbest && t3_baglanti && ge_baglanti && ge_hazir &&
                          !lazer_surus_kilitli() && !g_surum_uyusmaz;
        if (!surus_izni) { istek_v = 0; istek_w = 0; }

        karistirma_cikti_t kc;
        karistirma_hesapla(&g_kar_ayar, &g_kar_durum, istek_v, istek_w, hiz_yuzde, dt, &kc);

        if (!surus_izni && g_kar_durum.v_mm_s == 0 && g_kar_durum.w_mrad_s == 0) {
            vesc_hepsini_durdur();
        } else {
#if AYAR_TEZGAH_MODU
            if (g_tezgah_surus) {
                for (uint8_t m = 0; m < VESC_SAYISI; m++) vesc_hedef_rpm(m, g_tezgah_rpm[m]);
            } else
#endif
            {
                for (uint8_t m = 0; m < VESC_SAYISI; m++) vesc_hedef_rpm(m, kc.rpm[m]);
            }
        }

        // ---- Fren (KE-13)
        bool surus_var = (kc.sol_mm_s != 0 || kc.sag_mm_s != 0);
        bool rampa_bekleme = false;      // T3 rampa asamasinda KOSU_KOMUT ile bildirir
        fren_dongu(simdi, surus_var, ge_hazir, ck.fren_istek_serbest, rampa_bekleme);

        // ---- Yukler (KE-11)
        g_yavasliyor = (g_kar_durum.v_mm_s >= 0) ? (g_kar_durum.v_mm_s < onceki_v)
                                                 : (g_kar_durum.v_mm_s > onceki_v);
        onceki_v = g_kar_durum.v_mm_s;
        yukler_dongu(ck.yuk_serbest, ck.ikaz_zorunlu, ck.buzzer_zorunlu, ge_hazir,
                     g_yavasliyor, t3_baglanti);

        // ---- Lazer (KE-12)
        lazer_dongu(simdi, ck.lazer_serbest && t3_baglanti && ge_baglanti, ge_hazir,
                    vesc_arac_durdu(AYAR_ARAC_DURDU_RPM_ESIGI));

        // ---- Taret (KE-15, KE-16, KE-17)
        taret_dongu(simdi, ck.taret_serbest && !lazer_surus_kilitli(), ge_hazir);

        led_dongu(simdi, g_dm.durum);

        esp_task_wdt_reset();
        vTaskDelayUntil(&son, pdMS_TO_TICKS(AYAR_KONTROL_DONGU_MS));
    }
}

static void gorev_vesc(void *) {
    esp_task_wdt_add(nullptr);
    TickType_t son = xTaskGetTickCount();
    uint32_t son_yoklama = 0;
    for (;;) {
        uint32_t simdi = millis();
        // Kesme kacarsa diye FIFO periyodik de yoklanir (KE-06).
        if (sc_kesme_bekliyor() || (simdi - son_yoklama) >= AYAR_SC_YOKLAMA_MS) {
            son_yoklama = simdi;
            sc_hizmet();
        }
        vesc_dongu(simdi);
        esp_task_wdt_reset();
        vTaskDelayUntil(&son, pdMS_TO_TICKS(2));
    }
}

static void gorev_sensor(void *) {
    esp_task_wdt_add(nullptr);
    TickType_t son = xTaskGetTickCount();
    uint32_t onceki_i2c_hata = 0;
    for (;;) {
        sensorler_dongu(millis());
        // KE-22: I2C kilitlenmesinde hat kurtarma
        uint32_t h = i2c_hata_sayaci();
        if (h > onceki_i2c_hata + 20) {
            onceki_i2c_hata = h;
            i2c_kurtar();
        }
        esp_task_wdt_reset();
        vTaskDelayUntil(&son, pdMS_TO_TICKS(10));
    }
}

static void gorev_telemetri(void *) {
    esp_task_wdt_add(nullptr);
    TickType_t son = xTaskGetTickCount();
    for (;;) {
        telemetri_dongu(millis(), &g_dm);
        esp_task_wdt_reset();
        vTaskDelayUntil(&son, pdMS_TO_TICKS(10));
    }
}

static void gorev_konsol(void *) {
    esp_task_wdt_add(nullptr);
    for (;;) {
        konsol_dongu();
        esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

// Tezgah modunda konsoldan surus (KE-26)
void kontrol_tezgah_surus(bool acik, uint8_t motor, int32_t rpm) {
    g_tezgah_surus = acik;
    if (motor < VESC_SAYISI) g_tezgah_rpm[motor] = rpm;
    if (!acik) for (uint8_t m = 0; m < VESC_SAYISI; m++) g_tezgah_rpm[m] = 0;
}

// -------------------------------------------------------------------- setup
void setup() {
    // OR-04: once butun cikislar 0. Sira onemli: hicbir yuk, lazer veya
    // kontaktor cikisi kisa sureligine bile 1 olmaz.
    yukler_baslat();
    fren_baslat();
    lazer_baslat();
    pinMode(PIN_STEP_ISTEK, OUTPUT);
    digitalWrite(PIN_STEP_ISTEK, LOW);
    led_baslat();

    Serial.begin(115200);                     // OR-02: USB CDC
    delay(50);
    Serial.println();
    Serial.println("ikart kontrol ESP " AYAR_YAZILIM_SURUM);

    // KE-24: kablosuz radyo acilmaz. ESP'lerde kablosuz haberlesme yoktur.
    // (WiFi/BT kutuphaneleri hic baslatilmaz; sdkconfig'de de kapali.)

    dm_baslat(&g_dm, millis());
    karistirma_sifirla(&g_kar_durum);
    guvenlik_sifirla();

    hat_baslat();                             // KE-02, KE-04
    olay_baslat();                            // OR-07: reset nedeni
    olay_bildir(IKA_OLAY_SEVIYE_BILGI, OLAY_ACILIS, 0);

    // KE-01 acilis sirasi: cikislar 0 -> SC_RESET -> I2C + tarama -> UART -> BEKLEME
    i2c_baslat();
    sc_baslat();
    i2c_tara();
    vesc_baslat();
    sensorler_baslat();
    taret_baslat();
    konsol_baslat();

    // OR-06: gorev watchdog'u acik tutulur.
    esp_task_wdt_init(AYAR_GOREV_WDT_SURE_S, true);

    xTaskCreatePinnedToCore(gorev_aktarim, "aktarim", 4096, nullptr, 6, nullptr, 1);
    xTaskCreatePinnedToCore(gorev_ge, "ge", 4096, nullptr, 5, nullptr, 1);
    xTaskCreatePinnedToCore(gorev_kontrol, "kontrol", 6144, nullptr, 4, nullptr, 1);
    xTaskCreatePinnedToCore(gorev_vesc, "vesc", 4096, nullptr, 3, nullptr, 0);
    xTaskCreatePinnedToCore(gorev_sensor, "sensor", 4096, nullptr, 2, nullptr, 0);
    xTaskCreatePinnedToCore(gorev_telemetri, "telem", 4096, nullptr, 2, nullptr, 0);
    xTaskCreatePinnedToCore(gorev_konsol, "konsol", 4096, nullptr, 1, nullptr, 0);

    Serial.printf("protokol surumu %d\n", IKA_PROTOKOL_SURUM);
    Serial.println("gorevler basladi, durum BEKLEME bekleniyor");
}

void loop() {
    // Butun is gorevlerde. Arduino loop'u bos ve engellemeyen bekleme ile.
    vTaskDelay(pdMS_TO_TICKS(500));
}



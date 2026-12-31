// ayarlar.h -- Kontrol ESP'sinin TEK yapilandirma dosyasi (Teslim Edilecekler).
// Gereksinim belgesindeki "baslangic degeri" olan her sey burada toplanir.
// Protokolle ortak olan degerler protokol/mesajlar.yaml'dan uretilen
// ika_mesajlar.h icinden gelir; burada yeniden tanimlanmaz, yalnizca kullanilir.
#ifndef AYARLAR_H
#define AYARLAR_H

#include "ika_mesajlar.h"

// ======================= Surum =======================
#define AYAR_YAZILIM_SURUM "kontrol-esp 0.1.0"

// ======================= Zamanlama (ms) =======================
#define AYAR_T3_ZAMAN_ASIMI_MS      IKA_T3_KE_ZAMAN_ASIMI_MS   // 600  (KE-03)
#define AYAR_GE_ZAMAN_ASIMI_MS      IKA_KE_GE_ZAMAN_ASIMI_MS   // 300  (KE-04)
#define AYAR_GE_PERIYOT_MS          IKA_KE_GE_PERIYOT_MS       // 50
#define AYAR_VESC_KOMUT_PERIYOT_MS  IKA_VESC_KOMUT_PERIYOT_MS  // 20   (KE-07)
#define AYAR_VESC_TELEM_PERIYOT_MS  100                        // KE-10
#define AYAR_VESC_CEVAP_ZAMAN_ASIMI_MS IKA_VESC_CEVAP_ZAMAN_ASIMI_MS  // 500 VARSAYIM
#define AYAR_KONTROL_DONGU_MS       10                         // karar dongusu
#define AYAR_IMU_PERIYOT_MS         20                         // KE-18
#define AYAR_ADS_PERIYOT_MS         100                        // KE-19
#define AYAR_INA_PERIYOT_MS         200                        // KE-20
#define AYAR_LM75_PERIYOT_MS        1000
#define AYAR_IKART_DURUM_PERIYOT_MS 100                        // KE-21
#define AYAR_GUC_TELEM_PERIYOT_MS   200
#define AYAR_IMU_TELEM_PERIYOT_MS   50
#define AYAR_YUK_TEKRAR_MS          1000                       // YUK_KOMUT tekrari

// ======================= Surus =======================
#define AYAR_HIZ_SINIRI_MM_S        IKA_HIZ_SINIRI_MM_S          // 3000 (KARAR)
#define AYAR_ACISAL_SINIR_MRAD_S    IKA_ACISAL_HIZ_SINIRI_MRAD_S // 2000 (KARAR)
#define AYAR_IVME_SINIRI_MM_S2      IKA_IVME_SINIRI_MM_S2        // 1500 (KARAR)
#define AYAR_ACISAL_IVME_MRAD_S2    2000                         // VARSAYIM
#define AYAR_TEKER_YARICAPI_MM      IKA_TEKER_YARICAPI_MM        // 203 (8")
#define AYAR_IZ_GENISLIGI_MM        IKA_IZ_GENISLIGI_MM          // 800 VARSAYIM (mekanikten)
#define AYAR_ARAC_DURDU_RPM_ESIGI   IKA_ARAC_DURDU_RPM_ESIGI     // 0 (KARAR)
#define AYAR_HAREKET_RPM_ESIGI      5                            // "arac hareketli" bildirimi icin

// Motor basina yon isareti ve kutup cifti sayisi (KE-08).
// Sira: SOL_ON, SOL_ARKA, SAG_ON, SAG_ARKA. Sag taraf ters monte.
#define AYAR_MOTOR_YON_ISARETI      { +1, +1, -1, -1 }
#define AYAR_MOTOR_KUTUP_CIFTI      { 15, 15, 15, 15 }           // VARSAYIM: hub motor 15 cift

// ======================= Fren (KE-13) =======================
#define AYAR_FREN_BIRAK_GECIKME_MS  150   // surus baslayinca freni birakma gecikmesi
#define AYAR_FREN_SIKMA_GECIKME_MS  300   // arac durunca freni sikma gecikmesi
#define AYAR_FREN_RAMPA_BEKLEME_MS  2000  // rampadaki 2 s bekleme -> FREN_ISTEK = 0

// ======================= Lazer (KE-12) =======================
#define AYAR_LAZER_MIN_SURE_MS      IKA_LAZER_MIN_SURE_MS   // 1000
#define AYAR_LAZER_AZAMI_SURE_MS    IKA_LAZER_MAX_SURE_MS   // 3000 VARSAYIM (ust sinir)
#define AYAR_LAZER_MAX_DENEME       IKA_LAZER_MAX_DENEME    // 3
#define AYAR_LAZER_HAZIRLA_ZAMAN_ASIMI_MS 30000             // HAZIRLA'da bekleme siniri

// ======================= Taret (KE-14..KE-17) =======================
#define AYAR_STEP_MIKRO_ADIM        16
#define AYAR_STEP_MOTOR_ADIM        200                     // 1.8 derece
#define AYAR_STEP_TUR_DARBE         (AYAR_STEP_MOTOR_ADIM * AYAR_STEP_MIKRO_ADIM)  // 3200
#define AYAR_DISLI_ORANI_YATAY      10.0f                   // VARSAYIM (mekanikten)
#define AYAR_DISLI_ORANI_DIKEY      10.0f                   // VARSAYIM
#define AYAR_YATAY_ACI_SINIRI_CDEG  17000                   // +-170 derece, kablo sarilmasi (KE-16)
#define AYAR_DIKEY_ALT_SINIR_CDEG   (-1500)
#define AYAR_DIKEY_UST_SINIR_CDEG   6000
#define AYAR_TARET_AZAMI_HIZ_CDEG_S 6000
#define AYAR_TARET_IVME_CDEG_S2     12000
#define AYAR_EVE_GIT_HIZ_CDEG_S     1000
#define AYAR_EVE_GIT_AZAMI_ACI_CDEG 19000                   // bu aciyi gecerse hata
#define AYAR_HOME_FILTRE_ORNEK      3                       // en az 3 ardisik ornek
#define AYAR_SERVO_ASGARI_US        1000
#define AYAR_SERVO_AZAMI_US         2000
#define AYAR_SERVO_BASLANGIC_US     1500
#define AYAR_SERVO_AZAMI_HIZ_US_S   800                     // servo hiz siniri
#define AYAR_SERVO1_ASGARI_CDEG     (-9000)
#define AYAR_SERVO1_AZAMI_CDEG      9000
#define AYAR_SERVO2_ASGARI_CDEG     (-3000)
#define AYAR_SERVO2_AZAMI_CDEG      6000

// ======================= Sensorler =======================
#define AYAR_NTC_B                  3950.0f
#define AYAR_NTC_R25_OHM            10000.0f
#define AYAR_NTC_BOLUCU_OHM         10000.0f
#define AYAR_NTC_BESLEME_V          3.3f
#define AYAR_V12_CARPAN             5.545f                  // V12 = Vadc * 5.545
#define AYAR_VSYS_CARPAN            2.0f                    // ADS AIN3
#define AYAR_SU_ESIK_MV             2000                    // altinda su var sayilir
#define AYAR_INA238_SONT_UOHM       500                     // VARSAYIM (PDB sont 0.5 mOhm)
#define AYAR_INA238_AZAMI_AKIM_A    200.0f
#define AYAR_SICAKLIK_UYARI_C       ((float)IKA_SICAKLIK_UYARI_C)  // 70 VARSAYIM
#define AYAR_SICAKLIK_DURDUR_C      85.0f
#define AYAR_DEVRILME_SINIRI_DEG    ((float)IKA_DEVRILME_SINIR_DERECE)  // 45 (KE-18)
#define AYAR_CARPMA_IVME_MG         IKA_CARPMA_SINIR_MG     // 4000 VARSAYIM
#define AYAR_IMU_SUZGEC_ALFA        0.02f                   // tamamlayici suzgec

// ======================= I2C =======================
#define AYAR_I2C_HIZ_HZ             100000                  // KE-01: 100 kHz
#define AYAR_I2C_ZAMAN_ASIMI_MS     20                      // KE-22
#define AYAR_I2C_KURTARMA_DARBE     9                       // KE-22: SCL'ye 9 darbe

// ======================= SC16IS752 =======================
#define AYAR_SC_KRISTAL_HZ          14745600UL
#define AYAR_SC_BAUD                115200UL
#define AYAR_SC_BOLEN               8                       // 14745600 / (16 * 115200)
#define AYAR_SC_YOKLAMA_MS          5                       // kesme kacarsa diye (KE-06)

// ======================= Watchdog / LED =======================
#define AYAR_GOREV_WDT_SURE_S       5                       // OR-06
#define AYAR_LED_ADIM_MS            100                     // KE-25 desen adimi

// ======================= Tezgah =======================
#ifndef AYAR_TEZGAH_MODU
#define AYAR_TEZGAH_MODU            1                       // KE-26, yarismada -DAYAR_TEZGAH_MODU=0
#endif

#endif // AYARLAR_H



// Güvenlik ESP'nin bütün ayarlanabilir değerleri. Gereksinim Bölüm 9:
// "başlangıç değerlerinin toplandığı tek yapılandırma dosyası".
//
// Protokolden gelen değerler (süreler, eşikler) protokol/mesajlar.yaml'da
// tanımlıdır ve ika_mesajlar.h'den üretilir; buradakiler yalnızca takma addır.
// Onları değiştirmek için yaml'ı değiştir ve uret.py'yi çalıştır.
//
// `VARSAYIM` yazan değerler henüz doğrulanmadı; tezgâhta ölçülüp düzeltilecek.
#pragma once
#include "ika_mesajlar.h"

// --------------------------------------------------------------- süreler
#define AYAR_DONGU_MS              IKA_GE_DONGU_MS            // 10, ana döngü
#define AYAR_ON_SARJ_MS            IKA_ON_SARJ_SURE_MS        // 1000 GEÇİCİ
#define AYAR_KONTAKTOR_MS          IKA_KONTAKTOR_SURE_MS      // 200
#define AYAR_YKI_ZAMAN_ASIMI_MS    IKA_YKI_GE_ZAMAN_ASIMI_MS  // 1000
#define AYAR_KE_ZAMAN_ASIMI_MS     IKA_KE_GE_ZAMAN_ASIMI_MS   // 300
#define AYAR_WDI_PERIYOT_MS        IKA_WDI_PERIYOT_MS         // 160

// ----------------------------------------------------------------- VBAT
#define AYAR_VBAT_UYARI_MV         IKA_VBAT_UYARI_MV          // 48000 VARSAYIM
#define AYAR_VBAT_KESME_MV         IKA_VBAT_KESME_MV          // 44500 VARSAYIM
#define AYAR_VBAT_HISTEREZIS_MV    IKA_VBAT_HISTEREZIS_MV     // 1000
#define AYAR_VBAT_OLCUM_UST_MV     IKA_VBAT_OLCUM_UST_MV      // 65000

// Gerilim bölücünün oranı: ADC'de okunan mV bununla çarpılır.
#define AYAR_VBAT_BOLUCU           21                          // VARSAYIM (şemadan)

// Üç noktalı düzeltme tablosu: {ADC'den hesaplanan mV, multimetreyle ölçülen mV}.
// Şu an birim tablo (düzeltme yok). TEZGÂHTA DOLDURULACAK: ayarlı güç kaynağıyla
// 44 V, 51 V ve 58 V verip her birinde ölçülen değeri buraya yaz.
#define AYAR_VBAT_KALIBRASYON  {{44000, 44000}, {51000, 51000}, {58000, 58000}}

// VBAT ortalaması: yeni örnek 1/N ağırlıkla karışır (ADC gürültüsü için).
#define AYAR_VBAT_ORTALAMA_N       8

// ---------------------------------------------------------------- filtre
// Bir girişin değiştiğine karar vermek için kaç ardışık örnek gerekir (GE-03).
// 3 örnek x 10 ms = 30 ms. Açılıştaki ilk okuma filtresiz alınır.
#define AYAR_FILTRE_ORNEK          3

// ----------------------------------------------------------------- kayıt
#define AYAR_OLAY_KUYRUK           8    // RAM'deki olay halkası
#define AYAR_NVS_KAYIT_SAYISI      32   // NVS'te saklanan son olay sayısı (GE-10)

// ------------------------------------------------------------------ LED
#define AYAR_LED_ADIM_MS           100  // desendeki her bitin süresi

// ---------------------------------------------------------------- görev
#define AYAR_GOREV_WATCHDOG_S      1    // FreeRTOS görev watchdog'u

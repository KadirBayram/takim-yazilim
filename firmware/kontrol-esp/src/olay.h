// olay.h -- OLAY mesajlari, olay kodlari ve NVS kaydi (OR-07, KE-05).
#ifndef OLAY_H
#define OLAY_H

#include <stdint.h>
#include "ika_mesajlar.h"

// Olay kodlari yaml'dan uretilir (enumlar.olay_kod). Buradakiler yalnizca
// kisa takma adlardir; yeni kod once mesajlar.yaml'a eklenir.
#define OLAY_ACILIS               IKA_OLAY_KOD_ACILIS
#define OLAY_RESET_NEDENI         IKA_OLAY_KOD_ACILIS_RESET_NEDENI
#define OLAY_I2C_CIHAZ_YOK        IKA_OLAY_KOD_I2C_CIHAZ_YOK
#define OLAY_I2C_KURTARMA         IKA_OLAY_KOD_I2C_HAT_KURTARILDI
#define OLAY_I2C_ZAMAN_ASIMI      IKA_OLAY_KOD_I2C_ZAMAN_ASIMI
#define OLAY_T3_ZAMAN_ASIMI       IKA_OLAY_KOD_T3_ZAMAN_ASIMI
#define OLAY_T3_CRC_HATA          IKA_OLAY_KOD_T3_CRC_HATA
#define OLAY_T3_KAYIP_PAKET       IKA_OLAY_KOD_T3_KAYIP_PAKET
#define OLAY_GE_ZAMAN_ASIMI       IKA_OLAY_KOD_GE_ZAMAN_ASIMI
#define OLAY_GE_DURUM_DEGISTI     IKA_OLAY_KOD_GE_DURUM_DEGISTI
#define OLAY_VESC_ENERJISIZ       IKA_OLAY_KOD_VESC_ENERJISIZ
#define OLAY_VESC_HATA            IKA_OLAY_KOD_VESC_HATA_KODU
#define OLAY_VESC_ZAMAN_ASIMI     IKA_OLAY_KOD_VESC_CEVAP_YOK
#define OLAY_KOMUT_REDDEDILDI     IKA_OLAY_KOD_KOMUT_REDDEDILDI
#define OLAY_DURUM_DEGISTI        IKA_OLAY_KOD_DURUM_DEGISTI
#define OLAY_LAZER_ACILDI         IKA_OLAY_KOD_LAZER_ACILDI
#define OLAY_LAZER_KAPANDI        IKA_OLAY_KOD_LAZER_KAPANDI
#define OLAY_TARET_EV_HATA        IKA_OLAY_KOD_TARET_EV_BULUNAMADI
#define OLAY_TARET_SINIR          IKA_OLAY_KOD_TARET_SINIR
#define OLAY_TARET_KONUM_GECERSIZ IKA_OLAY_KOD_TARET_EV_YOK
#define OLAY_DEVRILME             IKA_OLAY_KOD_DEVRILME
#define OLAY_CARPMA               IKA_OLAY_KOD_CARPMA
#define OLAY_ASIRI_SICAKLIK       IKA_OLAY_KOD_SICAKLIK_YUKSEK
#define OLAY_SU_ALGILANDI         IKA_OLAY_KOD_SU_ALGILANDI
#define OLAY_VBAT_DUSUK           IKA_OLAY_KOD_VBAT_UYARI
#define OLAY_PDB_YOK              IKA_OLAY_KOD_PDB_YOK


void olay_baslat();
// Olayi T3'e gonderir ve son olaylar halkasina (NVS) yazar.
void olay_bildir(uint8_t seviye, uint16_t kod, int32_t deger);
void olay_son_listele();          // USB konsoluna son olaylari basar
void olay_nvs_yaz();              // halkayi NVS'e kaydeder

#endif // OLAY_H



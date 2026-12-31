/* OTOMATİK ÜRETİLDİ. ELLE DÜZENLEMEYİN.
 * Kaynak: protokol/mesajlar.yaml (surum 0.3)
 * Üretici: protokol/uretici/uret.py
 * Değişiklik gerekiyorsa yaml'ı düzenleyip üreticiyi yeniden çalıştırın. */
#ifndef IKA_MESAJLAR_H
#define IKA_MESAJLAR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ika_crc16.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------------------------------------------------------------------
 * Sabitler
 * ------------------------------------------------------------------------- */
#define IKA_PROTOKOL_SURUM 3 /* "surum" 0.3. surum her artınca bu da artar */
#define IKA_YKI_SURUS_PERIYOT_MS 50 /* VARSAYIM */
#define IKA_YKI_T3_ZAMAN_ASIMI_MS 500 /* VARSAYIM */
#define IKA_YKI_GE_PERIYOT_MS 50 /* VARSAYIM */
#define IKA_YKI_GE_ZAMAN_ASIMI_MS 1000 /* VARSAYIM (GE'de YKI_GUVENLIK zaman aşımı; Wi-Fi/LTE geçişinden uzun olmalı) */
#define IKA_TARET_PERIYOT_MS 50 /* VARSAYIM */
#define IKA_T3_KE_HEARTBEAT_MS 200 /* KARAR (15.10.2026) */
#define IKA_T3_KE_ZAMAN_ASIMI_MS 600 /* VARSAYIM (3 heartbeat) */
#define IKA_KE_GE_PERIYOT_MS 50 /* VARSAYIM */
#define IKA_KE_GE_ZAMAN_ASIMI_MS 300 /* VARSAYIM */
#define IKA_VESC_KOMUT_PERIYOT_MS 20 /* VARSAYIM */
#define IKA_GE_DONGU_MS 10 /* öneri */
#define IKA_HIZ_SINIRI_MM_S 3000 /* takım onayı 29.12.2026 (~11 km/h motor hızına göre). Kontrol ESP'de sabit üst sınır */
#define IKA_ACISAL_HIZ_SINIRI_MRAD_S 2000 /* takım onayı 29.12.2026 (2 rad/s) */
#define IKA_IVME_SINIRI_MM_S2 1500 /* takım onayı 29.12.2026 */
#define IKA_TEKER_YARICAPI_MM 203 /* takım onayı 29.12.2026 (8 inç) */
#define IKA_IZ_GENISLIGI_MM 800 /* VARSAYIM (sol-sağ teker merkezleri arası, mekanikten alınacak) */
#define IKA_ARAC_DURDU_RPM_ESIGI 0 /* takım onayı 29.12.2026. |rpm| <= eşik ise araç durmuş sayılır */
#define IKA_LAZER_MIN_SURE_MS 1000
#define IKA_LAZER_MAX_DENEME 3
#define IKA_LAZER_MAX_SURE_MS 3000 /* VARSAYIM (üst sınır; KE süreyi bununla kırpar) */
#define IKA_ACIL_DUR_SIFIRLA_KODU 0xA55A /* yanlışlıkla sıfırlamayı önlemek için sabit kod */
#define IKA_VBAT_UYARI_MV 48000 /* VARSAYIM */
#define IKA_VBAT_KESME_MV 44500 /* VARSAYIM (VESC LVC 44 V'un biraz üstü) */
#define IKA_VBAT_HISTEREZIS_MV 1000 /* VARSAYIM (kesmeden sonra bu kadar yükselmeden sıfırlama kabul edilmez) */
#define IKA_VBAT_OLCUM_UST_MV 65000 /* VARSAYIM (bunun üstü ölçüm hatası sayılır; tam dolu batarya 58,4 V) */
#define IKA_ON_SARJ_SURE_MS 1000 /* GEÇİCİ (takım, 29.12.2026). Tezgâhta ölçülüp değiştirilecek */
#define IKA_KONTAKTOR_SURE_MS 200 /* kontaktörün çekme/bırakma için tanınan süre (GE-07) */
#define IKA_WDI_PERIYOT_MS 160 /* TPS3430 penceresi 113-225 ms */
#define IKA_KUTUP_CIFTI 15 /* VARSAYIM! Motor etiketinden/VESC Tool'dan alınacak; yanlışsa hız yanlış olur */
#define IKA_MOTOR_YON_SOL_ON 1 /* VARSAYIM (1 = düz, 0 = ters) */
#define IKA_MOTOR_YON_SOL_ARKA 1 /* VARSAYIM */
#define IKA_MOTOR_YON_SAG_ON 0 /* VARSAYIM */
#define IKA_MOTOR_YON_SAG_ARKA 0 /* VARSAYIM */
#define IKA_FREN_BIRAKMA_GECIKME_MS 150 /* VARSAYIM (fren açılmadan motor döndürülmez) */
#define IKA_FREN_SIKMA_GECIKME_MS 200 /* VARSAYIM (araç durduktan sonra) */
#define IKA_VESC_CEVAP_ZAMAN_ASIMI_MS 500 /* VARSAYIM (5 cevapsız telemetri isteği) */
#define IKA_STEP_TUR_DARBE 3200 /* 1/16 mikroadım */
#define IKA_TARET_DISLI_ORANI 1 /* VARSAYIM (mekanikten alınacak) */
#define IKA_TARET_HIZ_SINIRI_CDEG_S 3000 /* VARSAYIM */
#define IKA_TARET_EV_HIZI_CDEG_S 500 /* VARSAYIM */
#define IKA_TARET_EV_MAX_CDEG 36000 /* VARSAYIM (ev sensörü bu açı içinde bulunmazsa hata) */
#define IKA_TARET_YATAY_SINIR_CDEG 17000 /* VARSAYIM (kablo sarılması, +/-) */
#define IKA_TARET_DIKEY_SINIR_CDEG 4500 /* VARSAYIM (+/-) */
#define IKA_SERVO_SINIR_CDEG 4500 /* VARSAYIM (+/-; 1000-2000 us) */
#define IKA_SERVO_HIZ_CDEG_S 9000 /* VARSAYIM */
#define IKA_DEVRILME_SINIR_DERECE 45 /* gereksinim KE-18 */
#define IKA_CARPMA_SINIR_MG 4000 /* VARSAYIM */
#define IKA_SICAKLIK_UYARI_C 70 /* VARSAYIM */
#define IKA_SU_ESIGI_MV 2000 /* VARSAYIM (kuru ~3300 mV, ıslanınca düşer) */
#define IKA_SONT_MIKROOHM 500 /* VARSAYIM (PDB'deki INA238 şöntü, Enes'ten alınacak) */
#define IKA_HAT_YKI_T3_PORT_T3 47000 /* portlar VARSAYIM */
#define IKA_HAT_YKI_T3_PORT_YKI 47001 /* portlar VARSAYIM */
#define IKA_HAT_T3_KE_BAUD 230400
#define IKA_HAT_KE_GE_BAUD 115200 /* baud VARSAYIM */

/* ---------------------------------------------------------------------------
 * Enum'lar. Pakette u8 olarak gider. ika_X_gecerli() tanımsız değeri yakalar.
 * ------------------------------------------------------------------------- */

typedef enum {
    IKA_DUGUM_YKI_PC = 1,
    IKA_DUGUM_ISTASYON_ESP = 2,
    IKA_DUGUM_T3 = 3,
    IKA_DUGUM_KONTROL_ESP = 4,
    IKA_DUGUM_GUVENLIK_ESP = 5,
    IKA_DUGUM_SIMULATOR = 6,
} ika_dugum_t;
static inline bool ika_dugum_gecerli(uint8_t deger)
{
    switch (deger) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        return true;
    default:
        return false;
    }
}

/* sistem_durumu: ORT-04 ortak durum makinesi */
typedef enum {
    IKA_SISTEM_DURUMU_ACILIS = 0,
    IKA_SISTEM_DURUMU_BEKLEME = 1, /* motorlar enerjisiz veya hız 0, komut bekleniyor */
    IKA_SISTEM_DURUMU_MANUEL = 2, /* YKİ'den sürülüyor */
    IKA_SISTEM_DURUMU_OTONOM = 3,
    IKA_SISTEM_DURUMU_ACIL_DUR = 4, /* kilitli, yalnızca ACIL_DUR_SIFIRLA ile çıkılır */
    IKA_SISTEM_DURUMU_HATA = 5,
} ika_sistem_durumu_t;
static inline bool ika_sistem_durumu_gecerli(uint8_t deger)
{
    switch (deger) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        return true;
    default:
        return false;
    }
}

/* guvenlik_durumu: Güvenlik ESP'sinin kendi durum makinesi */
typedef enum {
    IKA_GUVENLIK_DURUMU_ACILIS = 0,
    IKA_GUVENLIK_DURUMU_BEKLEME = 1, /* ONAY yok, sıfırlama bekleniyor */
    IKA_GUVENLIK_DURUMU_ON_SARJ = 2, /* ON_SARJ açık, DC bara doluyor */
    IKA_GUVENLIK_DURUMU_HAZIR = 3, /* ONAY verildi, kontaktör kapalı */
    IKA_GUVENLIK_DURUMU_ACIL_DUR = 4,
    IKA_GUVENLIK_DURUMU_HATA = 5, /* ör. kontaktör yapışması */
} ika_guvenlik_durumu_t;
static inline bool ika_guvenlik_durumu_gecerli(uint8_t deger)
{
    switch (deger) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        return true;
    default:
        return false;
    }
}

typedef enum {
    IKA_MOD_ISTEK_BEKLEME = 1,
    IKA_MOD_ISTEK_MANUEL = 2,
    IKA_MOD_ISTEK_OTONOM = 3,
} ika_mod_istek_t;
static inline bool ika_mod_istek_gecerli(uint8_t deger)
{
    switch (deger) {
    case 1:
    case 2:
    case 3:
        return true;
    default:
        return false;
    }
}

typedef enum {
    IKA_BAGLANTI_YOLU_YOK = 0,
    IKA_BAGLANTI_YOLU_WIFI = 1,
    IKA_BAGLANTI_YOLU_LTE = 2,
} ika_baglanti_yolu_t;
static inline bool ika_baglanti_yolu_gecerli(uint8_t deger)
{
    switch (deger) {
    case 0:
    case 1:
    case 2:
        return true;
    default:
        return false;
    }
}

typedef enum {
    IKA_LAZER_ADIM_IPTAL = 0,
    IKA_LAZER_ADIM_HAZIRLA = 1, /* araç durdurulur, sürüş kilitlenir, nişan alınır (lazer kapalı) */
    IKA_LAZER_ADIM_ATES = 2, /* lazer sure_ms boyunca açılır (en az LAZER_MIN_SURE_MS) */
} ika_lazer_adim_t;
static inline bool ika_lazer_adim_gecerli(uint8_t deger)
{
    switch (deger) {
    case 0:
    case 1:
    case 2:
        return true;
    default:
        return false;
    }
}

/* taret_cikis: VARSAYIM: nişan için hangisi kullanılacak kesin değil */
typedef enum {
    IKA_TARET_CIKIS_STEP = 0,
    IKA_TARET_CIKIS_SERVO = 1,
} ika_taret_cikis_t;
static inline bool ika_taret_cikis_gecerli(uint8_t deger)
{
    switch (deger) {
    case 0:
    case 1:
        return true;
    default:
        return false;
    }
}

typedef enum {
    IKA_TARET_KONTROL_HIZ = 0, /* yatay/dikey = hız (santiderece/s) */
    IKA_TARET_KONTROL_KONUM = 1, /* yatay/dikey = mutlak açı (santiderece) */
} ika_taret_kontrol_t;
static inline bool ika_taret_kontrol_gecerli(uint8_t deger)
{
    switch (deger) {
    case 0:
    case 1:
        return true;
    default:
        return false;
    }
}

typedef enum {
    IKA_KOSU_ISLEM_KAYIT_BASLA = 1,
    IKA_KOSU_ISLEM_KAYIT_DUR = 2,
    IKA_KOSU_ISLEM_PAS_HAKKI = 3,
    IKA_KOSU_ISLEM_OTONOM_BASLA = 4,
    IKA_KOSU_ISLEM_OTONOM_DUR = 5,
} ika_kosu_islem_t;
static inline bool ika_kosu_islem_gecerli(uint8_t deger)
{
    switch (deger) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        return true;
    default:
        return false;
    }
}

typedef enum {
    IKA_OLAY_SEVIYE_BILGI = 0,
    IKA_OLAY_SEVIYE_UYARI = 1,
    IKA_OLAY_SEVIYE_HATA = 2,
} ika_olay_seviye_t;
static inline bool ika_olay_seviye_gecerli(uint8_t deger)
{
    switch (deger) {
    case 0:
    case 1:
    case 2:
        return true;
    default:
        return false;
    }
}

/* olay_kod: OLAY.kod (u16) için. KURAL: verilen numara ASLA değişmez, yeni kod sona eklenir. */
typedef enum {
    IKA_OLAY_KOD_TANIMSIZ = 0,
    IKA_OLAY_KOD_SURUM_UYUSMAZ = 1, /* deger = karşı tarafın protokol_surum'u */
    IKA_OLAY_KOD_LAZER_RED_ARAC_HAREKETLI = 2, /* deger = en büyük |rpm| */
    IKA_OLAY_KOD_LAZER_RED_DENEME_BITTI = 3, /* deger = deneme sayısı */
    IKA_OLAY_KOD_LAZER_RED_HAZIRLA_YOK = 4, /* ATES geldi ama önce HAZIRLA gelmedi */
    IKA_OLAY_KOD_TARET_RED_LAZER_KILIDI = 5,
    IKA_OLAY_KOD_SURUS_RED_LAZER_KILIDI = 6,
    IKA_OLAY_KOD_PAKET_REDDEDILDI = 7, /* deger = mesaj tipi (sayaç zaten telemetride; bu yalnızca ilk red için) */
    IKA_OLAY_KOD_DURUM_DEGISTI = 8, /* deger = yeni durum (sistem_durumu veya guvenlik_durumu, kaynağa göre) */
    IKA_OLAY_KOD_ACIL_DUR_GIRILDI = 9, /* deger = acil_dur_nedeni bitleri */
    IKA_OLAY_KOD_SIFIRLAMA_REDDEDILDI = 10, /* deger = engel olan acil_dur_nedeni bitleri */
    IKA_OLAY_KOD_KOMUT_REDDEDILDI = 11, /* deger = mesaj tipi (durum izin vermiyor) */
    IKA_OLAY_KOD_VBAT_UYARI = 12, /* deger = mV */
    IKA_OLAY_KOD_KONTAKTOR_YAPISIK = 13,
    IKA_OLAY_KOD_KONTAKTOR_CEKMEDI = 14,
    IKA_OLAY_KOD_VBAT_OLCUM_HATASI = 15, /* deger = mV */
    IKA_OLAY_KOD_VESC_CEVAP_YOK = 16, /* deger = motor */
    IKA_OLAY_KOD_VESC_HATA_KODU = 17, /* deger = motor * 256 + mc_fault_code */
    IKA_OLAY_KOD_I2C_CIHAZ_YOK = 18, /* deger = I2C adresi */
    IKA_OLAY_KOD_I2C_HAT_KURTARILDI = 19,
    IKA_OLAY_KOD_DEVRILME = 20, /* deger = açı (derece) */
    IKA_OLAY_KOD_CARPMA = 21, /* deger = ivme (mg) */
    IKA_OLAY_KOD_SU_ALGILANDI = 22, /* deger = mV */
    IKA_OLAY_KOD_SICAKLIK_YUKSEK = 23, /* deger = 0,1 C */
    IKA_OLAY_KOD_TARET_EV_YOK = 24, /* konum komutu eve gitmeden geldi (deger = eksen) */
    IKA_OLAY_KOD_TARET_EV_BULUNAMADI = 25, /* deger = eksen */
    IKA_OLAY_KOD_ACILIS_RESET_NEDENI = 26, /* deger = esp_reset_reason() */
    IKA_OLAY_KOD_T3_ZAMAN_ASIMI = 27, /* KE: T3 heartbeat gelmiyor (deger = gecen ms) */
    IKA_OLAY_KOD_GE_ZAMAN_ASIMI = 28, /* KE: GUVENLIK_DURUM gelmiyor */
    IKA_OLAY_KOD_GE_DURUM_DEGISTI = 29, /* deger = guvenlik_durumu */
    IKA_OLAY_KOD_T3_CRC_HATA = 30, /* deger = toplam bozuk paket */
    IKA_OLAY_KOD_T3_KAYIP_PAKET = 31, /* deger = toplam kayip */
    IKA_OLAY_KOD_VESC_ENERJISIZ = 32, /* deger = motor (kontaktor acik, hata degil) */
    IKA_OLAY_KOD_I2C_ZAMAN_ASIMI = 33, /* deger = I2C adresi */
    IKA_OLAY_KOD_TARET_SINIR = 34, /* yazilim aci sinirina dayandi (deger = eksen) */
    IKA_OLAY_KOD_PDB_YOK = 35, /* PDB_OK = 0, yalnizca USB beslemesi */
    IKA_OLAY_KOD_LAZER_ACILDI = 36, /* deger = deneme sayisi */
    IKA_OLAY_KOD_LAZER_KAPANDI = 37, /* deger = 0 sure doldu, 1 kosul bozuldu */
    IKA_OLAY_KOD_ACILIS = 38, /* yazilim basladi */
} ika_olay_kod_t;
static inline bool ika_olay_kod_gecerli(uint8_t deger)
{
    switch (deger) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
    case 37:
    case 38:
        return true;
    default:
        return false;
    }
}

/* motor: VESC sırası (SC16IS752 #1 = M1,M2; #2 = M3,M4) */
typedef enum {
    IKA_MOTOR_SOL_ON = 0,
    IKA_MOTOR_SOL_ARKA = 1,
    IKA_MOTOR_SAG_ON = 2,
    IKA_MOTOR_SAG_ARKA = 3,
} ika_motor_t;
static inline bool ika_motor_gecerli(uint8_t deger)
{
    switch (deger) {
    case 0:
    case 1:
    case 2:
    case 3:
        return true;
    default:
        return false;
    }
}

/* ---------------------------------------------------------------------------
 * Bit alanları. MASKE dışındaki bitler her zaman 0 olmalı.
 * ------------------------------------------------------------------------- */

/* acil_dur_nedeni: u16, birden fazla bit aynı anda 1 olabilir */
#define IKA_ACIL_DUR_NEDENI_YKI_ESTOP (1u << 0) /* istasyondaki mantar buton */
#define IKA_ACIL_DUR_NEDENI_ARAC_ESTOP (1u << 1) /* araç üstündeki E-STOP (ESTOP_DURUM) */
#define IKA_ACIL_DUR_NEDENI_YKI_BAGLANTI_YOK (1u << 2)
#define IKA_ACIL_DUR_NEDENI_T3_BAGLANTI_YOK (1u << 3)
#define IKA_ACIL_DUR_NEDENI_KE_BAGLANTI_YOK (1u << 4)
#define IKA_ACIL_DUR_NEDENI_GE_BAGLANTI_YOK (1u << 5)
#define IKA_ACIL_DUR_NEDENI_VBAT_DUSUK (1u << 6)
#define IKA_ACIL_DUR_NEDENI_KONTAKTOR_HATASI (1u << 7)
#define IKA_ACIL_DUR_NEDENI_WATCHDOG_RESET (1u << 8)
#define IKA_ACIL_DUR_NEDENI_VESC_HATASI (1u << 9)
#define IKA_ACIL_DUR_NEDENI_ISTASYON_USB_YOK (1u << 10) /* PC istasyon ESP'sini göremiyor */
#define IKA_ACIL_DUR_NEDENI_YAZILIM (1u << 15)
#define IKA_ACIL_DUR_NEDENI_MASKE 0x87FFu

/* yuk_bayraklari: u8 */
#define IKA_YUK_BAYRAKLARI_FAR (1u << 0)
#define IKA_YUK_BAYRAKLARI_STOP (1u << 1) /* elle stop lambası (frenlemede ayrıca otomatik yanar) */
#define IKA_YUK_BAYRAKLARI_IKAZ (1u << 2)
#define IKA_YUK_BAYRAKLARI_BUZZER (1u << 3)
#define IKA_YUK_BAYRAKLARI_SINYAL_SAG (1u << 4) /* kontrol ESP IO3 */
#define IKA_YUK_BAYRAKLARI_SINYAL_SOL (1u << 5) /* kontrol ESP IO13 */
#define IKA_YUK_BAYRAKLARI_MASKE 0x003Fu

/* istasyon_butonlari: u16 (istasyon pin haritası: docs/donanim.md, sayılar VARSAYIM) */
#define IKA_ISTASYON_BUTONLARI_BTN1 (1u << 0)
#define IKA_ISTASYON_BUTONLARI_BTN2 (1u << 1)
#define IKA_ISTASYON_BUTONLARI_BTN3 (1u << 2)
#define IKA_ISTASYON_BUTONLARI_BTN4 (1u << 3)
#define IKA_ISTASYON_BUTONLARI_BTN5 (1u << 4)
#define IKA_ISTASYON_BUTONLARI_BTN6 (1u << 5)
#define IKA_ISTASYON_BUTONLARI_TETIK (1u << 6)
#define IKA_ISTASYON_BUTONLARI_KIRMIZI (1u << 7)
#define IKA_ISTASYON_BUTONLARI_TARET_SW (1u << 8)
#define IKA_ISTASYON_BUTONLARI_MASKE 0x01FFu

/* istasyon_anahtarlari: u8 */
#define IKA_ISTASYON_ANAHTARLARI_MOD_OTONOM (1u << 0) /* 0 = manuel, 1 = otonom */
#define IKA_ISTASYON_ANAHTARLARI_FAR (1u << 1)
#define IKA_ISTASYON_ANAHTARLARI_LAZER_KAPAK (1u << 2) /* kapaklı lazer anahtarı */
#define IKA_ISTASYON_ANAHTARLARI_MASKE 0x0007u

/* ---------------------------------------------------------------------------
 * Çerçeve: [tip u8][sira u16][veri][crc16 u16], hepsi little-endian.
 * ------------------------------------------------------------------------- */
#define IKA_CERCEVE_EK 5 /* tip + sira + crc */

/* Çözme sonucu. TS ve Python'daki hata adlarıyla aynı. */
typedef enum {
    IKA_COZ_TAMAM = 0,
    IKA_COZ_KISA,    /* 5 bayttan kısa */
    IKA_COZ_CRC,     /* CRC tutmuyor */
    IKA_COZ_TIP,     /* bilinmeyen veya beklenmeyen tip */
    IKA_COZ_UZUNLUK, /* uzunluk tipe uymuyor */
    IKA_COZ_ENUM,    /* enum alanında tanımsız değer */
    IKA_COZ_BIT      /* bit alanında tanımsız bit 1 */
} ika_coz_sonuc_t;

static inline const char *ika_coz_sonuc_adi(ika_coz_sonuc_t s)
{
    switch (s) {
    case IKA_COZ_TAMAM: return "TAMAM";
    case IKA_COZ_KISA: return "KISA";
    case IKA_COZ_CRC: return "CRC";
    case IKA_COZ_TIP: return "TIP";
    case IKA_COZ_UZUNLUK: return "UZUNLUK";
    case IKA_COZ_ENUM: return "ENUM";
    case IKA_COZ_BIT: return "BIT";
    }
    return "?";
}

/* Bayt yazma/okuma yardımcıları (little-endian). Yazanlar ilerlemiş işaretçiyi döndürür. */
static inline uint8_t *ika_ic_yaz_u8(uint8_t *p, uint8_t v) { p[0] = v; return p + 1; }
static inline uint8_t *ika_ic_yaz_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)(v >> 8);
    return p + 2;
}
static inline uint8_t *ika_ic_yaz_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)((v >> 8) & 0xFF);
    p[2] = (uint8_t)((v >> 16) & 0xFF);
    p[3] = (uint8_t)(v >> 24);
    return p + 4;
}
static inline uint8_t ika_ic_oku_u8(const uint8_t *p) { return p[0]; }
static inline uint16_t ika_ic_oku_u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}
static inline uint32_t ika_ic_oku_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* Başlığı (tip + sira) yazar, veri kısmının başını döndürür. */
static inline uint8_t *ika_ic_baslik_yaz(uint8_t *tampon, uint8_t tip, uint16_t sira)
{
    tampon[0] = tip;
    return ika_ic_yaz_u16(tampon + 1, sira);
}

/* Verinin arkasına CRC ekler, toplam çerçeve boyunu döndürür. */
static inline size_t ika_ic_crc_ekle(uint8_t *tampon, size_t veri_boyu)
{
    uint16_t crc = ika_crc16(tampon, 3 + veri_boyu);
    ika_ic_yaz_u16(tampon + 3 + veri_boyu, crc);
    return veri_boyu + IKA_CERCEVE_EK;
}

/* Paketin CRC'sini kontrol eder (paketin tipini bilmeden). */
static inline bool ika_ic_crc_dogru(const uint8_t *paket, size_t boy)
{
    return ika_crc16(paket, boy - 2) == ika_ic_oku_u16(paket + boy - 2);
}

/* ---------------------------------------------------------------------------
 * Mesajlar
 *   ika_X_paketle(): çerçeveyi yazar, boyunu döndürür. Tampon yetmezse veya
 *                    enum/bit alanı geçersizse 0 döndürür.
 *   ika_X_coz():     çerçeveyi denetler ve çözer. IKA_COZ_TAMAM değilse paket atılır.
 * ------------------------------------------------------------------------- */

/* HEARTBEAT (0x01): T3 -> Kontrol ESP canlılık sinyali. Gelmezse KE motorları durdurur.
 * Hatlar: T3_KE T3->KE (T3_KE_HEARTBEAT_MS) */
#define IKA_HEARTBEAT_TIP 0x01
#define IKA_HEARTBEAT_VERI_BOYU 8
typedef struct {
    uint16_t protokol_surum; /* PROTOKOL_SURUM; uyuşmazsa KE motor komutu 0 gönderir */
    uint8_t kaynak; /* enum dugum */
    uint8_t durum; /* enum sistem_durumu */
    uint32_t calisma_suresi_ms;
} ika_heartbeat_t;

static inline size_t ika_heartbeat_paketle(const ika_heartbeat_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_HEARTBEAT_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (!ika_dugum_gecerli(m->kaynak)) return 0;
    if (!ika_sistem_durumu_gecerli(m->durum)) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_HEARTBEAT_TIP, sira);
    p = ika_ic_yaz_u16(p, (uint16_t)m->protokol_surum);
    p = ika_ic_yaz_u8(p, (uint8_t)m->kaynak);
    p = ika_ic_yaz_u8(p, (uint8_t)m->durum);
    p = ika_ic_yaz_u32(p, (uint32_t)m->calisma_suresi_ms);
    return ika_ic_crc_ekle(tampon, IKA_HEARTBEAT_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_heartbeat_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_heartbeat_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_HEARTBEAT_TIP) return IKA_COZ_TIP;
    if (boy != IKA_HEARTBEAT_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->protokol_surum = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->kaynak = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->durum = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->calisma_suresi_ms = (uint32_t)ika_ic_oku_u32(p);
    p += 4;
    if (!ika_dugum_gecerli(m->kaynak)) return IKA_COZ_ENUM;
    if (!ika_sistem_durumu_gecerli(m->durum)) return IKA_COZ_ENUM;
    return IKA_COZ_TAMAM;
}

/* OLAY (0x02): Hata/uyarı/bilgi olayı. Kayıt (ORT-07) ve arayüzdeki olay listesi için. Kodlar enumlar.olay_kod'da.
 * Hatlar: T3_KE KE->T3 (olay), KE_GE GE->KE (olay), YKI_T3 T3->YKI (olay) */
#define IKA_OLAY_TIP 0x02
#define IKA_OLAY_VERI_BOYU 12
typedef struct {
    uint8_t kaynak; /* enum dugum */
    uint8_t seviye; /* enum olay_seviye */
    uint16_t kod; /* enumlar.olay_kod. Serbest u16: bilinmeyen kod paketi reddettirmez */
    int32_t deger;
    uint32_t zaman_ms; /* kaynağın açılıştan beri saati */
} ika_olay_t;

static inline size_t ika_olay_paketle(const ika_olay_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_OLAY_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (!ika_dugum_gecerli(m->kaynak)) return 0;
    if (!ika_olay_seviye_gecerli(m->seviye)) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_OLAY_TIP, sira);
    p = ika_ic_yaz_u8(p, (uint8_t)m->kaynak);
    p = ika_ic_yaz_u8(p, (uint8_t)m->seviye);
    p = ika_ic_yaz_u16(p, (uint16_t)m->kod);
    p = ika_ic_yaz_u32(p, (uint32_t)m->deger);
    p = ika_ic_yaz_u32(p, (uint32_t)m->zaman_ms);
    return ika_ic_crc_ekle(tampon, IKA_OLAY_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_olay_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_olay_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_OLAY_TIP) return IKA_COZ_TIP;
    if (boy != IKA_OLAY_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->kaynak = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->seviye = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->kod = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->deger = (int32_t)ika_ic_oku_u32(p);
    p += 4;
    m->zaman_ms = (uint32_t)ika_ic_oku_u32(p);
    p += 4;
    if (!ika_dugum_gecerli(m->kaynak)) return IKA_COZ_ENUM;
    if (!ika_olay_seviye_gecerli(m->seviye)) return IKA_COZ_ENUM;
    return IKA_COZ_TAMAM;
}

/* PING (0x03): Gecikme ölçümü (Wi-Fi/LTE geçiş kararı için). Alan PONG ile aynen geri döner.
 * Hatlar: YKI_T3 YKI->T3 (1000) */
#define IKA_PING_TIP 0x03
#define IKA_PING_VERI_BOYU 7
typedef struct {
    uint16_t protokol_surum;
    uint32_t yki_zaman_ms;
    uint8_t yol; /* enum baglanti_yolu */
} ika_ping_t;

static inline size_t ika_ping_paketle(const ika_ping_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_PING_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (!ika_baglanti_yolu_gecerli(m->yol)) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_PING_TIP, sira);
    p = ika_ic_yaz_u16(p, (uint16_t)m->protokol_surum);
    p = ika_ic_yaz_u32(p, (uint32_t)m->yki_zaman_ms);
    p = ika_ic_yaz_u8(p, (uint8_t)m->yol);
    return ika_ic_crc_ekle(tampon, IKA_PING_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_ping_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_ping_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_PING_TIP) return IKA_COZ_TIP;
    if (boy != IKA_PING_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->protokol_surum = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->yki_zaman_ms = (uint32_t)ika_ic_oku_u32(p);
    p += 4;
    m->yol = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    if (!ika_baglanti_yolu_gecerli(m->yol)) return IKA_COZ_ENUM;
    return IKA_COZ_TAMAM;
}

/* PONG (0x04): 
 * Hatlar: YKI_T3 T3->YKI (olay) */
#define IKA_PONG_TIP 0x04
#define IKA_PONG_VERI_BOYU 8
typedef struct {
    uint16_t protokol_surum; /* cevaplayanın kendi PROTOKOL_SURUM'u (PING'den kopyalanmaz) */
    uint32_t yki_zaman_ms; /* PING'den aynen kopyalanır */
    uint8_t cevaplayan; /* enum dugum */
    uint8_t yol; /* enum baglanti_yolu */
} ika_pong_t;

static inline size_t ika_pong_paketle(const ika_pong_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_PONG_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (!ika_dugum_gecerli(m->cevaplayan)) return 0;
    if (!ika_baglanti_yolu_gecerli(m->yol)) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_PONG_TIP, sira);
    p = ika_ic_yaz_u16(p, (uint16_t)m->protokol_surum);
    p = ika_ic_yaz_u32(p, (uint32_t)m->yki_zaman_ms);
    p = ika_ic_yaz_u8(p, (uint8_t)m->cevaplayan);
    p = ika_ic_yaz_u8(p, (uint8_t)m->yol);
    return ika_ic_crc_ekle(tampon, IKA_PONG_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_pong_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_pong_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_PONG_TIP) return IKA_COZ_TIP;
    if (boy != IKA_PONG_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->protokol_surum = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->yki_zaman_ms = (uint32_t)ika_ic_oku_u32(p);
    p += 4;
    m->cevaplayan = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->yol = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    if (!ika_dugum_gecerli(m->cevaplayan)) return IKA_COZ_ENUM;
    if (!ika_baglanti_yolu_gecerli(m->yol)) return IKA_COZ_ENUM;
    return IKA_COZ_TAMAM;
}

/* YKI_SURUS (0x10): Operatörün sürüş komutu. Aynı zamanda YKİ -> T3 heartbeat'idir: gelmezse T3 sıfır hız gönderir.
 * Hatlar: YKI_T3 YKI->T3 (YKI_SURUS_PERIYOT_MS) */
#define IKA_YKI_SURUS_TIP 0x10
#define IKA_YKI_SURUS_VERI_BOYU 13
typedef struct {
    int16_t dogrusal_hiz; /* [mm/s] */
    int16_t acisal_hiz; /* [mrad/s] pozitif = sola dönüş */
    uint8_t hiz_siniri; /* [%] istasyon POT1, 0-100 */
    uint8_t acil_dur; /* 1 = istasyon E-STOP basılı veya istasyon USB kopuk (YKI_GUVENLIK ile aynı anlam) */
    uint16_t neden; /* bit alanı acil_dur_nedeni */
    uint8_t yol; /* enum baglanti_yolu */
    uint32_t yki_zaman_ms;
} ika_yki_surus_t;

static inline size_t ika_yki_surus_paketle(const ika_yki_surus_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_YKI_SURUS_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (m->neden & ~IKA_ACIL_DUR_NEDENI_MASKE) return 0;
    if (!ika_baglanti_yolu_gecerli(m->yol)) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_YKI_SURUS_TIP, sira);
    p = ika_ic_yaz_u16(p, (uint16_t)m->dogrusal_hiz);
    p = ika_ic_yaz_u16(p, (uint16_t)m->acisal_hiz);
    p = ika_ic_yaz_u8(p, (uint8_t)m->hiz_siniri);
    p = ika_ic_yaz_u8(p, (uint8_t)m->acil_dur);
    p = ika_ic_yaz_u16(p, (uint16_t)m->neden);
    p = ika_ic_yaz_u8(p, (uint8_t)m->yol);
    p = ika_ic_yaz_u32(p, (uint32_t)m->yki_zaman_ms);
    return ika_ic_crc_ekle(tampon, IKA_YKI_SURUS_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_yki_surus_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_yki_surus_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_YKI_SURUS_TIP) return IKA_COZ_TIP;
    if (boy != IKA_YKI_SURUS_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->dogrusal_hiz = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->acisal_hiz = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->hiz_siniri = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->acil_dur = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->neden = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->yol = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->yki_zaman_ms = (uint32_t)ika_ic_oku_u32(p);
    p += 4;
    if (m->neden & ~IKA_ACIL_DUR_NEDENI_MASKE) return IKA_COZ_BIT;
    if (!ika_baglanti_yolu_gecerli(m->yol)) return IKA_COZ_ENUM;
    return IKA_COZ_TAMAM;
}

/* YKI_GUVENLIK (0x11): YKİ'den güvenlik ESP'sine heartbeat + E-STOP. Yol: YKİ -> T3 -> KE -> GE (karar 25.12.2026). T3 ve KE aynen aktarır, kendileri üretmez. Gelmezse GE ONAY'ı keser.
 * Hatlar: YKI_T3 YKI->T3 (YKI_GE_PERIYOT_MS), T3_KE T3->KE (YKI_GE_PERIYOT_MS), KE_GE KE->GE (YKI_GE_PERIYOT_MS) */
#define IKA_YKI_GUVENLIK_TIP 0x11
#define IKA_YKI_GUVENLIK_VERI_BOYU 8
typedef struct {
    uint8_t acil_dur; /* 1 = istasyon E-STOP basılı veya istasyon USB kopuk */
    uint16_t neden; /* bit alanı acil_dur_nedeni */
    uint8_t yol; /* enum baglanti_yolu */
    uint32_t yki_zaman_ms;
} ika_yki_guvenlik_t;

static inline size_t ika_yki_guvenlik_paketle(const ika_yki_guvenlik_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_YKI_GUVENLIK_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (m->neden & ~IKA_ACIL_DUR_NEDENI_MASKE) return 0;
    if (!ika_baglanti_yolu_gecerli(m->yol)) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_YKI_GUVENLIK_TIP, sira);
    p = ika_ic_yaz_u8(p, (uint8_t)m->acil_dur);
    p = ika_ic_yaz_u16(p, (uint16_t)m->neden);
    p = ika_ic_yaz_u8(p, (uint8_t)m->yol);
    p = ika_ic_yaz_u32(p, (uint32_t)m->yki_zaman_ms);
    return ika_ic_crc_ekle(tampon, IKA_YKI_GUVENLIK_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_yki_guvenlik_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_yki_guvenlik_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_YKI_GUVENLIK_TIP) return IKA_COZ_TIP;
    if (boy != IKA_YKI_GUVENLIK_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->acil_dur = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->neden = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->yol = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->yki_zaman_ms = (uint32_t)ika_ic_oku_u32(p);
    p += 4;
    if (m->neden & ~IKA_ACIL_DUR_NEDENI_MASKE) return IKA_COZ_BIT;
    if (!ika_baglanti_yolu_gecerli(m->yol)) return IKA_COZ_ENUM;
    return IKA_COZ_TAMAM;
}

/* ACIL_DUR_SIFIRLA (0x12): Operatörün elle sıfırlama isteği. Yalnızca E-STOP bırakılmış ve bütün heartbeat'ler geliyorsa kabul edilir.
 * Hatlar: YKI_T3 YKI->T3 (olay), T3_KE T3->KE (olay), KE_GE KE->GE (olay) */
#define IKA_ACIL_DUR_SIFIRLA_TIP 0x12
#define IKA_ACIL_DUR_SIFIRLA_VERI_BOYU 2
typedef struct {
    uint16_t kod; /* ACIL_DUR_SIFIRLA_KODU olmalı */
} ika_acil_dur_sifirla_t;

static inline size_t ika_acil_dur_sifirla_paketle(const ika_acil_dur_sifirla_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_ACIL_DUR_SIFIRLA_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_ACIL_DUR_SIFIRLA_TIP, sira);
    p = ika_ic_yaz_u16(p, (uint16_t)m->kod);
    return ika_ic_crc_ekle(tampon, IKA_ACIL_DUR_SIFIRLA_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_acil_dur_sifirla_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_acil_dur_sifirla_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_ACIL_DUR_SIFIRLA_TIP) return IKA_COZ_TIP;
    if (boy != IKA_ACIL_DUR_SIFIRLA_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->kod = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    return IKA_COZ_TAMAM;
}

/* MOD_KOMUT (0x13): 
 * Hatlar: YKI_T3 YKI->T3 (olay), T3_KE T3->KE (olay) */
#define IKA_MOD_KOMUT_TIP 0x13
#define IKA_MOD_KOMUT_VERI_BOYU 1
typedef struct {
    uint8_t istek; /* enum mod_istek */
} ika_mod_komut_t;

static inline size_t ika_mod_komut_paketle(const ika_mod_komut_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_MOD_KOMUT_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (!ika_mod_istek_gecerli(m->istek)) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_MOD_KOMUT_TIP, sira);
    p = ika_ic_yaz_u8(p, (uint8_t)m->istek);
    return ika_ic_crc_ekle(tampon, IKA_MOD_KOMUT_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_mod_komut_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_mod_komut_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_MOD_KOMUT_TIP) return IKA_COZ_TIP;
    if (boy != IKA_MOD_KOMUT_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->istek = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    if (!ika_mod_istek_gecerli(m->istek)) return IKA_COZ_ENUM;
    return IKA_COZ_TAMAM;
}

/* YUK_KOMUT (0x14): Far, stop, ikaz, buzzer, sağ ve sol sinyal lambaları. Lazer ayrı mesajdadır. Kayıp ihtimaline karşı 1 s'de bir tekrar edilir.
 * Hatlar: YKI_T3 YKI->T3 (1000), T3_KE T3->KE (1000) */
#define IKA_YUK_KOMUT_TIP 0x14
#define IKA_YUK_KOMUT_VERI_BOYU 1
typedef struct {
    uint8_t yukler; /* bit alanı yuk_bayraklari */
} ika_yuk_komut_t;

static inline size_t ika_yuk_komut_paketle(const ika_yuk_komut_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_YUK_KOMUT_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (m->yukler & ~IKA_YUK_BAYRAKLARI_MASKE) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_YUK_KOMUT_TIP, sira);
    p = ika_ic_yaz_u8(p, (uint8_t)m->yukler);
    return ika_ic_crc_ekle(tampon, IKA_YUK_KOMUT_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_yuk_komut_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_yuk_komut_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_YUK_KOMUT_TIP) return IKA_COZ_TIP;
    if (boy != IKA_YUK_KOMUT_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->yukler = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    if (m->yukler & ~IKA_YUK_BAYRAKLARI_MASKE) return IKA_COZ_BIT;
    return IKA_COZ_TAMAM;
}

/* TARET_KOMUT (0x15): Taret yatay/dikey. Lazer HAZIRLA veya ATES adımındayken KE reddeder (lazer kilidi).
 * Hatlar: YKI_T3 YKI->T3 (TARET_PERIYOT_MS), T3_KE T3->KE (TARET_PERIYOT_MS) */
#define IKA_TARET_KOMUT_TIP 0x15
#define IKA_TARET_KOMUT_VERI_BOYU 6
typedef struct {
    uint8_t cikis; /* enum taret_cikis */
    uint8_t kontrol; /* enum taret_kontrol */
    int16_t yatay; /* [cdeg veya cdeg/s] */
    int16_t dikey; /* [cdeg veya cdeg/s] */
} ika_taret_komut_t;

static inline size_t ika_taret_komut_paketle(const ika_taret_komut_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_TARET_KOMUT_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (!ika_taret_cikis_gecerli(m->cikis)) return 0;
    if (!ika_taret_kontrol_gecerli(m->kontrol)) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_TARET_KOMUT_TIP, sira);
    p = ika_ic_yaz_u8(p, (uint8_t)m->cikis);
    p = ika_ic_yaz_u8(p, (uint8_t)m->kontrol);
    p = ika_ic_yaz_u16(p, (uint16_t)m->yatay);
    p = ika_ic_yaz_u16(p, (uint16_t)m->dikey);
    return ika_ic_crc_ekle(tampon, IKA_TARET_KOMUT_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_taret_komut_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_taret_komut_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_TARET_KOMUT_TIP) return IKA_COZ_TIP;
    if (boy != IKA_TARET_KOMUT_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->cikis = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->kontrol = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->yatay = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->dikey = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    if (!ika_taret_cikis_gecerli(m->cikis)) return IKA_COZ_ENUM;
    if (!ika_taret_kontrol_gecerli(m->kontrol)) return IKA_COZ_ENUM;
    return IKA_COZ_TAMAM;
}

/* TARET_EVE_GIT (0x16): Step eksenleri ev anahtarlarına göre sıfırlanır.
 * Hatlar: YKI_T3 YKI->T3 (olay), T3_KE T3->KE (olay) */
#define IKA_TARET_EVE_GIT_TIP 0x16
#define IKA_TARET_EVE_GIT_VERI_BOYU 1
typedef struct {
    uint8_t eksen_maskesi; /* bit0 yatay, bit1 dikey */
} ika_taret_eve_git_t;

static inline size_t ika_taret_eve_git_paketle(const ika_taret_eve_git_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_TARET_EVE_GIT_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_TARET_EVE_GIT_TIP, sira);
    p = ika_ic_yaz_u8(p, (uint8_t)m->eksen_maskesi);
    return ika_ic_crc_ekle(tampon, IKA_TARET_EVE_GIT_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_taret_eve_git_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_taret_eve_git_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_TARET_EVE_GIT_TIP) return IKA_COZ_TIP;
    if (boy != IKA_TARET_EVE_GIT_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->eksen_maskesi = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    return IKA_COZ_TAMAM;
}

/* LAZER_KOMUT (0x17): İki adımlı atış. KE yalnızca araç durmuşsa (tüm |rpm| <= ARAC_DURDU_RPM_ESIGI) ATES'i kabul eder.
 * Hatlar: YKI_T3 YKI->T3 (olay), T3_KE T3->KE (olay) */
#define IKA_LAZER_KOMUT_TIP 0x17
#define IKA_LAZER_KOMUT_VERI_BOYU 3
typedef struct {
    uint8_t adim; /* enum lazer_adim */
    uint16_t sure_ms; /* ATES için. KE gerçek süreyi şöyle alır: sure_ms'i LAZER_MIN_SURE_MS..LAZER_MAX_SURE_MS aralığına kırpar */
} ika_lazer_komut_t;

static inline size_t ika_lazer_komut_paketle(const ika_lazer_komut_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_LAZER_KOMUT_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (!ika_lazer_adim_gecerli(m->adim)) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_LAZER_KOMUT_TIP, sira);
    p = ika_ic_yaz_u8(p, (uint8_t)m->adim);
    p = ika_ic_yaz_u16(p, (uint16_t)m->sure_ms);
    return ika_ic_crc_ekle(tampon, IKA_LAZER_KOMUT_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_lazer_komut_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_lazer_komut_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_LAZER_KOMUT_TIP) return IKA_COZ_TIP;
    if (boy != IKA_LAZER_KOMUT_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->adim = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->sure_ms = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    if (!ika_lazer_adim_gecerli(m->adim)) return IKA_COZ_ENUM;
    return IKA_COZ_TAMAM;
}

/* KOSU_KOMUT (0x18): Kayıt başlat/durdur, pas hakkı, otonom başlat/durdur. T3'te işlenir.
 * Hatlar: YKI_T3 YKI->T3 (olay) */
#define IKA_KOSU_KOMUT_TIP 0x18
#define IKA_KOSU_KOMUT_VERI_BOYU 3
typedef struct {
    uint8_t islem; /* enum kosu_islem */
    uint16_t deger; /* ör. pas hakkı için aşama no */
} ika_kosu_komut_t;

static inline size_t ika_kosu_komut_paketle(const ika_kosu_komut_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_KOSU_KOMUT_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (!ika_kosu_islem_gecerli(m->islem)) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_KOSU_KOMUT_TIP, sira);
    p = ika_ic_yaz_u8(p, (uint8_t)m->islem);
    p = ika_ic_yaz_u16(p, (uint16_t)m->deger);
    return ika_ic_crc_ekle(tampon, IKA_KOSU_KOMUT_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_kosu_komut_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_kosu_komut_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_KOSU_KOMUT_TIP) return IKA_COZ_TIP;
    if (boy != IKA_KOSU_KOMUT_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->islem = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->deger = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    if (!ika_kosu_islem_gecerli(m->islem)) return IKA_COZ_ENUM;
    return IKA_COZ_TAMAM;
}

/* SURUS_KOMUT (0x20): T3'ün KE'ye ilettiği son hız komutu (manuelde YKİ'den, otonomda planlayıcıdan). KE ayrıca HIZ_SINIRI_MM_S ile sınırlar ve rampalar.
 * Hatlar: T3_KE T3->KE (50) */
#define IKA_SURUS_KOMUT_TIP 0x20
#define IKA_SURUS_KOMUT_VERI_BOYU 5
typedef struct {
    int16_t dogrusal_hiz; /* [mm/s] */
    int16_t acisal_hiz; /* [mrad/s] */
    uint8_t hiz_siniri; /* [%] */
} ika_surus_komut_t;

static inline size_t ika_surus_komut_paketle(const ika_surus_komut_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_SURUS_KOMUT_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_SURUS_KOMUT_TIP, sira);
    p = ika_ic_yaz_u16(p, (uint16_t)m->dogrusal_hiz);
    p = ika_ic_yaz_u16(p, (uint16_t)m->acisal_hiz);
    p = ika_ic_yaz_u8(p, (uint8_t)m->hiz_siniri);
    return ika_ic_crc_ekle(tampon, IKA_SURUS_KOMUT_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_surus_komut_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_surus_komut_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_SURUS_KOMUT_TIP) return IKA_COZ_TIP;
    if (boy != IKA_SURUS_KOMUT_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->dogrusal_hiz = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->acisal_hiz = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->hiz_siniri = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    return IKA_COZ_TAMAM;
}

/* KONTROL_DURUM (0x30): KE -> GE. Aynı zamanda KE heartbeat'idir.
 * Hatlar: KE_GE KE->GE (KE_GE_PERIYOT_MS) */
#define IKA_KONTROL_DURUM_TIP 0x30
#define IKA_KONTROL_DURUM_VERI_BOYU 9
typedef struct {
    uint16_t protokol_surum; /* uyuşmazsa GE ONAY vermez */
    uint8_t durum; /* enum sistem_durumu */
    uint8_t t3_baglanti; /* 1 = T3 heartbeat geliyor */
    uint8_t arac_hareketli; /* 1 = herhangi bir |rpm| eşik üstünde */
    uint8_t fren_istek;
    uint8_t lazer_acik;
    uint16_t hata_kodu; /* KE'nin kendi acil durdurma nedenleri (acil_dur_nedeni bitleri). 0 değilse GE ACIL_DUR'a geçer */
} ika_kontrol_durum_t;

static inline size_t ika_kontrol_durum_paketle(const ika_kontrol_durum_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_KONTROL_DURUM_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (!ika_sistem_durumu_gecerli(m->durum)) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_KONTROL_DURUM_TIP, sira);
    p = ika_ic_yaz_u16(p, (uint16_t)m->protokol_surum);
    p = ika_ic_yaz_u8(p, (uint8_t)m->durum);
    p = ika_ic_yaz_u8(p, (uint8_t)m->t3_baglanti);
    p = ika_ic_yaz_u8(p, (uint8_t)m->arac_hareketli);
    p = ika_ic_yaz_u8(p, (uint8_t)m->fren_istek);
    p = ika_ic_yaz_u8(p, (uint8_t)m->lazer_acik);
    p = ika_ic_yaz_u16(p, (uint16_t)m->hata_kodu);
    return ika_ic_crc_ekle(tampon, IKA_KONTROL_DURUM_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_kontrol_durum_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_kontrol_durum_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_KONTROL_DURUM_TIP) return IKA_COZ_TIP;
    if (boy != IKA_KONTROL_DURUM_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->protokol_surum = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->durum = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->t3_baglanti = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->arac_hareketli = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->fren_istek = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->lazer_acik = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->hata_kodu = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    if (!ika_sistem_durumu_gecerli(m->durum)) return IKA_COZ_ENUM;
    return IKA_COZ_TAMAM;
}

/* GUVENLIK_DURUM (0x31): Güvenlik ESP'sinin durumu. GE -> KE heartbeat'idir. KE bunu T3'e, T3 YKİ'ye iletir (GE'nin ağ bağlantısı yok).
 * Hatlar: KE_GE GE->KE (KE_GE_PERIYOT_MS), T3_KE KE->T3 (100), YKI_T3 T3->YKI (100) */
#define IKA_GUVENLIK_DURUM_TIP 0x31
#define IKA_GUVENLIK_DURUM_VERI_BOYU 15
typedef struct {
    uint8_t durum; /* enum guvenlik_durumu */
    uint16_t neden; /* bit alanı acil_dur_nedeni */
    uint8_t onay; /* ONAY_ESP çıkışı */
    uint8_t kontaktor_fb; /* KONT_FB okuması, 1 = kapalı */
    uint8_t fren_izin;
    uint8_t on_sarj;
    uint8_t estop_basili; /* ESTOP_DURUM, 1 = basılı veya kablo kopuk */
    uint16_t vbat_mv; /* [mV] */
    uint16_t yki_son_ms; /* [ms] son YKI_GUVENLIK paketinden beri geçen süre (65535 = hiç) */
    uint8_t reset_nedeni; /* esp_reset_reason() değeri */
    uint16_t reddedilen_paket; /* GE'nin açılıştan beri reddettiği paket sayısı (bütün hatlar) */
} ika_guvenlik_durum_t;

static inline size_t ika_guvenlik_durum_paketle(const ika_guvenlik_durum_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_GUVENLIK_DURUM_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (!ika_guvenlik_durumu_gecerli(m->durum)) return 0;
    if (m->neden & ~IKA_ACIL_DUR_NEDENI_MASKE) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_GUVENLIK_DURUM_TIP, sira);
    p = ika_ic_yaz_u8(p, (uint8_t)m->durum);
    p = ika_ic_yaz_u16(p, (uint16_t)m->neden);
    p = ika_ic_yaz_u8(p, (uint8_t)m->onay);
    p = ika_ic_yaz_u8(p, (uint8_t)m->kontaktor_fb);
    p = ika_ic_yaz_u8(p, (uint8_t)m->fren_izin);
    p = ika_ic_yaz_u8(p, (uint8_t)m->on_sarj);
    p = ika_ic_yaz_u8(p, (uint8_t)m->estop_basili);
    p = ika_ic_yaz_u16(p, (uint16_t)m->vbat_mv);
    p = ika_ic_yaz_u16(p, (uint16_t)m->yki_son_ms);
    p = ika_ic_yaz_u8(p, (uint8_t)m->reset_nedeni);
    p = ika_ic_yaz_u16(p, (uint16_t)m->reddedilen_paket);
    return ika_ic_crc_ekle(tampon, IKA_GUVENLIK_DURUM_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_guvenlik_durum_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_guvenlik_durum_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_GUVENLIK_DURUM_TIP) return IKA_COZ_TIP;
    if (boy != IKA_GUVENLIK_DURUM_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->durum = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->neden = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->onay = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->kontaktor_fb = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->fren_izin = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->on_sarj = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->estop_basili = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->vbat_mv = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->yki_son_ms = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->reset_nedeni = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->reddedilen_paket = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    if (!ika_guvenlik_durumu_gecerli(m->durum)) return IKA_COZ_ENUM;
    if (m->neden & ~IKA_ACIL_DUR_NEDENI_MASKE) return IKA_COZ_BIT;
    return IKA_COZ_TAMAM;
}

/* VESC_TELEMETRI (0x40): Her motor için ayrı mesaj, motor başına 10 Hz. VESC COMM_GET_VALUES'tan çevrilir.
 * Hatlar: T3_KE KE->T3 (100), YKI_T3 T3->YKI (100) */
#define IKA_VESC_TELEMETRI_TIP 0x40
#define IKA_VESC_TELEMETRI_VERI_BOYU 23
typedef struct {
    uint8_t motor; /* enum motor */
    uint8_t baglanti; /* 1 = VESC cevap veriyor */
    int32_t rpm; /* [rpm] mekanik rpm (ERPM / kutup çifti, VARSAYIM: kutup çifti sayısı motordan alınacak) */
    int16_t akim_motor; /* [0.01 A] */
    int16_t akim_giris; /* [0.01 A] */
    uint16_t gerilim_giris; /* [0.01 V] */
    int16_t sicaklik_fet; /* [0.1 C] */
    int16_t sicaklik_motor; /* [0.1 C] */
    int16_t duty; /* [0.1 %] */
    int32_t takometre; /* VESC tachometer (odometri için) */
    uint8_t hata; /* VESC mc_fault_code */
} ika_vesc_telemetri_t;

static inline size_t ika_vesc_telemetri_paketle(const ika_vesc_telemetri_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_VESC_TELEMETRI_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (!ika_motor_gecerli(m->motor)) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_VESC_TELEMETRI_TIP, sira);
    p = ika_ic_yaz_u8(p, (uint8_t)m->motor);
    p = ika_ic_yaz_u8(p, (uint8_t)m->baglanti);
    p = ika_ic_yaz_u32(p, (uint32_t)m->rpm);
    p = ika_ic_yaz_u16(p, (uint16_t)m->akim_motor);
    p = ika_ic_yaz_u16(p, (uint16_t)m->akim_giris);
    p = ika_ic_yaz_u16(p, (uint16_t)m->gerilim_giris);
    p = ika_ic_yaz_u16(p, (uint16_t)m->sicaklik_fet);
    p = ika_ic_yaz_u16(p, (uint16_t)m->sicaklik_motor);
    p = ika_ic_yaz_u16(p, (uint16_t)m->duty);
    p = ika_ic_yaz_u32(p, (uint32_t)m->takometre);
    p = ika_ic_yaz_u8(p, (uint8_t)m->hata);
    return ika_ic_crc_ekle(tampon, IKA_VESC_TELEMETRI_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_vesc_telemetri_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_vesc_telemetri_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_VESC_TELEMETRI_TIP) return IKA_COZ_TIP;
    if (boy != IKA_VESC_TELEMETRI_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->motor = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->baglanti = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->rpm = (int32_t)ika_ic_oku_u32(p);
    p += 4;
    m->akim_motor = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->akim_giris = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->gerilim_giris = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->sicaklik_fet = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->sicaklik_motor = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->duty = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->takometre = (int32_t)ika_ic_oku_u32(p);
    p += 4;
    m->hata = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    if (!ika_motor_gecerli(m->motor)) return IKA_COZ_ENUM;
    return IKA_COZ_TAMAM;
}

/* IKART_DURUM (0x41): Kontrol ESP'nin genel durumu, 10 Hz. KE -> T3 yönünde heartbeat yerine de geçer.
 * Hatlar: T3_KE KE->T3 (100), YKI_T3 T3->YKI (100) */
#define IKA_IKART_DURUM_TIP 0x41
#define IKA_IKART_DURUM_VERI_BOYU 31
typedef struct {
    uint8_t durum; /* enum sistem_durumu */
    uint16_t neden; /* bit alanı acil_dur_nedeni */
    uint8_t pdb_ok;
    uint16_t v12_mv; /* [mV] */
    uint16_t vsys_mv; /* [mV] ADS1115 AIN3 (VSYS/2) */
    uint8_t yukler; /* bit alanı yuk_bayraklari gerçek çıkış durumu */
    uint8_t lazer_acik;
    uint8_t lazer_deneme;
    uint8_t fren_istek;
    uint8_t step_istek;
    int16_t taret_yatay; /* [cdeg] */
    int16_t taret_dikey; /* [cdeg] */
    uint8_t taret_ev_tamam; /* bit0 yatay, bit1 dikey */
    int16_t sicaklik_kart; /* [0.1 C] LM75BD */
    int16_t sicaklik_ntc1; /* [0.1 C] */
    int16_t sicaklik_ntc2; /* [0.1 C] */
    uint8_t su_algilandi;
    uint16_t t3_kayip_paket;
    uint16_t reddedilen_paket; /* KE'nin açılıştan beri reddettiği paket sayısı (bütün hatlar) */
    uint16_t hata_kodu;
} ika_ikart_durum_t;

static inline size_t ika_ikart_durum_paketle(const ika_ikart_durum_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_IKART_DURUM_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (!ika_sistem_durumu_gecerli(m->durum)) return 0;
    if (m->neden & ~IKA_ACIL_DUR_NEDENI_MASKE) return 0;
    if (m->yukler & ~IKA_YUK_BAYRAKLARI_MASKE) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_IKART_DURUM_TIP, sira);
    p = ika_ic_yaz_u8(p, (uint8_t)m->durum);
    p = ika_ic_yaz_u16(p, (uint16_t)m->neden);
    p = ika_ic_yaz_u8(p, (uint8_t)m->pdb_ok);
    p = ika_ic_yaz_u16(p, (uint16_t)m->v12_mv);
    p = ika_ic_yaz_u16(p, (uint16_t)m->vsys_mv);
    p = ika_ic_yaz_u8(p, (uint8_t)m->yukler);
    p = ika_ic_yaz_u8(p, (uint8_t)m->lazer_acik);
    p = ika_ic_yaz_u8(p, (uint8_t)m->lazer_deneme);
    p = ika_ic_yaz_u8(p, (uint8_t)m->fren_istek);
    p = ika_ic_yaz_u8(p, (uint8_t)m->step_istek);
    p = ika_ic_yaz_u16(p, (uint16_t)m->taret_yatay);
    p = ika_ic_yaz_u16(p, (uint16_t)m->taret_dikey);
    p = ika_ic_yaz_u8(p, (uint8_t)m->taret_ev_tamam);
    p = ika_ic_yaz_u16(p, (uint16_t)m->sicaklik_kart);
    p = ika_ic_yaz_u16(p, (uint16_t)m->sicaklik_ntc1);
    p = ika_ic_yaz_u16(p, (uint16_t)m->sicaklik_ntc2);
    p = ika_ic_yaz_u8(p, (uint8_t)m->su_algilandi);
    p = ika_ic_yaz_u16(p, (uint16_t)m->t3_kayip_paket);
    p = ika_ic_yaz_u16(p, (uint16_t)m->reddedilen_paket);
    p = ika_ic_yaz_u16(p, (uint16_t)m->hata_kodu);
    return ika_ic_crc_ekle(tampon, IKA_IKART_DURUM_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_ikart_durum_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_ikart_durum_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_IKART_DURUM_TIP) return IKA_COZ_TIP;
    if (boy != IKA_IKART_DURUM_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->durum = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->neden = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->pdb_ok = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->v12_mv = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->vsys_mv = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->yukler = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->lazer_acik = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->lazer_deneme = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->fren_istek = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->step_istek = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->taret_yatay = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->taret_dikey = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->taret_ev_tamam = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->sicaklik_kart = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->sicaklik_ntc1 = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->sicaklik_ntc2 = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->su_algilandi = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->t3_kayip_paket = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->reddedilen_paket = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->hata_kodu = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    if (!ika_sistem_durumu_gecerli(m->durum)) return IKA_COZ_ENUM;
    if (m->neden & ~IKA_ACIL_DUR_NEDENI_MASKE) return IKA_COZ_BIT;
    if (m->yukler & ~IKA_YUK_BAYRAKLARI_MASKE) return IKA_COZ_BIT;
    return IKA_COZ_TAMAM;
}

/* GUC_TELEMETRI (0x42): PDB üzerindeki INA238 (J17 üzerinden KE'nin I2C hattında), 5 Hz.
 * Hatlar: T3_KE KE->T3 (200), YKI_T3 T3->YKI (200) */
#define IKA_GUC_TELEMETRI_TIP 0x42
#define IKA_GUC_TELEMETRI_VERI_BOYU 10
typedef struct {
    uint16_t gerilim; /* [0.01 V] */
    int16_t akim; /* [0.1 A] */
    uint16_t guc; /* [W] */
    uint32_t tuketilen_mah; /* [mAh] */
} ika_guc_telemetri_t;

static inline size_t ika_guc_telemetri_paketle(const ika_guc_telemetri_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_GUC_TELEMETRI_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_GUC_TELEMETRI_TIP, sira);
    p = ika_ic_yaz_u16(p, (uint16_t)m->gerilim);
    p = ika_ic_yaz_u16(p, (uint16_t)m->akim);
    p = ika_ic_yaz_u16(p, (uint16_t)m->guc);
    p = ika_ic_yaz_u32(p, (uint32_t)m->tuketilen_mah);
    return ika_ic_crc_ekle(tampon, IKA_GUC_TELEMETRI_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_guc_telemetri_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_guc_telemetri_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_GUC_TELEMETRI_TIP) return IKA_COZ_TIP;
    if (boy != IKA_GUC_TELEMETRI_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->gerilim = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->akim = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->guc = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->tuketilen_mah = (uint32_t)ika_ic_oku_u32(p);
    p += 4;
    return IKA_COZ_TAMAM;
}

/* IKART_IMU (0x43): ikart üzerindeki MPU-6050. Ana IMU T3'tedir; bu yedek/kutu titreşimi için.
 * Hatlar: T3_KE KE->T3 (50), YKI_T3 T3->YKI (200) */
#define IKA_IKART_IMU_TIP 0x43
#define IKA_IKART_IMU_VERI_BOYU 12
typedef struct {
    int16_t ivme_x; /* [mg] */
    int16_t ivme_y; /* [mg] */
    int16_t ivme_z; /* [mg] */
    int16_t gyro_x; /* [0.1 deg/s] */
    int16_t gyro_y; /* [0.1 deg/s] */
    int16_t gyro_z; /* [0.1 deg/s] */
} ika_ikart_imu_t;

static inline size_t ika_ikart_imu_paketle(const ika_ikart_imu_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_IKART_IMU_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_IKART_IMU_TIP, sira);
    p = ika_ic_yaz_u16(p, (uint16_t)m->ivme_x);
    p = ika_ic_yaz_u16(p, (uint16_t)m->ivme_y);
    p = ika_ic_yaz_u16(p, (uint16_t)m->ivme_z);
    p = ika_ic_yaz_u16(p, (uint16_t)m->gyro_x);
    p = ika_ic_yaz_u16(p, (uint16_t)m->gyro_y);
    p = ika_ic_yaz_u16(p, (uint16_t)m->gyro_z);
    return ika_ic_crc_ekle(tampon, IKA_IKART_IMU_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_ikart_imu_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_ikart_imu_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_IKART_IMU_TIP) return IKA_COZ_TIP;
    if (boy != IKA_IKART_IMU_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->ivme_x = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->ivme_y = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->ivme_z = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->gyro_x = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->gyro_y = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->gyro_z = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    return IKA_COZ_TAMAM;
}

/* T3_DURUM (0x50): 
 * Hatlar: YKI_T3 T3->YKI (1000) */
#define IKA_T3_DURUM_TIP 0x50
#define IKA_T3_DURUM_VERI_BOYU 12
typedef struct {
    uint8_t durum; /* enum sistem_durumu */
    int16_t cpu_sicaklik; /* [0.1 C] */
    uint8_t disk_doluluk; /* [%] */
    uint8_t kayit_aktif;
    uint16_t kosu_suresi_s; /* [s] 15 dk koşu sayacı */
    uint8_t otonom_asama; /* 0 = yok; aşama listesi T3'te tanımlanacak */
    uint8_t ikart_baglanti;
    uint8_t yki_kayip_yuzde; /* [%] */
    uint16_t reddedilen_paket; /* T3'ün açılıştan beri reddettiği paket sayısı (bütün hatlar) */
} ika_t3_durum_t;

static inline size_t ika_t3_durum_paketle(const ika_t3_durum_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_T3_DURUM_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (!ika_sistem_durumu_gecerli(m->durum)) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_T3_DURUM_TIP, sira);
    p = ika_ic_yaz_u8(p, (uint8_t)m->durum);
    p = ika_ic_yaz_u16(p, (uint16_t)m->cpu_sicaklik);
    p = ika_ic_yaz_u8(p, (uint8_t)m->disk_doluluk);
    p = ika_ic_yaz_u8(p, (uint8_t)m->kayit_aktif);
    p = ika_ic_yaz_u16(p, (uint16_t)m->kosu_suresi_s);
    p = ika_ic_yaz_u8(p, (uint8_t)m->otonom_asama);
    p = ika_ic_yaz_u8(p, (uint8_t)m->ikart_baglanti);
    p = ika_ic_yaz_u8(p, (uint8_t)m->yki_kayip_yuzde);
    p = ika_ic_yaz_u16(p, (uint16_t)m->reddedilen_paket);
    return ika_ic_crc_ekle(tampon, IKA_T3_DURUM_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_t3_durum_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_t3_durum_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_T3_DURUM_TIP) return IKA_COZ_TIP;
    if (boy != IKA_T3_DURUM_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->durum = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->cpu_sicaklik = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->disk_doluluk = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->kayit_aktif = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->kosu_suresi_s = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->otonom_asama = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->ikart_baglanti = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->yki_kayip_yuzde = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->reddedilen_paket = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    if (!ika_sistem_durumu_gecerli(m->durum)) return IKA_COZ_ENUM;
    return IKA_COZ_TAMAM;
}

/* ISTASYON_GIRIS (0x60): İstasyon kartındaki bütün girişler, 50 Hz. USB koparsa PC bunu acil durdurma sayar.
 * Hatlar: IST_PC ESP->PC (20) */
#define IKA_ISTASYON_GIRIS_TIP 0x60
#define IKA_ISTASYON_GIRIS_VERI_BOYU 24
typedef struct {
    uint16_t protokol_surum; /* uyuşmazsa PC E-STOP gibi davranır ve kırmızı uyarı gösterir */
    int16_t surus_x; /* -1000..1000, kalibre edilmiş, ölü bölge uygulanmış */
    int16_t surus_y;
    int16_t taret_x;
    int16_t taret_y;
    uint16_t pot1; /* 0..1000 (hız sınırı) */
    uint16_t pot2;
    uint16_t pot3;
    uint16_t yedek_analog;
    uint16_t butonlar; /* bit alanı istasyon_butonlari */
    uint8_t anahtarlar; /* bit alanı istasyon_anahtarlari */
    uint8_t estop; /* 1 = basılı veya kablo kopuk (NC kontak) */
    uint16_t reddedilen_paket; /* istasyon ESP'nin reddettiği ISTASYON_CIKIS sayısı */
} ika_istasyon_giris_t;

static inline size_t ika_istasyon_giris_paketle(const ika_istasyon_giris_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_ISTASYON_GIRIS_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    if (m->butonlar & ~IKA_ISTASYON_BUTONLARI_MASKE) return 0;
    if (m->anahtarlar & ~IKA_ISTASYON_ANAHTARLARI_MASKE) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_ISTASYON_GIRIS_TIP, sira);
    p = ika_ic_yaz_u16(p, (uint16_t)m->protokol_surum);
    p = ika_ic_yaz_u16(p, (uint16_t)m->surus_x);
    p = ika_ic_yaz_u16(p, (uint16_t)m->surus_y);
    p = ika_ic_yaz_u16(p, (uint16_t)m->taret_x);
    p = ika_ic_yaz_u16(p, (uint16_t)m->taret_y);
    p = ika_ic_yaz_u16(p, (uint16_t)m->pot1);
    p = ika_ic_yaz_u16(p, (uint16_t)m->pot2);
    p = ika_ic_yaz_u16(p, (uint16_t)m->pot3);
    p = ika_ic_yaz_u16(p, (uint16_t)m->yedek_analog);
    p = ika_ic_yaz_u16(p, (uint16_t)m->butonlar);
    p = ika_ic_yaz_u8(p, (uint8_t)m->anahtarlar);
    p = ika_ic_yaz_u8(p, (uint8_t)m->estop);
    p = ika_ic_yaz_u16(p, (uint16_t)m->reddedilen_paket);
    return ika_ic_crc_ekle(tampon, IKA_ISTASYON_GIRIS_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_istasyon_giris_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_istasyon_giris_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_ISTASYON_GIRIS_TIP) return IKA_COZ_TIP;
    if (boy != IKA_ISTASYON_GIRIS_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->protokol_surum = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->surus_x = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->surus_y = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->taret_x = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->taret_y = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->pot1 = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->pot2 = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->pot3 = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->yedek_analog = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->butonlar = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    m->anahtarlar = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->estop = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->reddedilen_paket = (uint16_t)ika_ic_oku_u16(p);
    p += 2;
    if (m->butonlar & ~IKA_ISTASYON_BUTONLARI_MASKE) return IKA_COZ_BIT;
    if (m->anahtarlar & ~IKA_ISTASYON_ANAHTARLARI_MASKE) return IKA_COZ_BIT;
    return IKA_COZ_TAMAM;
}

/* ISTASYON_CIKIS (0x61): PC'den istasyon kartına: gösterge, LED, buzzer. Olayda ve 2 Hz tekrar.
 * Hatlar: IST_PC PC->ESP (500) */
#define IKA_ISTASYON_CIKIS_TIP 0x61
#define IKA_ISTASYON_CIKIS_VERI_BOYU 6
typedef struct {
    int16_t gosterge; /* TM1637'de gösterilecek sayı */
    uint8_t gosterge_modu; /* 0 sayı, 1 süre mm:ss, 2 kapalı */
    uint8_t led_baglanti; /* 0 kapalı, 1 yanık, 2 yavaş yanıp söner, 3 hızlı */
    uint8_t led_estop;
    uint8_t buzzer; /* 0 kapalı, 1 kısa bip, 2 sürekli */
} ika_istasyon_cikis_t;

static inline size_t ika_istasyon_cikis_paketle(const ika_istasyon_cikis_t *m, uint16_t sira, uint8_t *tampon, size_t tampon_boyu)
{
    if (tampon_boyu < IKA_ISTASYON_CIKIS_VERI_BOYU + IKA_CERCEVE_EK) return 0;
    uint8_t *p = ika_ic_baslik_yaz(tampon, IKA_ISTASYON_CIKIS_TIP, sira);
    p = ika_ic_yaz_u16(p, (uint16_t)m->gosterge);
    p = ika_ic_yaz_u8(p, (uint8_t)m->gosterge_modu);
    p = ika_ic_yaz_u8(p, (uint8_t)m->led_baglanti);
    p = ika_ic_yaz_u8(p, (uint8_t)m->led_estop);
    p = ika_ic_yaz_u8(p, (uint8_t)m->buzzer);
    return ika_ic_crc_ekle(tampon, IKA_ISTASYON_CIKIS_VERI_BOYU);
}

static inline ika_coz_sonuc_t ika_istasyon_cikis_coz(const uint8_t *paket, size_t boy, uint16_t *sira, ika_istasyon_cikis_t *m)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    if (paket[0] != IKA_ISTASYON_CIKIS_TIP) return IKA_COZ_TIP;
    if (boy != IKA_ISTASYON_CIKIS_VERI_BOYU + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *sira = ika_ic_oku_u16(paket + 1);
    const uint8_t *p = paket + 3;
    m->gosterge = (int16_t)ika_ic_oku_u16(p);
    p += 2;
    m->gosterge_modu = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->led_baglanti = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->led_estop = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    m->buzzer = (uint8_t)ika_ic_oku_u8(p);
    p += 1;
    return IKA_COZ_TAMAM;
}

/* ---------------------------------------------------------------------------
 * Genel: tipi bilinmeyen bir paketi önce bununla denetleyip sonra
 * tipine göre ika_X_coz() çağrılır.
 * ------------------------------------------------------------------------- */
#define IKA_MAKS_VERI_BOYU 31
#define IKA_MAKS_CERCEVE_BOYU (IKA_MAKS_VERI_BOYU + IKA_CERCEVE_EK)

/* Tipin veri boyu; bilinmeyen tip için -1. */
static inline int ika_veri_boyu(uint8_t tip)
{
    switch (tip) {
    case IKA_HEARTBEAT_TIP: return IKA_HEARTBEAT_VERI_BOYU;
    case IKA_OLAY_TIP: return IKA_OLAY_VERI_BOYU;
    case IKA_PING_TIP: return IKA_PING_VERI_BOYU;
    case IKA_PONG_TIP: return IKA_PONG_VERI_BOYU;
    case IKA_YKI_SURUS_TIP: return IKA_YKI_SURUS_VERI_BOYU;
    case IKA_YKI_GUVENLIK_TIP: return IKA_YKI_GUVENLIK_VERI_BOYU;
    case IKA_ACIL_DUR_SIFIRLA_TIP: return IKA_ACIL_DUR_SIFIRLA_VERI_BOYU;
    case IKA_MOD_KOMUT_TIP: return IKA_MOD_KOMUT_VERI_BOYU;
    case IKA_YUK_KOMUT_TIP: return IKA_YUK_KOMUT_VERI_BOYU;
    case IKA_TARET_KOMUT_TIP: return IKA_TARET_KOMUT_VERI_BOYU;
    case IKA_TARET_EVE_GIT_TIP: return IKA_TARET_EVE_GIT_VERI_BOYU;
    case IKA_LAZER_KOMUT_TIP: return IKA_LAZER_KOMUT_VERI_BOYU;
    case IKA_KOSU_KOMUT_TIP: return IKA_KOSU_KOMUT_VERI_BOYU;
    case IKA_SURUS_KOMUT_TIP: return IKA_SURUS_KOMUT_VERI_BOYU;
    case IKA_KONTROL_DURUM_TIP: return IKA_KONTROL_DURUM_VERI_BOYU;
    case IKA_GUVENLIK_DURUM_TIP: return IKA_GUVENLIK_DURUM_VERI_BOYU;
    case IKA_VESC_TELEMETRI_TIP: return IKA_VESC_TELEMETRI_VERI_BOYU;
    case IKA_IKART_DURUM_TIP: return IKA_IKART_DURUM_VERI_BOYU;
    case IKA_GUC_TELEMETRI_TIP: return IKA_GUC_TELEMETRI_VERI_BOYU;
    case IKA_IKART_IMU_TIP: return IKA_IKART_IMU_VERI_BOYU;
    case IKA_T3_DURUM_TIP: return IKA_T3_DURUM_VERI_BOYU;
    case IKA_ISTASYON_GIRIS_TIP: return IKA_ISTASYON_GIRIS_VERI_BOYU;
    case IKA_ISTASYON_CIKIS_TIP: return IKA_ISTASYON_CIKIS_VERI_BOYU;
    default: return -1;
    }
}

/* Kayıt ve hata ayıklama için mesaj adı. */
static inline const char *ika_mesaj_adi(uint8_t tip)
{
    switch (tip) {
    case IKA_HEARTBEAT_TIP: return "HEARTBEAT";
    case IKA_OLAY_TIP: return "OLAY";
    case IKA_PING_TIP: return "PING";
    case IKA_PONG_TIP: return "PONG";
    case IKA_YKI_SURUS_TIP: return "YKI_SURUS";
    case IKA_YKI_GUVENLIK_TIP: return "YKI_GUVENLIK";
    case IKA_ACIL_DUR_SIFIRLA_TIP: return "ACIL_DUR_SIFIRLA";
    case IKA_MOD_KOMUT_TIP: return "MOD_KOMUT";
    case IKA_YUK_KOMUT_TIP: return "YUK_KOMUT";
    case IKA_TARET_KOMUT_TIP: return "TARET_KOMUT";
    case IKA_TARET_EVE_GIT_TIP: return "TARET_EVE_GIT";
    case IKA_LAZER_KOMUT_TIP: return "LAZER_KOMUT";
    case IKA_KOSU_KOMUT_TIP: return "KOSU_KOMUT";
    case IKA_SURUS_KOMUT_TIP: return "SURUS_KOMUT";
    case IKA_KONTROL_DURUM_TIP: return "KONTROL_DURUM";
    case IKA_GUVENLIK_DURUM_TIP: return "GUVENLIK_DURUM";
    case IKA_VESC_TELEMETRI_TIP: return "VESC_TELEMETRI";
    case IKA_IKART_DURUM_TIP: return "IKART_DURUM";
    case IKA_GUC_TELEMETRI_TIP: return "GUC_TELEMETRI";
    case IKA_IKART_IMU_TIP: return "IKART_IMU";
    case IKA_T3_DURUM_TIP: return "T3_DURUM";
    case IKA_ISTASYON_GIRIS_TIP: return "ISTASYON_GIRIS";
    case IKA_ISTASYON_CIKIS_TIP: return "ISTASYON_CIKIS";
    default: return "?";
    }
}

/* Uzunluk, CRC ve tipi denetler; tip ve sırayı verir. Alanları çözmez. */
static inline ika_coz_sonuc_t ika_cerceve_denetle(const uint8_t *paket, size_t boy, uint8_t *tip, uint16_t *sira)
{
    if (boy < IKA_CERCEVE_EK) return IKA_COZ_KISA;
    if (!ika_ic_crc_dogru(paket, boy)) return IKA_COZ_CRC;
    int veri_boyu = ika_veri_boyu(paket[0]);
    if (veri_boyu < 0) return IKA_COZ_TIP;
    if (boy != (size_t)veri_boyu + IKA_CERCEVE_EK) return IKA_COZ_UZUNLUK;
    *tip = paket[0];
    *sira = ika_ic_oku_u16(paket + 1);
    return IKA_COZ_TAMAM;
}

#ifdef __cplusplus
}
#endif

#endif /* IKA_MESAJLAR_H */

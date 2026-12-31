// durum_makinesi.h -- Kontrol ESP sistem durum makinesi (Bolum 6.2, KE-05).
// Saf mantik: Arduino bagimliligi yok, bilgisayarda birim testle denenir (OR-08).
#ifndef DURUM_MAKINESI_H
#define DURUM_MAKINESI_H

#include <stdint.h>
#include <stdbool.h>

#include "ika_mesajlar.h"

// Durum makinesinin her cevrimde gordugu girisler.
typedef struct {
    bool t3_baglanti;          // HEARTBEAT zaman asimina ugramadi (KE-03)
    bool ge_baglanti;          // GUVENLIK_DURUM zaman asimina ugramadi (KE-04)
    bool ge_hazir;             // guvenlik durumu HAZIR
    bool ge_acil_dur;          // guvenlik ESP'si ACIL_DUR veya HATA bildiriyor
    uint16_t ge_neden;         // GUVENLIK_DURUM.neden (GE'nin bildirdigi gercek sebep)
    bool devrilme;             // KE-18
    bool asiri_sicaklik;       // KE-19
    bool su_algilandi;         // KE-19
    uint8_t mod_istek;         // 0 = istek yok, yoksa ika_mod_istek_t
    bool sifirla_istek;        // gecerli ACIL_DUR_SIFIRLA geldi
    uint32_t simdi_ms;
} dm_giris_t;

typedef struct {
    uint8_t durum;             // ika_sistem_durumu_t
    uint16_t neden;            // bit:acil_dur_nedeni
    uint32_t gecis_ms;         // son durum degisikligi zamani
    uint16_t son_hata_kodu;
} dm_t;

// Durum makinesinin her cevrimde urettigi cikis kurallari (Tablo 6.2).
typedef struct {
    bool surus_serbest;        // VESC'e sifirdan farkli hiz verilebilir
    bool fren_istek_serbest;   // FREN_ISTEK = 1 verilebilir
    bool lazer_serbest;        // lazer acilabilir
    bool taret_serbest;        // step / servo komut alabilir
    bool yuk_serbest;          // yukler komutla surulur
    bool ikaz_zorunlu;         // ikaz lambasi zorla acik
    bool buzzer_zorunlu;       // buzzer zorla acik
} dm_cikis_t;

#ifdef __cplusplus
extern "C" {
#endif

// KE'nin KENDI urettigi acil durdurma nedenleri. GE'nin bildirdigi nedenler
// buraya GIRMEZ: girerse iki taraf birbirinin nedenini geri besler ve
// ACIL_DUR'dan hic cikilamaz (entegrasyon testiyle bulundu, 31.12.2026).
#define DM_KE_NEDEN_MASKESI (IKA_ACIL_DUR_NEDENI_T3_BAGLANTI_YOK | \
                             IKA_ACIL_DUR_NEDENI_VESC_HATASI | \
                             IKA_ACIL_DUR_NEDENI_YAZILIM)

void dm_baslat(dm_t *s, uint32_t simdi_ms);

// KONTROL_DURUM.hata_kodu'na yazilacak deger: yalnizca KE kaynakli nedenler.
uint16_t dm_ge_bildirim_kodu(const dm_t *s);

// Bir cevrim calistirir. Durum degistiyse true doner (olay uretmek icin).
bool dm_calistir(dm_t *s, const dm_giris_t *g);

// Gecerli duruma gore izinleri verir (Bolum 6.2 tablosu).
void dm_cikis(const dm_t *s, dm_cikis_t *c);

// Disaridan acil durdurma (ornegin VESC hatasi, yazilim hatasi).
void dm_acil_dur(dm_t *s, uint16_t neden_bitleri, uint32_t simdi_ms);
void dm_hata(dm_t *s, uint16_t hata_kodu, uint32_t simdi_ms);

const char *dm_durum_adi(uint8_t durum);

#ifdef __cplusplus
}
#endif
#endif // DURUM_MAKINESI_H



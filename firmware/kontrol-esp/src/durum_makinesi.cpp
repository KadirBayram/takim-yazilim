// durum_makinesi.cpp -- bkz. durum_makinesi.h (Bolum 6.2)
#include "durum_makinesi.h"

static void gec(dm_t *s, uint8_t yeni, uint32_t simdi_ms) {
    s->durum = yeni;
    s->gecis_ms = simdi_ms;
}

void dm_baslat(dm_t *s, uint32_t simdi_ms) {
    s->durum = IKA_SISTEM_DURUMU_ACILIS;
    s->neden = 0;
    s->gecis_ms = simdi_ms;
    s->son_hata_kodu = 0;
}

void dm_acil_dur(dm_t *s, uint16_t neden_bitleri, uint32_t simdi_ms) {
    s->neden |= neden_bitleri;
    if (s->durum != IKA_SISTEM_DURUMU_ACIL_DUR && s->durum != IKA_SISTEM_DURUMU_HATA) {
        gec(s, IKA_SISTEM_DURUMU_ACIL_DUR, simdi_ms);
    }
}

void dm_hata(dm_t *s, uint16_t hata_kodu, uint32_t simdi_ms) {
    s->son_hata_kodu = hata_kodu;
    if (s->durum != IKA_SISTEM_DURUMU_HATA) gec(s, IKA_SISTEM_DURUMU_HATA, simdi_ms);
}

// Acil durdurma gerektiren nedenleri toplar.
static uint16_t nedenleri_topla(const dm_giris_t *g) {
    uint16_t n = 0;
    if (!g->t3_baglanti) n |= IKA_ACIL_DUR_NEDENI_T3_BAGLANTI_YOK;
    if (!g->ge_baglanti) n |= IKA_ACIL_DUR_NEDENI_GE_BAGLANTI_YOK;
    // GE'nin bildirdigi sebep oldugu gibi alinir (telemetride dogru gorunsun).
    // Bu bizim nedenimiz degildir, GE'ye geri gonderilmez.
    if (g->ge_acil_dur) n |= g->ge_neden;
    return n;
}

bool dm_calistir(dm_t *s, const dm_giris_t *g) {
    uint8_t onceki = s->durum;

    // Donanim/olcum kaynakli kalici hatalar her durumdan HATA'ya goturur.
    if (g->asiri_sicaklik || g->su_algilandi || g->devrilme) {
        if (s->durum != IKA_SISTEM_DURUMU_HATA) {
            s->neden |= IKA_ACIL_DUR_NEDENI_YAZILIM;
            gec(s, IKA_SISTEM_DURUMU_HATA, g->simdi_ms);
        }
        return s->durum != onceki;
    }

    uint16_t kotu = nedenleri_topla(g);
    if (kotu || g->ge_acil_dur) {   // GE neden bildirmese de durulur
        s->neden |= kotu;
        if (s->durum != IKA_SISTEM_DURUMU_ACIL_DUR && s->durum != IKA_SISTEM_DURUMU_HATA) {
            gec(s, IKA_SISTEM_DURUMU_ACIL_DUR, g->simdi_ms);
        }
        return s->durum != onceki;
    }

    switch (s->durum) {
        case IKA_SISTEM_DURUMU_ACILIS:
            // Kurulum bitti, haberlesme var -> BEKLEME (KE-01)
            gec(s, IKA_SISTEM_DURUMU_BEKLEME, g->simdi_ms);
            break;

        case IKA_SISTEM_DURUMU_BEKLEME:
            // Motor gucu olmadan MANUEL/OTONOM'a gecilmez.
            if (g->ge_hazir && g->mod_istek == IKA_MOD_ISTEK_MANUEL) {
                gec(s, IKA_SISTEM_DURUMU_MANUEL, g->simdi_ms);
            } else if (g->ge_hazir && g->mod_istek == IKA_MOD_ISTEK_OTONOM) {
                gec(s, IKA_SISTEM_DURUMU_OTONOM, g->simdi_ms);
            }
            break;

        case IKA_SISTEM_DURUMU_MANUEL:
        case IKA_SISTEM_DURUMU_OTONOM:
            if (!g->ge_hazir) {
                // Kontaktor acildi: surus yok, ama acil durum degil.
                gec(s, IKA_SISTEM_DURUMU_BEKLEME, g->simdi_ms);
            } else if (g->mod_istek == IKA_MOD_ISTEK_BEKLEME) {
                gec(s, IKA_SISTEM_DURUMU_BEKLEME, g->simdi_ms);
            } else if (g->mod_istek == IKA_MOD_ISTEK_MANUEL) {
                gec(s, IKA_SISTEM_DURUMU_MANUEL, g->simdi_ms);
            } else if (g->mod_istek == IKA_MOD_ISTEK_OTONOM) {
                gec(s, IKA_SISTEM_DURUMU_OTONOM, g->simdi_ms);
            }
            break;

        case IKA_SISTEM_DURUMU_ACIL_DUR:
            // Cikis yalnizca gecerli ACIL_DUR_SIFIRLA ile. Sifirlama komutunu
            // kontrol ESP'si kendisi uretmez, YKI'den gelir (KE-04a).
            if (g->sifirla_istek && g->t3_baglanti && g->ge_baglanti) {
                s->neden = 0;
                gec(s, IKA_SISTEM_DURUMU_BEKLEME, g->simdi_ms);
            }
            break;

        case IKA_SISTEM_DURUMU_HATA:
            // HATA'dan yalnizca guc kesilerek veya tezgah komutuyla cikilir.
            break;

        default:
            gec(s, IKA_SISTEM_DURUMU_ACILIS, g->simdi_ms);
            break;
    }
    return s->durum != onceki;
}

void dm_cikis(const dm_t *s, dm_cikis_t *c) {
    c->surus_serbest = false;
    c->fren_istek_serbest = false;
    c->lazer_serbest = false;
    c->taret_serbest = false;
    c->yuk_serbest = false;
    c->ikaz_zorunlu = false;
    c->buzzer_zorunlu = false;

    switch (s->durum) {
        case IKA_SISTEM_DURUMU_ACILIS:
            break;                                   // her sey kapali
        case IKA_SISTEM_DURUMU_BEKLEME:
            c->taret_serbest = true;
            c->yuk_serbest = true;
            break;
        case IKA_SISTEM_DURUMU_MANUEL:
        case IKA_SISTEM_DURUMU_OTONOM:
            c->surus_serbest = true;
            c->fren_istek_serbest = true;
            c->lazer_serbest = true;                 // kilit kosullari lazer.cpp'de
            c->taret_serbest = true;
            c->yuk_serbest = true;
            break;
        case IKA_SISTEM_DURUMU_ACIL_DUR:
            c->yuk_serbest = true;                   // ikaz ve buzzer acik, digerleri komutla
            c->ikaz_zorunlu = true;
            c->buzzer_zorunlu = true;
            break;
        case IKA_SISTEM_DURUMU_HATA:
            c->ikaz_zorunlu = true;
            break;
        default:
            break;
    }
}

uint16_t dm_ge_bildirim_kodu(const dm_t *s) {
    return (uint16_t)((s->neden | s->son_hata_kodu) & DM_KE_NEDEN_MASKESI);
}

const char *dm_durum_adi(uint8_t durum) {
    switch (durum) {
        case IKA_SISTEM_DURUMU_ACILIS:   return "ACILIS";
        case IKA_SISTEM_DURUMU_BEKLEME:  return "BEKLEME";
        case IKA_SISTEM_DURUMU_MANUEL:   return "MANUEL";
        case IKA_SISTEM_DURUMU_OTONOM:   return "OTONOM";
        case IKA_SISTEM_DURUMU_ACIL_DUR: return "ACIL_DUR";
        case IKA_SISTEM_DURUMU_HATA:     return "HATA";
        default:                         return "?";
    }
}



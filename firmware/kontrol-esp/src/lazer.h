// lazer.h -- Iki adimli lazer atisi ve kilidi (KE-12, sartname 6.10 Tablo 5).
#ifndef LAZER_H
#define LAZER_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    LAZER_BOS = 0,       // adim yok
    LAZER_HAZIR,         // HAZIRLA: arac durdurulur, surus ve taret kilitli
    LAZER_ATES,          // lazer acik
    LAZER_SOGUMA,        // en az sure doldu, kapandi
} lazer_asama_t;

void lazer_baslat();
// LAZER_KOMUT geldi. Kabul edilirse true, reddedilirse false (OLAY uretilir).
bool lazer_komut(uint8_t adim, uint16_t sure_ms, bool lazer_serbest, bool ge_hazir,
                 bool arac_durdu, uint32_t simdi_ms);
// Her cevrimde cagrilir. Herhangi bir kosul bozulursa lazer hemen kapatilir.
void lazer_dongu(uint32_t simdi_ms, bool lazer_serbest, bool ge_hazir, bool arac_durdu);
bool lazer_acik();
bool lazer_surus_kilitli();     // HAZIRLA veya ATES -> surus ve taret reddedilir
uint8_t lazer_deneme();
lazer_asama_t lazer_asama();

#endif // LAZER_H



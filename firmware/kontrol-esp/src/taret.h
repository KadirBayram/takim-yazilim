// taret.h -- Step motorlar, servolar ve eve gitme (KE-14..KE-17).
#ifndef TARET_H
#define TARET_H

#include <stdint.h>
#include <stdbool.h>

void taret_baslat();
// TARET_KOMUT. Kabul edilmezse false.
bool taret_komut(uint8_t cikis, uint8_t kontrol, int16_t yatay, int16_t dikey,
                 bool taret_serbest);
bool taret_eve_git(uint8_t eksen_maskesi, bool taret_serbest);
// Her cevrimde cagrilir. kont_onay: guvenlik ESP'si ONAY veriyor mu (HAZIR).
void taret_dongu(uint32_t simdi_ms, bool taret_serbest, bool kont_onay);
void taret_durdur();

int16_t taret_yatay_cdeg();
int16_t taret_dikey_cdeg();
uint8_t taret_ev_tamam();        // bit0 yatay, bit1 dikey
bool taret_step_istek();

#endif // TARET_H



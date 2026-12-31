// yukler.h -- Yuk cikislari ve fren istegi (KE-11, KE-13).
#ifndef YUKLER_H
#define YUKLER_H

#include <stdint.h>
#include <stdbool.h>

void yukler_baslat();                         // OR-04: hepsi 0
void yukler_komut(uint8_t bayraklar);         // YUK_KOMUT'tan gelen istek
uint8_t yukler_istek();                       // son istenen
uint8_t yukler_gercek();                      // gercek cikis durumu (IKART_DURUM)

// Her cevrimde cagrilir. Durum makinesinin izinleri ve otomatik kurallar uygulanir.
void yukler_dongu(bool yuk_serbest, bool ikaz_zorunlu, bool buzzer_zorunlu,
                  bool ge_hazir, bool yavasliyor, bool t3_baglanti);

// Fren (KE-13)
void fren_baslat();
void fren_dongu(uint32_t simdi_ms, bool surus_var, bool ge_hazir, bool fren_serbest,
                bool rampa_bekleme);
bool fren_istek();

// Tezgah modu: tek cikisi elle sur
void yukler_tezgah_yaz(uint8_t bit, bool deger);

#endif // YUKLER_H



// hat.h -- T3 ve guvenlik ESP UART hatlari (KE-02, KE-04, KE-04a).
// Cerceveleme, CRC ve paket reddi firmware/ortak'taki ika_alici'dan gelir;
// burada yalnizca UART'a yazma, okuma ve sayaclar vardir.
#ifndef HAT_H
#define HAT_H

#include "ika_alici.h"

// Gecerli bir cerceve geldiginde cagrilir. "cerceve" ham pakettir
// ([tip][sira][veri][crc]); oldugu gibi aktarmak icin de kullanilabilir.
typedef void (*hat_isleyici_t)(const uint8_t *cerceve, size_t boy, uint8_t tip, uint16_t sira);

void hat_baslat();

// Gonderen sira numarasi sayaclari (her hat icin ayri, KE-02).
uint16_t hat_t3_sira_al();
uint16_t hat_ge_sira_al();

// Hazir cerceveyi COBS'layip hatta yazar. Bos kalmazsa paketi atar (bloklamaz).
bool hat_t3_yaz(const uint8_t *cerceve, size_t boy);
bool hat_ge_yaz(const uint8_t *cerceve, size_t boy);

void hat_t3_oku(hat_isleyici_t isleyici);
void hat_ge_oku(hat_isleyici_t isleyici);

uint32_t hat_t3_son_ms();
uint32_t hat_ge_son_ms();
void hat_t3_son_damgala(uint32_t ms);
void hat_ge_son_damgala(uint32_t ms);

uint16_t hat_t3_kayip_paket();
uint16_t hat_reddedilen_paket();   // iki hattin toplami (IKART_DURUM)
void hat_icerik_reddi();           // cozulemeyen mesaj: sayaci artirir
uint32_t hat_t3_crc_hata();
uint32_t hat_ge_crc_hata();
uint32_t hat_t3_alinan();
void hat_sayaclari_sifirla();

#endif // HAT_H

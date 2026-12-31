// sc16is752.h -- I2C-UART koprusu surucusu (KE-06).
// Iki kopru (0x48, 0x49), her birinde A ve B kanali -> dort VESC UART'i.
// Alt adres bayti = (yazmac << 3) | (kanal << 1).
#ifndef SC16IS752_H
#define SC16IS752_H

#include <stdint.h>
#include <stdbool.h>

#define SC_KANAL_SAYISI 4          // 0: k1-A, 1: k1-B, 2: k2-A, 3: k2-B
#define SC_RX_TAMPON 256

// Donanim resetini verir, iki kopruyu 115200 8N1 olarak kurar, GPIO'lari 0 yapar.
bool sc_baslat();
bool sc_kanal_hazir(uint8_t kanal);

// FIFO'ya yazar; yazilan bayt sayisini doner.
uint16_t sc_yaz(uint8_t kanal, const uint8_t *v, uint16_t n);
// RX FIFO'yu bosaltir, halka tampona koyar. Okunan bayt sayisini doner.
uint16_t sc_oku(uint8_t kanal, uint8_t *v, uint16_t azami);
// Kanalin RX hatti surekli 0 mi (VESC enerjisiz, KE-10)?
bool sc_hat_dusuk(uint8_t kanal);

// SC_IRQ kesmesinde veya periyodik yoklamada cagrilir: dort kanalin IIR'i okunur.
void sc_hizmet();
bool sc_kesme_bekliyor();

// KE-23: yedek G/C. Kopru 1 GPIO0-3 = EXT_IO1-4, kopru 2 GPIO0-1 = EXT_IO5-6.
bool sc_ext_io_yaz(uint8_t no, bool deger);     // no: 1..6
bool sc_ext_io_oku(uint8_t no, bool *deger);

uint32_t sc_hata_sayaci();

#endif // SC16IS752_H



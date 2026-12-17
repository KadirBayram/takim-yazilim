// CRC-16/CCITT-FALSE (poly 0x1021, başlangıç 0xFFFF, yansıtma yok, son XOR yok).
// Kontrol değeri: "123456789" -> 0x29B1.
// Elle yazılmıştır (yaml'a bağlı değildir). Platformdan bağımsızdır.
#ifndef IKA_CRC16_H
#define IKA_CRC16_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// veri[0..boy-1] üzerinden CRC hesaplar.
uint16_t ika_crc16(const uint8_t *veri, size_t boy);

#ifdef __cplusplus
}
#endif

#endif // IKA_CRC16_H

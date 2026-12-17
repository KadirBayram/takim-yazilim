// CRC-16/CCITT-FALSE. Tablo kullanmaz: yavaş ama kısa ve okunur.
// Paketler 50 baytın altında olduğu için hız sorun değil.
#include "ika_crc16.h"

uint16_t ika_crc16(const uint8_t *veri, size_t boy)
{
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < boy; i++) {
        crc ^= (uint16_t)((uint16_t)veri[i] << 8);
        for (int bit = 0; bit < 8; bit++) {
            if (crc & 0x8000) {
                crc = (uint16_t)((crc << 1) ^ 0x1021);
            } else {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    return crc;
}

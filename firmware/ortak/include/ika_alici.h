// UART'tan gelen baytları çerçeveye çevirir: 0x00'a kadar biriktirir, COBS çözer, CRC/uzunluk/tip denetler.
// Reddedilen paketleri sayar. Platformdan bağımsızdır, malloc yok.
#ifndef IKA_ALICI_H
#define IKA_ALICI_H

#include "ika_cobs.h"
#include "ika_mesajlar.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IKA_CERCEVE_MAKS 96 // en uzun mesaj bundan kısadır
#define IKA_KODLU_MAKS (IKA_COBS_KODLU_MAKS(IKA_CERCEVE_MAKS) + 1)

typedef struct {
    uint8_t ham[IKA_KODLU_MAKS]; // 0x00 gelene kadar biriken baytlar
    size_t ham_boy;
    bool tasti;
    uint8_t cerceve[IKA_CERCEVE_MAKS]; // son geçerli çerçeve
    size_t cerceve_boy;
    uint16_t reddedilen;
} ika_alici_t;

void ika_alici_baslat(ika_alici_t *a);

// Bir bayt verir. Geçerli bir çerçeve tamamlandıysa true döner (a->cerceve, a->cerceve_boy).
bool ika_alici_bayt(ika_alici_t *a, uint8_t bayt);

// Çerçeveyi COBS + 0x00 ile hatta gönderilecek hâle getirir. Yazılan bayt sayısını döndürür (0 = sığmadı).
size_t ika_hatta_hazirla(const uint8_t *cerceve, size_t boy, uint8_t *cikis, size_t cikis_boyu);

// Sıra numarası öncekinden yeni mi? (65535 -> 0 taşması hesaba katılır)
static inline bool ika_sira_yeni(uint16_t onceki, uint16_t gelen)
{
    return (int16_t)(uint16_t)(gelen - onceki) > 0;
}

#ifdef __cplusplus
}
#endif

#endif // IKA_ALICI_H

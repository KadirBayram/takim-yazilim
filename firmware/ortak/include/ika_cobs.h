// COBS (Consistent Overhead Byte Stuffing) kodlama ve çözme.
// UART ve USB hatlarında çerçeve COBS ile kodlanır, sonuna 0x00 ayırıcı eklenir.
// Bu fonksiyonlar ayırıcıyı EKLEMEZ ve BEKLEMEZ: ayırıcıyı çağıran ekler/ayıklar.
// Elle yazılmıştır (yaml'a bağlı değildir). Platformdan bağımsızdır, malloc yok.
#ifndef IKA_COBS_H
#define IKA_COBS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Kodlanmış çıktının en fazla kaç bayt olacağı (ayırıcı hariç).
#define IKA_COBS_KODLU_MAKS(boy) ((boy) + ((boy) / 254) + 1)

// giris'i kodlar, cikis'a yazar. Yazılan bayt sayısını döndürür.
// cikis_boyu yetmezse 0 döndürür.
size_t ika_cobs_kodla(const uint8_t *giris, size_t boy, uint8_t *cikis, size_t cikis_boyu);

// Kodlanmış giris'i (ayırıcı hariç) çözer, cikis'a yazar. Çözülen bayt sayısını döndürür.
// Bozuk giriş (içinde 0x00, eksik blok) veya yetersiz cikis_boyu durumunda 0 döndürür.
size_t ika_cobs_coz(const uint8_t *giris, size_t boy, uint8_t *cikis, size_t cikis_boyu);

#ifdef __cplusplus
}
#endif

#endif // IKA_COBS_H

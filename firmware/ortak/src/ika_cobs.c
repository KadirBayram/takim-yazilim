// COBS kodlama/çözme. TS ve Python sürümleri (protokol/uretilen) ile aynı algoritma:
// 254 sıfırsız bayttan sonra blok kapatılır, yeni blok açılır.
#include "ika_cobs.h"

size_t ika_cobs_kodla(const uint8_t *giris, size_t boy, uint8_t *cikis, size_t cikis_boyu)
{
    if (cikis_boyu < IKA_COBS_KODLU_MAKS(boy)) {
        return 0;
    }

    size_t yaz = 1;      // sıradaki baytın yazılacağı yer
    size_t kod_yeri = 0; // bu bloğun kod baytının yeri
    uint8_t kod = 1;     // bloktaki bayt sayısı + 1

    for (size_t i = 0; i < boy; i++) {
        if (giris[i] == 0) {
            // Sıfır geldi: bloğu kapat, yeni blok aç.
            cikis[kod_yeri] = kod;
            kod_yeri = yaz++;
            kod = 1;
        } else {
            cikis[yaz++] = giris[i];
            kod++;
            if (kod == 0xFF) {
                // 254 sıfırsız bayt doldu: bloğu kapat, yeni blok aç.
                cikis[kod_yeri] = kod;
                kod_yeri = yaz++;
                kod = 1;
            }
        }
    }
    cikis[kod_yeri] = kod;
    return yaz;
}

size_t ika_cobs_coz(const uint8_t *giris, size_t boy, uint8_t *cikis, size_t cikis_boyu)
{
    size_t oku = 0;
    size_t yaz = 0;

    while (oku < boy) {
        uint8_t kod = giris[oku++];
        if (kod == 0) {
            return 0; // kodlanmış veride 0x00 olamaz
        }
        // Bloktaki kod-1 baytı kopyala.
        for (uint8_t k = 1; k < kod; k++) {
            if (oku >= boy || yaz >= cikis_boyu || giris[oku] == 0) {
                return 0; // blok eksik, çıktı dolu veya araya 0x00 girmiş
            }
            cikis[yaz++] = giris[oku++];
        }
        // Blok 0xFF değilse ve son blok değilse, yerine bir sıfır gelir.
        if (kod != 0xFF && oku < boy) {
            if (yaz >= cikis_boyu) {
                return 0;
            }
            cikis[yaz++] = 0;
        }
    }
    return yaz;
}

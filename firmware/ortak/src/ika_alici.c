#include "ika_alici.h"

void ika_alici_baslat(ika_alici_t *a)
{
    a->ham_boy = 0;
    a->tasti = false;
    a->cerceve_boy = 0;
    a->reddedilen = 0;
}

// 0x00 geldi: birikeni çöz ve denetle.
static bool paketi_bitir(ika_alici_t *a)
{
    size_t ham_boy = a->ham_boy;
    bool tasti = a->tasti;
    a->ham_boy = 0;
    a->tasti = false;
    if (ham_boy == 0 && !tasti) {
        return false; // art arda 0x00: boş, hata sayılmaz
    }
    uint8_t tip;
    uint16_t sira;
    if (!tasti) {
        a->cerceve_boy = ika_cobs_coz(a->ham, ham_boy, a->cerceve, sizeof(a->cerceve));
        if (ika_cerceve_denetle(a->cerceve, a->cerceve_boy, &tip, &sira) == IKA_COZ_TAMAM) {
            return true;
        }
    }
    a->reddedilen++;
    return false;
}

bool ika_alici_bayt(ika_alici_t *a, uint8_t bayt)
{
    if (bayt == 0) {
        return paketi_bitir(a);
    }
    if (a->ham_boy >= sizeof(a->ham)) {
        a->tasti = true; // çok uzun: 0x00'a kadar yut, sonra reddet
        return false;
    }
    a->ham[a->ham_boy++] = bayt;
    return false;
}

size_t ika_hatta_hazirla(const uint8_t *cerceve, size_t boy, uint8_t *cikis, size_t cikis_boyu)
{
    if (cikis_boyu == 0) {
        return 0;
    }
    size_t n = ika_cobs_kodla(cerceve, boy, cikis, cikis_boyu - 1);
    if (n == 0) {
        return 0;
    }
    cikis[n] = 0;
    return n + 1;
}

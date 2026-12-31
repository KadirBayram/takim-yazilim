// Güvenlik ESP'nin mesaj katmanı: UART baytlarını mantığa, mantığın çıktısını UART'a bağlar.
// Arduino başlığı içermez; gönderme işlevi dışarıdan verilir (kartta UART, bilgisayarda simülatör).
#pragma once
#include "guvenlik_mantik.h"
#include "ika_alici.h"

typedef void (*GonderIslevi)(const uint8_t *veri, size_t boy);
typedef void (*OlayIslevi)(const Olay &o);

class GuvenlikDugum {
public:
    GuvenlikMantik mantik;

    void baslat(uint32_t now_ms, bool watchdog_reseti, uint8_t reset_nedeni, GonderIslevi gonder, OlayIslevi olay_kaydet);
    void bayt_geldi(uint8_t bayt, uint32_t now_ms);
    const GuvenlikCikis &dongu(const GuvenlikGiris &g, uint32_t now_ms);
    uint16_t alici_hata() const { return alici_.reddedilen; }
    uint16_t icerik_hata() const { return icerik_red_; }

private:
    void cerceve_isle(uint32_t now_ms);
    void durum_gonder(uint32_t now_ms);
    void olay_gonder(const Olay &o, uint32_t now_ms);
    void hatta_yaz(const uint8_t *cerceve, size_t boy);

    ika_alici_t alici_;
    GonderIslevi gonder_ = nullptr;
    OlayIslevi olay_kaydet_ = nullptr;
    uint8_t reset_nedeni_ = 0;
    uint16_t icerik_red_ = 0;
    uint16_t sira_ = 0;
    uint32_t son_durum_ms_ = 0;
};

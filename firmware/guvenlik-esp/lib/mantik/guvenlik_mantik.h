// Güvenlik ESP karar mantığı (GE-01..GE-09). Arduino başlığı içermez; zaman dışarıdan verilir.
#pragma once
#include "ayarlar.h"
#include "ika_mesajlar.h"

// Pinlerden okunan ham değerler (Pin Raporu Bölüm 5).
struct GuvenlikGiris {
    bool estop_durum; // 0 = normal, 1 = basılı veya kablo kopuk
    bool kont_fb;     // 0 = kontaktör kapalı (çekili), 1 = kontaktör açık
    uint32_t vbat_mv;
};

struct GuvenlikCikis {
    bool onay_esp = false;
    bool on_sarj = false;
    bool fren_izin = false;
    bool wd_en = false;
};

// Tezgâhta ve testte değiştirilebilen süreler. Başlangıç değerleri mesajlar.yaml'dan gelir.
struct GuvenlikAyar {
    uint32_t on_sarj_ms = AYAR_ON_SARJ_MS;
    uint32_t kontaktor_ms = AYAR_KONTAKTOR_MS;
    uint32_t yki_zaman_asimi_ms = AYAR_YKI_ZAMAN_ASIMI_MS;
    uint32_t ke_zaman_asimi_ms = AYAR_KE_ZAMAN_ASIMI_MS;
};

struct Olay {
    uint8_t seviye;
    uint16_t kod;
    int32_t deger;
};

class GuvenlikMantik {
public:
    GuvenlikAyar ayar;

    // Açılışta bir kez. watchdog_reseti: önceki reset watchdog'dan mı geldi.
    void baslat(uint32_t now_ms, bool watchdog_reseti);

    // Gelen mesajlar (çözülmüş).
    void ke_mesaji(const ika_kontrol_durum_t &m, uint32_t now_ms);
    void yki_mesaji(const ika_yki_guvenlik_t &m, uint16_t sira, uint32_t now_ms);
    void sifirlama_istegi(uint16_t kod, uint32_t now_ms);

    // Her GE_DONGU_MS'de bir çağrılır, çıkışları döndürür.
    const GuvenlikCikis &dongu(const GuvenlikGiris &g, uint32_t now_ms);

    void durum_doldur(ika_guvenlik_durum_t &m, uint32_t now_ms) const;
    ika_guvenlik_durumu_t durum() const { return durum_; }
    uint16_t neden() const { return neden_; }
    bool olay_al(Olay &o); // sıradaki olayı verir, yoksa false

#ifdef TEZGAH_MODU
    void tezgah_hata_temizle(uint32_t now_ms); // HATA -> ACIL_DUR
#endif

private:
    static const int OLAY_KUYRUK = AYAR_OLAY_KUYRUK;

    void girisleri_isle(const GuvenlikGiris &g);
    void vbat_isle(uint32_t vbat_mv);
    uint16_t bozuk_kosullar(uint32_t now_ms) const; // çalışırken ACIL_DUR yapan nedenler
    uint16_t eksik_kosullar(uint32_t now_ms) const; // sıfırlamaya engel olan nedenler
    bool kontaktor_yapisik(uint32_t now_ms) const;
    void on_sarj_adimi(uint32_t now_ms);
    void durum_gec(ika_guvenlik_durumu_t yeni, uint32_t now_ms);
    void acil_dur(uint16_t neden, uint32_t now_ms);
    void hata(uint16_t kod, int32_t deger, uint32_t now_ms);
    void onay_yaz(bool deger, uint32_t now_ms);
    void olay_ekle(uint8_t seviye, uint16_t kod, int32_t deger);

    ika_guvenlik_durumu_t durum_ = IKA_GUVENLIK_DURUMU_ACILIS;
    uint32_t durum_ms_ = 0;
    uint16_t neden_ = 0;
    GuvenlikCikis cikis_;
    uint32_t onay_degisim_ms_ = 0;

    bool estop_ = true; // ilk okumaya kadar basılı say
    bool estop_ilk_ = true;
    uint8_t estop_sifir_ = 0;
    bool fb_kapali_ = false;
    uint8_t fb_sayac_ = 0;
    uint32_t vbat_ = 0;
    bool vbat_ilk_ = true;
    bool vbat_dusuk_ = false;
    bool vbat_uyari_ = false;

    bool ke_var_ = false;
    uint32_t ke_ms_ = 0;
    ika_kontrol_durum_t ke_ = {};
    bool yki_var_ = false;
    uint32_t yki_ms_ = 0;
    uint16_t yki_sira_ = 0;
    ika_yki_guvenlik_t yki_ = {};
    bool surum_bildirildi_ = false;

    Olay olaylar_[OLAY_KUYRUK];
    uint8_t olay_bas_ = 0;
    uint8_t olay_sayi_ = 0;
};

// Harici watchdog (TPS3430) darbesinin zamanlaması (GE-02).
// adim() yalnızca ana döngüdeki bütün kontroller bittiğinde çağrılır.
class WatchdogDarbe {
public:
    void baslat(uint32_t now_ms) { son_dusen_ms_ = now_ms; }
    bool adim(uint32_t now_ms); // WDI pinine yazılacak seviye
private:
    uint32_t son_dusen_ms_ = 0;
};

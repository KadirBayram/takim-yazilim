// sc16is752.cpp -- bkz. sc16is752.h (KE-06, KE-23)
#include <Arduino.h>

#include "sc16is752.h"
#include "ayarlar.h"
#include "i2c_hat.h"
#include "olay.h"
#include "pinler.h"

// Yazmaclar (genel yazmac adresleri)
#define REG_RHR 0x00
#define REG_THR 0x00
#define REG_IER 0x01
#define REG_FCR 0x02
#define REG_IIR 0x02
#define REG_LCR 0x03
#define REG_MCR 0x04
#define REG_LSR 0x05
#define REG_TXLVL 0x08
#define REG_RXLVL 0x09
#define REG_IODIR 0x0A
#define REG_IOSTATE 0x0B
#define REG_IOINTENA 0x0C
#define REG_IOCONTROL 0x0E
#define REG_EFCR 0x0F
// LCR = 0x80 iken
#define REG_DLL 0x00
#define REG_DLH 0x01
// LCR = 0xBF iken
#define REG_EFR 0x02

static const uint8_t KOPRU_ADRES[2] = {ADR_SC_KOPRU1, ADR_SC_KOPRU2};
static bool s_hazir[SC_KANAL_SAYISI] = {false, false, false, false};
static uint32_t s_hata = 0;
static volatile bool s_kesme = false;
static uint8_t s_gpio_durum[2] = {0, 0};

static inline uint8_t adres_of(uint8_t kanal) { return KOPRU_ADRES[kanal >> 1]; }
static inline uint8_t altadres(uint8_t yazmac, uint8_t kanal) {
    return (uint8_t)((yazmac << 3) | ((kanal & 1) << 1));
}

static bool sc_reg_yaz(uint8_t kanal, uint8_t yazmac, uint8_t deger) {
    uint8_t v[2] = {altadres(yazmac, kanal), deger};
    bool ok = i2c_yaz(adres_of(kanal), v, 2);
    if (!ok) s_hata++;
    return ok;
}

static bool sc_reg_oku(uint8_t kanal, uint8_t yazmac, uint8_t *deger) {
    uint8_t a = altadres(yazmac, kanal);
    bool ok = i2c_yaz_oku(adres_of(kanal), &a, 1, deger, 1);
    if (!ok) s_hata++;
    return ok;
}

static void IRAM_ATTR sc_irq_isr() { s_kesme = true; }

bool sc_kesme_bekliyor() {
    bool k = s_kesme;
    s_kesme = false;
    return k;
}

static bool kanal_kur(uint8_t kanal) {
    // Baud: bolen 8 (kristal 14,7456 MHz, 115200 baud)
    if (!sc_reg_yaz(kanal, REG_LCR, 0x80)) return false;              // bolen yazmaclarini ac
    if (!sc_reg_yaz(kanal, REG_DLL, (uint8_t)(AYAR_SC_BOLEN & 0xFF))) return false;
    if (!sc_reg_yaz(kanal, REG_DLH, (uint8_t)(AYAR_SC_BOLEN >> 8))) return false;
    if (!sc_reg_yaz(kanal, REG_LCR, 0xBF)) return false;              // EFR erisimi
    if (!sc_reg_yaz(kanal, REG_EFR, 0x10)) return false;              // gelismis islevler, akis kontrolu KAPALI
    if (!sc_reg_yaz(kanal, REG_LCR, 0x03)) return false;              // 8N1
    if (!sc_reg_yaz(kanal, REG_FCR, 0x07)) return false;              // FIFO acik, RX/TX temizle
    if (!sc_reg_yaz(kanal, REG_FCR, 0x01)) return false;              // FIFO acik kalsin
    if (!sc_reg_yaz(kanal, REG_MCR, 0x00)) return false;              // akis kontrolu yok
    if (!sc_reg_yaz(kanal, REG_EFCR, 0x00)) return false;
    if (!sc_reg_yaz(kanal, REG_IER, 0x01)) return false;              // RX veri kesmesi
    // Dogrulama: yazilan boleni geri oku
    uint8_t geri = 0;
    sc_reg_yaz(kanal, REG_LCR, 0x80);
    bool ok = sc_reg_oku(kanal, REG_DLL, &geri);
    sc_reg_yaz(kanal, REG_LCR, 0x03);
    return ok && geri == (uint8_t)(AYAR_SC_BOLEN & 0xFF);
}

bool sc_baslat() {
    // KE-01: SC_RESET en az 1 ms 0, sonra 1
    pinMode(PIN_SC_RESET, OUTPUT);
    digitalWrite(PIN_SC_RESET, LOW);
    delay(2);
    digitalWrite(PIN_SC_RESET, HIGH);
    delay(5);

    pinMode(PIN_SC_IRQ, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(PIN_SC_IRQ), sc_irq_isr, FALLING);

    bool hepsi = true;
    for (uint8_t k = 0; k < SC_KANAL_SAYISI; k++) {
        s_hazir[k] = kanal_kur(k);
        if (!s_hazir[k]) {
            hepsi = false;
            olay_bildir(IKA_OLAY_SEVIYE_HATA, OLAY_I2C_CIHAZ_YOK, adres_of(k));
        }
    }
    // KE-23: kullanilmayan kopru GPIO'lari cikis ve 0
    for (uint8_t k = 0; k < 2; k++) {
        uint8_t kanal = (uint8_t)(k * 2);
        sc_reg_yaz(kanal, REG_IOCONTROL, 0x00);   // GPIO olarak kullan (modem pini degil)
        sc_reg_yaz(kanal, REG_IODIR, 0xFF);       // hepsi cikis
        sc_reg_yaz(kanal, REG_IOSTATE, 0x00);     // hepsi 0
        sc_reg_yaz(kanal, REG_IOINTENA, 0x00);
        s_gpio_durum[k] = 0;
    }
    return hepsi;
}

bool sc_kanal_hazir(uint8_t kanal) { return kanal < SC_KANAL_SAYISI && s_hazir[kanal]; }

uint16_t sc_yaz(uint8_t kanal, const uint8_t *v, uint16_t n) {
    if (!sc_kanal_hazir(kanal)) return 0;
    uint8_t bos = 0;
    if (!sc_reg_oku(kanal, REG_TXLVL, &bos)) return 0;
    if (bos == 0) return 0;
    uint16_t yaz = (n < bos) ? n : bos;
    uint8_t tampon[1 + 64];
    tampon[0] = altadres(REG_THR, kanal);
    if (yaz > 64) yaz = 64;
    for (uint16_t i = 0; i < yaz; i++) tampon[1 + i] = v[i];
    if (!i2c_yaz(adres_of(kanal), tampon, (uint16_t)(yaz + 1))) { s_hata++; return 0; }
    return yaz;
}

uint16_t sc_oku(uint8_t kanal, uint8_t *v, uint16_t azami) {
    if (!sc_kanal_hazir(kanal)) return 0;
    uint8_t seviye = 0;
    if (!sc_reg_oku(kanal, REG_RXLVL, &seviye)) return 0;
    if (seviye == 0) return 0;
    uint16_t oku = (seviye < azami) ? seviye : azami;
    if (oku > 64) oku = 64;
    uint8_t a = altadres(REG_RHR, kanal);
    if (!i2c_yaz_oku(adres_of(kanal), &a, 1, v, oku)) { s_hata++; return 0; }
    return oku;
}

bool sc_hat_dusuk(uint8_t kanal) {
    // VESC enerjisizken RX hatti surekli 0 okunur -> LSR'de break/framing hatasi birikir.
    uint8_t lsr = 0;
    if (!sc_reg_oku(kanal, REG_LSR, &lsr)) return false;
    return (lsr & 0x10) != 0;        // break interrupt
}

void sc_hizmet() {
    // Kesme kacarsa diye cagiran taraf bunu periyodik de cagirir (KE-06).
    for (uint8_t k = 0; k < SC_KANAL_SAYISI; k++) {
        if (!s_hazir[k]) continue;
        uint8_t iir = 0;
        sc_reg_oku(k, REG_IIR, &iir);
    }
}

bool sc_ext_io_yaz(uint8_t no, bool deger) {
    if (no < 1 || no > 6) return false;
    uint8_t kopru = (no <= 4) ? 0 : 1;
    uint8_t bit = (no <= 4) ? (uint8_t)(no - 1) : (uint8_t)(no - 5);
    uint8_t kanal = (uint8_t)(kopru * 2);
    if (deger) s_gpio_durum[kopru] |= (uint8_t)(1u << bit);
    else       s_gpio_durum[kopru] &= (uint8_t)~(1u << bit);
    return sc_reg_yaz(kanal, REG_IOSTATE, s_gpio_durum[kopru]);
}

bool sc_ext_io_oku(uint8_t no, bool *deger) {
    if (no < 1 || no > 6) return false;
    uint8_t kopru = (no <= 4) ? 0 : 1;
    uint8_t bit = (no <= 4) ? (uint8_t)(no - 1) : (uint8_t)(no - 5);
    uint8_t kanal = (uint8_t)(kopru * 2);
    uint8_t durum = 0;
    if (!sc_reg_oku(kanal, REG_IOSTATE, &durum)) return false;
    *deger = (durum >> bit) & 1;
    return true;
}

uint32_t sc_hata_sayaci() { return s_hata; }



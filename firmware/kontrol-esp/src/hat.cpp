// hat.cpp -- bkz. hat.h
#include <Arduino.h>

#include "hat.h"
#include "ayarlar.h"
#include "pinler.h"

#define T3_SERI Serial1
#define GE_SERI Serial2

static ika_alici_t s_t3_alici, s_ge_alici;
static uint16_t s_t3_sira = 0, s_ge_sira = 0;
static uint32_t s_t3_son_ms = 0, s_ge_son_ms = 0;
static uint16_t s_t3_kayip = 0;
static uint16_t s_icerik_red = 0;
static bool s_t3_ilk = true;
static uint16_t s_t3_beklenen_sira = 0;
static uint32_t s_t3_alinan = 0;

void hat_baslat() {
    ika_alici_baslat(&s_t3_alici);
    ika_alici_baslat(&s_ge_alici);
    // OR-02: UART0 (IO43/IO44) acilmaz; bunlar ev konumu girisidir.
    T3_SERI.begin(230400, SERIAL_8N1, PIN_T3_RX, PIN_T3_TX);      // KE-02
    T3_SERI.setRxBufferSize(1024);
    T3_SERI.setTxBufferSize(1024);
    GE_SERI.begin(IKA_HAT_KE_GE_BAUD, SERIAL_8N1, PIN_SAFE_RX, PIN_SAFE_TX);  // KE-04
    GE_SERI.setRxBufferSize(512);
    GE_SERI.setTxBufferSize(512);
}

uint16_t hat_t3_sira_al() { return s_t3_sira++; }
uint16_t hat_ge_sira_al() { return s_ge_sira++; }

static bool yaz(HardwareSerial &s, const uint8_t *cerceve, size_t boy) {
    uint8_t hat[IKA_KODLU_MAKS];
    size_t n = ika_hatta_hazirla(cerceve, boy, hat, sizeof(hat));
    if (n == 0) return false;
    // Tampon dolu ise paketi at: gonderme ana donguyu bekletmez (OR-06).
    if ((size_t)s.availableForWrite() < n) return false;
    return s.write(hat, n) == n;
}

bool hat_t3_yaz(const uint8_t *cerceve, size_t boy) { return yaz(T3_SERI, cerceve, boy); }
bool hat_ge_yaz(const uint8_t *cerceve, size_t boy) { return yaz(GE_SERI, cerceve, boy); }

static void oku(HardwareSerial &s, ika_alici_t &a, uint32_t &son_ms, hat_isleyici_t isleyici,
                bool t3) {
    // Bir cagrida en fazla bir tampon dolusu: cok trafikte gorev kilitlenmez.
    for (int kalan = 512; kalan > 0 && s.available(); kalan--) {
        if (!ika_alici_bayt(&a, (uint8_t)s.read())) continue;
        uint8_t tip = a.cerceve[0];
        uint16_t sira = (uint16_t)(a.cerceve[1] | ((uint16_t)a.cerceve[2] << 8));
        if (t3) {
            // KE-02: sira numarasiyla kayip paket sayaci
            if (s_t3_ilk) {
                s_t3_ilk = false;
            } else if (sira != s_t3_beklenen_sira) {
                s_t3_kayip = (uint16_t)(s_t3_kayip + (uint16_t)(sira - s_t3_beklenen_sira));
            }
            s_t3_beklenen_sira = (uint16_t)(sira + 1);
            s_t3_alinan++;
        }
        son_ms = millis();
        isleyici(a.cerceve, a.cerceve_boy, tip, sira);
    }
}

void hat_t3_oku(hat_isleyici_t isleyici) { oku(T3_SERI, s_t3_alici, s_t3_son_ms, isleyici, true); }
void hat_ge_oku(hat_isleyici_t isleyici) { oku(GE_SERI, s_ge_alici, s_ge_son_ms, isleyici, false); }

uint32_t hat_t3_son_ms() { return s_t3_son_ms; }
uint32_t hat_ge_son_ms() { return s_ge_son_ms; }
void hat_t3_son_damgala(uint32_t ms) { s_t3_son_ms = ms; }
void hat_ge_son_damgala(uint32_t ms) { s_ge_son_ms = ms; }
uint16_t hat_t3_kayip_paket() { return s_t3_kayip; }
void hat_icerik_reddi() { s_icerik_red++; }

uint16_t hat_reddedilen_paket() {
    return (uint16_t)(s_t3_alici.reddedilen + s_ge_alici.reddedilen + s_icerik_red);
}

uint32_t hat_t3_crc_hata() { return s_t3_alici.reddedilen; }
uint32_t hat_ge_crc_hata() { return s_ge_alici.reddedilen; }
uint32_t hat_t3_alinan() { return s_t3_alinan; }

void hat_sayaclari_sifirla() {
    s_t3_alici.reddedilen = 0;
    s_ge_alici.reddedilen = 0;
    s_icerik_red = 0;
    s_t3_kayip = 0;
    s_t3_alinan = 0;
}

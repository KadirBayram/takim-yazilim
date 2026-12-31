// vesc.cpp -- bkz. vesc.h
#include <Arduino.h>
#include <string.h>

#include "vesc.h"
#include "ayarlar.h"
#include "olay.h"
#include "sc16is752.h"

#define COMM_GET_VALUES 4
#define COMM_SET_RPM    8

static const int8_t YON[VESC_SAYISI] = AYAR_MOTOR_YON_ISARETI;
static const uint8_t KUTUP[VESC_SAYISI] = AYAR_MOTOR_KUTUP_CIFTI;

static vesc_telemetri_t s_tel[VESC_SAYISI];
static int32_t s_hedef[VESC_SAYISI];
static uint32_t s_son_komut_ms = 0;
static uint32_t s_son_telem_ms = 0;
static uint8_t s_sira = 0;              // telemetri istegi sirasi
static uint32_t s_hata = 0;

// Alinan paketleri biriktiren basit durum makinesi (motor basina).
typedef struct {
    uint8_t tampon[128];
    uint16_t n;
    uint16_t bekleyen;      // 0 = baslangic bekleniyor
} vesc_alici_t;
static vesc_alici_t s_alici[VESC_SAYISI];

// CRC16/XMODEM (poly 0x1021, init 0x0000)
static uint16_t crc16_xmodem(const uint8_t *v, uint16_t n) {
    uint16_t crc = 0;
    for (uint16_t i = 0; i < n; i++) {
        crc ^= (uint16_t)v[i] << 8;
        for (uint8_t b = 0; b < 8; b++)
            crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
    }
    return crc;
}

static void paket_gonder(uint8_t motor, const uint8_t *veri, uint8_t n) {
    uint8_t p[64];
    uint8_t i = 0;
    p[i++] = 0x02;
    p[i++] = n;
    memcpy(p + i, veri, n);
    i = (uint8_t)(i + n);
    uint16_t crc = crc16_xmodem(veri, n);
    p[i++] = (uint8_t)(crc >> 8);
    p[i++] = (uint8_t)(crc & 0xFF);
    p[i++] = 0x03;
    sc_yaz(motor, p, i);
}

static void set_rpm_gonder(uint8_t motor, int32_t erpm) {
    uint8_t v[5];
    v[0] = COMM_SET_RPM;
    v[1] = (uint8_t)((uint32_t)erpm >> 24);
    v[2] = (uint8_t)((uint32_t)erpm >> 16);
    v[3] = (uint8_t)((uint32_t)erpm >> 8);
    v[4] = (uint8_t)((uint32_t)erpm);
    paket_gonder(motor, v, 5);
}

static void get_values_gonder(uint8_t motor) {
    uint8_t v[1] = {COMM_GET_VALUES};
    paket_gonder(motor, v, 1);
}

// Big-endian okuyucular (VESC protokolu BE'dir)
static int16_t be16(const uint8_t *v) { return (int16_t)(((uint16_t)v[0] << 8) | v[1]); }
static int32_t be32(const uint8_t *v) {
    return (int32_t)(((uint32_t)v[0] << 24) | ((uint32_t)v[1] << 16) |
                     ((uint32_t)v[2] << 8) | v[3]);
}

static void get_values_isle(uint8_t motor, const uint8_t *d, uint16_t n) {
    // COMM_GET_VALUES cevabi (VESC 3.x+ sirasi)
    if (n < 56) return;
    vesc_telemetri_t *t = &s_tel[motor];
    uint16_t i = 1;                       // d[0] = COMM_GET_VALUES
    t->sicaklik_fet = be16(d + i); i += 2;            // 0.1 C
    t->sicaklik_motor = be16(d + i); i += 2;          // 0.1 C
    t->akim_motor = (int16_t)be32(d + i); i += 4;     // 0.01 A
    t->akim_giris = (int16_t)be32(d + i); i += 4;     // 0.01 A
    i += 4;                                            // avg_id
    i += 4;                                            // avg_iq
    t->duty = be16(d + i); i += 2;                     // 0.001 oran = 0.1 %
    t->erpm = be32(d + i); i += 4;
    t->gerilim_giris = (uint16_t)(be16(d + i) * 10); i += 2;   // 0.1 V -> 0.01 V
    i += 4 * 4;                                        // amp_hours x2, watt_hours x2
    t->takometre = be32(d + i); i += 4;
    i += 4;                                            // tachometer_abs
    t->hata = d[i];

    uint8_t kutup = KUTUP[motor] ? KUTUP[motor] : 1;
    t->rpm = t->erpm / (int32_t)kutup;
    t->baglanti = true;
    t->enerjisiz = false;
    t->son_cevap_ms = millis();
    if (t->hata != 0) olay_bildir(IKA_OLAY_SEVIYE_HATA, OLAY_VESC_HATA, (motor << 8) | t->hata);
}

static void bayt_isle(uint8_t motor, uint8_t b) {
    vesc_alici_t *a = &s_alici[motor];
    if (a->n == 0) {
        if (b != 0x02) return;            // kisa paket baslangici
        a->tampon[a->n++] = b;
        a->bekleyen = 0;
        return;
    }
    if (a->n == 1) {
        a->tampon[a->n++] = b;
        a->bekleyen = b;                  // veri uzunlugu
        if (a->bekleyen == 0 || a->bekleyen > sizeof(a->tampon) - 5) a->n = 0;
        return;
    }
    a->tampon[a->n++] = b;
    uint16_t toplam = (uint16_t)(2 + a->bekleyen + 3);   // bas + veri + crc + son
    if (a->n < toplam) {
        if (a->n >= sizeof(a->tampon)) a->n = 0;
        return;
    }
    // Tam paket
    const uint8_t *veri = a->tampon + 2;
    uint16_t crc = (uint16_t)((a->tampon[2 + a->bekleyen] << 8) | a->tampon[3 + a->bekleyen]);
    uint8_t son = a->tampon[4 + a->bekleyen];
    if (son == 0x03 && crc == crc16_xmodem(veri, a->bekleyen)) {
        if (veri[0] == COMM_GET_VALUES) get_values_isle(motor, veri, a->bekleyen);
    } else {
        s_hata++;
    }
    a->n = 0;
}

void vesc_baslat() {
    memset(s_tel, 0, sizeof(s_tel));
    memset(s_hedef, 0, sizeof(s_hedef));
    memset(s_alici, 0, sizeof(s_alici));
}

void vesc_hedef_rpm(uint8_t motor, int32_t mekanik_rpm) {
    if (motor >= VESC_SAYISI) return;
    s_hedef[motor] = mekanik_rpm;
}

void vesc_hepsini_durdur() {
    for (uint8_t m = 0; m < VESC_SAYISI; m++) s_hedef[m] = 0;
}

void vesc_dongu(uint32_t simdi_ms) {
    // 1) Gelen baytlar
    uint8_t v[64];
    for (uint8_t m = 0; m < VESC_SAYISI; m++) {
        uint16_t n = sc_oku(m, v, sizeof(v));
        for (uint16_t i = 0; i < n; i++) bayt_isle(m, v[i]);
    }

    // 2) Komutlar: her motora VESC_KOMUT_PERIYOT_MS ile SUREKLI gonderilir (KE-07).
    //    Komut kesilirse VESC kendi zaman asimiyla durur.
    if (simdi_ms - s_son_komut_ms >= AYAR_VESC_KOMUT_PERIYOT_MS) {
        s_son_komut_ms = simdi_ms;
        for (uint8_t m = 0; m < VESC_SAYISI; m++) {
            int32_t erpm = s_hedef[m] * (int32_t)YON[m] * (int32_t)KUTUP[m];
            set_rpm_gonder(m, erpm);
        }
    }

    // 3) Telemetri: motor basina 10 Hz, sirayla sorularak I2C yuku dagitilir (KE-10).
    uint32_t telem_adim = AYAR_VESC_TELEM_PERIYOT_MS / VESC_SAYISI;
    if (simdi_ms - s_son_telem_ms >= telem_adim) {
        s_son_telem_ms = simdi_ms;
        get_values_gonder(s_sira);
        s_sira = (uint8_t)((s_sira + 1) % VESC_SAYISI);
    }

    // 4) Baglanti denetimi. RX surekli 0 ise "enerjisiz", hata yagmuru uretilmez.
    for (uint8_t m = 0; m < VESC_SAYISI; m++) {
        vesc_telemetri_t *t = &s_tel[m];
        if (t->son_cevap_ms != 0 &&
            simdi_ms - t->son_cevap_ms > AYAR_VESC_CEVAP_ZAMAN_ASIMI_MS) {
            if (t->baglanti) {
                t->baglanti = false;
                t->enerjisiz = sc_hat_dusuk(m);
                t->rpm = 0;
                t->erpm = 0;
                olay_bildir(t->enerjisiz ? IKA_OLAY_SEVIYE_BILGI : IKA_OLAY_SEVIYE_HATA,
                            t->enerjisiz ? OLAY_VESC_ENERJISIZ : OLAY_VESC_ZAMAN_ASIMI, m);
            }
        }
    }
}

const vesc_telemetri_t *vesc_telemetri(uint8_t motor) {
    return (motor < VESC_SAYISI) ? &s_tel[motor] : &s_tel[0];
}

bool vesc_arac_hareketli(int32_t rpm_esigi) {
    for (uint8_t m = 0; m < VESC_SAYISI; m++) {
        int32_t r = s_tel[m].rpm;
        if (r < 0) r = -r;
        if (r > rpm_esigi) return true;
    }
    return false;
}

bool vesc_arac_durdu(int32_t rpm_esigi) {
    // KE-12: dort tekerin de |rpm| esigin altinda olmasi gerekir.
    // Cevap vermeyen VESC "duruyor" sayilmaz; enerjisiz olan sayilir.
    for (uint8_t m = 0; m < VESC_SAYISI; m++) {
        const vesc_telemetri_t *t = &s_tel[m];
        if (t->enerjisiz) continue;
        if (!t->baglanti) return false;
        int32_t r = t->rpm;
        if (r < 0) r = -r;
        if (r > rpm_esigi) return false;
    }
    return true;
}

uint32_t vesc_hata_sayaci() { return s_hata; }



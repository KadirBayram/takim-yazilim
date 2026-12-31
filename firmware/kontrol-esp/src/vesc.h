// vesc.h -- Flipsky 75100 VESC UART protokolu (KE-07, KE-08, KE-10).
// Paket: 0x02 [uzunluk] [veri] [crc16 XMODEM] 0x03
#ifndef VESC_H
#define VESC_H

#include <stdint.h>
#include <stdbool.h>

#define VESC_SAYISI 4

typedef struct {
    bool baglanti;             // VESC cevap veriyor
    bool enerjisiz;            // RX hatti surekli 0 (kontaktor acik)
    int32_t rpm;               // mekanik rpm
    int32_t erpm;
    int16_t akim_motor;        // 0.01 A
    int16_t akim_giris;        // 0.01 A
    uint16_t gerilim_giris;    // 0.01 V
    int16_t sicaklik_fet;      // 0.1 C
    int16_t sicaklik_motor;    // 0.1 C
    int16_t duty;              // 0.1 %
    int32_t takometre;
    uint8_t hata;              // mc_fault_code
    uint32_t son_cevap_ms;
} vesc_telemetri_t;

void vesc_baslat();
// Hedef mekanik rpm'i yazar (yon isareti ve kutup cifti burada uygulanir).
void vesc_hedef_rpm(uint8_t motor, int32_t mekanik_rpm);
void vesc_hepsini_durdur();                    // dort motora da 0 rpm
// Periyodik gorevden cagrilir: komut gonderme, telemetri isteme, cevap ayristirma.
void vesc_dongu(uint32_t simdi_ms);
const vesc_telemetri_t *vesc_telemetri(uint8_t motor);
bool vesc_arac_hareketli(int32_t rpm_esigi);   // herhangi bir |rpm| esik ustunde
bool vesc_arac_durdu(int32_t rpm_esigi);       // dort tekerin de |rpm| <= esik (KE-12)
uint32_t vesc_hata_sayaci();

#endif // VESC_H



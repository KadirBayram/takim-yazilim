// led.h -- Durum LED'i desenleri (KE-25). Desen tablosu README'de.
#ifndef LED_H
#define LED_H
#include <stdint.h>
void led_baslat();
void led_dongu(uint32_t simdi_ms, uint8_t sistem_durumu);
#endif



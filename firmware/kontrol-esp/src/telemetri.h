// telemetri.h -- KE->T3 telemetri mesajlari (KE-10, KE-21).
#ifndef TELEMETRI_H
#define TELEMETRI_H
#include <stdint.h>
#include "durum_makinesi.h"
void telemetri_dongu(uint32_t simdi_ms, const dm_t *dm);
#endif



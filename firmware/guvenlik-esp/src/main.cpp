// Güvenlik ESP: yalnızca kurulum ve sabit periyotlu tek döngü. Kararlar lib/mantik'te.
#include <Arduino.h>
#include <esp_task_wdt.h>
#include "donanim.h"
#include "guvenlik_dugum.h"

#if defined(YARISMA) && defined(TEZGAH_MODU)
#error "TEZGAH_MODU yarisma derlemesinde kullanilamaz"
#endif

static const uint32_t GOREV_WATCHDOG_S = AYAR_GOREV_WATCHDOG_S;
static const uint32_t ISARET = 0x1CA5AFE5;

static GuvenlikDugum dugum;
static WatchdogDarbe watchdog;
static uint32_t sonraki_ms;

// NVS yazması flash'ı bekletir; döngüyü geciktirmesin diye ayrı, düşük öncelikli görevde yapılır.
static QueueHandle_t kayit_kuyrugu;
static void kayit_kuyruga(const Olay &o) { xQueueSend(kayit_kuyrugu, &o, 0); }
static void kayit_gorevi(void *)
{
    Olay o;
    for (;;) {
        if (xQueueReceive(kayit_kuyrugu, &o, portMAX_DELAY)) kayit_ekle(o);
    }
}

// TPS3430 reseti EN pininden gelir ve esp_reset_reason() bunu "güç verildi" olarak gösterebilir.
// Bu yüzden RAM'e işaret de bırakılır. İşaretin resetten sağ çıktığı KARTTA DOĞRULANMALI (T-07).
// Yanlış algılansa bile sonuç güvenlidir: iki durumda da ONAY elle sıfırlama ister.
RTC_NOINIT_ATTR static uint32_t calisiyordu;

static bool watchdog_reseti_mi(esp_reset_reason_t neden)
{
    bool ic = neden == ESP_RST_TASK_WDT || neden == ESP_RST_INT_WDT || neden == ESP_RST_WDT;
    return ic || (neden == ESP_RST_POWERON && calisiyordu == ISARET);
}

#ifdef TEZGAH_MODU
static void tezgah_komutu()
{
    if (!Serial.available()) return;
    char c = Serial.read();
    if (c == 'o') kayit_yazdir();
    if (c == 'h') dugum.mantik.tezgah_hata_temizle(millis());
    if (c == 'd') {
        GuvenlikGiris g = donanim_giris_oku();
        Serial.printf("durum=%d neden=0x%04X estop=%d kont_fb=%d vbat=%u mV\n", dugum.mantik.durum(),
                      dugum.mantik.neden(), g.estop_durum, g.kont_fb, (unsigned)g.vbat_mv);
    }
    if (c == 'k') { // T-07: ana döngüyü kasten kilitle
        Serial.println("Dongu kilitlendi, watchdog resetlemeli");
        for (;;) {}
    }
}
#else
static void tezgah_komutu()
{
    if (Serial.available() && Serial.read() == 'o') kayit_yazdir(); // yalnızca okuma (GE-10)
}
#endif

void setup()
{
    donanim_cikislari_sifirla();
    Serial.begin(115200);
    Serial.setTxTimeoutMs(0); // USB takılı değilken log döngüyü bekletmesin
    esp_reset_reason_t neden = esp_reset_reason();
    bool wd = watchdog_reseti_mi(neden);
    calisiyordu = ISARET;

    kayit_baslat();
    kayit_kuyrugu = xQueueCreate(16, sizeof(Olay));
    xTaskCreatePinnedToCore(kayit_gorevi, "kayit", 4096, nullptr, 1, nullptr, 0);
    donanim_baslat();

    esp_task_wdt_init(GOREV_WATCHDOG_S, true);
    esp_task_wdt_add(nullptr);
    uint32_t now = millis();
    dugum.baslat(now, wd, (uint8_t)neden, uart_gonder, kayit_kuyruga);
    watchdog.baslat(now);
    sonraki_ms = now;
}

void loop()
{
    uint32_t now = millis();
    for (int b = uart_oku(); b >= 0; b = uart_oku()) {
        dugum.bayt_geldi((uint8_t)b, now);
    }
    if ((int32_t)(now - sonraki_ms) < 0) return;
    sonraki_ms = now + IKA_GE_DONGU_MS;

    donanim_cikis_yaz(dugum.dongu(donanim_giris_oku(), now));
    donanim_led(dugum.mantik.durum(), now);
    tezgah_komutu();
    donanim_wdi_yaz(watchdog.adim(now)); // en sonda: bütün kontroller bitti
    esp_task_wdt_reset();
}

#include "donanim.h"
#include <Preferences.h>
#include "ayarlar.h"
#include "pinler.h"

static const uint8_t CIKISLAR[] = {ONAY_ESP, ON_SARJ, FREN_IZIN, WD_EN, WDI, LED_SAFE};
static const uint32_t VBAT_BOLUCU = AYAR_VBAT_BOLUCU;

void donanim_cikislari_sifirla()
{
    for (uint8_t pin : CIKISLAR) {
        digitalWrite(pin, LOW); // önce seviye, sonra yön: çıkış hiç 1 olmaz
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
    }
}

void donanim_baslat()
{
    pinMode(ESTOP_DURUM, INPUT);
    pinMode(KONT_FB, INPUT);
    analogSetPinAttenuation(VBAT_SNS, ADC_11db);
    Serial1.setTxBufferSize(512); // gönderme döngüyü bekletmesin
    Serial1.begin(IKA_HAT_KE_GE_BAUD, SERIAL_8N1, CTRL_RX, CTRL_TX);
}

// Kalibrasyon tablosu (GE-08). VARSAYIM: henüz ölçülmedi, olculen = gercek yazıldı.
// Tezgâhta 44, 51 ve 58 V verip "durum" komutundaki ham değeri "olculen" sütununa yaz.
struct KalibrasyonNoktasi { int32_t olculen_mv, gercek_mv; };
static const KalibrasyonNoktasi KALIBRASYON[3] = AYAR_VBAT_KALIBRASYON;

static uint32_t vbat_kalibre(int32_t olculen)
{
    int i = olculen < KALIBRASYON[1].olculen_mv ? 0 : 1;
    const KalibrasyonNoktasi &a = KALIBRASYON[i], &b = KALIBRASYON[i + 1];
    int32_t v = a.gercek_mv + (olculen - a.olculen_mv) * (b.gercek_mv - a.gercek_mv) / (b.olculen_mv - a.olculen_mv);
    return v > 0 ? (uint32_t)v : 0;
}

GuvenlikGiris donanim_giris_oku()
{
    GuvenlikGiris g;
    g.estop_durum = digitalRead(ESTOP_DURUM);
    g.kont_fb = digitalRead(KONT_FB);
    g.vbat_mv = vbat_kalibre((int32_t)(analogReadMilliVolts(VBAT_SNS) * VBAT_BOLUCU));
    return g;
}

void donanim_cikis_yaz(const GuvenlikCikis &c)
{
    digitalWrite(ONAY_ESP, c.onay_esp);
    digitalWrite(FREN_IZIN, c.fren_izin);
    digitalWrite(ON_SARJ, c.on_sarj);
    digitalWrite(WD_EN, c.wd_en);
}

void donanim_wdi_yaz(bool seviye) { digitalWrite(WDI, seviye); }

// LED desenleri: 16 adım x 100 ms, bit = 1 yanık. Tablo README'de.
void donanim_led(ika_guvenlik_durumu_t durum, uint32_t now_ms)
{
    static const uint16_t DESEN[] = {
        0x0000, // ACILIS: sönük
        0x0001, // BEKLEME: 1,6 s'de bir kısa
        0x3333, // ON_SARJ: hızlı
        0xFFFF, // HAZIR: sürekli
        0x00FF, // ACIL_DUR: yavaş yanıp söner
        0x0015, // HATA: üç kısa
    };
    digitalWrite(LED_SAFE, (DESEN[durum] >> ((now_ms / AYAR_LED_ADIM_MS) % 16)) & 1);
}

void uart_gonder(const uint8_t *veri, size_t boy)
{
    if ((size_t)Serial1.availableForWrite() >= boy) { // yer yoksa paketi at, döngüyü bekletme
        Serial1.write(veri, boy);
    }
}

int uart_oku() { return Serial1.read(); }

// --- Olay kaydı ------------------------------------------------------------
static const uint8_t KAYIT_SAYISI = AYAR_NVS_KAYIT_SAYISI;
static Preferences nvs;
static uint32_t kayit_no = 0;

static void anahtar_yap(char *s, size_t boy, uint32_t no) { snprintf(s, boy, "o%u", (unsigned)(no % KAYIT_SAYISI)); }

void kayit_baslat()
{
    nvs.begin("olaylar", false);
    kayit_no = nvs.getUInt("no", 0);
}

void kayit_ekle(const Olay &o)
{
    if (o.kod == IKA_OLAY_KOD_SIFIRLAMA_REDDEDILDI) {
        return; // operatör art arda basabilir, flash'ı yormayalım
    }
    char anahtar[8];
    anahtar_yap(anahtar, sizeof(anahtar), kayit_no);
    nvs.putBytes(anahtar, &o, sizeof(o));
    nvs.putUInt("no", ++kayit_no);
}

void kayit_yazdir()
{
    uint32_t ilk = kayit_no > KAYIT_SAYISI ? kayit_no - KAYIT_SAYISI : 0;
    for (uint32_t no = ilk; no < kayit_no; no++) {
        char anahtar[8];
        Olay o;
        anahtar_yap(anahtar, sizeof(anahtar), no);
        if (nvs.getBytes(anahtar, &o, sizeof(o)) == sizeof(o)) {
            Serial.printf("#%u seviye=%u kod=%u deger=%d\n", (unsigned)no, o.seviye, o.kod, (int)o.deger);
        }
    }
}

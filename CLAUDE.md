# CLAUDE.md: Minval İKA yazılım deposu

Bu dosyayı her oturumun başında oku. Burada aracın mimarisi, depo düzeni ve uyulması zorunlu kurallar var.
Donanım ayrıntıları (pin haritaları, I2C adresleri, kapı mantığı): `docs/donanim.md`.
Bütün mesajların tek kaynağı: `protokol/mesajlar.yaml`.

`[VARSAYIM]` ile işaretli her şey henüz Ihsan tarafından onaylanmamıştır. Onaylanmış gibi kullanma; koda sabit olarak gömme, tek bir yapılandırma yerinde tut ve yanına `// VARSAYIM` yorumu koy.

---

## 1. Proje ve ekip

- TEKNOFEST İnsansız Kara Aracı (İKA) yarışması, Minval Teknoloji Takımı. Şartname: TEKNOFEST 2026 İKA V1.3.
- Depo sahibi: Ihsan (elektronik ekibi, ikart kartının tasarımcısı).
- Gömülü yazılım ekibi **yeni başlıyor**. Bu yüzden:
  - Kod basit, kısa fonksiyonlu ve Türkçe yorumlu olmalı. Akıllıca ama okunmaz kod yazma.
  - Donanıma dokunan katman ince kalmalı. Mantık bilgisayarda birim testle denenebilmeli.
  - Her yeni modülün yanında "nasıl çalıştırılır" yazan kısa bir README olmalı.
- Dil: Ihsan ile ve dokümanlarda **Türkçe**. Kodda tanımlayıcılar ASCII Türkçe (`dogrusal_hiz`, `acil_dur`); ğ, ş, ı gibi harfler tanımlayıcıda kullanılmaz. `[VARSAYIM: isimlendirme dili]`
- Ihsan adım adım ve kısa anlatım ister. Bir seferde tek konu, tek adım. Çok sayıda değişikliği tek mesaja yığma; her adımın sonunda dur, ne yaptığını 3-5 satırda özetle, onay bekle.

## 2. Sistem mimarisi (kısa)

```
 YER İSTASYONU (YKİ)                                     ARAÇ
 ┌──────────────────────────┐   Wi-Fi 5 GHz / LTE   ┌────────┐  Ethernet  ┌──────────────┐ UART 230400 ┌──────────────────────┐
 │ İstasyon ESP32-S3 ─USB─► │ ◄──────────────────►  │ Router │ ◄────────► │ T3 Gemstone  │ ◄─────────► │ ikart                │
 │ PC: yki-kopru + web UI   │        UDP            │ (+LTE) │            │ ROS 2 Humble │             │  Kontrol ESP32-S3    │──► 4× VESC (UART, izole)
 └──────────────────────────┘                       └───┬────┘            └──────────────┘             │  Güvenlik ESP32-S3   │──► PDB (kontaktör, fren, yükler)
                                                        │  Wi-Fi (doğrudan, UDP)                       └──────────┬───────────┘
                                                        └──────────────────────────────────────────────► Güvenlik ESP
```

| Birim | Görevi |
|---|---|
| **İstasyon ESP32-S3** (`firmware/yki-esp`) | Joystick, pot, buton, anahtar ve istasyon E-STOP'unu okur, USB (CDC seri) ile PC'ye yollar. TM1637 gösterge, LED, buzzer sürer. Wi-Fi kullanmaz. |
| **YKİ PC** (`arayuz/`) | `yki-kopru`: USB'den istasyonu okur, araca UDP komut ve heartbeat yollar, telemetriyi alır, web arayüzüne WebSocket ile verir. Web arayüzü tarayıcıda çalışır. |
| **Router** | Araçta. Wi-Fi + LTE. T3'e Ethernet ile bağlı. Güvenlik ESP'si de bu ağa kendi Wi-Fi'ı ile bağlanır. |
| **T3 Gemstone O1** (`t3/`) | Ubuntu 22.04, ARM64, TI AM67A. ROS 2 Humble. Kameralar (3 adet), LiDAR (Hesai XT16, Ethernet), IMU, GPS, kayıt, canlı yayın, otonomi. YKİ komutlarını kontrol ESP'sine iletir. |
| **Kontrol ESP32-S3** (`firmware/kontrol-esp`) | T3'ten komut alır. 4 VESC'i 2× SC16IS752 (I2C→UART) üzerinden sürer ve telemetri okur. Yükler (far, stop, ikaz, buzzer, yedek, lazer), 2 taret step motoru (TMC2209 STEP/DIR), 2 servo, fren isteği. Ek I2C sensörler: MPU-6050, LM75BD, ADS1115, PDB'deki INA238. Güvenlik kararı **vermez**. |
| **Güvenlik ESP32-S3** (`firmware/guvenlik-esp`) | Şartname 7.8 gereği ayrı güvenlik alt sistemi. Kontaktör ONAY'ı, fren izni, ön şarj, E-STOP ve kontaktör geri bildirimi, VBAT ölçümü. Harici watchdog TPS3430. YKİ heartbeat'ini ve istasyon E-STOP'unu **kendi Wi-Fi'ı üzerinden doğrudan** alır (karar: 07.12.2026). |
| **PDB** | Ayrı kart (tasarımcı: Enes). Regülatörler, sigortalar, yük anahtarları, kontaktör ve fren sürücüleri. ikart'tan 3,3 V lojik sinyallerle sürülür. Yazılım yok. |
| **4× VESC** (Flipsky 75100 Pro V2.0) | Hub motor sürücüleri. Her biri ayrı UART, 115200 baud, optokuplörlü. VESC'in kendi protokolü (bkz. bölüm 5.4). |

Güç zinciri: Batarya 16S LiFePO4 51,2 V (tam dolu 58,4 V) → sigorta → şalter → PDB → E-STOP → kontaktör (normalde açık) → 4× VESC. Fren yaylıdır (enerji yokken sıkar), beslemesi E-STOP'tan bağımsızdır.

Araç: 4 hub motor, skid steer (sol/sağ teker çiftleri). Kütle 180 kg civarı. `[VARSAYIM: kütle ve teker çapı değişebilir, simülatörde parametre olarak tut]`

## 3. Depo düzeni

```
ika-yazilim/
├── CLAUDE.md
├── docs/donanim.md              # pin haritaları, adresler, kapı mantığı
├── protokol/
│   ├── mesajlar.yaml            # TEK KAYNAK. Elle düzenlenen tek protokol dosyası
│   ├── uretici/uret.py          # yaml → C, TypeScript, Python
│   ├── test_vektorleri/         # üreticinin yazdığı örnek paketler (3 dil de bunlarla test edilir)
│   └── uretilen/                # ÜRETİLİR, elle düzenlenmez (ts/, python/). C çıktısı: firmware/ortak/include/ika_mesajlar.h
├── firmware/
│   ├── ortak/                   # COBS, CRC16, çerçeve kodu (C, platformdan bağımsız) + üretilen C başlığı
│   ├── kontrol-esp/             # PlatformIO, Arduino çatısı
│   ├── guvenlik-esp/            # PlatformIO, Arduino çatısı, ayrı proje
│   └── yki-esp/                 # PlatformIO, Arduino çatısı
├── t3/                          # ROS 2 Humble çalışma alanı (src/ altında paketler)
├── arayuz/
│   ├── kopru/                   # yki-kopru: Node.js + TypeScript (USB seri + UDP + WebSocket)
│   └── web/                     # tarayıcı arayüzü
└── simulator/                   # sanal araç (Python): T3 + güvenlik ESP + ikart'ı taklit eder
```

## 4. Seçilen teknolojiler

| Alan | Seçim | Durum |
|---|---|---|
| ESP yazılımı | **PlatformIO + Arduino çatısı** (ESP32-S3) | Karar (17.12.2026) |
| ESP birim testleri | PlatformIO `native` ortamı + Unity | Öneri |
| T3 | **ROS 2 Humble**, Ubuntu 22.04, düğümler Python (`rclpy`) | Karar (17.12.2026) |
| Arayüz | **Web tabanlı** | Karar (17.12.2026) |
| Web çatısı | Vite + React + TypeScript | `[VARSAYIM]` |
| YKİ köprüsü | Node.js + TypeScript (`serialport`, `dgram`, `ws`) | `[VARSAYIM]` |
| Canlı video | T3'te MediaMTX, tarayıcıya WebRTC (H.264 donanım kodlayıcı) | `[VARSAYIM]` |
| LiDAR/harita görüntüsü | İleride `rosbridge` veya Foxglove. Sürüş komutları için **kullanılmaz** | `[VARSAYIM]` |
| Simülatör | Python 3.10+ | `[VARSAYIM]` |

Neden komutlar rosbridge ile değil kendi UDP protokolümüzle gidiyor: (1) güvenlik ESP'si ROS konuşamaz ama YKİ heartbeat'ini doğrudan almak zorunda, (2) LTE'de TCP/WebSocket gecikmesi ve takılması sürüş için uygun değil, (3) aynı ikili mesajlar her yerde kullanılınca tek tanım yeter.

## 5. Haberleşme

Bütün mesajlar `protokol/mesajlar.yaml`'da tanımlıdır. **Elle mesaj yapısı yazma.** Yeni mesaj veya alan gerekiyorsa önce yaml'ı değiştir, `uret.py`'yi çalıştır, sonra kodu yaz. yaml'daki `surum` artırılır.

### 5.1 Çerçeve (bütün hatlarda aynı)

```
[tip u8][sira u16][veri ...][crc16 u16]        (bütün çok baytlı alanlar little-endian)
```
- CRC: **CRC-16/CCITT-FALSE** (poly 0x1021, başlangıç 0xFFFF, yansıtma yok). "123456789" → 0x29B1. CRC, tip+sıra+veri üzerinden hesaplanır.
- UART ve USB hatlarında çerçeve **COBS** ile kodlanır ve sonuna `0x00` eklenir. UDP'de COBS yoktur (datagram zaten sınırlıdır), CRC yine vardır.
- Uzunluk alanı yok: veri uzunluğu tipten bilinir. Uzunluğu tutmayan paket reddedilir.
- Tanımsız enum değeri veya tanımsız bit 1 gelirse de paket reddedilir; reddedilenler sayılıp telemetride gösterilir. Protokol sürümü uyuşmazsa araç sürülmez. Ayrıntı: `mesajlar.yaml` başlığı.
- Sıra numarası her gönderen için ayrı sayılır. Alıcı kayıp ve çift paketi sayar (Wi-Fi ile LTE aynı anda açıkken çift paket normaldir, atılır).

### 5.2 Hatlar

| Hat | Fiziksel | Ayar |
|---|---|---|
| `IST_PC` | İstasyon ESP ↔ PC, USB CDC | COBS. Baud USB'de anlamsız; 115200 yazılır |
| `YKI_T3` | PC ↔ T3, UDP | T3 portu 47000, YKİ portu 47001 `[VARSAYIM]` |
| `YKI_GE` | PC ↔ Güvenlik ESP, UDP | GE portu 47002 `[VARSAYIM]` |
| `T3_KE` | T3 ↔ Kontrol ESP, UART | **230400 baud, 8N1, COBS** (karar 15.10.2026). T3 tarafı UART-WKUP0 (header pin 18 TX / 26 RX, device tree gerekebilir) |
| `KE_GE` | Kontrol ESP ↔ Güvenlik ESP, UART (kart içi) | 115200 baud `[VARSAYIM]` |
| `KOPRU_WEB` | yki-kopru ↔ tarayıcı, WebSocket | Aynı mesajlar JSON olarak (alan adları yaml ile aynı) |

IP adresleri (router, T3, güvenlik ESP) henüz belirlenmedi: `[VARSAYIM]` T3 192.168.10.2, güvenlik ESP 192.168.10.3, YKİ PC 192.168.10.100. Tek yapılandırma dosyasında tut.

LTE yolu: operatör ağında doğrudan erişim olmadığı için VPN (WireGuard önerisi). Güvenlik ESP'sine de ulaşılabilmesi için VPN'in **router'da** sonlanması gerekir. `[VARSAYIM: LTE router modeli seçilmedi]`

### 5.3 Zaman aşımları

| Kaynak → alıcı | Periyot | Zaman aşımı | Zaman aşımında ne olur | Durum |
|---|---|---|---|---|
| YKİ → T3 (`YKI_SURUS` heartbeat yerine geçer) | 50 ms | 500 ms | T3 sıfır hız gönderir, sistem ACIL_DUR | `[VARSAYIM]` |
| YKİ → Güvenlik ESP (`YKI_GUVENLIK`) | 50 ms | 1000 ms | ONAY ve FREN_IZIN kesilir, kilitlenir | `[VARSAYIM]`, Wi-Fi/LTE geçiş süresinden uzun olmalı |
| T3 → Kontrol ESP (`HEARTBEAT`) | **200 ms** (karar) | 600 ms | Motor komutu 0, FREN_ISTEK 0, lazer kapalı, GE'ye bildirilir | zaman aşımı `[VARSAYIM]` |
| Kontrol ESP ↔ Güvenlik ESP | 50 ms | 300 ms | GE: ONAY ve FREN_IZIN keser. KE: motor komutu 0 | `[VARSAYIM]` |
| Kontrol ESP → VESC | 20 ms (50 Hz) | VESC ayarı (VESC Tool "timeout") | VESC motoru bırakır | `[VARSAYIM]` |
| Güvenlik ESP → TPS3430 WDI | ~160 ms | donanım penceresi ~113–225 ms | WDO güvenlik ESP'sini resetler, ONAY donanımla düşer | donanım |

Değerler sahada (özellikle LTE gecikmesi ölçüldükten sonra) kesinleşecek. Bütün değerler tek dosyada (`protokol/mesajlar.yaml` → `sabitler`) tutulur.

### 5.4 VESC protokolü (bizim değil)

Kontrol ESP'si VESC'in kendi UART protokolünü konuşur: `0x02, uzunluk, veri, CRC16, 0x03`. VESC CRC'si **CRC-16/XMODEM** (başlangıç 0x0000; "123456789" → 0x31C3), bizimkinden farklı. Komut numaraları `vedderb/bldc` deposundaki `datatypes.h`'den alınır ve teyit edilir. Kullanılacaklar: `COMM_SET_RPM` (öneri, hız modu) `[VARSAYIM: rpm mi akım mı açık]`, `COMM_GET_VALUES`. Bu kod `firmware/kontrol-esp/lib/vesc/` altında, bilgisayarda test edilebilir şekilde yazılır.

## 6. Güvenlik kuralları (ihlal edilmez)

1. **0 = güvenli.** ikart'taki her çıkışta 0: kontaktör açık, fren sıkılı, yükler kapalı, step sürücüler boşta. Açılışta ve resette bütün çıkışlar 0 yazılır, sonra mantık başlar.
2. **Güvenlik ESP'si yalnızca güvenlik işi yapar.** Ona sensör, ekran, ek çevre birimi, büyük kütüphane eklenmez (Ihsan'ın kuralı, 07.12.2026). Kodu kontrol ESP kodundan ayrıdır; yalnızca `firmware/ortak/` ve üretilen protokol başlığını paylaşır.
3. **Haberleşme koparsa araç durur** (şartname 7.8, otonom modda da). Hiçbir zaman aşımı kontrolü "test için" kapatılmaz. Tezgâh testi gerekiyorsa ayrı derleme bayrağıyla (`TEZGAH_MODU`) yapılır ve yarışma derlemesinde bu bayrak derlenemez olmalı (`#error`).
4. **E-STOP kilitlenir.** ACIL_DUR'dan çıkış yalnızca E-STOP bırakılmış, bütün heartbeat'ler geliyor ve operatör YKİ'den `ACIL_DUR_SIFIRLA` gönderdiyse olur. Kendiliğinden harekete dönülmez.
5. **Lazer kuralları** (şartname 6.10, Tablo 5, ihlal −10 puan): lazer yalnızca 4 tekerin rpm'i sıfıra yakınken açılır; lazer açıkken sürüş ve taret komutları reddedilir; lazer en az 1 s açık kalır; en fazla 3 deneme. Kural T3'te **ve** kontrol ESP'sinde uygulanır (kontrol ESP son savunma hattı).
6. **Hız sınırı kontrol ESP'sinde sabittir.** T3 hatalı komut gönderse bile aşılmaz. İvme rampası uygulanır.
7. Donanım kapıları yazılımdan bağımsızdır (bkz. `docs/donanim.md`): kontaktör ONAY'ı, fren bırakma, step EN, servo PWM ve lazer, güvenlik tarafının izni olmadan çalışmaz. Yazılım bunlara güvenip kendi kontrollerini atlamaz.
8. Güvenlik ESP'si: tek ana döngü, sabit periyot (10 ms öneri). WDI darbesi yalnızca döngüdeki bütün kontroller bittiyse verilir. Döngüde bloklayan çağrı (`delay`, uzun Wi-Fi bekleme) yok.

## 7. Kod yazma kuralları

- **Katmanlar (her ESP projesinde):**
  - `src/main.cpp`: sadece kurulum ve döngü. Mantık yok.
  - `include/pinler.h`: **bütün pinler sadece burada.** Pin haritası `docs/donanim.md`'den kopyalanır. Pin haritası öneri aşamasındaysa dosyada yazılır.
  - `lib/donanim/`: GPIO, UART, I2C, LEDC sarmalayıcıları (ince).
  - `lib/mantik/`: durum makinesi, zaman aşımı, skid steer, lazer kilidi, rampalar. **Arduino başlığı içermez**, zamanı parametre olarak alır (`now_ms`). `pio test -e native` ile bilgisayarda test edilir.
- Dinamik bellek (`malloc`, `new`, `String`) mantık ve protokol kodunda kullanılmaz. Sabit boyutlu tampon.
- Üretilen dosyalar (`protokol/uretilen/`, `firmware/ortak/include/ika_mesajlar.h`) elle düzenlenmez. Başlarında "OTOMATİK ÜRETİLDİ" yazar.
- Her mantık modülü için test yazılır. Güvenlik ESP'sindeki her kural için en az bir "kötü durum" testi (E-STOP kablosu kopuk, heartbeat gelmiyor, kontaktör yapışmış).
- Bir değişiklik bittiğinde: ilgili testler çalıştırılır, sonuç kısaca yazılır. Test geçmeden "bitti" denmez.
- Commit mesajları Türkçe ve kısa. Bir commit bir konu.

## 8. Simülatör

`simulator/` gerçek aracın yerine geçer, böylece arayüz ve T3 kodu donanım olmadan geliştirilir.
- YKİ tarafına karşı: T3 ve güvenlik ESP'si gibi davranır (UDP 47000 ve 47002 portları).
- T3 köprüsüne karşı: kontrol ESP'si gibi davranır (sanal seri port, `socat` ile pty).
- Basit araç modeli: skid steer kinematiği, VESC telemetrisi (rpm, akım, sıcaklık), batarya düşüşü, kontaktör ve fren durumu.
- Arıza enjeksiyonu (klavye veya komut satırı): E-STOP, bağlantı kopması, paket kaybı ve gecikme, VESC hatası, düşük batarya, kontaktör yapışması.
- Simülatör de `protokol/uretilen/python` modülünü kullanır; ayrı mesaj tanımı yazılmaz.

## 9. Çalışma sırası

1. Protokol üreticisi + 3 dilde testler (test vektörleriyle karşılıklı doğrulama).
2. Simülatör (YKİ tarafı).
3. `yki-kopru` + web arayüzü iskeleti (simülatöre bağlanır).
4. İstasyon ESP yazılımı (`yki-esp`).
5. Kontrol ESP mantık katmanı + native testler, sonra donanım katmanı.
6. Güvenlik ESP mantık katmanı + native testler, sonra donanım katmanı.
7. T3 ROS 2 köprüleri (ikart köprüsü, YKİ köprüsü), kamera yayını.
8. Gerçek donanımla tezgâh testi (tekerler havada).

## 10. Onaylanmamış konular (kod bunlara göre esnek kalmalı)

| Konu | Şu anki varsayım |
|---|---|
| Pin haritaları | `docs/donanim.md`'deki tablolar şemada çizildi; kart üretilip test edilmedi |
| ikart Rev B düzeltmeleri (E-STOP ve lazer donanım kapıları, güvenlik ESP harici anten) | Önerildi (14.12.2026), uygulanıp uygulanmadığı bilinmiyor |
| Fren mantığı | FREN_BIRAK = FREN_IZIN VE FREN_ISTEK. Fren tipi ve adedi seçilmedi |
| VESC modu | rpm (hız) modu |
| Zaman aşımları, portlar, IP'ler | Bölüm 5.2 ve 5.3 |
| Web çatısı, köprü dili, video yolu | Bölüm 4 |
| Taret | 2 step (yatay/dikey, ev anahtarlı) + 2 servo çıkışı var; hangisinin nişan için kullanılacağı kesin değil, ikisi de desteklenir |
| İstasyon girişleri | `docs/donanim.md`'deki istasyon pin haritası (6 görev butonu, 3 pot) sayıları teyit edilmedi |
| Ön şarj bekleme süresi | Tezgâhta ölçülecek |

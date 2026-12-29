# Donanım özeti (yazılımın bilmesi gerekenler)

Kaynak: ikart GPIO Pin Raporu ve ikart şeması (Aralık 2026); sinyal lambası pinleri kart v3-6 bilgisine göre (takım, 29.12.2026). Kart henüz üretilmedi ve test edilmedi.
Pinler kodda **yalnızca** her projenin `include/pinler.h` dosyasında tanımlanır.

## 1. Kontrol ESP32-S3 (U8, ESP32-S3-WROOM-1 N16R8)

| GPIO | Net | Yön | Not |
|---|---|---|---|
| IO4 | PDB_OK | giriş (ADC) | PDB 5 V var mı (22k/33k bölücü) |
| IO5 | STEP_ISTEK | çıkış | Step sürücü EN isteği. Donanımda KONT_ONAY ile VE'lenir |
| IO6 | V12_SNS | ADC1 | 12 V ölçümü (R 100k/22k: 12 V → 2,16 V) |
| IO7 | LAZER_EN | çıkış | Lazer (5 V, ikart üstünde Q6/Q7 ile) |
| IO8 | FAR_EN | çıkış | → PDB |
| IO9 | STOP_EN | çıkış | → PDB (stop lambası) |
| IO10 | IKAZ_EN | çıkış | → PDB (döner ikaz lambası) |
| IO11 | BUZZER_EN | çıkış | → PDB (12 V buzzer) |
| IO12 | STEP_DIKEY | çıkış | TMC2209 #2 STEP |
| IO13 | SINYAL_SOL_EN | çıkış | → PDB (sol sinyal lambası; eski şemada YEDEK_EN) |
| IO3 | SINYAL_SAG_EN | çıkış | → PDB (sağ sinyal lambası, kart v3-6). Strapping pini: resette dışarıdan 1'e çekilmemeli |
| IO14 | SERVO1_PWM | çıkış | 50 Hz. Donanımda KONT_ONAY ile VE'lenir |
| IO15 | SAFE_TX | UART | → güvenlik ESP |
| IO16 | SAFE_RX | UART | ← güvenlik ESP |
| IO17 | T3_TX | UART | → T3 (230400) |
| IO18 | T3_RX | UART | ← T3 |
| IO19 / IO20 | USB D− / D+ | | Native USB (programlama, log, tezgâh komut satırı) |
| IO21 | SERVO2_PWM | çıkış | 50 Hz, KONT_ONAY ile VE'li |
| IO38 | SC_RESET | çıkış | iki SC16IS752'nin RESET'i, aktif düşük |
| IO39 | SC_IRQ | giriş | iki SC16IS752 IRQ'su birleşik (açık drenaj, aktif düşük) |
| IO40 | DIR_DIKEY | çıkış | TMC2209 #2 DIR |
| IO41 | I2C_SDA | | 4,7 kΩ pull-up |
| IO42 | I2C_SCL | | |
| IO43 | HOME_DIKEY | giriş | ev anahtarı, basınca 0. Açılışta ROM logu basar |
| IO44 | HOME_YATAY | giriş | ev anahtarı, basınca 0 |
| IO47 | FREN_ISTEK | çıkış | 1 = freni bırakmak istiyorum |
| IO48 | LED_CTRL | çıkış | mavi LED |
| IO1 | STEP_YATAY | çıkış | TMC2209 #1 STEP |
| IO2 | DIR_YATAY | çıkış | TMC2209 #1 DIR |
| IO0, IO45, IO46 | — | | strapping, kullanılmaz |
| IO35–IO37 | — | | PSRAM'a ayrılmış, kullanılmaz |

TMC2209: bağımsız STEP/DIR modu, 1/16 mikroadım (MS1=MS2=1), UART kullanılmıyor, akım VREF ile ~1,2 A RMS.

### I2C adresleri (kontrol ESP hattı, 7 bit)

| Adres | Parça | Görev |
|---|---|---|
| 0x40 | INA238 (PDB'de, J17) | batarya akım/gerilim/güç |
| 0x48 | SC16IS752 #1 (U13) | kanal A = M1 sol ön, kanal B = M2 sol arka |
| 0x49 | SC16IS752 #2 (U14) | kanal A = M3 sağ ön, kanal B = M4 sağ arka |
| 0x4B | ADS1115 (U19) | AIN0 NTC1, AIN1 NTC2, AIN2 su sensörü (100k pull-up), AIN3 VSYS/2 |
| 0x4F | LM75BD (U18) | kart sıcaklığı |
| 0x68 | MPU-6050 (U17) | ivme + jiroskop (INT bağlı değil) |

SC16IS752: 14,7456 MHz kristal, VESC hattı 115200 baud. Adresler datasheet tablosundan doğrulanmalı.
SC16IS752 GPIO0-3 (#1) ve GPIO0-1 (#2): J18 yedek G/Ç (EXT_IO1-6), I2C üzerinden yavaş işler için.
VESC RX yolunda optokuplör + Schmitt tersleyici var; mantık seviyesi yazılıma normal (terslenmemiş) gelir.

## 2. Güvenlik ESP32-S3 (U10)

| GPIO | Net | Yön | Not |
|---|---|---|---|
| IO4 | VBAT_SNS | ADC1 | 200k (PDB'de) / 10k bölücü: 58,4 V → 2,78 V. Çok noktalı kalibrasyon gerekir |
| IO5 | ESTOP_DURUM | giriş | 0 = normal, **1 = basılı veya kablo kopuk** (NC kontak + pull-up) |
| IO6 | KONT_FB | giriş | kontaktör yardımcı kontağı |
| IO7 | ONAY_ESP | çıkış | kontaktör onayı (VE kapısına) |
| IO8 | WDI | çıkış | TPS3430 watchdog darbesi |
| IO9 | WD_EN | çıkış | 1 = watchdog etkin (100k pull-down: açılışta kapalı) |
| IO10 | ON_SARJ | çıkış | ön şarj rölesi (PDB) |
| IO11 | FREN_IZIN | çıkış | fren bırakma izni |
| IO12 | LED_SAFE | çıkış | sarı LED |
| IO17 / IO18 | CTRL_TX / CTRL_RX | UART | kontrol ESP ile |
| IO19 / IO20 | USB2 D− / D+ | | iç USB-C, sadece programlama |

Watchdog (TPS3430): SET0 = 1, SET1 = WD_EN. Pencere ~113–225 ms, WDI'yi ~160 ms'de bir darbele. WDO, güvenlik ESP'sinin EN pinine bağlı: beslenmezse ESP resetlenir, ONAY donanımla düşer. Açılışta WD_EN = 0; kurulum bitince 1 yapılır.

**Bu ESP'ye başka hiçbir şey bağlanmaz** (Ihsan'ın kuralı).

## 3. Donanım kapıları (yazılımdan bağımsız)

| Çıkış (PDB'ye/yüke) | Mantık | Durum |
|---|---|---|
| KONT_ONAY (kontaktör) | ONAY_ESP VE EN_SAFE (watchdog sağlıklı) | çizildi |
| | … VE ESTOP_OK | Rev B önerisi |
| FREN_BIRAK | FREN_IZIN (GE) VE FREN_ISTEK (KE) | çizildi, fren mantığı onay bekliyor |
| | … VE ESTOP_OK | Rev B önerisi |
| Step sürücü EN | STEP_ISTEK VE KONT_ONAY | çizildi |
| Servo PWM 1/2 | SERVOx_PWM VE KONT_ONAY | çizildi |
| Lazer | LAZER_EN VE KONT_ONAY | Rev B önerisi (öncesinde yalnızca LAZER_EN) |

Bütün çıkışlarda 100 kΩ pull-down var: ESP resetteyken her şey 0 (güvenli).

## 4. Güvenlik ESP önerilen sıralama (açılış)

1. Bütün çıkışlar 0. WD_EN = 0.
2. Kontroller: E-STOP bırakılmış, VBAT > VBAT_KESME_MV, KONT_FB = açık, KE ve YKİ heartbeat'leri geliyor.
3. Operatör `ACIL_DUR_SIFIRLA` gönderir.
4. WD_EN = 1, WDI darbelenmeye başlar.
5. ON_SARJ = 1, bekleme (süre tezgâhta ölçülecek).
6. ONAY_ESP = 1 → KONT_FB kapalı olmalı (olmazsa HATA). ON_SARJ = 0.
7. FREN_IZIN = 1 (fren yine de KE'nin FREN_ISTEK'i olmadan bırakılmaz).
Herhangi bir kontrol bozulursa: ONAY_ESP = 0, FREN_IZIN = 0, ACIL_DUR (kilitli).

## 5. İstasyon ESP32-S3 (YKİ kartı, N16R8, sadece USB ile beslenir)

| GPIO | Net | Not |
|---|---|---|
| IO1 / IO2 | SURUS_X / SURUS_Y | ADC1, sürüş kolu potları |
| IO4 / IO5 | TARET_X / TARET_Y | ADC1, taret joystick (3,3 V ile beslenir) |
| IO6 / IO7 / IO8 | POT1 / POT2 / POT3 | ADC1. POT1 = hız sınırı |
| IO9 | YEDEK_AN | ADC1 |
| IO15, IO16, IO17, IO18, IO21, IO47 | BTN1–BTN6 | görev butonları, basınca 0 |
| IO11 | ESTOP_IN | **NC kontak: 0 = normal, 1 = basılı veya kablo kopuk** |
| IO12 | TETIK | sürüş kolu tetiği |
| IO13 | KIRMIZI_BTN | sürüş kolu kırmızı buton |
| IO14 | TARET_SW | taret joystick butonu |
| IO38 | MOD_SW | manuel / otonom anahtarı |
| IO39 | FAR_SW | far anahtarı |
| IO40 | LAZER_SW | kapaklı lazer anahtarı |
| IO41 / IO42 | TM_CLK / TM_DIO | TM1637 gösterge (I2C değil) |
| IO3 | LED_BAG | bağlantı LED'i |
| IO48 | LED_ESTOP | E-STOP LED'i |
| IO10 | BUZZER | 5 V aktif buzzer (2N7002 ile) |
| IO43 / IO44 | DBG_TX / DBG_RX | yedek / hata ayıklama |

Buton, pot sayıları ve atamaları teyit edilmedi (`[VARSAYIM]`).

## 6. T3 Gemstone O1

- Ubuntu 22.04 (jammy) ARM64, TI AM67A. Doküman: https://docs.t3gemstone.org/tr/development
- ikart UART: UART-WKUP0, header pin 18 (TX) / 26 (RX), 3,3 V. Device tree ayarı gerekebilir; pinler doğrulanmalı.
- Kameralar: ön ve arka 2 CSI portunda, nişan kamerası USB (UVC) `[VARSAYIM: dağılım değişebilir]`. 3 kameranın kaydı hakeme teslim edilir (şartname 6.14).
- LiDAR: Hesai XT16, Ethernet UDP (varsayılan 192.168.1.201, veri portu 2368). Öneri: T3'te ayrı USB-Ethernet adaptörü.
- IMU ve GPS (M8N) T3'e bağlı. Pusula yok.

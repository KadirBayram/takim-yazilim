// OTOMATİK ÜRETİLDİ. ELLE DÜZENLEMEYİN.
// Kaynak: protokol/mesajlar.yaml (surum 0.3)
// Üretici: protokol/uretici/uret.py
/* eslint-disable */

// ---------------------------------------------------------------------------
// Sabitler
// ---------------------------------------------------------------------------
export const PROTOKOL_SURUM = 3; // "surum" 0.3. surum her artınca bu da artar
export const YKI_SURUS_PERIYOT_MS = 50; // VARSAYIM
export const YKI_T3_ZAMAN_ASIMI_MS = 500; // VARSAYIM
export const YKI_GE_PERIYOT_MS = 50; // VARSAYIM
export const YKI_GE_ZAMAN_ASIMI_MS = 1000; // VARSAYIM (GE'de YKI_GUVENLIK zaman aşımı; Wi-Fi/LTE geçişinden uzun olmalı)
export const TARET_PERIYOT_MS = 50; // VARSAYIM
export const T3_KE_HEARTBEAT_MS = 200; // KARAR (15.10.2026)
export const T3_KE_ZAMAN_ASIMI_MS = 600; // VARSAYIM (3 heartbeat)
export const KE_GE_PERIYOT_MS = 50; // VARSAYIM
export const KE_GE_ZAMAN_ASIMI_MS = 300; // VARSAYIM
export const VESC_KOMUT_PERIYOT_MS = 20; // VARSAYIM
export const GE_DONGU_MS = 10; // öneri
export const HIZ_SINIRI_MM_S = 3000; // takım onayı 29.12.2026 (~11 km/h motor hızına göre). Kontrol ESP'de sabit üst sınır
export const ACISAL_HIZ_SINIRI_MRAD_S = 2000; // takım onayı 29.12.2026 (2 rad/s)
export const IVME_SINIRI_MM_S2 = 1500; // takım onayı 29.12.2026
export const TEKER_YARICAPI_MM = 203; // takım onayı 29.12.2026 (8 inç)
export const IZ_GENISLIGI_MM = 800; // VARSAYIM (sol-sağ teker merkezleri arası, mekanikten alınacak)
export const ARAC_DURDU_RPM_ESIGI = 0; // takım onayı 29.12.2026. |rpm| <= eşik ise araç durmuş sayılır
export const LAZER_MIN_SURE_MS = 1000;
export const LAZER_MAX_DENEME = 3;
export const LAZER_MAX_SURE_MS = 3000; // VARSAYIM (üst sınır; KE süreyi bununla kırpar)
export const ACIL_DUR_SIFIRLA_KODU = 0xA55A; // yanlışlıkla sıfırlamayı önlemek için sabit kod
export const VBAT_UYARI_MV = 48000; // VARSAYIM
export const VBAT_KESME_MV = 44500; // VARSAYIM (VESC LVC 44 V'un biraz üstü)
export const VBAT_HISTEREZIS_MV = 1000; // VARSAYIM (kesmeden sonra bu kadar yükselmeden sıfırlama kabul edilmez)
export const VBAT_OLCUM_UST_MV = 65000; // VARSAYIM (bunun üstü ölçüm hatası sayılır; tam dolu batarya 58,4 V)
export const ON_SARJ_SURE_MS = 1000; // GEÇİCİ (takım, 29.12.2026). Tezgâhta ölçülüp değiştirilecek
export const KONTAKTOR_SURE_MS = 200; // kontaktörün çekme/bırakma için tanınan süre (GE-07)
export const WDI_PERIYOT_MS = 160; // TPS3430 penceresi 113-225 ms
export const KUTUP_CIFTI = 15; // VARSAYIM! Motor etiketinden/VESC Tool'dan alınacak; yanlışsa hız yanlış olur
export const MOTOR_YON_SOL_ON = 1; // VARSAYIM (1 = düz, 0 = ters)
export const MOTOR_YON_SOL_ARKA = 1; // VARSAYIM
export const MOTOR_YON_SAG_ON = 0; // VARSAYIM
export const MOTOR_YON_SAG_ARKA = 0; // VARSAYIM
export const FREN_BIRAKMA_GECIKME_MS = 150; // VARSAYIM (fren açılmadan motor döndürülmez)
export const FREN_SIKMA_GECIKME_MS = 200; // VARSAYIM (araç durduktan sonra)
export const VESC_CEVAP_ZAMAN_ASIMI_MS = 500; // VARSAYIM (5 cevapsız telemetri isteği)
export const STEP_TUR_DARBE = 3200; // 1/16 mikroadım
export const TARET_DISLI_ORANI = 1; // VARSAYIM (mekanikten alınacak)
export const TARET_HIZ_SINIRI_CDEG_S = 3000; // VARSAYIM
export const TARET_EV_HIZI_CDEG_S = 500; // VARSAYIM
export const TARET_EV_MAX_CDEG = 36000; // VARSAYIM (ev sensörü bu açı içinde bulunmazsa hata)
export const TARET_YATAY_SINIR_CDEG = 17000; // VARSAYIM (kablo sarılması, +/-)
export const TARET_DIKEY_SINIR_CDEG = 4500; // VARSAYIM (+/-)
export const SERVO_SINIR_CDEG = 4500; // VARSAYIM (+/-; 1000-2000 us)
export const SERVO_HIZ_CDEG_S = 9000; // VARSAYIM
export const DEVRILME_SINIR_DERECE = 45; // gereksinim KE-18
export const CARPMA_SINIR_MG = 4000; // VARSAYIM
export const SICAKLIK_UYARI_C = 70; // VARSAYIM
export const SU_ESIGI_MV = 2000; // VARSAYIM (kuru ~3300 mV, ıslanınca düşer)
export const SONT_MIKROOHM = 500; // VARSAYIM (PDB'deki INA238 şöntü, Enes'ten alınacak)
export const HAT_YKI_T3_PORT_T3 = 47000; // portlar VARSAYIM
export const HAT_YKI_T3_PORT_YKI = 47001; // portlar VARSAYIM
export const HAT_T3_KE_BAUD = 230400;
export const HAT_KE_GE_BAUD = 115200; // baud VARSAYIM

// ---------------------------------------------------------------------------
// Enum'lar
// ---------------------------------------------------------------------------

export const Dugum = {
  YKI_PC: 1,
  ISTASYON_ESP: 2,
  T3: 3,
  KONTROL_ESP: 4,
  GUVENLIK_ESP: 5,
  SIMULATOR: 6,
} as const;
export type Dugum = (typeof Dugum)[keyof typeof Dugum];

// sistem_durumu: ORT-04 ortak durum makinesi
export const SistemDurumu = {
  ACILIS: 0,
  BEKLEME: 1, // motorlar enerjisiz veya hız 0, komut bekleniyor
  MANUEL: 2, // YKİ'den sürülüyor
  OTONOM: 3,
  ACIL_DUR: 4, // kilitli, yalnızca ACIL_DUR_SIFIRLA ile çıkılır
  HATA: 5,
} as const;
export type SistemDurumu = (typeof SistemDurumu)[keyof typeof SistemDurumu];

// guvenlik_durumu: Güvenlik ESP'sinin kendi durum makinesi
export const GuvenlikDurumu = {
  ACILIS: 0,
  BEKLEME: 1, // ONAY yok, sıfırlama bekleniyor
  ON_SARJ: 2, // ON_SARJ açık, DC bara doluyor
  HAZIR: 3, // ONAY verildi, kontaktör kapalı
  ACIL_DUR: 4,
  HATA: 5, // ör. kontaktör yapışması
} as const;
export type GuvenlikDurumu = (typeof GuvenlikDurumu)[keyof typeof GuvenlikDurumu];

export const ModIstek = {
  BEKLEME: 1,
  MANUEL: 2,
  OTONOM: 3,
} as const;
export type ModIstek = (typeof ModIstek)[keyof typeof ModIstek];

export const BaglantiYolu = {
  YOK: 0,
  WIFI: 1,
  LTE: 2,
} as const;
export type BaglantiYolu = (typeof BaglantiYolu)[keyof typeof BaglantiYolu];

export const LazerAdim = {
  IPTAL: 0,
  HAZIRLA: 1, // araç durdurulur, sürüş kilitlenir, nişan alınır (lazer kapalı)
  ATES: 2, // lazer sure_ms boyunca açılır (en az LAZER_MIN_SURE_MS)
} as const;
export type LazerAdim = (typeof LazerAdim)[keyof typeof LazerAdim];

// taret_cikis: VARSAYIM: nişan için hangisi kullanılacak kesin değil
export const TaretCikis = {
  STEP: 0,
  SERVO: 1,
} as const;
export type TaretCikis = (typeof TaretCikis)[keyof typeof TaretCikis];

export const TaretKontrol = {
  HIZ: 0, // yatay/dikey = hız (santiderece/s)
  KONUM: 1, // yatay/dikey = mutlak açı (santiderece)
} as const;
export type TaretKontrol = (typeof TaretKontrol)[keyof typeof TaretKontrol];

export const KosuIslem = {
  KAYIT_BASLA: 1,
  KAYIT_DUR: 2,
  PAS_HAKKI: 3,
  OTONOM_BASLA: 4,
  OTONOM_DUR: 5,
} as const;
export type KosuIslem = (typeof KosuIslem)[keyof typeof KosuIslem];

export const OlaySeviye = {
  BILGI: 0,
  UYARI: 1,
  HATA: 2,
} as const;
export type OlaySeviye = (typeof OlaySeviye)[keyof typeof OlaySeviye];

// olay_kod: OLAY.kod (u16) için. KURAL: verilen numara ASLA değişmez, yeni kod sona eklenir.
export const OlayKod = {
  TANIMSIZ: 0,
  SURUM_UYUSMAZ: 1, // deger = karşı tarafın protokol_surum'u
  LAZER_RED_ARAC_HAREKETLI: 2, // deger = en büyük |rpm|
  LAZER_RED_DENEME_BITTI: 3, // deger = deneme sayısı
  LAZER_RED_HAZIRLA_YOK: 4, // ATES geldi ama önce HAZIRLA gelmedi
  TARET_RED_LAZER_KILIDI: 5,
  SURUS_RED_LAZER_KILIDI: 6,
  PAKET_REDDEDILDI: 7, // deger = mesaj tipi (sayaç zaten telemetride; bu yalnızca ilk red için)
  DURUM_DEGISTI: 8, // deger = yeni durum (sistem_durumu veya guvenlik_durumu, kaynağa göre)
  ACIL_DUR_GIRILDI: 9, // deger = acil_dur_nedeni bitleri
  SIFIRLAMA_REDDEDILDI: 10, // deger = engel olan acil_dur_nedeni bitleri
  KOMUT_REDDEDILDI: 11, // deger = mesaj tipi (durum izin vermiyor)
  VBAT_UYARI: 12, // deger = mV
  KONTAKTOR_YAPISIK: 13,
  KONTAKTOR_CEKMEDI: 14,
  VBAT_OLCUM_HATASI: 15, // deger = mV
  VESC_CEVAP_YOK: 16, // deger = motor
  VESC_HATA_KODU: 17, // deger = motor * 256 + mc_fault_code
  I2C_CIHAZ_YOK: 18, // deger = I2C adresi
  I2C_HAT_KURTARILDI: 19,
  DEVRILME: 20, // deger = açı (derece)
  CARPMA: 21, // deger = ivme (mg)
  SU_ALGILANDI: 22, // deger = mV
  SICAKLIK_YUKSEK: 23, // deger = 0,1 C
  TARET_EV_YOK: 24, // konum komutu eve gitmeden geldi (deger = eksen)
  TARET_EV_BULUNAMADI: 25, // deger = eksen
  ACILIS_RESET_NEDENI: 26, // deger = esp_reset_reason()
  T3_ZAMAN_ASIMI: 27, // KE: T3 heartbeat gelmiyor (deger = gecen ms)
  GE_ZAMAN_ASIMI: 28, // KE: GUVENLIK_DURUM gelmiyor
  GE_DURUM_DEGISTI: 29, // deger = guvenlik_durumu
  T3_CRC_HATA: 30, // deger = toplam bozuk paket
  T3_KAYIP_PAKET: 31, // deger = toplam kayip
  VESC_ENERJISIZ: 32, // deger = motor (kontaktor acik, hata degil)
  I2C_ZAMAN_ASIMI: 33, // deger = I2C adresi
  TARET_SINIR: 34, // yazilim aci sinirina dayandi (deger = eksen)
  PDB_YOK: 35, // PDB_OK = 0, yalnizca USB beslemesi
  LAZER_ACILDI: 36, // deger = deneme sayisi
  LAZER_KAPANDI: 37, // deger = 0 sure doldu, 1 kosul bozuldu
  ACILIS: 38, // yazilim basladi
} as const;
export type OlayKod = (typeof OlayKod)[keyof typeof OlayKod];

// motor: VESC sırası (SC16IS752 #1 = M1,M2; #2 = M3,M4)
export const Motor = {
  SOL_ON: 0,
  SOL_ARKA: 1,
  SAG_ON: 2,
  SAG_ARKA: 3,
} as const;
export type Motor = (typeof Motor)[keyof typeof Motor];

// ---------------------------------------------------------------------------
// Bit alanları (değerler maskedir). MASKE dışındaki bitler 0 olmalı.
// ---------------------------------------------------------------------------

// acil_dur_nedeni: u16, birden fazla bit aynı anda 1 olabilir
export const AcilDurNedeni = {
  YKI_ESTOP: 0x0001, // istasyondaki mantar buton
  ARAC_ESTOP: 0x0002, // araç üstündeki E-STOP (ESTOP_DURUM)
  YKI_BAGLANTI_YOK: 0x0004,
  T3_BAGLANTI_YOK: 0x0008,
  KE_BAGLANTI_YOK: 0x0010,
  GE_BAGLANTI_YOK: 0x0020,
  VBAT_DUSUK: 0x0040,
  KONTAKTOR_HATASI: 0x0080,
  WATCHDOG_RESET: 0x0100,
  VESC_HATASI: 0x0200,
  ISTASYON_USB_YOK: 0x0400, // PC istasyon ESP'sini göremiyor
  YAZILIM: 0x8000,
} as const;
export const ACIL_DUR_NEDENI_MASKE = 0x87ff;

// yuk_bayraklari: u8
export const YukBayraklari = {
  FAR: 0x0001,
  STOP: 0x0002, // elle stop lambası (frenlemede ayrıca otomatik yanar)
  IKAZ: 0x0004,
  BUZZER: 0x0008,
  SINYAL_SAG: 0x0010, // kontrol ESP IO3
  SINYAL_SOL: 0x0020, // kontrol ESP IO13
} as const;
export const YUK_BAYRAKLARI_MASKE = 0x003f;

// istasyon_butonlari: u16 (istasyon pin haritası: docs/donanim.md, sayılar VARSAYIM)
export const IstasyonButonlari = {
  BTN1: 0x0001,
  BTN2: 0x0002,
  BTN3: 0x0004,
  BTN4: 0x0008,
  BTN5: 0x0010,
  BTN6: 0x0020,
  TETIK: 0x0040,
  KIRMIZI: 0x0080,
  TARET_SW: 0x0100,
} as const;
export const ISTASYON_BUTONLARI_MASKE = 0x01ff;

// istasyon_anahtarlari: u8
export const IstasyonAnahtarlari = {
  MOD_OTONOM: 0x0001, // 0 = manuel, 1 = otonom
  FAR: 0x0002,
  LAZER_KAPAK: 0x0004, // kapaklı lazer anahtarı
} as const;
export const ISTASYON_ANAHTARLARI_MASKE = 0x0007;

// ---------------------------------------------------------------------------
// Mesajlar (alan adları yaml ile aynı; WebSocket JSON'u da bu adları kullanır)
// ---------------------------------------------------------------------------

/** HEARTBEAT (0x01): T3 -> Kontrol ESP canlılık sinyali. Gelmezse KE motorları durdurur.
 *  Hatlar: T3_KE T3->KE (T3_KE_HEARTBEAT_MS) */
export interface Heartbeat {
  protokol_surum: number; // PROTOKOL_SURUM; uyuşmazsa KE motor komutu 0 gönderir
  kaynak: Dugum; // enum dugum
  durum: SistemDurumu; // enum sistem_durumu
  calisma_suresi_ms: number;
}

/** OLAY (0x02): Hata/uyarı/bilgi olayı. Kayıt (ORT-07) ve arayüzdeki olay listesi için. Kodlar enumlar.olay_kod'da.
 *  Hatlar: T3_KE KE->T3 (olay), KE_GE GE->KE (olay), YKI_T3 T3->YKI (olay) */
export interface Olay {
  kaynak: Dugum; // enum dugum
  seviye: OlaySeviye; // enum olay_seviye
  kod: number; // enumlar.olay_kod. Serbest u16: bilinmeyen kod paketi reddettirmez
  deger: number;
  zaman_ms: number; // kaynağın açılıştan beri saati
}

/** PING (0x03): Gecikme ölçümü (Wi-Fi/LTE geçiş kararı için). Alan PONG ile aynen geri döner.
 *  Hatlar: YKI_T3 YKI->T3 (1000) */
export interface Ping {
  protokol_surum: number;
  yki_zaman_ms: number;
  yol: BaglantiYolu; // enum baglanti_yolu
}

/** PONG (0x04): 
 *  Hatlar: YKI_T3 T3->YKI (olay) */
export interface Pong {
  protokol_surum: number; // cevaplayanın kendi PROTOKOL_SURUM'u (PING'den kopyalanmaz)
  yki_zaman_ms: number; // PING'den aynen kopyalanır
  cevaplayan: Dugum; // enum dugum
  yol: BaglantiYolu; // enum baglanti_yolu
}

/** YKI_SURUS (0x10): Operatörün sürüş komutu. Aynı zamanda YKİ -> T3 heartbeat'idir: gelmezse T3 sıfır hız gönderir.
 *  Hatlar: YKI_T3 YKI->T3 (YKI_SURUS_PERIYOT_MS) */
export interface YkiSurus {
  dogrusal_hiz: number; // [mm/s]
  acisal_hiz: number; // [mrad/s] pozitif = sola dönüş
  hiz_siniri: number; // [%] istasyon POT1, 0-100
  acil_dur: number; // 1 = istasyon E-STOP basılı veya istasyon USB kopuk (YKI_GUVENLIK ile aynı anlam)
  neden: number; // bit alanı acil_dur_nedeni
  yol: BaglantiYolu; // enum baglanti_yolu
  yki_zaman_ms: number;
}

/** YKI_GUVENLIK (0x11): YKİ'den güvenlik ESP'sine heartbeat + E-STOP. Yol: YKİ -> T3 -> KE -> GE (karar 25.12.2026). T3 ve KE aynen aktarır, kendileri üretmez. Gelmezse GE ONAY'ı keser.
 *  Hatlar: YKI_T3 YKI->T3 (YKI_GE_PERIYOT_MS), T3_KE T3->KE (YKI_GE_PERIYOT_MS), KE_GE KE->GE (YKI_GE_PERIYOT_MS) */
export interface YkiGuvenlik {
  acil_dur: number; // 1 = istasyon E-STOP basılı veya istasyon USB kopuk
  neden: number; // bit alanı acil_dur_nedeni
  yol: BaglantiYolu; // enum baglanti_yolu
  yki_zaman_ms: number;
}

/** ACIL_DUR_SIFIRLA (0x12): Operatörün elle sıfırlama isteği. Yalnızca E-STOP bırakılmış ve bütün heartbeat'ler geliyorsa kabul edilir.
 *  Hatlar: YKI_T3 YKI->T3 (olay), T3_KE T3->KE (olay), KE_GE KE->GE (olay) */
export interface AcilDurSifirla {
  kod: number; // ACIL_DUR_SIFIRLA_KODU olmalı
}

/** MOD_KOMUT (0x13): 
 *  Hatlar: YKI_T3 YKI->T3 (olay), T3_KE T3->KE (olay) */
export interface ModKomut {
  istek: ModIstek; // enum mod_istek
}

/** YUK_KOMUT (0x14): Far, stop, ikaz, buzzer, sağ ve sol sinyal lambaları. Lazer ayrı mesajdadır. Kayıp ihtimaline karşı 1 s'de bir tekrar edilir.
 *  Hatlar: YKI_T3 YKI->T3 (1000), T3_KE T3->KE (1000) */
export interface YukKomut {
  yukler: number; // bit alanı yuk_bayraklari
}

/** TARET_KOMUT (0x15): Taret yatay/dikey. Lazer HAZIRLA veya ATES adımındayken KE reddeder (lazer kilidi).
 *  Hatlar: YKI_T3 YKI->T3 (TARET_PERIYOT_MS), T3_KE T3->KE (TARET_PERIYOT_MS) */
export interface TaretKomut {
  cikis: TaretCikis; // enum taret_cikis
  kontrol: TaretKontrol; // enum taret_kontrol
  yatay: number; // [cdeg veya cdeg/s]
  dikey: number; // [cdeg veya cdeg/s]
}

/** TARET_EVE_GIT (0x16): Step eksenleri ev anahtarlarına göre sıfırlanır.
 *  Hatlar: YKI_T3 YKI->T3 (olay), T3_KE T3->KE (olay) */
export interface TaretEveGit {
  eksen_maskesi: number; // bit0 yatay, bit1 dikey
}

/** LAZER_KOMUT (0x17): İki adımlı atış. KE yalnızca araç durmuşsa (tüm |rpm| <= ARAC_DURDU_RPM_ESIGI) ATES'i kabul eder.
 *  Hatlar: YKI_T3 YKI->T3 (olay), T3_KE T3->KE (olay) */
export interface LazerKomut {
  adim: LazerAdim; // enum lazer_adim
  sure_ms: number; // ATES için. KE gerçek süreyi şöyle alır: sure_ms'i LAZER_MIN_SURE_MS..LAZER_MAX_SURE_MS aralığına kırpar
}

/** KOSU_KOMUT (0x18): Kayıt başlat/durdur, pas hakkı, otonom başlat/durdur. T3'te işlenir.
 *  Hatlar: YKI_T3 YKI->T3 (olay) */
export interface KosuKomut {
  islem: KosuIslem; // enum kosu_islem
  deger: number; // ör. pas hakkı için aşama no
}

/** SURUS_KOMUT (0x20): T3'ün KE'ye ilettiği son hız komutu (manuelde YKİ'den, otonomda planlayıcıdan). KE ayrıca HIZ_SINIRI_MM_S ile sınırlar ve rampalar.
 *  Hatlar: T3_KE T3->KE (50) */
export interface SurusKomut {
  dogrusal_hiz: number; // [mm/s]
  acisal_hiz: number; // [mrad/s]
  hiz_siniri: number; // [%]
}

/** KONTROL_DURUM (0x30): KE -> GE. Aynı zamanda KE heartbeat'idir.
 *  Hatlar: KE_GE KE->GE (KE_GE_PERIYOT_MS) */
export interface KontrolDurum {
  protokol_surum: number; // uyuşmazsa GE ONAY vermez
  durum: SistemDurumu; // enum sistem_durumu
  t3_baglanti: number; // 1 = T3 heartbeat geliyor
  arac_hareketli: number; // 1 = herhangi bir |rpm| eşik üstünde
  fren_istek: number;
  lazer_acik: number;
  hata_kodu: number; // KE'nin kendi acil durdurma nedenleri (acil_dur_nedeni bitleri). 0 değilse GE ACIL_DUR'a geçer
}

/** GUVENLIK_DURUM (0x31): Güvenlik ESP'sinin durumu. GE -> KE heartbeat'idir. KE bunu T3'e, T3 YKİ'ye iletir (GE'nin ağ bağlantısı yok).
 *  Hatlar: KE_GE GE->KE (KE_GE_PERIYOT_MS), T3_KE KE->T3 (100), YKI_T3 T3->YKI (100) */
export interface GuvenlikDurum {
  durum: GuvenlikDurumu; // enum guvenlik_durumu
  neden: number; // bit alanı acil_dur_nedeni
  onay: number; // ONAY_ESP çıkışı
  kontaktor_fb: number; // KONT_FB okuması, 1 = kapalı
  fren_izin: number;
  on_sarj: number;
  estop_basili: number; // ESTOP_DURUM, 1 = basılı veya kablo kopuk
  vbat_mv: number; // [mV]
  yki_son_ms: number; // [ms] son YKI_GUVENLIK paketinden beri geçen süre (65535 = hiç)
  reset_nedeni: number; // esp_reset_reason() değeri
  reddedilen_paket: number; // GE'nin açılıştan beri reddettiği paket sayısı (bütün hatlar)
}

/** VESC_TELEMETRI (0x40): Her motor için ayrı mesaj, motor başına 10 Hz. VESC COMM_GET_VALUES'tan çevrilir.
 *  Hatlar: T3_KE KE->T3 (100), YKI_T3 T3->YKI (100) */
export interface VescTelemetri {
  motor: Motor; // enum motor
  baglanti: number; // 1 = VESC cevap veriyor
  rpm: number; // [rpm] mekanik rpm (ERPM / kutup çifti, VARSAYIM: kutup çifti sayısı motordan alınacak)
  akim_motor: number; // [0.01 A]
  akim_giris: number; // [0.01 A]
  gerilim_giris: number; // [0.01 V]
  sicaklik_fet: number; // [0.1 C]
  sicaklik_motor: number; // [0.1 C]
  duty: number; // [0.1 %]
  takometre: number; // VESC tachometer (odometri için)
  hata: number; // VESC mc_fault_code
}

/** IKART_DURUM (0x41): Kontrol ESP'nin genel durumu, 10 Hz. KE -> T3 yönünde heartbeat yerine de geçer.
 *  Hatlar: T3_KE KE->T3 (100), YKI_T3 T3->YKI (100) */
export interface IkartDurum {
  durum: SistemDurumu; // enum sistem_durumu
  neden: number; // bit alanı acil_dur_nedeni
  pdb_ok: number;
  v12_mv: number; // [mV]
  vsys_mv: number; // [mV] ADS1115 AIN3 (VSYS/2)
  yukler: number; // bit alanı yuk_bayraklari gerçek çıkış durumu
  lazer_acik: number;
  lazer_deneme: number;
  fren_istek: number;
  step_istek: number;
  taret_yatay: number; // [cdeg]
  taret_dikey: number; // [cdeg]
  taret_ev_tamam: number; // bit0 yatay, bit1 dikey
  sicaklik_kart: number; // [0.1 C] LM75BD
  sicaklik_ntc1: number; // [0.1 C]
  sicaklik_ntc2: number; // [0.1 C]
  su_algilandi: number;
  t3_kayip_paket: number;
  reddedilen_paket: number; // KE'nin açılıştan beri reddettiği paket sayısı (bütün hatlar)
  hata_kodu: number;
}

/** GUC_TELEMETRI (0x42): PDB üzerindeki INA238 (J17 üzerinden KE'nin I2C hattında), 5 Hz.
 *  Hatlar: T3_KE KE->T3 (200), YKI_T3 T3->YKI (200) */
export interface GucTelemetri {
  gerilim: number; // [0.01 V]
  akim: number; // [0.1 A]
  guc: number; // [W]
  tuketilen_mah: number; // [mAh]
}

/** IKART_IMU (0x43): ikart üzerindeki MPU-6050. Ana IMU T3'tedir; bu yedek/kutu titreşimi için.
 *  Hatlar: T3_KE KE->T3 (50), YKI_T3 T3->YKI (200) */
export interface IkartImu {
  ivme_x: number; // [mg]
  ivme_y: number; // [mg]
  ivme_z: number; // [mg]
  gyro_x: number; // [0.1 deg/s]
  gyro_y: number; // [0.1 deg/s]
  gyro_z: number; // [0.1 deg/s]
}

/** T3_DURUM (0x50): 
 *  Hatlar: YKI_T3 T3->YKI (1000) */
export interface T3Durum {
  durum: SistemDurumu; // enum sistem_durumu
  cpu_sicaklik: number; // [0.1 C]
  disk_doluluk: number; // [%]
  kayit_aktif: number;
  kosu_suresi_s: number; // [s] 15 dk koşu sayacı
  otonom_asama: number; // 0 = yok; aşama listesi T3'te tanımlanacak
  ikart_baglanti: number;
  yki_kayip_yuzde: number; // [%]
  reddedilen_paket: number; // T3'ün açılıştan beri reddettiği paket sayısı (bütün hatlar)
}

/** ISTASYON_GIRIS (0x60): İstasyon kartındaki bütün girişler, 50 Hz. USB koparsa PC bunu acil durdurma sayar.
 *  Hatlar: IST_PC ESP->PC (20) */
export interface IstasyonGiris {
  protokol_surum: number; // uyuşmazsa PC E-STOP gibi davranır ve kırmızı uyarı gösterir
  surus_x: number; // -1000..1000, kalibre edilmiş, ölü bölge uygulanmış
  surus_y: number;
  taret_x: number;
  taret_y: number;
  pot1: number; // 0..1000 (hız sınırı)
  pot2: number;
  pot3: number;
  yedek_analog: number;
  butonlar: number; // bit alanı istasyon_butonlari
  anahtarlar: number; // bit alanı istasyon_anahtarlari
  estop: number; // 1 = basılı veya kablo kopuk (NC kontak)
  reddedilen_paket: number; // istasyon ESP'nin reddettiği ISTASYON_CIKIS sayısı
}

/** ISTASYON_CIKIS (0x61): PC'den istasyon kartına: gösterge, LED, buzzer. Olayda ve 2 Hz tekrar.
 *  Hatlar: IST_PC PC->ESP (500) */
export interface IstasyonCikis {
  gosterge: number; // TM1637'de gösterilecek sayı
  gosterge_modu: number; // 0 sayı, 1 süre mm:ss, 2 kapalı
  led_baglanti: number; // 0 kapalı, 1 yanık, 2 yavaş yanıp söner, 3 hızlı
  led_estop: number;
  buzzer: number; // 0 kapalı, 1 kısa bip, 2 sürekli
}

export interface MesajTipleri {
  HEARTBEAT: Heartbeat;
  OLAY: Olay;
  PING: Ping;
  PONG: Pong;
  YKI_SURUS: YkiSurus;
  YKI_GUVENLIK: YkiGuvenlik;
  ACIL_DUR_SIFIRLA: AcilDurSifirla;
  MOD_KOMUT: ModKomut;
  YUK_KOMUT: YukKomut;
  TARET_KOMUT: TaretKomut;
  TARET_EVE_GIT: TaretEveGit;
  LAZER_KOMUT: LazerKomut;
  KOSU_KOMUT: KosuKomut;
  SURUS_KOMUT: SurusKomut;
  KONTROL_DURUM: KontrolDurum;
  GUVENLIK_DURUM: GuvenlikDurum;
  VESC_TELEMETRI: VescTelemetri;
  IKART_DURUM: IkartDurum;
  GUC_TELEMETRI: GucTelemetri;
  IKART_IMU: IkartImu;
  T3_DURUM: T3Durum;
  ISTASYON_GIRIS: IstasyonGiris;
  ISTASYON_CIKIS: IstasyonCikis;
}
export type MesajAdi = keyof MesajTipleri;

export const MESAJ_TANIMLARI: Record<MesajAdi, MesajTanimi> = {
  HEARTBEAT: {
    tip: 0x01,
    veriBoyu: 8,
    alanlar: [
      { ad: 'protokol_surum', tip: 'u16' },
      { ad: 'kaynak', tip: 'u8', enumDegerleri: [1, 2, 3, 4, 5, 6] },
      { ad: 'durum', tip: 'u8', enumDegerleri: [0, 1, 2, 3, 4, 5] },
      { ad: 'calisma_suresi_ms', tip: 'u32' },
    ],
  },
  OLAY: {
    tip: 0x02,
    veriBoyu: 12,
    alanlar: [
      { ad: 'kaynak', tip: 'u8', enumDegerleri: [1, 2, 3, 4, 5, 6] },
      { ad: 'seviye', tip: 'u8', enumDegerleri: [0, 1, 2] },
      { ad: 'kod', tip: 'u16' },
      { ad: 'deger', tip: 'i32' },
      { ad: 'zaman_ms', tip: 'u32' },
    ],
  },
  PING: {
    tip: 0x03,
    veriBoyu: 7,
    alanlar: [
      { ad: 'protokol_surum', tip: 'u16' },
      { ad: 'yki_zaman_ms', tip: 'u32' },
      { ad: 'yol', tip: 'u8', enumDegerleri: [0, 1, 2] },
    ],
  },
  PONG: {
    tip: 0x04,
    veriBoyu: 8,
    alanlar: [
      { ad: 'protokol_surum', tip: 'u16' },
      { ad: 'yki_zaman_ms', tip: 'u32' },
      { ad: 'cevaplayan', tip: 'u8', enumDegerleri: [1, 2, 3, 4, 5, 6] },
      { ad: 'yol', tip: 'u8', enumDegerleri: [0, 1, 2] },
    ],
  },
  YKI_SURUS: {
    tip: 0x10,
    veriBoyu: 13,
    alanlar: [
      { ad: 'dogrusal_hiz', tip: 'i16' },
      { ad: 'acisal_hiz', tip: 'i16' },
      { ad: 'hiz_siniri', tip: 'u8' },
      { ad: 'acil_dur', tip: 'u8' },
      { ad: 'neden', tip: 'u16', bitMaskesi: ACIL_DUR_NEDENI_MASKE },
      { ad: 'yol', tip: 'u8', enumDegerleri: [0, 1, 2] },
      { ad: 'yki_zaman_ms', tip: 'u32' },
    ],
  },
  YKI_GUVENLIK: {
    tip: 0x11,
    veriBoyu: 8,
    alanlar: [
      { ad: 'acil_dur', tip: 'u8' },
      { ad: 'neden', tip: 'u16', bitMaskesi: ACIL_DUR_NEDENI_MASKE },
      { ad: 'yol', tip: 'u8', enumDegerleri: [0, 1, 2] },
      { ad: 'yki_zaman_ms', tip: 'u32' },
    ],
  },
  ACIL_DUR_SIFIRLA: {
    tip: 0x12,
    veriBoyu: 2,
    alanlar: [
      { ad: 'kod', tip: 'u16' },
    ],
  },
  MOD_KOMUT: {
    tip: 0x13,
    veriBoyu: 1,
    alanlar: [
      { ad: 'istek', tip: 'u8', enumDegerleri: [1, 2, 3] },
    ],
  },
  YUK_KOMUT: {
    tip: 0x14,
    veriBoyu: 1,
    alanlar: [
      { ad: 'yukler', tip: 'u8', bitMaskesi: YUK_BAYRAKLARI_MASKE },
    ],
  },
  TARET_KOMUT: {
    tip: 0x15,
    veriBoyu: 6,
    alanlar: [
      { ad: 'cikis', tip: 'u8', enumDegerleri: [0, 1] },
      { ad: 'kontrol', tip: 'u8', enumDegerleri: [0, 1] },
      { ad: 'yatay', tip: 'i16' },
      { ad: 'dikey', tip: 'i16' },
    ],
  },
  TARET_EVE_GIT: {
    tip: 0x16,
    veriBoyu: 1,
    alanlar: [
      { ad: 'eksen_maskesi', tip: 'u8' },
    ],
  },
  LAZER_KOMUT: {
    tip: 0x17,
    veriBoyu: 3,
    alanlar: [
      { ad: 'adim', tip: 'u8', enumDegerleri: [0, 1, 2] },
      { ad: 'sure_ms', tip: 'u16' },
    ],
  },
  KOSU_KOMUT: {
    tip: 0x18,
    veriBoyu: 3,
    alanlar: [
      { ad: 'islem', tip: 'u8', enumDegerleri: [1, 2, 3, 4, 5] },
      { ad: 'deger', tip: 'u16' },
    ],
  },
  SURUS_KOMUT: {
    tip: 0x20,
    veriBoyu: 5,
    alanlar: [
      { ad: 'dogrusal_hiz', tip: 'i16' },
      { ad: 'acisal_hiz', tip: 'i16' },
      { ad: 'hiz_siniri', tip: 'u8' },
    ],
  },
  KONTROL_DURUM: {
    tip: 0x30,
    veriBoyu: 9,
    alanlar: [
      { ad: 'protokol_surum', tip: 'u16' },
      { ad: 'durum', tip: 'u8', enumDegerleri: [0, 1, 2, 3, 4, 5] },
      { ad: 't3_baglanti', tip: 'u8' },
      { ad: 'arac_hareketli', tip: 'u8' },
      { ad: 'fren_istek', tip: 'u8' },
      { ad: 'lazer_acik', tip: 'u8' },
      { ad: 'hata_kodu', tip: 'u16' },
    ],
  },
  GUVENLIK_DURUM: {
    tip: 0x31,
    veriBoyu: 15,
    alanlar: [
      { ad: 'durum', tip: 'u8', enumDegerleri: [0, 1, 2, 3, 4, 5] },
      { ad: 'neden', tip: 'u16', bitMaskesi: ACIL_DUR_NEDENI_MASKE },
      { ad: 'onay', tip: 'u8' },
      { ad: 'kontaktor_fb', tip: 'u8' },
      { ad: 'fren_izin', tip: 'u8' },
      { ad: 'on_sarj', tip: 'u8' },
      { ad: 'estop_basili', tip: 'u8' },
      { ad: 'vbat_mv', tip: 'u16' },
      { ad: 'yki_son_ms', tip: 'u16' },
      { ad: 'reset_nedeni', tip: 'u8' },
      { ad: 'reddedilen_paket', tip: 'u16' },
    ],
  },
  VESC_TELEMETRI: {
    tip: 0x40,
    veriBoyu: 23,
    alanlar: [
      { ad: 'motor', tip: 'u8', enumDegerleri: [0, 1, 2, 3] },
      { ad: 'baglanti', tip: 'u8' },
      { ad: 'rpm', tip: 'i32' },
      { ad: 'akim_motor', tip: 'i16' },
      { ad: 'akim_giris', tip: 'i16' },
      { ad: 'gerilim_giris', tip: 'u16' },
      { ad: 'sicaklik_fet', tip: 'i16' },
      { ad: 'sicaklik_motor', tip: 'i16' },
      { ad: 'duty', tip: 'i16' },
      { ad: 'takometre', tip: 'i32' },
      { ad: 'hata', tip: 'u8' },
    ],
  },
  IKART_DURUM: {
    tip: 0x41,
    veriBoyu: 31,
    alanlar: [
      { ad: 'durum', tip: 'u8', enumDegerleri: [0, 1, 2, 3, 4, 5] },
      { ad: 'neden', tip: 'u16', bitMaskesi: ACIL_DUR_NEDENI_MASKE },
      { ad: 'pdb_ok', tip: 'u8' },
      { ad: 'v12_mv', tip: 'u16' },
      { ad: 'vsys_mv', tip: 'u16' },
      { ad: 'yukler', tip: 'u8', bitMaskesi: YUK_BAYRAKLARI_MASKE },
      { ad: 'lazer_acik', tip: 'u8' },
      { ad: 'lazer_deneme', tip: 'u8' },
      { ad: 'fren_istek', tip: 'u8' },
      { ad: 'step_istek', tip: 'u8' },
      { ad: 'taret_yatay', tip: 'i16' },
      { ad: 'taret_dikey', tip: 'i16' },
      { ad: 'taret_ev_tamam', tip: 'u8' },
      { ad: 'sicaklik_kart', tip: 'i16' },
      { ad: 'sicaklik_ntc1', tip: 'i16' },
      { ad: 'sicaklik_ntc2', tip: 'i16' },
      { ad: 'su_algilandi', tip: 'u8' },
      { ad: 't3_kayip_paket', tip: 'u16' },
      { ad: 'reddedilen_paket', tip: 'u16' },
      { ad: 'hata_kodu', tip: 'u16' },
    ],
  },
  GUC_TELEMETRI: {
    tip: 0x42,
    veriBoyu: 10,
    alanlar: [
      { ad: 'gerilim', tip: 'u16' },
      { ad: 'akim', tip: 'i16' },
      { ad: 'guc', tip: 'u16' },
      { ad: 'tuketilen_mah', tip: 'u32' },
    ],
  },
  IKART_IMU: {
    tip: 0x43,
    veriBoyu: 12,
    alanlar: [
      { ad: 'ivme_x', tip: 'i16' },
      { ad: 'ivme_y', tip: 'i16' },
      { ad: 'ivme_z', tip: 'i16' },
      { ad: 'gyro_x', tip: 'i16' },
      { ad: 'gyro_y', tip: 'i16' },
      { ad: 'gyro_z', tip: 'i16' },
    ],
  },
  T3_DURUM: {
    tip: 0x50,
    veriBoyu: 12,
    alanlar: [
      { ad: 'durum', tip: 'u8', enumDegerleri: [0, 1, 2, 3, 4, 5] },
      { ad: 'cpu_sicaklik', tip: 'i16' },
      { ad: 'disk_doluluk', tip: 'u8' },
      { ad: 'kayit_aktif', tip: 'u8' },
      { ad: 'kosu_suresi_s', tip: 'u16' },
      { ad: 'otonom_asama', tip: 'u8' },
      { ad: 'ikart_baglanti', tip: 'u8' },
      { ad: 'yki_kayip_yuzde', tip: 'u8' },
      { ad: 'reddedilen_paket', tip: 'u16' },
    ],
  },
  ISTASYON_GIRIS: {
    tip: 0x60,
    veriBoyu: 24,
    alanlar: [
      { ad: 'protokol_surum', tip: 'u16' },
      { ad: 'surus_x', tip: 'i16' },
      { ad: 'surus_y', tip: 'i16' },
      { ad: 'taret_x', tip: 'i16' },
      { ad: 'taret_y', tip: 'i16' },
      { ad: 'pot1', tip: 'u16' },
      { ad: 'pot2', tip: 'u16' },
      { ad: 'pot3', tip: 'u16' },
      { ad: 'yedek_analog', tip: 'u16' },
      { ad: 'butonlar', tip: 'u16', bitMaskesi: ISTASYON_BUTONLARI_MASKE },
      { ad: 'anahtarlar', tip: 'u8', bitMaskesi: ISTASYON_ANAHTARLARI_MASKE },
      { ad: 'estop', tip: 'u8' },
      { ad: 'reddedilen_paket', tip: 'u16' },
    ],
  },
  ISTASYON_CIKIS: {
    tip: 0x61,
    veriBoyu: 6,
    alanlar: [
      { ad: 'gosterge', tip: 'i16' },
      { ad: 'gosterge_modu', tip: 'u8' },
      { ad: 'led_baglanti', tip: 'u8' },
      { ad: 'led_estop', tip: 'u8' },
      { ad: 'buzzer', tip: 'u8' },
    ],
  },
};

// Tip numarasından mesaj adı.
export const TIPTEN_AD = new Map<number, MesajAdi>(
  (Object.keys(MESAJ_TANIMLARI) as MesajAdi[]).map((ad) => [MESAJ_TANIMLARI[ad].tip, ad]),
);

// ---------------------------------------------------------------------------
// Çerçeve: [tip u8][sira u16][veri][crc16 u16], hepsi little-endian.
// ---------------------------------------------------------------------------
export const CERCEVE_EK = 5; // tip + sira + crc

export type TemelTip = 'u8' | 'i8' | 'u16' | 'i16' | 'u32' | 'i32';

export interface AlanTanimi {
  ad: string;
  tip: TemelTip;
  enumDegerleri?: readonly number[]; // varsa değer bunlardan biri olmalı
  bitMaskesi?: number; // varsa maske dışındaki bitler 0 olmalı
}

export interface MesajTanimi {
  tip: number;
  veriBoyu: number;
  alanlar: readonly AlanTanimi[];
}

// Çözme hatası adları. C (IKA_COZ_*) ve Python (CozHatasi.neden) ile aynı.
export type CozHatasi = 'KISA' | 'CRC' | 'TIP' | 'UZUNLUK' | 'ENUM' | 'BIT';

const TIP_BOYU: Record<TemelTip, number> = { u8: 1, i8: 1, u16: 2, i16: 2, u32: 4, i32: 4 };
const TIP_ARALIGI: Record<TemelTip, [number, number]> = {
  u8: [0, 0xff],
  i8: [-0x80, 0x7f],
  u16: [0, 0xffff],
  i16: [-0x8000, 0x7fff],
  u32: [0, 0xffffffff],
  i32: [-0x80000000, 0x7fffffff],
};

// CRC-16/CCITT-FALSE. "123456789" -> 0x29B1.
export function crc16(veri: Uint8Array): number {
  let crc = 0xffff;
  for (const bayt of veri) {
    crc ^= bayt << 8;
    for (let bit = 0; bit < 8; bit++) {
      crc = crc & 0x8000 ? ((crc << 1) ^ 0x1021) & 0xffff : (crc << 1) & 0xffff;
    }
  }
  return crc;
}

// COBS kodlama. Sondaki 0x00 ayırıcıyı EKLEMEZ.
export function cobsKodla(veri: Uint8Array): Uint8Array {
  const cikis: number[] = [0];
  let kodYeri = 0;
  let kod = 1;
  for (const bayt of veri) {
    if (bayt === 0) {
      cikis[kodYeri] = kod;
      kodYeri = cikis.length;
      cikis.push(0);
      kod = 1;
    } else {
      cikis.push(bayt);
      kod++;
      if (kod === 0xff) {
        cikis[kodYeri] = kod;
        kodYeri = cikis.length;
        cikis.push(0);
        kod = 1;
      }
    }
  }
  cikis[kodYeri] = kod;
  return Uint8Array.from(cikis);
}

// COBS çözme. Girişte ayırıcı (0x00) olmamalı. Bozuksa null döndürür.
export function cobsCoz(veri: Uint8Array): Uint8Array | null {
  const cikis: number[] = [];
  let i = 0;
  while (i < veri.length) {
    const kod = veri[i++];
    if (kod === 0) return null;
    for (let k = 1; k < kod; k++) {
      if (i >= veri.length || veri[i] === 0) return null;
      cikis.push(veri[i++]);
    }
    if (kod !== 0xff && i < veri.length) cikis.push(0);
  }
  return Uint8Array.from(cikis);
}

function degerYaz(dv: DataView, yer: number, tip: TemelTip, deger: number): void {
  switch (tip) {
    case 'u8': dv.setUint8(yer, deger); break;
    case 'i8': dv.setInt8(yer, deger); break;
    case 'u16': dv.setUint16(yer, deger, true); break;
    case 'i16': dv.setInt16(yer, deger, true); break;
    case 'u32': dv.setUint32(yer, deger, true); break;
    case 'i32': dv.setInt32(yer, deger, true); break;
  }
}

function degerOku(dv: DataView, yer: number, tip: TemelTip): number {
  switch (tip) {
    case 'u8': return dv.getUint8(yer);
    case 'i8': return dv.getInt8(yer);
    case 'u16': return dv.getUint16(yer, true);
    case 'i16': return dv.getInt16(yer, true);
    case 'u32': return dv.getUint32(yer, true);
    case 'i32': return dv.getInt32(yer, true);
  }
}

// Alan değeri gönderilebilir mi? Değilse hata adını, uygunsa null döndürür.
function alanHatasi(alan: AlanTanimi, deger: number): CozHatasi | 'ARALIK' | null {
  const [enAz, enCok] = TIP_ARALIGI[alan.tip];
  if (!Number.isInteger(deger) || deger < enAz || deger > enCok) return 'ARALIK';
  if (alan.enumDegerleri && !alan.enumDegerleri.includes(deger)) return 'ENUM';
  if (alan.bitMaskesi !== undefined && (deger & ~alan.bitMaskesi) !== 0) return 'BIT';
  return null;
}

// Mesajı çerçeveler (COBS'suz). Hatalı alan değerinde RangeError fırlatır.
export function paketle<A extends MesajAdi>(ad: A, mesaj: MesajTipleri[A], sira: number): Uint8Array {
  const tanim = MESAJ_TANIMLARI[ad];
  const paket = new Uint8Array(tanim.veriBoyu + CERCEVE_EK);
  const dv = new DataView(paket.buffer);
  dv.setUint8(0, tanim.tip);
  dv.setUint16(1, sira & 0xffff, true);
  const degerler = mesaj as unknown as Record<string, number>;
  let yer = 3;
  for (const alan of tanim.alanlar) {
    const deger = degerler[alan.ad];
    const sorun = alanHatasi(alan, deger);
    if (sorun) throw new RangeError(`${ad}.${alan.ad} = ${deger}: ${sorun}`);
    degerYaz(dv, yer, alan.tip, deger);
    yer += TIP_BOYU[alan.tip];
  }
  dv.setUint16(yer, crc16(paket.subarray(0, yer)), true);
  return paket;
}

export type CozSonucu =
  | { [A in MesajAdi]: { tamam: true; ad: A; tip: number; sira: number; mesaj: MesajTipleri[A] } }[MesajAdi]
  | { tamam: false; hata: CozHatasi };

// Çerçeveyi (COBS'suz) denetler ve çözer.
export function coz(paket: Uint8Array): CozSonucu {
  if (paket.length < CERCEVE_EK) return { tamam: false, hata: 'KISA' };
  const dv = new DataView(paket.buffer, paket.byteOffset, paket.byteLength);
  const crcYeri = paket.length - 2;
  if (crc16(paket.subarray(0, crcYeri)) !== dv.getUint16(crcYeri, true)) return { tamam: false, hata: 'CRC' };
  const ad = TIPTEN_AD.get(paket[0]);
  if (ad === undefined) return { tamam: false, hata: 'TIP' };
  const tanim = MESAJ_TANIMLARI[ad];
  if (paket.length !== tanim.veriBoyu + CERCEVE_EK) return { tamam: false, hata: 'UZUNLUK' };
  const mesaj: Record<string, number> = {};
  let yer = 3;
  for (const alan of tanim.alanlar) {
    mesaj[alan.ad] = degerOku(dv, yer, alan.tip);
    yer += TIP_BOYU[alan.tip];
  }
  for (const alan of tanim.alanlar) {
    const sorun = alanHatasi(alan, mesaj[alan.ad]);
    if (sorun === 'ENUM' || sorun === 'BIT') return { tamam: false, hata: sorun };
  }
  // Alanlar tanım tablosundan okunduğu için mesaj, ad'a ait arayüze uyar.
  return { tamam: true, ad, tip: tanim.tip, sira: dv.getUint16(1, true), mesaj } as unknown as CozSonucu;
}

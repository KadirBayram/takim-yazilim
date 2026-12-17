// Ekranın ihtiyaç duyduğu her şey tek bir nesnede.
// Bu bir protokol mesajı DEĞİL: gelen mesajlardan (GUVENLIK_DURUM, VESC_TELEMETRI,
// IKART_DURUM, PONG ...) toplanan "ekran özeti". Alan adları yaml ile aynı tutuldu,
// böylece ileride köprüden gelen mesajları buraya yazmak kolay olur.

import type { BaglantiYolu, GuvenlikDurumu, SistemDurumu } from './geciciTipler';

export interface MotorOzeti {
  motor: number; // yaml: enumlar.motor (0 SOL_ON, 1 SOL_ARKA, 2 SAG_ON, 3 SAG_ARKA)
  baglanti: number; // 1 = VESC cevap veriyor
  rpm: number;
  akim_motor: number; // 0.01 A
  sicaklik_fet: number; // 0.1 C
  sicaklik_motor: number; // 0.1 C
  hata: number; // VESC mc_fault_code, 0 = hata yok
}

export interface EkranDurumu {
  // Bağlantı (yki-kopru'nun kendi ölçtükleri)
  yol: BaglantiYolu;
  t3_son_ms: number; // T3'ten son paketten beri geçen süre
  ge_son_ms: number; // Güvenlik ESP'den son paketten beri geçen süre
  gecikme_ms: number; // PING/PONG gidiş-dönüş
  istasyon_usb: boolean; // istasyon ESP USB'de görünüyor mu

  // Sistem (IKART_DURUM / T3_DURUM)
  sistem_durumu: SistemDurumu;

  // Güvenlik (GUVENLIK_DURUM)
  guvenlik_durumu: GuvenlikDurumu;
  neden: number; // bit:acil_dur_nedeni
  onay: number;
  kontaktor_fb: number;
  fren_izin: number;
  estop_basili: number; // araç üstündeki E-STOP
  vbat_mv: number;
  wifi_rssi: number;

  // İstasyon (ISTASYON_GIRIS)
  istasyon_estop: number; // 1 = istasyon mantar butonu basılı

  // Motorlar (VESC_TELEMETRI, 4 adet)
  motorlar: MotorOzeti[];
}

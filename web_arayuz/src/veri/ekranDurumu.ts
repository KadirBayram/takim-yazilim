// Ekranın ihtiyaç duyduğu her şey tek bir nesnede.
// Bu bir protokol mesajı DEĞİL: gelen mesajlardan (GUVENLIK_DURUM, VESC_TELEMETRI,
// IKART_DURUM, ISTASYON_GIRIS ...) toplanan "ekran özeti".
// Alanların tipleri üretilen mesaj tiplerinden alınır: yaml'da bir alan değişirse
// TypeScript burada hata verir ve ekran sessizce bozulmaz.

import type { BaglantiYolu, GuvenlikDurum, IkartDurum, IstasyonGiris, VescTelemetri } from './protokol';

// VESC_TELEMETRI'nin ekranda gösterilen kısmı (motor başına bir tane).
export type MotorOzeti = Pick<
  VescTelemetri,
  'motor' | 'baglanti' | 'rpm' | 'akim_motor' | 'sicaklik_fet' | 'sicaklik_motor' | 'hata'
>;

// GUVENLIK_DURUM'un ekranda gösterilen kısmı. "durum" ekranda guvenlik_durumu adıyla tutulur.
type GuvenlikOzeti = Pick<
  GuvenlikDurum,
  'neden' | 'onay' | 'kontaktor_fb' | 'fren_izin' | 'estop_basili' | 'vbat_mv' | 'wifi_rssi'
>;

export interface EkranDurumu extends GuvenlikOzeti {
  // Bağlantı (yki-kopru'nun kendi ölçtükleri, protokolde yok)
  yol: BaglantiYolu;
  t3_son_ms: number; // T3'ten son paketten beri geçen süre
  ge_son_ms: number; // Güvenlik ESP'den son paketten beri geçen süre
  gecikme_ms: number; // PING/PONG gidiş-dönüş
  istasyon_usb: boolean; // istasyon ESP USB'de görünüyor mu

  sistem_durumu: IkartDurum['durum']; // IKART_DURUM.durum
  guvenlik_durumu: GuvenlikDurum['durum']; // GUVENLIK_DURUM.durum
  istasyon_estop: IstasyonGiris['estop']; // ISTASYON_GIRIS.estop, 1 = istasyon mantar butonu basılı

  motorlar: MotorOzeti[]; // VESC_TELEMETRI, 4 adet (yaml: enumlar.motor sırası)
}

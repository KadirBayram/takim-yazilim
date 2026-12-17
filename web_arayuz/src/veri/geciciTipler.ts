// =====================================================================
// GEÇİCİ DOSYA
// Protokol üreticisi (protokol/uretici/uret.py) henüz yazılmadı.
// Buradaki enum'lar ve sabitler protokol/mesajlar.yaml'dan elle kopyalandı.
// Üretici yazılınca bu dosya silinecek ve her şey
// protokol/uretilen/ts/mesajlar.ts'den alınacak.
// =====================================================================

// yaml: enumlar.sistem_durumu
export const SistemDurumu = {
  ACILIS: 0,
  BEKLEME: 1,
  MANUEL: 2,
  OTONOM: 3,
  ACIL_DUR: 4,
  HATA: 5,
} as const;
export type SistemDurumu = (typeof SistemDurumu)[keyof typeof SistemDurumu];

// yaml: enumlar.guvenlik_durumu
export const GuvenlikDurumu = {
  ACILIS: 0,
  BEKLEME: 1,
  ON_SARJ: 2,
  HAZIR: 3,
  ACIL_DUR: 4,
  HATA: 5,
} as const;
export type GuvenlikDurumu = (typeof GuvenlikDurumu)[keyof typeof GuvenlikDurumu];

// yaml: enumlar.baglanti_yolu
export const BaglantiYolu = { YOK: 0, WIFI: 1, LTE: 2 } as const;
export type BaglantiYolu = (typeof BaglantiYolu)[keyof typeof BaglantiYolu];

// yaml: bitalanlari.acil_dur_nedeni (bit numarası -> ad)
export const ACIL_DUR_NEDENI_BITLERI: Record<number, string> = {
  0: 'YKI_ESTOP',
  1: 'ARAC_ESTOP',
  2: 'YKI_BAGLANTI_YOK',
  3: 'T3_BAGLANTI_YOK',
  4: 'KE_BAGLANTI_YOK',
  5: 'GE_BAGLANTI_YOK',
  6: 'VBAT_DUSUK',
  7: 'KONTAKTOR_HATASI',
  8: 'WATCHDOG_RESET',
  9: 'VESC_HATASI',
  10: 'ISTASYON_USB_YOK',
  15: 'YAZILIM',
};

// yaml: sabitler (VARSAYIM işaretliler yaml'da da VARSAYIM)
export const YKI_T3_ZAMAN_ASIMI_MS = 500; // VARSAYIM
export const YKI_GE_ZAMAN_ASIMI_MS = 1000; // VARSAYIM
export const TEKER_YARICAPI_MM = 203; // VARSAYIM
export const VBAT_UYARI_MV = 48000; // VARSAYIM
export const VBAT_KESME_MV = 44500; // VARSAYIM

// Enum değerinden adı bulur (ekranda göstermek için).
export function enumAdi(tablo: Record<string, number>, deger: number): string {
  for (const ad in tablo) {
    if (tablo[ad] === deger) return ad;
  }
  return `? (${deger})`;
}

// Bit alanındaki 1 olan bitlerin adlarını verir.
export function bitAdlari(deger: number): string[] {
  const adlar: string[] = [];
  for (let bit = 0; bit < 16; bit++) {
    if (deger & (1 << bit)) adlar.push(ACIL_DUR_NEDENI_BITLERI[bit] ?? `BIT${bit}`);
  }
  return adlar;
}

// Arayüzün protokole tek giriş kapısı.
// Sabitler, enum'lar ve mesaj tipleri ÜRETİLEN dosyadan gelir (protokol/uretilen/ts/mesajlar.ts).
// Bileşenler oradan doğrudan değil, hep bu dosyadan alır; böylece yol tek yerde durur.
// Yaml değişince: python protokol/uretici/uret.py, sonra npm run build.

export * from '../../../protokol/uretilen/ts/mesajlar';

// ---------------------------------------------------------------------------
// Ekran yardımcıları (elle yazıldı, üretilmez)
// ---------------------------------------------------------------------------

// Enum değerinden adı bulur. Ör. enumAdi(SistemDurumu, 2) -> "MANUEL".
export function enumAdi(tablo: Readonly<Record<string, number>>, deger: number): string {
  for (const ad in tablo) {
    if (tablo[ad] === deger) return ad;
  }
  return `? (${deger})`;
}

// Bit alanında 1 olan bitlerin adlarını verir. Ör. bitAdlari(AcilDurNedeni, 0x0009) -> ["YKI_ESTOP", "T3_BAGLANTI_YOK"].
// Tanımsız bit 1 ise "BIT<n>" olarak gösterilir (normalde böyle paket zaten reddedilir).
export function bitAdlari(tablo: Readonly<Record<string, number>>, deger: number): string[] {
  const adlar: string[] = [];
  let kalan = deger;
  for (const ad in tablo) {
    if (deger & tablo[ad]) {
      adlar.push(ad);
      kalan &= ~tablo[ad];
    }
  }
  for (let bit = 0; bit < 32; bit++) {
    if (kalan & (1 << bit)) adlar.push(`BIT${bit}`);
  }
  return adlar;
}

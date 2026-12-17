// TypeScript protokol testleri (protokol/uretilen/ts/mesajlar.ts).
//
// Çalıştırma (depo kökünden, npm paketi gerekmez, Node 22+):
//   node --experimental-strip-types --no-warnings --test protokol/testler/protokol.test.ts
//
// Sınananlar: CRC, COBS, her mesajın test vektörü, kötü paketlerin reddi.

import { test } from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import * as ip from '../uretilen/ts/mesajlar.ts';

const VEKTOR_KLASOR = path.join(path.dirname(fileURLToPath(import.meta.url)), '..', 'test_vektorleri');

interface MesajVektoru {
  ad: ip.MesajAdi;
  tip: number;
  sira: number;
  alanlar: Record<string, number>;
  cerceve_hex: string;
  cobs_hex: string;
}

const hexten = (h: string) => Uint8Array.from(Buffer.from(h, 'hex'));
const hexe = (u: Uint8Array) => Buffer.from(u).toString('hex');

function vektorleriOku(): MesajVektoru[] {
  return fs
    .readdirSync(VEKTOR_KLASOR)
    .filter((ad) => ad.endsWith('.json'))
    .sort()
    .map((ad) => JSON.parse(fs.readFileSync(path.join(VEKTOR_KLASOR, ad), 'utf8')))
    .filter((v) => 'ad' in v);
}

// CRC'si doğru bir çerçeve kurar (kötü durum testleri için).
function cerceveYap(tip: number, sira: number, veri: number[]): Uint8Array {
  const paket = new Uint8Array(3 + veri.length + 2);
  paket[0] = tip;
  paket[1] = sira & 0xff;
  paket[2] = sira >> 8;
  paket.set(veri, 3);
  const crc = ip.crc16(paket.subarray(0, 3 + veri.length));
  paket[3 + veri.length] = crc & 0xff;
  paket[4 + veri.length] = crc >> 8;
  return paket;
}

function redNedeni(paket: Uint8Array): string {
  const sonuc = ip.coz(paket);
  assert.equal(sonuc.tamam, false, 'paket reddedilmeliydi');
  return sonuc.tamam ? '' : sonuc.hata;
}

// ---------------------------------------------------------------- CRC ve COBS
test('CRC "123456789" = 0x29B1', () => {
  assert.equal(ip.crc16(new TextEncoder().encode('123456789')), 0x29b1);
});

test('ortak CRC ve COBS örnekleri', () => {
  const ortak = JSON.parse(fs.readFileSync(path.join(VEKTOR_KLASOR, '_ortak.json'), 'utf8'));
  for (const o of ortak.crc16) assert.equal(ip.crc16(hexten(o.veri_hex)), o.crc);
  for (const o of ortak.cobs) {
    const kodlu = ip.cobsKodla(hexten(o.veri_hex));
    assert.equal(hexe(kodlu), o.cobs_hex);
    assert.ok(!kodlu.includes(0));
    assert.equal(hexe(ip.cobsCoz(hexten(o.cobs_hex))!), o.veri_hex);
  }
});

test('bozuk COBS reddedilir', () => {
  assert.equal(ip.cobsCoz(Uint8Array.from([0x05, 0x11, 0x22])), null);
  assert.equal(ip.cobsCoz(Uint8Array.from([0x03, 0x11, 0x00])), null);
});

// ---------------------------------------------------------------- Vektörler
test('her mesaj için bir vektör var', () => {
  assert.equal(vektorleriOku().length, Object.keys(ip.MESAJ_TANIMLARI).length);
});

for (const v of vektorleriOku()) {
  test(`vektör: ${v.ad}`, () => {
    const paket = ip.paketle(v.ad, v.alanlar as never, v.sira);
    assert.equal(hexe(paket), v.cerceve_hex);
    assert.equal(hexe(ip.cobsKodla(paket)) + '00', v.cobs_hex);

    const sonuc = ip.coz(hexten(v.cerceve_hex));
    assert.ok(sonuc.tamam);
    assert.equal(sonuc.ad, v.ad);
    assert.equal(sonuc.sira, v.sira);
    assert.deepEqual(sonuc.mesaj, v.alanlar);
  });
}

// ---------------------------------------------------------------- Kötü paketler
const iyi = ip.paketle(
  'HEARTBEAT',
  { protokol_surum: ip.PROTOKOL_SURUM, kaynak: ip.Dugum.T3, durum: ip.SistemDurumu.MANUEL, calisma_suresi_ms: 1234 },
  7,
);

test('iyi paket kabul edilir', () => {
  const sonuc = ip.coz(iyi);
  assert.ok(sonuc.tamam && sonuc.ad === 'HEARTBEAT');
  assert.equal(sonuc.mesaj.calisma_suresi_ms, 1234);
});

test('bozuk CRC reddedilir', () => {
  const bozuk = iyi.slice();
  bozuk[bozuk.length - 1] ^= 0x01;
  assert.equal(redNedeni(bozuk), 'CRC');
  const bozukVeri = iyi.slice();
  bozukVeri[4] ^= 0x80;
  assert.equal(redNedeni(bozukVeri), 'CRC');
});

test('kısa paket reddedilir', () => {
  for (let boy = 0; boy < 5; boy++) assert.equal(redNedeni(iyi.subarray(0, boy)), 'KISA');
});

test('yanlış uzunluk reddedilir', () => {
  const veri = Array.from(iyi.subarray(3, iyi.length - 2));
  assert.equal(redNedeni(cerceveYap(ip.MESAJ_TANIMLARI.HEARTBEAT.tip, 1, veri.slice(0, -1))), 'UZUNLUK');
  assert.equal(redNedeni(cerceveYap(ip.MESAJ_TANIMLARI.HEARTBEAT.tip, 1, [...veri, 0])), 'UZUNLUK');
});

test('bilinmeyen tip reddedilir', () => {
  assert.equal(ip.TIPTEN_AD.has(0xee), false);
  assert.equal(redNedeni(cerceveYap(0xee, 1, [1, 2])), 'TIP');
});

test('tanımsız enum reddedilir', () => {
  // LAZER_KOMUT: adim (u8 enum, 0..2), sure_ms (u16). adim = 7 tanımsız.
  assert.equal(redNedeni(cerceveYap(ip.MESAJ_TANIMLARI.LAZER_KOMUT.tip, 1, [7, 0xe8, 0x03])), 'ENUM');
});

test('tanımsız bit reddedilir (u8 ve u16)', () => {
  assert.equal(ip.YUK_BAYRAKLARI_MASKE & 0x80, 0);
  assert.equal(redNedeni(cerceveYap(ip.MESAJ_TANIMLARI.YUK_KOMUT.tip, 1, [0x80])), 'BIT');
  // YKI_GUVENLIK: acil_dur u8, neden u16 (bit 12 tanımsız), yol u8, yki_zaman_ms u32
  assert.equal(ip.ACIL_DUR_NEDENI_MASKE & (1 << 12), 0);
  const veri = [0, 0x00, 0x10, ip.BaglantiYolu.WIFI, 1, 0, 0, 0];
  assert.equal(redNedeni(cerceveYap(ip.MESAJ_TANIMLARI.YKI_GUVENLIK.tip, 1, veri)), 'BIT');
});

test('paketle geçersiz değeri reddeder', () => {
  assert.throws(() => ip.paketle('LAZER_KOMUT', { adim: 7 as ip.LazerAdim, sure_ms: 1000 }, 1), RangeError);
  assert.throws(() => ip.paketle('YUK_KOMUT', { yukler: 0x80 }, 1), RangeError);
  assert.throws(() => ip.paketle('TARET_EVE_GIT', { eksen_maskesi: 256 }, 1), RangeError);
});

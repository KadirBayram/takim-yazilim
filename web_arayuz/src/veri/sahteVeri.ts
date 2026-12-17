// SAHTE VERİ ÜRETİCİSİ
// Simülatör ve yki-kopru hazır olana kadar ekranı beslemek için.
// Araç ileri-geri gidip gelir, batarya yavaşça düşer.
// Arıza düğmeleri (E-STOP, bağlantı kopması) ekranın tepkisini denemek için.

import { useEffect, useState } from 'react';
import type { EkranDurumu, MotorOzeti } from './ekranDurumu';
import { AcilDurNedeni, BaglantiYolu, GuvenlikDurumu, Motor, SistemDurumu } from './protokol';

export interface SahteArizalar {
  istasyon_estop: boolean;
  arac_estop: boolean;
  t3_koptu: boolean;
  ge_koptu: boolean;
}

export const ARIZA_YOK: SahteArizalar = {
  istasyon_estop: false,
  arac_estop: false,
  t3_koptu: false,
  ge_koptu: false,
};

const GUNCELLEME_MS = 100;
const BATARYA_BASLANGIC_MV = 54000;
const HIC_GELMEDI_MS = 65535; // yaml'daki yki_son_ms ile aynı kural: 65535 = hiç

// Bir motor için sahte telemetri.
function sahteMotor(motor: Motor, rpm: number, zaman_s: number): MotorOzeti {
  const yuk = Math.abs(rpm) / 300; // 0..1 civarı
  return {
    motor,
    baglanti: 1,
    rpm: Math.round(rpm + Math.sin(zaman_s * 3 + motor) * 2),
    akim_motor: Math.round(yuk * 1500 + Math.random() * 50),
    sicaklik_fet: Math.round(350 + yuk * 100 + motor * 5),
    sicaklik_motor: Math.round(400 + yuk * 150 + motor * 8),
    hata: 0,
  };
}

// zaman_s anındaki sahte ekran durumunu hesaplar.
export function sahteDurumHesapla(zaman_s: number, ariza: SahteArizalar): EkranDurumu {
  const acil_dur = ariza.istasyon_estop || ariza.arac_estop || ariza.t3_koptu || ariza.ge_koptu;

  // Hareket: 20 s periyotla ileri-geri, biraz da dönüş.
  const dogrusal = acil_dur ? 0 : Math.sin((zaman_s * 2 * Math.PI) / 20) * 120; // rpm
  const donus = acil_dur ? 0 : Math.sin((zaman_s * 2 * Math.PI) / 7) * 30; // rpm
  const sol = dogrusal - donus;
  const sag = dogrusal + donus;

  // Acil durum nedeni bitleri (yaml: bitalanlari.acil_dur_nedeni)
  let neden = 0;
  if (ariza.istasyon_estop) neden |= AcilDurNedeni.YKI_ESTOP;
  if (ariza.arac_estop) neden |= AcilDurNedeni.ARAC_ESTOP;
  if (ariza.t3_koptu) neden |= AcilDurNedeni.T3_BAGLANTI_YOK;
  if (ariza.ge_koptu) neden |= AcilDurNedeni.GE_BAGLANTI_YOK;

  const hazir = !acil_dur;

  return {
    yol: BaglantiYolu.WIFI,
    t3_son_ms: ariza.t3_koptu ? HIC_GELMEDI_MS : 20 + Math.round(Math.random() * 40),
    ge_son_ms: ariza.ge_koptu ? HIC_GELMEDI_MS : 20 + Math.round(Math.random() * 40),
    gecikme_ms: 15 + Math.round(Math.random() * 20),
    istasyon_usb: true,

    sistem_durumu: acil_dur ? SistemDurumu.ACIL_DUR : SistemDurumu.MANUEL,

    guvenlik_durumu: acil_dur ? GuvenlikDurumu.ACIL_DUR : GuvenlikDurumu.HAZIR,
    neden,
    onay: hazir ? 1 : 0,
    kontaktor_fb: hazir ? 1 : 0,
    fren_izin: hazir ? 1 : 0,
    estop_basili: ariza.arac_estop ? 1 : 0,
    vbat_mv: Math.round(BATARYA_BASLANGIC_MV - zaman_s * 5), // saniyede 5 mV düşer
    wifi_rssi: -55 + Math.round(Math.random() * 6),

    istasyon_estop: ariza.istasyon_estop ? 1 : 0,

    motorlar: [
      sahteMotor(Motor.SOL_ON, sol, zaman_s),
      sahteMotor(Motor.SOL_ARKA, sol, zaman_s),
      sahteMotor(Motor.SAG_ON, sag, zaman_s),
      sahteMotor(Motor.SAG_ARKA, sag, zaman_s),
    ],
  };
}

// React kancası: her GUNCELLEME_MS'de yeni sahte durum verir.
export function useSahteVeri(ariza: SahteArizalar): EkranDurumu {
  const [baslangic] = useState(() => performance.now());
  const [durum, setDurum] = useState(() => sahteDurumHesapla(0, ariza));

  useEffect(() => {
    const zamanlayici = setInterval(() => {
      const zaman_s = (performance.now() - baslangic) / 1000;
      setDurum(sahteDurumHesapla(zaman_s, ariza));
    }, GUNCELLEME_MS);
    return () => clearInterval(zamanlayici);
  }, [ariza, baslangic]);

  return durum;
}

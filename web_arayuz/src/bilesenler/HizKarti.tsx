// Araç hızı: dört tekerin rpm'inden hesaplanır (skid steer).
import type { EkranDurumu } from '../veri/ekranDurumu';
import { TEKER_YARICAPI_MM } from '../veri/geciciTipler';
import { Kart, Satir } from './Kart';

// rpm -> km/h. Çevre = 2*pi*r, dakikadaki tur sayısıyla çarpılır.
export function rpmdenKmh(rpm: number): number {
  const mm_dk = rpm * 2 * Math.PI * TEKER_YARICAPI_MM;
  return (mm_dk * 60) / 1_000_000;
}

export function HizKarti(props: { durum: EkranDurumu }) {
  const m = props.durum.motorlar;
  const sol_rpm = (m[0].rpm + m[1].rpm) / 2;
  const sag_rpm = (m[2].rpm + m[3].rpm) / 2;
  const ham_kmh = rpmdenKmh((sol_rpm + sag_rpm) / 2);
  const hiz_kmh = Math.abs(ham_kmh) < 0.05 ? 0 : ham_kmh; // "-0.0" görünmesin

  return (
    <Kart baslik="Hız">
      <div className="buyuk-sayi">
        {hiz_kmh.toFixed(1)} <small>km/h</small>
      </div>
      <Satir ad="Yön">{Math.abs(hiz_kmh) < 0.1 ? 'duruyor' : hiz_kmh > 0 ? 'ileri' : 'geri'}</Satir>
      <Satir ad="Sol taraf">{sol_rpm.toFixed(0)} rpm</Satir>
      <Satir ad="Sağ taraf">{sag_rpm.toFixed(0)} rpm</Satir>
    </Kart>
  );
}

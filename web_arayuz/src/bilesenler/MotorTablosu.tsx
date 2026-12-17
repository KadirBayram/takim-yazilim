// Dört motorun VESC telemetrisi tablo halinde.
import type { EkranDurumu, MotorOzeti } from '../veri/ekranDurumu';
import { Motor } from '../veri/protokol';
import { Kart, Rozet } from './Kart';

// Ekranda görünen adlar (yaml: enumlar.motor)
const MOTOR_ADLARI: Record<Motor, string> = {
  [Motor.SOL_ON]: 'Sol ön',
  [Motor.SOL_ARKA]: 'Sol arka',
  [Motor.SAG_ON]: 'Sağ ön',
  [Motor.SAG_ARKA]: 'Sağ arka',
};

function MotorSatiri(props: { m: MotorOzeti }) {
  const m = props.m;
  return (
    <tr>
      <td>{MOTOR_ADLARI[m.motor]}</td>
      <td>{m.baglanti ? <Rozet renk="iyi">VAR</Rozet> : <Rozet renk="kotu">YOK</Rozet>}</td>
      <td className="sayi">{m.rpm}</td>
      <td className="sayi">{(m.akim_motor / 100).toFixed(1)} A</td>
      <td className="sayi">{(m.sicaklik_fet / 10).toFixed(1)} °C</td>
      <td className="sayi">{(m.sicaklik_motor / 10).toFixed(1)} °C</td>
      <td>{m.hata === 0 ? <Rozet renk="iyi">yok</Rozet> : <Rozet renk="kotu">{m.hata}</Rozet>}</td>
    </tr>
  );
}

export function MotorTablosu(props: { durum: EkranDurumu }) {
  return (
    <Kart baslik="Motorlar (VESC)" genis>
      <table className="tablo">
        <thead>
          <tr>
            <th>Motor</th>
            <th>Bağlantı</th>
            <th>rpm</th>
            <th>Akım</th>
            <th>FET</th>
            <th>Motor</th>
            <th>Hata</th>
          </tr>
        </thead>
        <tbody>
          {props.durum.motorlar.map((m) => (
            <MotorSatiri key={m.motor} m={m} />
          ))}
        </tbody>
      </table>
    </Kart>
  );
}

// Ekranın en üstündeki büyük şerit: sistem durumu ve acil durdurma.
// Acil durdurmadayken kırmızı olur ve nedenleri yazar.
import type { EkranDurumu } from '../veri/ekranDurumu';
import { AcilDurNedeni, bitAdlari, enumAdi, SistemDurumu } from '../veri/protokol';

export function EstopGostergesi(props: { durum: EkranDurumu }) {
  const d = props.durum;
  const acil_dur = d.sistem_durumu === SistemDurumu.ACIL_DUR || d.neden !== 0;
  const nedenler = bitAdlari(AcilDurNedeni, d.neden);

  return (
    <header className={acil_dur ? 'estop estop-aktif' : 'estop'}>
      <div className="estop-baslik">{acil_dur ? 'ACİL DURDURMA' : 'SİSTEM NORMAL'}</div>
      <div className="estop-ayrinti">
        Durum: <b>{enumAdi(SistemDurumu, d.sistem_durumu)}</b>
        {nedenler.length > 0 && <> · Neden: {nedenler.join(', ')}</>}
      </div>
      <div className="estop-butonlar">
        <span>İstasyon E-STOP: <b>{d.istasyon_estop ? 'BASILI' : 'bırakılmış'}</b></span>
        <span>Araç E-STOP: <b>{d.estop_basili ? 'BASILI' : 'bırakılmış'}</b></span>
      </div>
    </header>
  );
}

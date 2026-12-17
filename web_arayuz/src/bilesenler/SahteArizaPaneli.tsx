// SADECE SAHTE VERİ MODUNDA: ekranın arızalara tepkisini denemek için düğmeler.
// Gerçek araca bağlanınca bu panel kaldırılacak.
import type { SahteArizalar } from '../veri/sahteVeri';
import { ARIZA_YOK } from '../veri/sahteVeri';

const DUGMELER: { alan: keyof SahteArizalar; yazi: string }[] = [
  { alan: 'istasyon_estop', yazi: 'İstasyon E-STOP' },
  { alan: 'arac_estop', yazi: 'Araç E-STOP' },
  { alan: 't3_koptu', yazi: 'T3 bağlantısı kopsun' },
  { alan: 'ge_koptu', yazi: 'Güvenlik ESP kopsun' },
];

export function SahteArizaPaneli(props: {
  ariza: SahteArizalar;
  degistir: (yeni: SahteArizalar) => void;
}) {
  return (
    <div className="sahte-panel">
      <span className="sahte-etiket">SAHTE VERİ · arıza dene:</span>
      {DUGMELER.map((d) => (
        <button
          key={d.alan}
          className={props.ariza[d.alan] ? 'sahte-dugme secili' : 'sahte-dugme'}
          onClick={() => props.degistir({ ...props.ariza, [d.alan]: !props.ariza[d.alan] })}
        >
          {d.yazi}
        </button>
      ))}
      <button className="sahte-dugme" onClick={() => props.degistir(ARIZA_YOK)}>
        Hepsini temizle
      </button>
    </div>
  );
}

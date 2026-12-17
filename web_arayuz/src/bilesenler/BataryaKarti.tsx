// Batarya: 16S LiFePO4, güvenlik ESP'sinin ölçtüğü VBAT.
import type { EkranDurumu } from '../veri/ekranDurumu';
import { VBAT_KESME_MV, VBAT_UYARI_MV } from '../veri/geciciTipler';
import { Kart, Rozet, Satir } from './Kart';

const VBAT_DOLU_MV = 58400; // 16S LiFePO4 tam dolu (CLAUDE.md bölüm 2)

// Kesme gerilimi ile tam dolu arasını 0-100 olarak verir (kaba gösterge, gerçek SoC değil).
function yuzdeHesapla(vbat_mv: number): number {
  const oran = (vbat_mv - VBAT_KESME_MV) / (VBAT_DOLU_MV - VBAT_KESME_MV);
  return Math.max(0, Math.min(100, Math.round(oran * 100)));
}

export function BataryaKarti(props: { durum: EkranDurumu }) {
  const vbat = props.durum.vbat_mv;
  const yuzde = yuzdeHesapla(vbat);
  const renk = vbat <= VBAT_KESME_MV ? 'kotu' : vbat <= VBAT_UYARI_MV ? 'uyari' : 'iyi';

  return (
    <Kart baslik="Batarya">
      <div className="buyuk-sayi">
        {(vbat / 1000).toFixed(2)} <small>V</small>
      </div>
      <div className="cubuk">
        <div className={`cubuk-dolu cubuk-${renk}`} style={{ width: `${yuzde}%` }} />
      </div>
      <Satir ad="Doluluk (kaba)">%{yuzde}</Satir>
      <Satir ad="Durum">
        <Rozet renk={renk}>{renk === 'kotu' ? 'KESME' : renk === 'uyari' ? 'DÜŞÜK' : 'NORMAL'}</Rozet>
      </Satir>
    </Kart>
  );
}

// Bütün kartların ortak çerçevesi ve küçük yardımcı parçalar.
import type { ReactNode } from 'react';

export type Renk = 'iyi' | 'uyari' | 'kotu' | 'notr';

export function Kart(props: { baslik: string; children: ReactNode; genis?: boolean }) {
  return (
    <section className={props.genis ? 'kart kart-genis' : 'kart'}>
      <h2>{props.baslik}</h2>
      {props.children}
    </section>
  );
}

// Renkli küçük etiket (ör. "HAZIR", "KOPUK").
export function Rozet(props: { renk: Renk; children: ReactNode }) {
  return <span className={`rozet rozet-${props.renk}`}>{props.children}</span>;
}

// "Ad: değer" satırı.
export function Satir(props: { ad: string; children: ReactNode }) {
  return (
    <div className="satir">
      <span className="satir-ad">{props.ad}</span>
      <span className="satir-deger">{props.children}</span>
    </div>
  );
}

// Ana ekran. Şimdilik veriyi sahte üreticiden alır.
// yki-kopru hazır olunca useSahteVeri yerine WebSocket'ten beslenen bir kanca gelecek.
import { useState } from 'react';
import { BaglantiKarti } from './bilesenler/BaglantiKarti';
import { BataryaKarti } from './bilesenler/BataryaKarti';
import { EstopGostergesi } from './bilesenler/EstopGostergesi';
import { GuvenlikKarti } from './bilesenler/GuvenlikKarti';
import { HizKarti } from './bilesenler/HizKarti';
import { MotorTablosu } from './bilesenler/MotorTablosu';
import { SahteArizaPaneli } from './bilesenler/SahteArizaPaneli';
import { ARIZA_YOK, useSahteVeri, type SahteArizalar } from './veri/sahteVeri';

export function App() {
  const [ariza, setAriza] = useState<SahteArizalar>(ARIZA_YOK);
  const durum = useSahteVeri(ariza);

  return (
    <div className="sayfa">
      <EstopGostergesi durum={durum} />
      <main className="izgara">
        <BaglantiKarti durum={durum} />
        <HizKarti durum={durum} />
        <BataryaKarti durum={durum} />
        <GuvenlikKarti durum={durum} />
        <MotorTablosu durum={durum} />
      </main>
      <SahteArizaPaneli ariza={ariza} degistir={setAriza} />
    </div>
  );
}

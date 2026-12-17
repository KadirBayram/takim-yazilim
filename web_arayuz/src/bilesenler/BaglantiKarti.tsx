// Bağlantı durumu: T3, güvenlik ESP'si, istasyon USB, gecikme.
import type { EkranDurumu } from '../veri/ekranDurumu';
import {
  BaglantiYolu,
  enumAdi,
  YKI_GE_ZAMAN_ASIMI_MS,
  YKI_T3_ZAMAN_ASIMI_MS,
} from '../veri/geciciTipler';
import { Kart, Rozet, Satir } from './Kart';

// Son paketten beri geçen süreye bakıp rozet çizer.
function BaglantiRozeti(props: { son_ms: number; zaman_asimi_ms: number }) {
  if (props.son_ms >= props.zaman_asimi_ms) return <Rozet renk="kotu">KOPUK</Rozet>;
  if (props.son_ms >= props.zaman_asimi_ms / 2) return <Rozet renk="uyari">{props.son_ms} ms</Rozet>;
  return <Rozet renk="iyi">{props.son_ms} ms</Rozet>;
}

export function BaglantiKarti(props: { durum: EkranDurumu }) {
  const d = props.durum;
  return (
    <Kart baslik="Bağlantı">
      <Satir ad="Yol">{enumAdi(BaglantiYolu, d.yol)}</Satir>
      <Satir ad="T3">
        <BaglantiRozeti son_ms={d.t3_son_ms} zaman_asimi_ms={YKI_T3_ZAMAN_ASIMI_MS} />
      </Satir>
      <Satir ad="Güvenlik ESP">
        <BaglantiRozeti son_ms={d.ge_son_ms} zaman_asimi_ms={YKI_GE_ZAMAN_ASIMI_MS} />
      </Satir>
      <Satir ad="İstasyon USB">
        {d.istasyon_usb ? <Rozet renk="iyi">VAR</Rozet> : <Rozet renk="kotu">YOK</Rozet>}
      </Satir>
      <Satir ad="Gecikme (PING)">{d.gecikme_ms} ms</Satir>
      <Satir ad="Wi-Fi RSSI (GE)">{d.wifi_rssi} dBm</Satir>
    </Kart>
  );
}

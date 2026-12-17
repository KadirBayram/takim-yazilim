// Güvenlik ESP'sinin durumu (GUVENLIK_DURUM mesajı).
import type { EkranDurumu } from '../veri/ekranDurumu';
import { enumAdi, GuvenlikDurumu } from '../veri/geciciTipler';
import { Kart, Rozet, Satir } from './Kart';

// 1/0 değerini rozet olarak gösterir.
function AcikKapali(props: { deger: number; acik: string; kapali: string }) {
  return props.deger ? <Rozet renk="iyi">{props.acik}</Rozet> : <Rozet renk="notr">{props.kapali}</Rozet>;
}

export function GuvenlikKarti(props: { durum: EkranDurumu }) {
  const d = props.durum;
  const durumRengi =
    d.guvenlik_durumu === GuvenlikDurumu.HAZIR
      ? 'iyi'
      : d.guvenlik_durumu === GuvenlikDurumu.ACIL_DUR || d.guvenlik_durumu === GuvenlikDurumu.HATA
        ? 'kotu'
        : 'uyari';

  return (
    <Kart baslik="Güvenlik ESP">
      <Satir ad="Durum">
        <Rozet renk={durumRengi}>{enumAdi(GuvenlikDurumu, d.guvenlik_durumu)}</Rozet>
      </Satir>
      <Satir ad="ONAY">
        <AcikKapali deger={d.onay} acik="VERİLDİ" kapali="YOK" />
      </Satir>
      <Satir ad="Kontaktör">
        <AcikKapali deger={d.kontaktor_fb} acik="KAPALI (enerjili)" kapali="AÇIK" />
      </Satir>
      <Satir ad="Fren izni">
        <AcikKapali deger={d.fren_izin} acik="VAR" kapali="YOK (sıkılı)" />
      </Satir>
    </Kart>
  );
}

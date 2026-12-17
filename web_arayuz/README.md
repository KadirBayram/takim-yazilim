# web_arayuz: YKİ web arayüzü

Operatör ekranı (Vite + React + TypeScript). **Şimdilik sahte veriyle çalışır**; simülatöre ve araca bağlı değildir.

## Nasıl çalıştırılır

```
cd web_arayuz
npm install        # yalnızca ilk sefer
npm run dev        # http://localhost:5173
npm run build      # tip kontrolü + dist/ çıktısı
```

## Klasörler

- `src/App.tsx`: ana ekran
- `src/bilesenler/`: kartlar (E-STOP şeridi, bağlantı, hız, batarya, güvenlik, motorlar)
- `src/veri/sahteVeri.ts`: sahte veri üreticisi. Alttaki sarı panelden arıza (E-STOP, bağlantı kopması) denenir.
- `src/veri/protokol.ts`: protokole tek giriş. Sabit, enum ve mesaj tiplerini üretilen `protokol/uretilen/ts/mesajlar.ts`'den alır.
- `src/veri/ekranDurumu.ts`: ekran özeti; alan tipleri üretilen mesaj tiplerinden gelir.

`protokol/mesajlar.yaml` değişince önce depo kökünde `python protokol/uretici/uret.py`, sonra `npm run build`. Bir alan değiştiyse TypeScript hatası nerede düzeltileceğini gösterir.

## Sonraki adımlar

1. yki-kopru hazır olunca `useSahteVeri` yerine WebSocket'ten beslenen kanca yaz.

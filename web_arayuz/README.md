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
- `src/veri/geciciTipler.ts`: **geçici**. Enum ve sabitler yaml'dan elle kopyalandı; protokol üreticisi yazılınca silinecek.

## Sonraki adımlar

1. Protokol üreticisi TS çıktısını verince `geciciTipler.ts` yerine onu kullan.
2. yki-kopru hazır olunca `useSahteVeri` yerine WebSocket'ten beslenen kanca yaz.

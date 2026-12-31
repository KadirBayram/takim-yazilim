# Kontrol ESP (ikart U8) -- "sofor"

T3'ten komut alir, 4 VESC'i surer, yukleri/tareti/lazeri yonetir, telemetri yollar.
Guvenlik karari **vermez**; onu guvenlik ESP'si verir (`../guvenlik-esp`).

## Kurulum (VS Code)
1. VS Code'da **PlatformIO IDE** eklentisini kur.
2. `File > Open Folder` ile **bu klasoru** ac (`firmware/kontrol-esp`).
3. Alt cubuktaki tik (Build) ile derle. Kart takiliysa ok (Upload) ile yukle.

## Komutlar
```
pio run -e kontrol-esp            # tezgah yazilimi (USB konsolu acik)
pio run -e kontrol-esp-yarisma    # yarisma yazilimi (tezgah komutlari derlenmez)
pio run -e kontrol-esp -t upload  # karta yukle
pio device monitor                # USB konsolu (115200)
pio test -e test_pc               # bilgisayarda birim testler (kart gerekmez)
```

## Mimari
- `include/pinler.h` -- butun pinler yalnizca burada (`docs/donanim.md`'den).
- `include/ayarlar.h` -- butun ayarlanabilir degerler tek dosyada. Protokol sabitleri
  `protokol/mesajlar.yaml`'dan uretilir; buradaki `AYAR_*` yalnizca takma addir.
- `src/durum_makinesi.*`, `src/karistirma.*` -- Arduino'suz mantik, bilgisayarda test edilir.
- `src/hat.*` -- UART hatlari. Cerceveleme, CRC ve paket reddi `firmware/ortak`tan gelir.
- Mesaj yapilari elle yazilmaz: `protokol/mesajlar.yaml` -> `python protokol/uretici/uret.py`.

## Kartta dogrulanacaklar
- IO3 strapping pinidir (SINYAL_SAG_EN): acilista kisa sureli darbe olusuyor mu?
- VESC kutup cifti 15 **VARSAYIM**; yanlissa rpm ve hiz yanlis olur (kaptana sorulacak).
- Iz genisligi 800 mm **VARSAYIM**; yerinde donus hizini etkiler.
- Taret disli orani ve ev anahtari yonu kartta olculecek.

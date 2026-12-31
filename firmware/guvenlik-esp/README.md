# Güvenlik ESP
E-STOP, kontaktör, ön şarj, fren izni ve batarya gerilimini denetler. Kararlar `lib/mantik/`, donanım `lib/donanim/`.

**Kurulum:** VS Code'a "PlatformIO IDE" eklentisini kur, sonra bu klasörü (`firmware/guvenlik-esp`) aç.

| İş | Komut |
|---|---|
| Bilgisayarda test | `pio test -e native` (gcc gerekir) |
| Kontrol ESP ile entegrasyon testi | `pio test -e entegrasyon` |
| Tezgâh yazılımını yükle | `pio run -e tezgah -t upload` (kart içi USB-C) |
| Yarışma yazılımını yükle | `pio run -e yarisma -t upload` |

## Ayarlar

Bütün ayarlanabilir değerler `include/ayarlar.h` dosyasındadır (gereksinim
Bölüm 9). Protokolden gelen süreler ve eşikler `protokol/mesajlar.yaml`'da
tanımlıdır; `ayarlar.h`'dekiler onların takma adıdır. `VARSAYIM` yazan
değerler tezgâhta ölçülüp düzeltilecek. En önemlisi `AYAR_VBAT_KALIBRASYON`:
şu an düzeltme yapmıyor, ayarlı güç kaynağıyla 44 / 51 / 58 V verip ölçülen
değerler yazılmalı.

## Entegrasyon testi

`test/test_entegrasyon/` kontrol ESP'nin durum makinesiyle güvenlik ESP'nin
düğümünü bellekteki bir UART hattı üzerinden gerçek protokol çerçeveleriyle
konuşturur. İki tarafın aynı mesaj biçimini kullandığını ve birbirinin
kararına doğru tepki verdiğini kart olmadan doğrular.
| Seri ekran | `pio device monitor` |

**Komut satırı (USB, tek harf):** `d` durum · `o` kayıtlı olaylar · `h` HATA'yı temizle · `k` döngüyü kilitle (T-07). Yarışma yazılımında yalnızca `o` vardır.

**LED (sarı, IO12):** sönük = ACILIS · 1,6 s'de bir kısa = BEKLEME · hızlı = ON_SARJ · sürekli = HAZIR · yavaş = ACIL_DUR · üç kısa = HATA

**Süreler ve eşikler:** `protokol/mesajlar.yaml` → `sabitler`. Değiştirince `python protokol/uretici/uret.py` çalıştır.

**Kartta doğrulanacak:** VBAT kalibrasyonu (`lib/donanim/donanim.cpp`), watchdog resetinin güç açılışından ayırt edilmesi (T-07), ön şarj süresi.

# Kabul testleri (T-01 .. T-12)

Gereksinim belgesi **Bolum 8**'deki 12 senaryoyu tezgahta (tekerler havada)
uygular, her biri icin **durma suresini olcer** ve teknik kontrol ile AKV
videosunda kanit olarak kullanilacak tabloyu uretir.

Program, test sirasinda **T3'un yerine gecer**: kontrol ESP'sinin T3 UART'ina
baglanir, HEARTBEAT ve YKI_GUVENLIK gonderir, telemetriyi okur. Mesaj yapilari
`protokol/mesajlar.yaml`'dan uretilen Python modulunden gelir; burada elle mesaj
tanimi yoktur.

## Kurulum

```
pip install -r requirements.txt
```

Gerekli tek paket `pyserial`. `--sahte` modunda o bile gerekmez.

## Kullanim

```
python kabul.py --sahte                  # kart yokken programi dene (menu)
python kabul.py --sahte --hepsi          # sahte arac uzerinde 12 testi sirayla
python kabul.py --port /dev/ttyUSB0      # gercek tezgah testi (Windows: COM5)
python kabul.py --port COM5 --test T-01  # tek test
python kabul.py --port COM5 --hepsi      # hepsi, sirayla
python kabul.py --port COM5 --otomatik   # yalnizca elle mudahale gerekmeyenler
```

Menude test numarasini (`T-01`) yazarak tek test, `h` ile hepsi, `o` ile
otomatikler calisir, `r` rapor yazar, `c` cikar.

## Her testte ne oluyor

1. Hazirlik adimlari ekrana yazilir, operator Enter'a basar.
2. Arac HAZIR durumuna getirilir (gerekirse ACIL_DUR sifirlamasi gonderilir).
3. Durma suresi olculecek testlerde **tekerler dondurulur** (1000 mm/s).
4. Tetik: ya program uygular (T-03, T-04, T-05, T-10), ya operator yapar
   (buton, kablo, gerilim) ve Enter'a basar.
5. Tetigin **gercek ani** mumkunse telemetriden yakalanir (E-STOP girisi,
   VBAT'in esigi gecmesi, kontrol ESP'sinin susmasi). Boylece olculen sure
   operatorun tus reflexini icermez.
6. Beklenen sonuc olusana kadar beklenir, gecen sure ms olarak yazilir.
7. Kilitlenmesi gereken testlerde buton/kablo birakilir ve **kendiliginden
   kalkmadigi** dogrulanir (guvenlik kurali 4).

## Testler

| No | Tetik | Kim yapar |
|---|---|---|
| T-01 | Arac ustundeki E-STOP'a basilir | elle |
| T-02 | E-STOP yardimci kontak kablosu cekilir | elle |
| T-03 | Istasyon E-STOP'u (YKI_GUVENLIK acil_dur = 1) | program |
| T-04 | YKI baglantisi kesilir (YKI_GUVENLIK durur) | program |
| T-05 | T3 baglantisi kesilir (HEARTBEAT durur) | program |
| T-06 | Kontrol ESP'si resetlenir (SW1) | elle |
| T-07 | Guvenlik ESP dongusu kilitlenir (tezgah modu komutu) | elle |
| T-08 | Kontaktor yapismasi (KONT_K GND'de) | elle |
| T-09 | VBAT kesme esiginin altina dusurulur | elle |
| T-10 | Donerken lazer, lazer acikken surus | program |
| T-11 | Bir VESC'in UART kablosu cekilir | elle |
| T-12 | PDB I2C kablosu cekilir | elle |

T-07 icin guvenlik ESP'sinin **tezgah modu** derlemesi gerekir; yarisma
derlemesinde donguyu kilitleyen komut yoktur (guvenlik kurali 3).
T-10'da lazer cikisina LED takmak guvenlidir.

## Rapor

Her kosumun sonunda `rapor/kabul-YYYYAAGG-SSDD.md` ve `.csv` yazilir; menuden
`r` ile istedigin an da yazdirabilirsin.
Markdown tablosu dogrudan teknik kontrol dosyasina konabilir.

## --sahte modu

`sahte_arac.py` gercek ikart yazilimini **taklit eder**, yerine gecmez.
Sahte arac uzerinde testlerin gecmesi, programin ve protokolun dogru
calistigini gosterir; **donanim kanidi degildir**. Kanit icin `--port` ile
gercek kart uzerinde tekrarlanmalidir.

Sahte modda olculen bazi sureler 0 ms cikar: taklit, tetikle ayni dongude
tepki verir. Gercek kartta bu sureler olculebilir buyukluktedir.

## Dosyalar

| Dosya | Isi |
|---|---|
| `kabul.py` | menu, kosum sirasi, rapor |
| `testler.py` | T-01..T-12 tanimlari (senaryo, beklenen sonuc, olcut) |
| `hat.py` | seri hat uzerinden T3 taklidi ve canli telemetri durumu |
| `tasima.py` | gercek seri port / bellek ici sahte hat |
| `sahte_arac.py` | kart yokken denemek icin taklit arac |

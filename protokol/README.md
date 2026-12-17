# Protokol
Tek kaynak `mesajlar.yaml`. Değiştirince `surum` ve `PROTOKOL_SURUM`'u artır, üreticiyi çalıştır, testleri çalıştır, hepsini birlikte commit'le.
Üretici (Python 3.10+, `pip install pyyaml`), depo kökünden: `python protokol/uretici/uret.py`
Çıktılar elle düzenlenmez: `firmware/ortak/include/ika_mesajlar.h`, `uretilen/ts/`, `uretilen/python/ika_protokol/`, `test_vektorleri/`.
Testler (depo kökünden):
- Python: `python -m unittest discover -s protokol/testler -v` (üretilen dosyalar güncel değilse de kırılır)
- TS (Node 22+): `node --experimental-strip-types --no-warnings --test protokol/testler/protokol.test.ts`
- C (gcc): `gcc -std=c99 -Wall -Wextra -Werror -I firmware/ortak/include -I protokol/test_vektorleri firmware/ortak/src/*.c firmware/ortak/test/test_protokol.c -o test_protokol && ./test_protokol`
COBS ve CRC'nin C kodu (`firmware/ortak/src/`) elle yazılmıştır; yaml'a bağlı değildir.

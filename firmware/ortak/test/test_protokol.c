// C protokol testleri: CRC, COBS, her mesajın test vektörü, kötü paketlerin reddi.
//
// Çalıştırma (depo kökünden, gcc gerekir):
//   gcc -std=c99 -Wall -Wextra -Werror -I firmware/ortak/include -I protokol/test_vektorleri
//       firmware/ortak/src/*.c firmware/ortak/test/test_protokol.c -o test_protokol
//   ./test_protokol
//
// Test çerçevesi kullanılmaz: basit KONTROL makrosu, sonunda özet. Hata varsa çıkış kodu 1.

#include <stdio.h>
#include <string.h>

#include "ika_cobs.h"
#include "ika_crc16.h"
#include "ika_mesajlar.h"
#include "ika_vektorler.h"

static int gecen = 0;
static int kalan = 0;

#define KONTROL(kosul, aciklama)                                        \
    do {                                                                \
        if (kosul) {                                                    \
            gecen++;                                                    \
        } else {                                                        \
            kalan++;                                                    \
            printf("  HATA: %s (satır %d)\n", aciklama, __LINE__);      \
        }                                                               \
    } while (0)

// CRC'si doğru bir çerçeve kurar (kötü durum testleri için). Toplam boyu döndürür.
static size_t cerceve_yap(uint8_t *tampon, uint8_t tip, const uint8_t *veri, size_t veri_boyu)
{
    tampon[0] = tip;
    tampon[1] = 1; // sira = 1
    tampon[2] = 0;
    memcpy(tampon + 3, veri, veri_boyu);
    uint16_t crc = ika_crc16(tampon, 3 + veri_boyu);
    tampon[3 + veri_boyu] = (uint8_t)(crc & 0xFF);
    tampon[4 + veri_boyu] = (uint8_t)(crc >> 8);
    return veri_boyu + 5;
}

static void test_crc(void)
{
    printf("CRC\n");
    const uint8_t metin[] = "123456789";
    KONTROL(ika_crc16(metin, 9) == 0x29B1, "CRC(\"123456789\") 0x29B1 olmalı");
}

static void test_cobs(void)
{
    printf("COBS\n");
    for (int i = 0; i < IKA_COBS_ORNEGI_SAYISI; i++) {
        const ika_cobs_ornegi_t *o = &IKA_COBS_ORNEKLERI[i];
        uint8_t kodlu[300];
        uint8_t cozulen[300];
        size_t k = ika_cobs_kodla(o->veri, o->veri_boyu, kodlu, sizeof kodlu);
        KONTROL(k == o->kodlu_boyu && memcmp(kodlu, o->kodlu, k) == 0, "COBS kodlama örnekle aynı olmalı");
        size_t c = ika_cobs_coz(o->kodlu, o->kodlu_boyu, cozulen, sizeof cozulen);
        KONTROL(c == o->veri_boyu && memcmp(cozulen, o->veri, c) == 0, "COBS çözme örnekle aynı olmalı");
    }
    uint8_t cikis[16];
    const uint8_t eksik[] = {0x05, 0x11, 0x22};
    const uint8_t sifirli[] = {0x03, 0x11, 0x00};
    KONTROL(ika_cobs_coz(eksik, sizeof eksik, cikis, sizeof cikis) == 0, "eksik blok reddedilmeli");
    KONTROL(ika_cobs_coz(sifirli, sizeof sifirli, cikis, sizeof cikis) == 0, "içinde 0x00 olan reddedilmeli");
    const uint8_t veri[] = {1, 2, 3};
    KONTROL(ika_cobs_kodla(veri, sizeof veri, cikis, 2) == 0, "küçük tamponda kodlama 0 döndürmeli");
}

static void test_vektorler(void)
{
    printf("Mesaj vektörleri (%d)\n", IKA_VEKTOR_TESTI_SAYISI);
    for (int i = 0; i < IKA_VEKTOR_TESTI_SAYISI; i++) {
        int sonuc = IKA_VEKTOR_TESTLERI[i].dene();
        if (sonuc != 0) {
            printf("  %s: adım %d\n", IKA_VEKTOR_TESTLERI[i].ad, sonuc);
        }
        KONTROL(sonuc == 0, "vektör testi");
    }
}

static void test_kotu_paketler(void)
{
    printf("Kötü paketler\n");
    ika_heartbeat_t hb = {IKA_PROTOKOL_SURUM, IKA_DUGUM_T3, IKA_SISTEM_DURUMU_MANUEL, 1234};
    uint8_t iyi[IKA_MAKS_CERCEVE_BOYU];
    size_t boy = ika_heartbeat_paketle(&hb, 7, iyi, sizeof iyi);
    KONTROL(boy == IKA_HEARTBEAT_VERI_BOYU + IKA_CERCEVE_EK, "iyi paket paketlenmeli");

    ika_heartbeat_t c;
    uint16_t sira;
    KONTROL(ika_heartbeat_coz(iyi, boy, &sira, &c) == IKA_COZ_TAMAM && sira == 7, "iyi paket kabul edilmeli");

    uint8_t tip;
    KONTROL(ika_cerceve_denetle(iyi, boy, &tip, &sira) == IKA_COZ_TAMAM && tip == IKA_HEARTBEAT_TIP,
            "ika_cerceve_denetle iyi paketi kabul etmeli");

    // Bozuk CRC
    uint8_t bozuk[IKA_MAKS_CERCEVE_BOYU];
    memcpy(bozuk, iyi, boy);
    bozuk[boy - 1] ^= 0x01;
    KONTROL(ika_heartbeat_coz(bozuk, boy, &sira, &c) == IKA_COZ_CRC, "bozuk CRC reddedilmeli");
    memcpy(bozuk, iyi, boy);
    bozuk[4] ^= 0x80;
    KONTROL(ika_heartbeat_coz(bozuk, boy, &sira, &c) == IKA_COZ_CRC, "bozuk veri baytı reddedilmeli");

    // Kısa paket
    for (size_t k = 0; k < IKA_CERCEVE_EK; k++) {
        KONTROL(ika_heartbeat_coz(iyi, k, &sira, &c) == IKA_COZ_KISA, "kısa paket reddedilmeli");
    }

    // Yanlış uzunluk (CRC doğru, veri bir bayt eksik / fazla)
    uint8_t veri[IKA_MAKS_VERI_BOYU + 1];
    memset(veri, 0, sizeof veri);
    memcpy(veri, iyi + 3, IKA_HEARTBEAT_VERI_BOYU);
    uint8_t paket[IKA_MAKS_CERCEVE_BOYU + 1];
    size_t pboy = cerceve_yap(paket, IKA_HEARTBEAT_TIP, veri, IKA_HEARTBEAT_VERI_BOYU - 1);
    KONTROL(ika_heartbeat_coz(paket, pboy, &sira, &c) == IKA_COZ_UZUNLUK, "eksik veri reddedilmeli");
    pboy = cerceve_yap(paket, IKA_HEARTBEAT_TIP, veri, IKA_HEARTBEAT_VERI_BOYU + 1);
    KONTROL(ika_heartbeat_coz(paket, pboy, &sira, &c) == IKA_COZ_UZUNLUK, "fazla veri reddedilmeli");

    // Bilinmeyen tip
    const uint8_t iki_bayt[] = {1, 2};
    pboy = cerceve_yap(paket, 0xEE, iki_bayt, sizeof iki_bayt);
    KONTROL(ika_veri_boyu(0xEE) < 0, "0xEE tanımsız tip olmalı");
    KONTROL(ika_cerceve_denetle(paket, pboy, &tip, &sira) == IKA_COZ_TIP, "bilinmeyen tip reddedilmeli");
    KONTROL(ika_heartbeat_coz(paket, pboy, &sira, &c) == IKA_COZ_TIP, "başka tip reddedilmeli");

    // Tanımsız enum: LAZER_KOMUT adim = 7
    ika_lazer_komut_t lazer;
    const uint8_t lazer_veri[] = {7, 0xE8, 0x03};
    pboy = cerceve_yap(paket, IKA_LAZER_KOMUT_TIP, lazer_veri, sizeof lazer_veri);
    KONTROL(ika_lazer_komut_coz(paket, pboy, &sira, &lazer) == IKA_COZ_ENUM, "tanımsız enum reddedilmeli");

    // Tanımsız bit: YUK_KOMUT yukler = 0x80
    ika_yuk_komut_t yuk;
    const uint8_t yuk_veri[] = {0x80};
    pboy = cerceve_yap(paket, IKA_YUK_KOMUT_TIP, yuk_veri, sizeof yuk_veri);
    KONTROL((IKA_YUK_BAYRAKLARI_MASKE & 0x80) == 0, "bit 7 tanımsız olmalı");
    KONTROL(ika_yuk_komut_coz(paket, pboy, &sira, &yuk) == IKA_COZ_BIT, "tanımsız bit (u8) reddedilmeli");

    // Tanımsız bit (u16): YKI_GUVENLIK neden bit 12
    ika_yki_guvenlik_t yg;
    const uint8_t yg_veri[] = {0, 0x00, 0x10, IKA_BAGLANTI_YOLU_WIFI, 1, 0, 0, 0};
    pboy = cerceve_yap(paket, IKA_YKI_GUVENLIK_TIP, yg_veri, sizeof yg_veri);
    KONTROL((IKA_ACIL_DUR_NEDENI_MASKE & (1u << 12)) == 0, "bit 12 tanımsız olmalı");
    KONTROL(ika_yki_guvenlik_coz(paket, pboy, &sira, &yg) == IKA_COZ_BIT, "tanımsız bit (u16) reddedilmeli");

    // paketle geçersiz değeri ve küçük tamponu reddeder
    ika_lazer_komut_t kotu_lazer = {7, 1000};
    KONTROL(ika_lazer_komut_paketle(&kotu_lazer, 1, paket, sizeof paket) == 0, "paketle tanımsız enumu reddetmeli");
    ika_yuk_komut_t kotu_yuk = {0x80};
    KONTROL(ika_yuk_komut_paketle(&kotu_yuk, 1, paket, sizeof paket) == 0, "paketle tanımsız biti reddetmeli");
    KONTROL(ika_heartbeat_paketle(&hb, 1, paket, 4) == 0, "paketle küçük tamponda 0 döndürmeli");
}

int main(void)
{
    test_crc();
    test_cobs();
    test_vektorler();
    test_kotu_paketler();
    printf("\n%d kontrol geçti, %d kontrol kaldı\n", gecen, kalan);
    return kalan == 0 ? 0 : 1;
}

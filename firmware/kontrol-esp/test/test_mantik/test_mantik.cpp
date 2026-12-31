// test_mantik.cpp -- Durum makinesi, skid steer karistirma ve cerceve birim testleri
// (OR-08, teslim edilecekler). Bilgisayarda calisir: pio test -e test_pc
#include <unity.h>

#include "durum_makinesi.h"
#include "ika_alici.h"
#include "ika_crc16.h"
#include "ika_cobs.h"
#include "karistirma.h"
#include "ayarlar.h"

static karistirma_ayar_t ayar() {
    karistirma_ayar_t a = {AYAR_HIZ_SINIRI_MM_S, AYAR_ACISAL_SINIR_MRAD_S,
                           AYAR_IVME_SINIRI_MM_S2, AYAR_ACISAL_IVME_MRAD_S2,
                           AYAR_IZ_GENISLIGI_MM, AYAR_TEKER_YARICAPI_MM};
    return a;
}

// ---------------------------------------------------------------- CRC / COBS
void test_crc_bilinen_deger() {
    // CRC-16/CCITT-FALSE("123456789") = 0x29B1
    const uint8_t v[] = "123456789";
    TEST_ASSERT_EQUAL_HEX16(0x29B1, ika_crc16(v, 9));
}

void test_cobs_gidis_donus() {
    const uint8_t g[] = {0x11, 0x00, 0x00, 0x22, 0x00, 0x33};
    uint8_t c[32], geri[32];
    size_t n = ika_cobs_kodla(g, sizeof(g), c, sizeof(c));
    TEST_ASSERT_GREATER_THAN(0, n);
    for (size_t i = 0; i < n; i++) TEST_ASSERT_NOT_EQUAL(0, c[i]);   // ayirici cikmaz
    size_t m = ika_cobs_coz(c, n, geri, sizeof(geri));
    TEST_ASSERT_EQUAL(sizeof(g), m);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(g, geri, sizeof(g));
}

void test_cerceve_gidis_donus() {
    ika_surus_komut_t m = {1500, -250, 80};
    uint8_t cer[IKA_CERCEVE_MAKS], hat[IKA_KODLU_MAKS];
    size_t cn = ika_surus_komut_paketle(&m, 0x1234, cer, sizeof(cer));
    TEST_ASSERT_GREATER_THAN(0, cn);
    size_t hn = ika_hatta_hazirla(cer, cn, hat, sizeof(hat));
    TEST_ASSERT_EQUAL(0x00, hat[hn - 1]);                 // ayirici

    ika_alici_t a;
    ika_alici_baslat(&a);
    bool tamam = false;
    for (size_t i = 0; i < hn; i++) tamam = ika_alici_bayt(&a, hat[i]);
    TEST_ASSERT_TRUE(tamam);
    TEST_ASSERT_EQUAL_HEX8(IKA_SURUS_KOMUT_TIP, a.cerceve[0]);

    uint16_t sira = 0;
    ika_surus_komut_t geri;
    TEST_ASSERT_EQUAL(IKA_COZ_TAMAM,
                      ika_surus_komut_coz(a.cerceve, a.cerceve_boy, &sira, &geri));
    TEST_ASSERT_EQUAL_HEX16(0x1234, sira);
    TEST_ASSERT_EQUAL_INT16(1500, geri.dogrusal_hiz);
    TEST_ASSERT_EQUAL_INT16(-250, geri.acisal_hiz);       // isaretli alan korunur
    TEST_ASSERT_EQUAL_UINT8(80, geri.hiz_siniri);
}

void test_bozuk_crc_atilir() {
    ika_mod_komut_t m = {IKA_MOD_ISTEK_MANUEL};
    uint8_t cer[IKA_CERCEVE_MAKS], hat[IKA_KODLU_MAKS];
    size_t cn = ika_mod_komut_paketle(&m, 7, cer, sizeof(cer));
    cer[cn - 1] = (uint8_t)(cer[cn - 1] ^ 0xFF);          // CRC'yi boz
    size_t hn = ika_hatta_hazirla(cer, cn, hat, sizeof(hat));

    ika_alici_t a;
    ika_alici_baslat(&a);
    bool tamam = false;
    for (size_t i = 0; i < hn; i++) tamam = ika_alici_bayt(&a, hat[i]) || tamam;
    TEST_ASSERT_FALSE(tamam);                             // OR-05: cerceve verilmez
    TEST_ASSERT_EQUAL_UINT16(1, a.reddedilen);            //        ve sayilir
}

// OR-05: uzunlugu tipine uymayan paket reddedilir
void test_yanlis_uzunluk_reddedilir() {
    ika_mod_komut_t m = {IKA_MOD_ISTEK_MANUEL};
    uint8_t cer[IKA_CERCEVE_MAKS];
    size_t cn = ika_mod_komut_paketle(&m, 7, cer, sizeof(cer));
    cer[cn - 2] = 0xAA;                                   // fazladan bir veri bayti
    uint16_t crc = ika_crc16(cer, cn - 1);                // CRC dogru olsun
    cer[cn - 1] = (uint8_t)(crc & 0xFF);
    cer[cn] = (uint8_t)(crc >> 8);
    uint16_t sira = 0;
    ika_mod_komut_t geri;
    TEST_ASSERT_EQUAL(IKA_COZ_UZUNLUK, ika_mod_komut_coz(cer, cn + 1, &sira, &geri));
}

// OR-05: tanimsiz enum degeri reddedilir
void test_tanimsiz_enum_reddedilir() {
    ika_mod_komut_t m = {IKA_MOD_ISTEK_MANUEL};
    uint8_t cer[IKA_CERCEVE_MAKS];
    size_t cn = ika_mod_komut_paketle(&m, 7, cer, sizeof(cer));
    cer[3] = 0x7F;                                        // istek alani
    uint16_t crc = ika_crc16(cer, cn - 2);                // CRC'yi yeniden hesapla
    cer[cn - 2] = (uint8_t)(crc & 0xFF);
    cer[cn - 1] = (uint8_t)(crc >> 8);
    uint16_t sira = 0;
    ika_mod_komut_t geri;
    TEST_ASSERT_EQUAL(IKA_COZ_ENUM, ika_mod_komut_coz(cer, cn, &sira, &geri));
}

// ----------------------------------------------------------------- Karistirma
void test_ileri_dort_teker_ayni() {
    karistirma_ayar_t a = ayar();
    karistirma_durum_t d; karistirma_sifirla(&d);
    karistirma_cikti_t c;
    for (int i = 0; i < 1000; i++) karistirma_hesapla(&a, &d, 1000, 0, 100, 10, &c);
    TEST_ASSERT_EQUAL_INT32(1000, c.sol_mm_s);
    TEST_ASSERT_EQUAL_INT32(1000, c.sag_mm_s);
    TEST_ASSERT_EQUAL_INT32(c.rpm[0], c.rpm[1]);
    TEST_ASSERT_EQUAL_INT32(c.rpm[0], c.rpm[2]);
    TEST_ASSERT_EQUAL_INT32(c.rpm[0], c.rpm[3]);
    TEST_ASSERT_TRUE(c.rpm[0] > 0);                        // ileri komutunda ileri doner
}

void test_hiz_siniri_kirpilir() {
    // KE-09: T3 hatali komut gonderse bile sinir asilamaz.
    karistirma_ayar_t a = ayar();
    karistirma_durum_t d; karistirma_sifirla(&d);
    karistirma_cikti_t c;
    for (int i = 0; i < 2000; i++) karistirma_hesapla(&a, &d, 32000, 0, 100, 10, &c);
    TEST_ASSERT_EQUAL_INT32(AYAR_HIZ_SINIRI_MM_S, d.v_mm_s);
    TEST_ASSERT_TRUE(c.sol_mm_s <= AYAR_HIZ_SINIRI_MM_S);
    TEST_ASSERT_TRUE(c.sag_mm_s <= AYAR_HIZ_SINIRI_MM_S);
}

void test_pot_hiz_siniri() {
    karistirma_ayar_t a = ayar();
    karistirma_durum_t d; karistirma_sifirla(&d);
    karistirma_cikti_t c;
    for (int i = 0; i < 2000; i++) karistirma_hesapla(&a, &d, 3000, 0, 50, 10, &c);
    TEST_ASSERT_EQUAL_INT32(1500, d.v_mm_s);               // POT1 %50
}

void test_ivme_rampasi() {
    // 1500 mm/s^2, 10 ms -> cevrim basina en fazla 15 mm/s
    karistirma_ayar_t a = ayar();
    karistirma_durum_t d; karistirma_sifirla(&d);
    karistirma_cikti_t c;
    karistirma_hesapla(&a, &d, 3000, 0, 100, 10, &c);
    TEST_ASSERT_EQUAL_INT32(15, d.v_mm_s);
    karistirma_hesapla(&a, &d, 3000, 0, 100, 10, &c);
    TEST_ASSERT_EQUAL_INT32(30, d.v_mm_s);
    // 0'a dusus de rampali
    karistirma_hesapla(&a, &d, 0, 0, 100, 10, &c);
    TEST_ASSERT_EQUAL_INT32(15, d.v_mm_s);
}

void test_yerinde_donus() {
    // v=0, w=+1000 mrad/s (sola): sol geri, sag ileri
    karistirma_ayar_t a = ayar();
    karistirma_durum_t d; karistirma_sifirla(&d);
    karistirma_cikti_t c;
    for (int i = 0; i < 2000; i++) karistirma_hesapla(&a, &d, 0, 1000, 100, 10, &c);
    TEST_ASSERT_EQUAL_INT32(1000, d.w_mrad_s);
    // fark = w * b / 2000 = 1000 * 800 / 2000 = 400 mm/s
    TEST_ASSERT_EQUAL_INT32(-400, c.sol_mm_s);
    TEST_ASSERT_EQUAL_INT32(400, c.sag_mm_s);
}

void test_teker_doygunlugunda_oran_korunur() {
    karistirma_ayar_t a = ayar();
    karistirma_durum_t d; karistirma_sifirla(&d);
    karistirma_cikti_t c;
    for (int i = 0; i < 4000; i++) karistirma_hesapla(&a, &d, 3000, 2000, 100, 10, &c);
    // fark = 2000*800/2000 = 800 -> sol 2200, sag 3800 -> olcekle
    TEST_ASSERT_EQUAL_INT32(AYAR_HIZ_SINIRI_MM_S, c.sag_mm_s);
    TEST_ASSERT_TRUE(c.sol_mm_s < c.sag_mm_s);
    TEST_ASSERT_TRUE(c.sol_mm_s > 0);
}

void test_rpm_cevrimi() {
    // r = 203 mm -> cevre = 1.2755 m. 3000 mm/s -> 3000*60/1275.5 = 141 rpm
    TEST_ASSERT_INT32_WITHIN(1, 141, karistirma_mm_s_rpm(3000, 203));
    TEST_ASSERT_EQUAL_INT32(0, karistirma_mm_s_rpm(0, 203));
    TEST_ASSERT_INT32_WITHIN(1, -141, karistirma_mm_s_rpm(-3000, 203));
}

// -------------------------------------------------------------- Durum makinesi
static dm_giris_t iyi_giris(uint32_t t) {
    dm_giris_t g = {};
    g.t3_baglanti = true;
    g.ge_baglanti = true;
    g.ge_hazir = true;
    g.ge_acil_dur = false;
    g.devrilme = false;
    g.asiri_sicaklik = false;
    g.su_algilandi = false;
    g.mod_istek = 0;
    g.sifirla_istek = false;
    g.simdi_ms = t;
    return g;
}

void test_acilistan_beklemeye() {
    dm_t s; dm_baslat(&s, 0);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_ACILIS, s.durum);
    dm_giris_t g = iyi_giris(10);
    dm_calistir(&s, &g);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_BEKLEME, s.durum);
}

void test_manuele_gecis_ge_hazir_sarti() {
    dm_t s; dm_baslat(&s, 0);
    dm_giris_t g = iyi_giris(10); dm_calistir(&s, &g);
    // GE HAZIR degilken MANUEL'e gecilmez
    g = iyi_giris(20); g.ge_hazir = false; g.mod_istek = IKA_MOD_ISTEK_MANUEL;
    dm_calistir(&s, &g);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_BEKLEME, s.durum);
    g = iyi_giris(30); g.mod_istek = IKA_MOD_ISTEK_MANUEL;
    dm_calistir(&s, &g);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_MANUEL, s.durum);
}

void test_t3_kaybinda_acil_dur() {
    // KE-03: T3 heartbeat kesilince ACIL_DUR, surus serbest degil
    dm_t s; dm_baslat(&s, 0);
    dm_giris_t g = iyi_giris(10); dm_calistir(&s, &g);
    g = iyi_giris(20); g.mod_istek = IKA_MOD_ISTEK_MANUEL; dm_calistir(&s, &g);
    g = iyi_giris(30); g.t3_baglanti = false; dm_calistir(&s, &g);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_ACIL_DUR, s.durum);
    TEST_ASSERT_TRUE(s.neden & IKA_ACIL_DUR_NEDENI_T3_BAGLANTI_YOK);
    dm_cikis_t c; dm_cikis(&s, &c);
    TEST_ASSERT_FALSE(c.surus_serbest);
    TEST_ASSERT_FALSE(c.fren_istek_serbest);
    TEST_ASSERT_FALSE(c.lazer_serbest);
    TEST_ASSERT_FALSE(c.taret_serbest);
    TEST_ASSERT_TRUE(c.ikaz_zorunlu);
    TEST_ASSERT_TRUE(c.buzzer_zorunlu);
}

void test_ge_kaybinda_acil_dur() {
    dm_t s; dm_baslat(&s, 0);
    dm_giris_t g = iyi_giris(10); dm_calistir(&s, &g);
    g = iyi_giris(20); g.ge_baglanti = false; dm_calistir(&s, &g);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_ACIL_DUR, s.durum);
    TEST_ASSERT_TRUE(s.neden & IKA_ACIL_DUR_NEDENI_GE_BAGLANTI_YOK);
}

void test_acil_durdan_yalnizca_sifirlama_ile_cikilir() {
    dm_t s; dm_baslat(&s, 0);
    dm_giris_t g = iyi_giris(10); dm_calistir(&s, &g);
    g = iyi_giris(20); g.t3_baglanti = false; dm_calistir(&s, &g);
    // Neden duzeldi ama sifirlama yok -> hala ACIL_DUR
    g = iyi_giris(30); dm_calistir(&s, &g);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_ACIL_DUR, s.durum);
    // Sifirlama geldi
    g = iyi_giris(40); g.sifirla_istek = true; dm_calistir(&s, &g);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_BEKLEME, s.durum);
    TEST_ASSERT_EQUAL_UINT16(0, s.neden);
}

void test_hatadan_cikilamaz() {
    dm_t s; dm_baslat(&s, 0);
    dm_giris_t g = iyi_giris(10); dm_calistir(&s, &g);
    g = iyi_giris(20); g.devrilme = true; dm_calistir(&s, &g);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_HATA, s.durum);
    g = iyi_giris(30); g.sifirla_istek = true; dm_calistir(&s, &g);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_HATA, s.durum);
}

void test_beklemede_surus_yok_taret_var() {
    // Tablo 6.2
    dm_t s; dm_baslat(&s, 0);
    dm_giris_t g = iyi_giris(10); dm_calistir(&s, &g);
    dm_cikis_t c; dm_cikis(&s, &c);
    TEST_ASSERT_FALSE(c.surus_serbest);
    TEST_ASSERT_FALSE(c.lazer_serbest);
    TEST_ASSERT_TRUE(c.taret_serbest);
    TEST_ASSERT_TRUE(c.yuk_serbest);
}

void test_ge_hazir_dusunce_beklemeye_doner() {
    dm_t s; dm_baslat(&s, 0);
    dm_giris_t g = iyi_giris(10); dm_calistir(&s, &g);
    g = iyi_giris(20); g.mod_istek = IKA_MOD_ISTEK_MANUEL; dm_calistir(&s, &g);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_MANUEL, s.durum);
    g = iyi_giris(30); g.ge_hazir = false; dm_calistir(&s, &g);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_BEKLEME, s.durum);
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_crc_bilinen_deger);
    RUN_TEST(test_cobs_gidis_donus);
    RUN_TEST(test_cerceve_gidis_donus);
    RUN_TEST(test_bozuk_crc_atilir);
    RUN_TEST(test_yanlis_uzunluk_reddedilir);
    RUN_TEST(test_tanimsiz_enum_reddedilir);
    RUN_TEST(test_ileri_dort_teker_ayni);
    RUN_TEST(test_hiz_siniri_kirpilir);
    RUN_TEST(test_pot_hiz_siniri);
    RUN_TEST(test_ivme_rampasi);
    RUN_TEST(test_yerinde_donus);
    RUN_TEST(test_teker_doygunlugunda_oran_korunur);
    RUN_TEST(test_rpm_cevrimi);
    RUN_TEST(test_acilistan_beklemeye);
    RUN_TEST(test_manuele_gecis_ge_hazir_sarti);
    RUN_TEST(test_t3_kaybinda_acil_dur);
    RUN_TEST(test_ge_kaybinda_acil_dur);
    RUN_TEST(test_acil_durdan_yalnizca_sifirlama_ile_cikilir);
    RUN_TEST(test_hatadan_cikilamaz);
    RUN_TEST(test_beklemede_surus_yok_taret_var);
    RUN_TEST(test_ge_hazir_dusunce_beklemeye_doner);
    return UNITY_END();
}

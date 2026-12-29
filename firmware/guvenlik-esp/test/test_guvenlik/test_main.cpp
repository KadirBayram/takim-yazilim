// Güvenlik ESP birim testleri:  pio test -e native
#include <string.h>
#include <unity.h>
#include "guvenlik_dugum.h"

static GuvenlikMantik m;
static GuvenlikGiris g;
static GuvenlikCikis c;
static uint32_t t;
static uint16_t sira;
static bool ke_gelsin, yki_gelsin, kontaktor_saglam;
static ika_kontrol_durum_t ke;
static ika_yki_guvenlik_t yki;

static void bekle(uint32_t ms)
{
    for (uint32_t son = t + ms; t < son;) {
        t += 10;
        if (t % 50 == 0 && ke_gelsin) m.ke_mesaji(ke, t);
        if (t % 50 == 0 && yki_gelsin) m.yki_mesaji(yki, ++sira, t);
        if (kontaktor_saglam) g.kont_fb = !c.onay_esp; // kontaktör ONAY'ı izler
        c = m.dongu(g, t);
    }
}
static void sifirla() { m.sifirlama_istegi(IKA_ACIL_DUR_SIFIRLA_KODU, t); }
static void hazir_yap()
{
    bekle(200);
    sifirla();
    bekle(1300);
    TEST_ASSERT_EQUAL(IKA_GUVENLIK_DURUMU_HAZIR, m.durum());
}
static void kapali_olmali(int durum)
{
    TEST_ASSERT_EQUAL(durum, m.durum());
    TEST_ASSERT_FALSE(c.onay_esp);
    TEST_ASSERT_FALSE(c.fren_izin);
    TEST_ASSERT_FALSE(c.on_sarj);
}

void setUp()
{
    m = GuvenlikMantik();
    c = GuvenlikCikis();
    t = 1000;
    sira = 0;
    ke_gelsin = yki_gelsin = kontaktor_saglam = true;
    memset(&ke, 0, sizeof(ke));
    memset(&yki, 0, sizeof(yki));
    ke.protokol_surum = IKA_PROTOKOL_SURUM;
    ke.durum = IKA_SISTEM_DURUMU_BEKLEME;
    ke.t3_baglanti = 1;
    g.estop_durum = false;
    g.kont_fb = true;
    g.vbat_mv = 52000;
    m.baslat(t, false);
}
void tearDown() {}

static void test_acilista_kendiliginden_kapanmaz()
{
    bekle(5000);
    kapali_olmali(IKA_GUVENLIK_DURUMU_BEKLEME);
}
static void test_on_sarj_sirasi()
{
    bekle(200);
    sifirla();
    bekle(500);
    TEST_ASSERT_TRUE(c.on_sarj);
    TEST_ASSERT_FALSE(c.onay_esp);
    bekle(800);
    TEST_ASSERT_EQUAL(IKA_GUVENLIK_DURUMU_HAZIR, m.durum());
    TEST_ASSERT_TRUE(c.onay_esp);
    TEST_ASSERT_TRUE(c.fren_izin);
    TEST_ASSERT_FALSE(c.on_sarj);
}
static void test_yanlis_kod_ve_eksik_baglanti_reddedilir()
{
    bekle(200);
    m.sifirlama_istegi(0x1234, t);
    bekle(100);
    kapali_olmali(IKA_GUVENLIK_DURUMU_BEKLEME);
    ke.t3_baglanti = 0;
    bekle(100);
    sifirla();
    bekle(100);
    kapali_olmali(IKA_GUVENLIK_DURUMU_BEKLEME);
}
static void test_estop_tek_dongude_keser_ve_kilitlenir() // T-01, T-02
{
    hazir_yap();
    g.estop_durum = true;
    bekle(10);
    kapali_olmali(IKA_GUVENLIK_DURUMU_ACIL_DUR);
    sifirla(); // basılıyken sıfırlanmaz
    bekle(500);
    kapali_olmali(IKA_GUVENLIK_DURUMU_ACIL_DUR);
    g.estop_durum = false;
    bekle(3000);
    kapali_olmali(IKA_GUVENLIK_DURUMU_ACIL_DUR);
    hazir_yap();
}
static void test_estop_birakma_filtresi()
{
    g.estop_durum = true;
    bekle(100);
    g.estop_durum = false;
    bekle(20); // yalnızca 2 örnek
    sifirla();
    bekle(10);
    kapali_olmali(IKA_GUVENLIK_DURUMU_ACIL_DUR);
}
static void test_istasyon_estop() // T-03
{
    hazir_yap();
    yki.acil_dur = 1;
    yki.neden = IKA_ACIL_DUR_NEDENI_YKI_ESTOP;
    bekle(60);
    kapali_olmali(IKA_GUVENLIK_DURUMU_ACIL_DUR);
    TEST_ASSERT_TRUE(m.neden() & IKA_ACIL_DUR_NEDENI_YKI_ESTOP);
}
static void test_yki_kopmasi() // T-04
{
    hazir_yap();
    yki_gelsin = false;
    bekle(900);
    TEST_ASSERT_EQUAL(IKA_GUVENLIK_DURUMU_HAZIR, m.durum());
    bekle(150);
    kapali_olmali(IKA_GUVENLIK_DURUMU_ACIL_DUR);
    TEST_ASSERT_TRUE(m.neden() & IKA_ACIL_DUR_NEDENI_YKI_BAGLANTI_YOK);
}
static void test_eski_sira_baglantiyi_canli_tutmaz()
{
    hazir_yap();
    yki_gelsin = false;
    for (int i = 0; i < 110; i++) {
        m.yki_mesaji(yki, sira, t); // hep aynı paket
        bekle(10);
    }
    kapali_olmali(IKA_GUVENLIK_DURUMU_ACIL_DUR);
}
static void test_yki_yeniden_baslayinca_kabul_edilir()
{
    hazir_yap();
    sira = 5000;
    bekle(100);
    yki_gelsin = false;
    bekle(1500);
    sira = 0;
    yki_gelsin = true;
    hazir_yap();
}
static void test_t3_kopmasi_ke_bildirir() // T-05
{
    hazir_yap();
    ke.hata_kodu = IKA_ACIL_DUR_NEDENI_T3_BAGLANTI_YOK;
    bekle(60);
    kapali_olmali(IKA_GUVENLIK_DURUMU_ACIL_DUR);
}
static void test_ke_kopmasi() // T-06
{
    hazir_yap();
    ke_gelsin = false;
    bekle(310);
    kapali_olmali(IKA_GUVENLIK_DURUMU_ACIL_DUR);
    TEST_ASSERT_TRUE(m.neden() & IKA_ACIL_DUR_NEDENI_KE_BAGLANTI_YOK);
}
static void test_surum_uyusmazsa_onay_yok()
{
    ke.protokol_surum = IKA_PROTOKOL_SURUM + 1;
    bekle(200);
    sifirla();
    bekle(2000);
    kapali_olmali(IKA_GUVENLIK_DURUMU_BEKLEME);
}
static void test_watchdog_reseti() // T-07
{
    m = GuvenlikMantik();
    m.baslat(t, true);
    bekle(2000);
    kapali_olmali(IKA_GUVENLIK_DURUMU_ACIL_DUR);
    TEST_ASSERT_TRUE(m.neden() & IKA_ACIL_DUR_NEDENI_WATCHDOG_RESET);
}
static void test_kontaktor_yapisik() // T-08
{
    kontaktor_saglam = false;
    g.kont_fb = false;
    bekle(300);
    kapali_olmali(IKA_GUVENLIK_DURUMU_HATA);
    g.kont_fb = true;
    sifirla(); // HATA sıfırlamayla kalkmaz
    bekle(2000);
    kapali_olmali(IKA_GUVENLIK_DURUMU_HATA);
}
static void test_acil_durda_yapisik_kalirsa_hata()
{
    hazir_yap();
    kontaktor_saglam = false; // geri bildirim kapalı kaldı
    g.estop_durum = true;
    bekle(150);
    TEST_ASSERT_EQUAL(IKA_GUVENLIK_DURUMU_ACIL_DUR, m.durum());
    bekle(100);
    kapali_olmali(IKA_GUVENLIK_DURUMU_HATA);
}
static void test_kontaktor_cekmez()
{
    kontaktor_saglam = false; // hep açık
    bekle(200);
    sifirla();
    bekle(1300);
    kapali_olmali(IKA_GUVENLIK_DURUMU_HATA);
}
static void test_dusuk_batarya() // T-09
{
    hazir_yap();
    g.vbat_mv = 47000; // yalnızca uyarı
    bekle(500);
    TEST_ASSERT_EQUAL(IKA_GUVENLIK_DURUMU_HAZIR, m.durum());
    bool uyari = false;
    Olay o;
    while (m.olay_al(o)) uyari |= o.kod == IKA_OLAY_KOD_VBAT_UYARI;
    TEST_ASSERT_TRUE(uyari);
    g.vbat_mv = 44000;
    bekle(500);
    kapali_olmali(IKA_GUVENLIK_DURUMU_ACIL_DUR);
    g.vbat_mv = 45000; // histerezis içinde: hâlâ kabul edilmez
    bekle(500);
    sifirla();
    bekle(100);
    kapali_olmali(IKA_GUVENLIK_DURUMU_ACIL_DUR);
}
static void test_millis_tasmasi()
{
    t = 0xFFFFFFFFu - 1500;
    t -= t % 10;
    m = GuvenlikMantik();
    m.baslat(t, false);
    for (int i = 0; i < 400; i++) { // taşmanın üstünden geç
        t += 10;
        if (i % 5 == 0) { m.ke_mesaji(ke, t); m.yki_mesaji(yki, ++sira, t); }
        if (i == 20) sifirla();
        g.kont_fb = !c.onay_esp;
        c = m.dongu(g, t);
    }
    TEST_ASSERT_EQUAL(IKA_GUVENLIK_DURUMU_HAZIR, m.durum());
}
static void test_wdi_penceresi()
{
    WatchdogDarbe w;
    w.baslat(0);
    bool onceki = false;
    uint32_t son = 0;
    int kenar = 0;
    for (uint32_t z = 10; z < 5000; z += 10) {
        bool s = w.adim(z);
        if (onceki && !s) {
            TEST_ASSERT_TRUE(z - son > 113 && z - son < 225);
            son = z;
            kenar++;
        }
        onceki = s;
    }
    TEST_ASSERT_TRUE(kenar > 25);
}

// Mesaj katmanı: gerçek baytlarla
static int gonderilen;
static void say(const uint8_t *, size_t) { gonderilen++; }
static void test_dugum_bozuk_paketi_atar()
{
    static GuvenlikDugum d;
    d.baslat(0, false, 1, say, nullptr);
    ika_yki_guvenlik_t y = {};
    y.acil_dur = 1;
    uint8_t p[IKA_CERCEVE_MAKS], hat[IKA_KODLU_MAKS];
    size_t n = ika_yki_guvenlik_paketle(&y, 1, p, sizeof(p));
    p[3] ^= 1; // CRC artık tutmaz
    size_t k = ika_hatta_hazirla(p, n, hat, sizeof(hat));
    for (size_t i = 0; i < k; i++) d.bayt_geldi(hat[i], 10);
    TEST_ASSERT_EQUAL(IKA_GUVENLIK_DURUMU_BEKLEME, d.mantik.durum());
    p[3] ^= 1;
    k = ika_hatta_hazirla(p, n, hat, sizeof(hat));
    for (size_t i = 0; i < k; i++) d.bayt_geldi(hat[i], 20);
    TEST_ASSERT_EQUAL(IKA_GUVENLIK_DURUMU_ACIL_DUR, d.mantik.durum());
    gonderilen = 0;
    GuvenlikGiris x = {false, true, 52000};
    d.dongu(x, 60);
    TEST_ASSERT_TRUE(gonderilen >= 1);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_acilista_kendiliginden_kapanmaz);
    RUN_TEST(test_on_sarj_sirasi);
    RUN_TEST(test_yanlis_kod_ve_eksik_baglanti_reddedilir);
    RUN_TEST(test_estop_tek_dongude_keser_ve_kilitlenir);
    RUN_TEST(test_estop_birakma_filtresi);
    RUN_TEST(test_istasyon_estop);
    RUN_TEST(test_yki_kopmasi);
    RUN_TEST(test_eski_sira_baglantiyi_canli_tutmaz);
    RUN_TEST(test_yki_yeniden_baslayinca_kabul_edilir);
    RUN_TEST(test_t3_kopmasi_ke_bildirir);
    RUN_TEST(test_ke_kopmasi);
    RUN_TEST(test_surum_uyusmazsa_onay_yok);
    RUN_TEST(test_watchdog_reseti);
    RUN_TEST(test_kontaktor_yapisik);
    RUN_TEST(test_acil_durda_yapisik_kalirsa_hata);
    RUN_TEST(test_kontaktor_cekmez);
    RUN_TEST(test_dusuk_batarya);
    RUN_TEST(test_millis_tasmasi);
    RUN_TEST(test_wdi_penceresi);
    RUN_TEST(test_dugum_bozuk_paketi_atar);
    return UNITY_END();
}

// Kontrol ESP <-> Guvenlik ESP entegrasyon testi (bilgisayarda calisir).
//
// Iki ESP'nin kart ici UART hattini bellekte kurar:
//   KE durum makinesi (kontrol-esp/src/durum_makinesi.c) ve
//   GE dugumu (guvenlik-esp/lib/mantik) gercek protokol cerceveleriyle konusur.
// Amac: iki tarafin ayni mesaj bicimini kullandigini ve birbirinin kararina
// dogru tepki verdigini kartsiz dogrulamak.
//
//   pio test -e entegrasyon

#include <unity.h>
#include <string.h>

#include "durum_makinesi.h"
#include "guvenlik_dugum.h"
#include "ika_alici.h"
#include "ika_mesajlar.h"

// ----------------------------------------------------------------- hat
// Tek yonlu bayt kuyrugu. Kart ici UART'in yerine gecer.
struct Kuyruk {
    uint8_t v[8192];
    size_t bas = 0, son = 0;

    void yaz(const uint8_t *veri, size_t boy) {
        if (son + boy > sizeof(v)) {        // okunani basa cek
            memmove(v, v + bas, son - bas);
            son -= bas;
            bas = 0;
        }
        for (size_t i = 0; i < boy && son < sizeof(v); i++) v[son++] = veri[i];
    }
    int oku() { return (bas < son) ? v[bas++] : -1; }
    void temizle() { bas = son = 0; }
};

static Kuyruk g_ke_ge;    // KE -> GE
static Kuyruk g_ge_ke;    // GE -> KE

static void ge_gonder(const uint8_t *veri, size_t boy) { g_ge_ke.yaz(veri, boy); }
static void ge_olay_kaydet(const Olay &) {}

static void hatta_koy(Kuyruk &k, const uint8_t *cerceve, size_t boy) {
    uint8_t hat[IKA_KODLU_MAKS];
    size_t n = ika_hatta_hazirla(cerceve, boy, hat, sizeof(hat));
    TEST_ASSERT_GREATER_THAN(0, n);
    k.yaz(hat, n);
}

// ------------------------------------------------------------- KE tarafi
// Kontrol ESP'nin GE ile konusan kismi: durum makinesi + mesajlasma.
struct KeTarafi {
    dm_t dm;
    ika_alici_t alici;
    uint16_t sira = 0;

    // disaridan ayarlanabilen kosullar
    bool t3_baglanti = true;
    uint16_t protokol_surum = IKA_PROTOKOL_SURUM;  // bozuk surum denemesi icin
    uint16_t hata_kodu = 0;                        // KE-03: kendi acil durdurma nedeni
    uint8_t mod_istek = 0;
    bool sifirla_istek = false;
    bool sus = false;                               // KE reset taklidi: hatta yazmaz
    bool yki_acil_dur = false;                      // istasyon E-STOP (KE-04a ile aktarilir)
    bool yki_aktar = true;                          // YKI_GUVENLIK aktarimi suruyor mu

    // GE'den gelenler
    bool ge_geldi = false, ge_hazir = false, ge_acil = false;
    uint32_t ge_son_ms = 0;
    ika_guvenlik_durum_t ge_durum{};
    uint16_t cozulemeyen = 0;

    uint32_t son_durum_ms = 0, son_yki_ms = 0;

    void baslat(uint32_t now) {
        dm_baslat(&dm, now);
        ika_alici_baslat(&alici);
        memset(&ge_durum, 0, sizeof(ge_durum));
    }

    void cevrim(uint32_t now) {
        // 1) GE'den gelen baytlar
        int b;
        while ((b = g_ge_ke.oku()) >= 0) {
            if (!ika_alici_bayt(&alici, (uint8_t)b)) continue;
            uint16_t s = 0;
            if (alici.cerceve[0] == IKA_GUVENLIK_DURUM_TIP) {
                ika_guvenlik_durum_t m;
                if (ika_guvenlik_durum_coz(alici.cerceve, alici.cerceve_boy, &s, &m)
                    == IKA_COZ_TAMAM) {
                    ge_durum = m;
                    ge_geldi = true;
                    ge_son_ms = now;
                    ge_hazir = (m.durum == IKA_GUVENLIK_DURUMU_HAZIR);
                    ge_acil = (m.durum == IKA_GUVENLIK_DURUMU_ACIL_DUR
                               || m.durum == IKA_GUVENLIK_DURUMU_HATA);
                } else {
                    cozulemeyen++;
                }
            }
        }

        // 2) Durum makinesi
        dm_giris_t g;
        memset(&g, 0, sizeof(g));
        g.t3_baglanti = t3_baglanti;
        g.ge_baglanti = ge_geldi && (now - ge_son_ms) <= IKA_KE_GE_ZAMAN_ASIMI_MS;
        g.ge_hazir = ge_hazir && g.ge_baglanti;
        g.ge_acil_dur = ge_acil;
        g.ge_neden = ge_durum.neden;
        g.mod_istek = mod_istek;
        g.sifirla_istek = sifirla_istek;
        g.simdi_ms = now;
        dm_calistir(&dm, &g);
        mod_istek = 0;
        sifirla_istek = false;

        if (sus) return;    // kontrol ESP resetlendi: hatta tek bayt bile cikmaz

        // 3) KONTROL_DURUM (KE heartbeat'i)
        if (now - son_durum_ms >= IKA_KE_GE_PERIYOT_MS) {
            son_durum_ms = now;
            ika_kontrol_durum_t m;
            memset(&m, 0, sizeof(m));
            m.protokol_surum = protokol_surum;
            m.durum = (ika_sistem_durumu_t)dm.durum;
            m.t3_baglanti = t3_baglanti ? 1 : 0;
            m.arac_hareketli = 0;
            m.fren_istek = 0;
            m.lazer_acik = 0;
            m.hata_kodu = (uint16_t)(dm_ge_bildirim_kodu(&dm) | hata_kodu);
            uint8_t c[IKA_CERCEVE_MAKS];
            hatta_koy(g_ke_ge, c, ika_kontrol_durum_paketle(&m, sira++, c, sizeof(c)));
        }

        // 4) KE-04a: YKI_GUVENLIK oldugu gibi aktarilir
        if (yki_aktar && now - son_yki_ms >= IKA_YKI_GE_PERIYOT_MS) {
            son_yki_ms = now;
            ika_yki_guvenlik_t y;
            memset(&y, 0, sizeof(y));
            y.acil_dur = yki_acil_dur ? 1 : 0;
            y.neden = yki_acil_dur ? (uint16_t)IKA_ACIL_DUR_NEDENI_YKI_ESTOP : 0;
            y.yol = IKA_BAGLANTI_YOLU_WIFI;
            y.yki_zaman_ms = now;
            uint8_t c[IKA_CERCEVE_MAKS];
            hatta_koy(g_ke_ge, c, ika_yki_guvenlik_paketle(&y, sira++, c, sizeof(c)));
        }
    }

    void sifirla_gonder(uint32_t now) {
        ika_acil_dur_sifirla_t s;
        s.kod = IKA_ACIL_DUR_SIFIRLA_KODU;
        uint8_t c[IKA_CERCEVE_MAKS];
        hatta_koy(g_ke_ge, c, ika_acil_dur_sifirla_paketle(&s, sira++, c, sizeof(c)));
        sifirla_istek = true;   // KE kendi durum makinesini de sifirlar
        (void)now;
    }
};

// ------------------------------------------------------------- GE tarafi
struct GeTarafi {
    GuvenlikDugum dugum;
    GuvenlikGiris giris{};
    bool estop = false;
    uint32_t vbat_mv = 52000;
    bool kontaktor_yapisik = false;
    uint32_t onay_degisti_ms = 0;
    bool onceki_onay = false;
    // Gercek kontaktorun cekme/birakma suresi. GE'nin tanidigi sure
    // IKA_KONTAKTOR_SURE_MS; kontaktor bundan hizli olmak zorundadir.
    static const uint32_t CEKME_MS = IKA_KONTAKTOR_SURE_MS / 2;

    void baslat(uint32_t now) {
        giris.estop_durum = false;
        giris.kont_fb = true;          // 1 = kontaktor acik
        giris.vbat_mv = vbat_mv;
        dugum.baslat(now, false, 1, ge_gonder, ge_olay_kaydet);
    }

    void cevrim(uint32_t now) {
        int b;
        while ((b = g_ke_ge.oku()) >= 0) dugum.bayt_geldi((uint8_t)b, now);

        giris.estop_durum = estop;
        giris.vbat_mv = vbat_mv;
        const GuvenlikCikis &c = dugum.dongu(giris, now);

        // Kontaktor ONAY'i KONTAKTOR_SURE_MS gecikmeyle izler (0 = kapali).
        if (c.onay_esp != onceki_onay) {
            onceki_onay = c.onay_esp;
            onay_degisti_ms = now;
        }
        if (kontaktor_yapisik) {
            giris.kont_fb = false;                 // hep kapali gorunur
        } else if (now - onay_degisti_ms >= CEKME_MS) {
            giris.kont_fb = !c.onay_esp;
        }
    }
};

// ------------------------------------------------------------- kosucu
static KeTarafi ke;
static GeTarafi ge;
static uint32_t g_now;

static void kur() {
    g_ke_ge.temizle();
    g_ge_ke.temizle();
    ke = KeTarafi();
    ge = GeTarafi();
    g_now = 1000;
    ke.baslat(g_now);
    ge.baslat(g_now);
}

// Iki tarafi birlikte ilerletir (10 ms cevrim, GE_DONGU_MS).
static void calis(uint32_t sure_ms) {
    for (uint32_t i = 0; i < sure_ms; i += IKA_GE_DONGU_MS) {
        g_now += IKA_GE_DONGU_MS;
        ke.cevrim(g_now);
        ge.cevrim(g_now);
    }
}

// Araci HAZIR + MANUEL durumuna getirir.
static void hazira_getir() {
    calis(400);
    ke.sifirla_gonder(g_now);        // acilista GE BEKLEME'dedir, sifirlama ister
    calis(IKA_ON_SARJ_SURE_MS + 600);
    ke.mod_istek = IKA_MOD_ISTEK_MANUEL;
    calis(100);
}

// --------------------------------------------------------------- testler

// En temel soru: iki taraf ayni mesaj bicimini mi kullaniyor?
void test_iki_taraf_birbirini_anliyor() {
    kur();
    hazira_getir();
    TEST_ASSERT_EQUAL_UINT16(0, ke.cozulemeyen);               // GE'nin paketleri cozuldu
    TEST_ASSERT_EQUAL_UINT16(0, ke.ge_durum.reddedilen_paket);  // KE'nin paketleri kabul edildi
    TEST_ASSERT_EQUAL_UINT16(0, ge.dugum.alici_hata());
    TEST_ASSERT_EQUAL_UINT16(0, ge.dugum.icerik_hata());
    TEST_ASSERT_TRUE(ke.ge_geldi);
}

void test_hazira_birlikte_geliyor() {
    kur();
    hazira_getir();
    TEST_ASSERT_EQUAL_UINT8(IKA_GUVENLIK_DURUMU_HAZIR, ke.ge_durum.durum);
    TEST_ASSERT_EQUAL_UINT8(1, ke.ge_durum.onay);
    TEST_ASSERT_EQUAL_UINT8(1, ke.ge_durum.kontaktor_fb);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_MANUEL, ke.dm.durum);
}

// T-01 yolu: arac ustundeki E-STOP
void test_arac_estop_ikisini_de_durduruyor() {
    kur();
    hazira_getir();
    ge.estop = true;
    calis(300);
    TEST_ASSERT_EQUAL_UINT8(IKA_GUVENLIK_DURUMU_ACIL_DUR, ke.ge_durum.durum);
    TEST_ASSERT_EQUAL_UINT8(0, ke.ge_durum.onay);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_ACIL_DUR, ke.dm.durum);

    // Kilit: buton birakilinca kendiliginden kalkmaz
    ge.estop = false;
    calis(2000);
    TEST_ASSERT_EQUAL_UINT8(IKA_GUVENLIK_DURUMU_ACIL_DUR, ke.ge_durum.durum);
    TEST_ASSERT_EQUAL_UINT8(0, ke.ge_durum.onay);

    // Yalnizca YKI'den gelen sifirlama ile cikilir
    ke.sifirla_gonder(g_now);
    calis(IKA_ON_SARJ_SURE_MS + 600);
    TEST_ASSERT_EQUAL_UINT8(IKA_GUVENLIK_DURUMU_HAZIR, ke.ge_durum.durum);
}

// T-03 yolu: istasyon E-STOP'u KE uzerinden aktarilir (KE-04a)
void test_istasyon_estop_aktarimi() {
    kur();
    hazira_getir();
    ke.yki_acil_dur = true;
    calis(300);
    TEST_ASSERT_EQUAL_UINT8(IKA_GUVENLIK_DURUMU_ACIL_DUR, ke.ge_durum.durum);
    TEST_ASSERT_TRUE(ke.ge_durum.neden & IKA_ACIL_DUR_NEDENI_YKI_ESTOP);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_ACIL_DUR, ke.dm.durum);
}

// T-04 yolu: YKI aktarimi kesilirse GE zaman asimina duser
void test_yki_aktarimi_kesilince_onay_kesilir() {
    kur();
    hazira_getir();
    ke.yki_aktar = false;
    calis(IKA_YKI_GE_ZAMAN_ASIMI_MS + 300);
    TEST_ASSERT_EQUAL_UINT8(IKA_GUVENLIK_DURUMU_ACIL_DUR, ke.ge_durum.durum);
    TEST_ASSERT_EQUAL_UINT8(0, ke.ge_durum.onay);
}

// T-06 yolu: kontrol ESP susarsa GE ONAY'i keser
void test_ke_susunca_onay_kesilir() {
    kur();
    hazira_getir();
    ke.sus = true;
    calis(IKA_KE_GE_ZAMAN_ASIMI_MS + 200);
    ika_guvenlik_durum_t gd = {};
    ge.dugum.mantik.durum_doldur(gd, g_now);
    TEST_ASSERT_EQUAL_UINT8(0, gd.onay);
    TEST_ASSERT_TRUE(gd.neden & IKA_ACIL_DUR_NEDENI_KE_BAGLANTI_YOK);
}

// KE-03: kontrol ESP kendi acil durdurma nedenini bildirince GE de durur
void test_ke_hata_kodu_geyi_durduruyor() {
    kur();
    hazira_getir();
    ke.hata_kodu = IKA_ACIL_DUR_NEDENI_VESC_HATASI;
    calis(300);
    TEST_ASSERT_EQUAL_UINT8(IKA_GUVENLIK_DURUMU_ACIL_DUR, ke.ge_durum.durum);
    TEST_ASSERT_EQUAL_UINT8(0, ke.ge_durum.onay);
}

// Protokol surumu uyusmazsa GE ONAY vermez (yaml karari 17.12.2026)
void test_surum_uyusmazsa_onay_yok() {
    kur();
    ke.protokol_surum = IKA_PROTOKOL_SURUM + 1;
    calis(400);
    ke.sifirla_gonder(g_now);
    calis(IKA_ON_SARJ_SURE_MS + 600);
    ika_guvenlik_durum_t gd = {};
    ge.dugum.mantik.durum_doldur(gd, g_now);
    TEST_ASSERT_EQUAL_UINT8(0, gd.onay);
    TEST_ASSERT_NOT_EQUAL(IKA_GUVENLIK_DURUMU_HAZIR, gd.durum);
}

// T-08 yolu: kontaktor yapisik kalirsa HATA, ONAY verilmez
void test_kontaktor_yapisik_hata() {
    kur();
    ge.kontaktor_yapisik = true;
    calis(400);
    ke.sifirla_gonder(g_now);
    calis(IKA_ON_SARJ_SURE_MS + 1000);
    ika_guvenlik_durum_t gd = {};
    ge.dugum.mantik.durum_doldur(gd, g_now);
    TEST_ASSERT_EQUAL_UINT8(0, gd.onay);
    TEST_ASSERT_EQUAL_UINT8(IKA_GUVENLIK_DURUMU_HATA, gd.durum);
}

// T-09 yolu: VBAT kesme esiginin altina duserse ACIL_DUR
void test_vbat_dusunce_acil_dur() {
    kur();
    hazira_getir();
    ge.vbat_mv = IKA_VBAT_KESME_MV - 500;
    calis(500);
    TEST_ASSERT_EQUAL_UINT8(IKA_GUVENLIK_DURUMU_ACIL_DUR, ke.ge_durum.durum);
    TEST_ASSERT_TRUE(ke.ge_durum.neden & IKA_ACIL_DUR_NEDENI_VBAT_DUSUK);
    TEST_ASSERT_EQUAL_UINT8(IKA_SISTEM_DURUMU_ACIL_DUR, ke.dm.durum);
}

// Uzun sure calisinca tek paket bile reddedilmemeli (bicim ve sira uyumu)
void test_uzun_kosuda_paket_kaybi_yok() {
    kur();
    hazira_getir();
    calis(10000);
    ika_guvenlik_durum_t gd = {};
    ge.dugum.mantik.durum_doldur(gd, g_now);
    TEST_ASSERT_EQUAL_UINT16(0, gd.reddedilen_paket);
    TEST_ASSERT_EQUAL_UINT16(0, ke.cozulemeyen);
    TEST_ASSERT_EQUAL_UINT8(IKA_GUVENLIK_DURUMU_HAZIR, gd.durum);
}

void setUp() {}
void tearDown() {}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_iki_taraf_birbirini_anliyor);
    RUN_TEST(test_hazira_birlikte_geliyor);
    RUN_TEST(test_arac_estop_ikisini_de_durduruyor);
    RUN_TEST(test_istasyon_estop_aktarimi);
    RUN_TEST(test_yki_aktarimi_kesilince_onay_kesilir);
    RUN_TEST(test_ke_susunca_onay_kesilir);
    RUN_TEST(test_ke_hata_kodu_geyi_durduruyor);
    RUN_TEST(test_surum_uyusmazsa_onay_yok);
    RUN_TEST(test_kontaktor_yapisik_hata);
    RUN_TEST(test_vbat_dusunce_acil_dur);
    RUN_TEST(test_uzun_kosuda_paket_kaybi_yok);
    return UNITY_END();
}

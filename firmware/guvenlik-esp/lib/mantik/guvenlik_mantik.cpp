#include "guvenlik_mantik.h"
#include "ayarlar.h"

static const uint8_t FILTRE_ORNEK = AYAR_FILTRE_ORNEK; // ardışık örnek sayısı (GE-03)

void GuvenlikMantik::baslat(uint32_t now_ms, bool watchdog_reseti)
{
    cikis_ = GuvenlikCikis();
    onay_degisim_ms_ = now_ms;
    cikis_.wd_en = true; // kurulum bitti
    if (watchdog_reseti) {
        acil_dur(IKA_ACIL_DUR_NEDENI_WATCHDOG_RESET, now_ms);
    } else {
        durum_gec(IKA_GUVENLIK_DURUMU_BEKLEME, now_ms);
    }
}

// --- Gelen mesajlar --------------------------------------------------------

void GuvenlikMantik::ke_mesaji(const ika_kontrol_durum_t &m, uint32_t now_ms)
{
    if (m.protokol_surum != IKA_PROTOKOL_SURUM) {
        // Sürüm tutmuyorsa paket heartbeat sayılmaz; ONAY verilmez.
        if (!surum_bildirildi_) {
            olay_ekle(IKA_OLAY_SEVIYE_HATA, IKA_OLAY_KOD_SURUM_UYUSMAZ, m.protokol_surum);
            surum_bildirildi_ = true;
        }
        return;
    }
    ke_ = m;
    ke_ms_ = now_ms;
    ke_var_ = true;
}

void GuvenlikMantik::yki_mesaji(const ika_yki_guvenlik_t &m, uint16_t sira, uint32_t now_ms)
{
    // Bağlantı canlıyken eski veya çift paket atılır. Bağlantı koptuysa sayaç baştan
    // başlayabilir (YKİ programı yeniden açılmış olabilir), o yüzden ilk paket kabul edilir.
    bool canli = yki_var_ && (now_ms - yki_ms_ < ayar.yki_zaman_asimi_ms);
    if (canli && (int16_t)(uint16_t)(sira - yki_sira_) <= 0) {
        return;
    }
    yki_ = m;
    yki_sira_ = sira;
    yki_ms_ = now_ms;
    yki_var_ = true;
    // E-STOP paketi döngüyü beklemez.
    if (m.acil_dur && durum_ != IKA_GUVENLIK_DURUMU_HATA) {
        acil_dur(bozuk_kosullar(now_ms), now_ms);
    }
}

void GuvenlikMantik::sifirlama_istegi(uint16_t kod, uint32_t now_ms)
{
    if (kod != IKA_ACIL_DUR_SIFIRLA_KODU) {
        return;
    }
    if (durum_ != IKA_GUVENLIK_DURUMU_BEKLEME && durum_ != IKA_GUVENLIK_DURUMU_ACIL_DUR) {
        return;
    }
    uint16_t eksik = eksik_kosullar(now_ms);
    if (eksik) {
        olay_ekle(IKA_OLAY_SEVIYE_UYARI, IKA_OLAY_KOD_SIFIRLAMA_REDDEDILDI, eksik);
        return;
    }
    neden_ = 0;
    cikis_.on_sarj = true;
    durum_gec(IKA_GUVENLIK_DURUMU_ON_SARJ, now_ms);
}

// --- Koşullar --------------------------------------------------------------

uint16_t GuvenlikMantik::bozuk_kosullar(uint32_t now_ms) const
{
    uint16_t n = 0;
    if (estop_) n |= IKA_ACIL_DUR_NEDENI_ARAC_ESTOP;
    if (vbat_dusuk_) n |= IKA_ACIL_DUR_NEDENI_VBAT_DUSUK;
    if (yki_var_) {
        if (now_ms - yki_ms_ >= ayar.yki_zaman_asimi_ms) n |= IKA_ACIL_DUR_NEDENI_YKI_BAGLANTI_YOK;
        if (yki_.acil_dur) n |= yki_.neden ? yki_.neden : (uint16_t)IKA_ACIL_DUR_NEDENI_YKI_ESTOP;
    }
    if (ke_var_) {
        if (now_ms - ke_ms_ >= ayar.ke_zaman_asimi_ms) n |= IKA_ACIL_DUR_NEDENI_KE_BAGLANTI_YOK;
        n |= ke_.hata_kodu & IKA_ACIL_DUR_NEDENI_MASKE; // KE'nin kendi bildirdiği nedenler
    }
    return n;
}

uint16_t GuvenlikMantik::eksik_kosullar(uint32_t now_ms) const
{
    uint16_t n = bozuk_kosullar(now_ms);
    if (!yki_var_) n |= IKA_ACIL_DUR_NEDENI_YKI_BAGLANTI_YOK;
    if (!ke_var_) n |= IKA_ACIL_DUR_NEDENI_KE_BAGLANTI_YOK;
    if (ke_var_ && !ke_.t3_baglanti) n |= IKA_ACIL_DUR_NEDENI_T3_BAGLANTI_YOK;
    if (fb_kapali_) n |= IKA_ACIL_DUR_NEDENI_KONTAKTOR_HATASI;
    return n;
}

bool GuvenlikMantik::kontaktor_yapisik(uint32_t now_ms) const
{
    // ONAY yokken kontak kapalı. Bırakma süresi kadar tolerans tanınır.
    return !cikis_.onay_esp && fb_kapali_ && now_ms - onay_degisim_ms_ >= ayar.kontaktor_ms;
}

// --- Girişler --------------------------------------------------------------

void GuvenlikMantik::girisleri_isle(const GuvenlikGiris &g)
{
    // E-STOP: basma anında geçerli, bırakma için 3 ardışık 0 gerekir.
    if (estop_ilk_) { // açılıştaki ilk okuma olduğu gibi alınır
        estop_ilk_ = false;
        estop_ = g.estop_durum;
    }
    if (g.estop_durum) {
        estop_ = true;
        estop_sifir_ = 0;
    } else if (estop_ && ++estop_sifir_ >= FILTRE_ORNEK) {
        estop_ = false;
    }
    // Kontaktör geri bildirimi: iki yönde de 3 örnek.
    bool kapali = !g.kont_fb;
    fb_sayac_ = (kapali == fb_kapali_) ? 0 : fb_sayac_ + 1;
    if (fb_sayac_ >= FILTRE_ORNEK) {
        fb_kapali_ = kapali;
        fb_sayac_ = 0;
    }
    vbat_isle(g.vbat_mv);
}

void GuvenlikMantik::vbat_isle(uint32_t vbat_mv)
{
    // Basit ortalama filtresi: her örnek 1/8 ağırlıkla katılır.
    vbat_ = vbat_ilk_ ? vbat_mv
                      : (vbat_ * (AYAR_VBAT_ORTALAMA_N - 1) + vbat_mv) / AYAR_VBAT_ORTALAMA_N;
    vbat_ilk_ = false;

    if (vbat_ < IKA_VBAT_KESME_MV) {
        vbat_dusuk_ = true;
    } else if (vbat_ >= IKA_VBAT_KESME_MV + IKA_VBAT_HISTEREZIS_MV) {
        vbat_dusuk_ = false;
    }
    if (vbat_ < IKA_VBAT_UYARI_MV && !vbat_uyari_) {
        vbat_uyari_ = true;
        olay_ekle(IKA_OLAY_SEVIYE_UYARI, IKA_OLAY_KOD_VBAT_UYARI, (int32_t)vbat_);
    } else if (vbat_ >= IKA_VBAT_UYARI_MV + IKA_VBAT_HISTEREZIS_MV) {
        vbat_uyari_ = false;
    }
}

// --- Durum makinesi (gereksinim 6.1) ---------------------------------------

const GuvenlikCikis &GuvenlikMantik::dongu(const GuvenlikGiris &g, uint32_t now_ms)
{
    girisleri_isle(g);
    if (durum_ == IKA_GUVENLIK_DURUMU_ACILIS || durum_ == IKA_GUVENLIK_DURUMU_HATA) {
        return cikis_;
    }
    if (kontaktor_yapisik(now_ms)) {
        hata(IKA_OLAY_KOD_KONTAKTOR_YAPISIK, 0, now_ms);
        return cikis_;
    }
    if (vbat_ > IKA_VBAT_OLCUM_UST_MV) {
        hata(IKA_OLAY_KOD_VBAT_OLCUM_HATASI, (int32_t)vbat_, now_ms);
        return cikis_;
    }
    uint16_t bozuk = bozuk_kosullar(now_ms);
    if (bozuk) {
        acil_dur(bozuk, now_ms);
        return cikis_;
    }
    if (durum_ == IKA_GUVENLIK_DURUMU_ON_SARJ) {
        on_sarj_adimi(now_ms);
    } else if (durum_ == IKA_GUVENLIK_DURUMU_HAZIR && !fb_kapali_) {
        // Çalışırken kontaktör kendiliğinden açıldı.
        hata(IKA_OLAY_KOD_KONTAKTOR_CEKMEDI, 0, now_ms);
    }
    return cikis_;
}

// ON_SARJ -> süre doldu: ONAY -> kontaktör çekti: ON_SARJ kapat, FREN_IZIN aç, HAZIR (GE-06)
void GuvenlikMantik::on_sarj_adimi(uint32_t now_ms)
{
    if (!cikis_.onay_esp) {
        if (now_ms - durum_ms_ >= ayar.on_sarj_ms) {
            onay_yaz(true, now_ms);
        }
        return;
    }
    if (fb_kapali_) {
        cikis_.on_sarj = false;
        cikis_.fren_izin = true;
        durum_gec(IKA_GUVENLIK_DURUMU_HAZIR, now_ms);
    } else if (now_ms - onay_degisim_ms_ >= ayar.kontaktor_ms) {
        hata(IKA_OLAY_KOD_KONTAKTOR_CEKMEDI, 0, now_ms);
    }
}

void GuvenlikMantik::acil_dur(uint16_t neden, uint32_t now_ms)
{
    onay_yaz(false, now_ms);
    cikis_.on_sarj = false;
    cikis_.fren_izin = false;
    if (neden & ~neden_) { // yeni bir neden eklendi
        neden_ |= neden;
        olay_ekle(IKA_OLAY_SEVIYE_HATA, IKA_OLAY_KOD_ACIL_DUR_GIRILDI, neden_);
    }
    if (durum_ != IKA_GUVENLIK_DURUMU_ACIL_DUR) {
        durum_gec(IKA_GUVENLIK_DURUMU_ACIL_DUR, now_ms);
    }
}

void GuvenlikMantik::hata(uint16_t kod, int32_t deger, uint32_t now_ms)
{
    onay_yaz(false, now_ms);
    cikis_.on_sarj = false;
    cikis_.fren_izin = false;
    if (kod != IKA_OLAY_KOD_VBAT_OLCUM_HATASI) {
        neden_ |= IKA_ACIL_DUR_NEDENI_KONTAKTOR_HATASI;
    }
    olay_ekle(IKA_OLAY_SEVIYE_HATA, kod, deger);
    durum_gec(IKA_GUVENLIK_DURUMU_HATA, now_ms);
}

void GuvenlikMantik::onay_yaz(bool deger, uint32_t now_ms)
{
    if (cikis_.onay_esp != deger) {
        cikis_.onay_esp = deger;
        onay_degisim_ms_ = now_ms;
    }
}

void GuvenlikMantik::durum_gec(ika_guvenlik_durumu_t yeni, uint32_t now_ms)
{
    durum_ = yeni;
    durum_ms_ = now_ms;
    olay_ekle(IKA_OLAY_SEVIYE_BILGI, IKA_OLAY_KOD_DURUM_DEGISTI, yeni);
}

#ifdef TEZGAH_MODU
void GuvenlikMantik::tezgah_hata_temizle(uint32_t now_ms)
{
    if (durum_ == IKA_GUVENLIK_DURUMU_HATA) {
        durum_gec(IKA_GUVENLIK_DURUMU_ACIL_DUR, now_ms);
    }
}
#endif

// --- Telemetri ve olaylar --------------------------------------------------

void GuvenlikMantik::durum_doldur(ika_guvenlik_durum_t &m, uint32_t now_ms) const
{
    m.durum = durum_;
    m.neden = neden_;
    m.onay = cikis_.onay_esp;
    m.kontaktor_fb = fb_kapali_;
    m.fren_izin = cikis_.fren_izin;
    m.on_sarj = cikis_.on_sarj;
    m.estop_basili = estop_;
    m.vbat_mv = (uint16_t)(vbat_ > 65535 ? 65535 : vbat_);
    uint32_t gecen = now_ms - yki_ms_;
    m.yki_son_ms = (uint16_t)((!yki_var_ || gecen > 65535) ? 65535 : gecen);
}

void GuvenlikMantik::olay_ekle(uint8_t seviye, uint16_t kod, int32_t deger)
{
    if (olay_sayi_ >= OLAY_KUYRUK) { // doluysa en eskiyi at
        olay_bas_ = (olay_bas_ + 1) % OLAY_KUYRUK;
        olay_sayi_--;
    }
    olaylar_[(olay_bas_ + olay_sayi_) % OLAY_KUYRUK] = {seviye, kod, deger};
    olay_sayi_++;
}

bool GuvenlikMantik::olay_al(Olay &o)
{
    if (olay_sayi_ == 0) {
        return false;
    }
    o = olaylar_[olay_bas_];
    olay_bas_ = (olay_bas_ + 1) % OLAY_KUYRUK;
    olay_sayi_--;
    return true;
}

bool WatchdogDarbe::adim(uint32_t now_ms)
{
    uint32_t gecen = now_ms - son_dusen_ms_;
    if (gecen >= IKA_WDI_PERIYOT_MS) {
        son_dusen_ms_ = now_ms; // düşen kenar şimdi
        return false;
    }
    return gecen >= IKA_WDI_PERIYOT_MS / 2; // yarı periyotta yeniden 1
}

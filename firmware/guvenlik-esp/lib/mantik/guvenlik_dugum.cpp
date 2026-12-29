#include "guvenlik_dugum.h"

void GuvenlikDugum::baslat(uint32_t now_ms, bool watchdog_reseti, uint8_t reset_nedeni, GonderIslevi gonder,
                           OlayIslevi olay_kaydet)
{
    ika_alici_baslat(&alici_);
    gonder_ = gonder;
    olay_kaydet_ = olay_kaydet;
    reset_nedeni_ = reset_nedeni;
    son_durum_ms_ = now_ms;
    Olay acilis = {IKA_OLAY_SEVIYE_BILGI, IKA_OLAY_KOD_ACILIS_RESET_NEDENI, reset_nedeni};
    olay_gonder(acilis, now_ms);
    mantik.baslat(now_ms, watchdog_reseti);
}

void GuvenlikDugum::bayt_geldi(uint8_t bayt, uint32_t now_ms)
{
    if (ika_alici_bayt(&alici_, bayt)) {
        cerceve_isle(now_ms);
    }
}

void GuvenlikDugum::cerceve_isle(uint32_t now_ms)
{
    const uint8_t *p = alici_.cerceve;
    size_t boy = alici_.cerceve_boy;
    uint16_t sira;
    bool tamam = false;
    switch (p[0]) {
    case IKA_KONTROL_DURUM_TIP: {
        ika_kontrol_durum_t m;
        tamam = ika_kontrol_durum_coz(p, boy, &sira, &m) == IKA_COZ_TAMAM;
        if (tamam) mantik.ke_mesaji(m, now_ms);
        break;
    }
    case IKA_YKI_GUVENLIK_TIP: {
        ika_yki_guvenlik_t m;
        tamam = ika_yki_guvenlik_coz(p, boy, &sira, &m) == IKA_COZ_TAMAM;
        if (tamam) mantik.yki_mesaji(m, sira, now_ms);
        break;
    }
    case IKA_ACIL_DUR_SIFIRLA_TIP: {
        ika_acil_dur_sifirla_t m;
        tamam = ika_acil_dur_sifirla_coz(p, boy, &sira, &m) == IKA_COZ_TAMAM;
        if (tamam) mantik.sifirlama_istegi(m.kod, now_ms);
        break;
    }
    default:
        break; // güvenlik ESP'sini ilgilendirmeyen mesaj
    }
    if (!tamam) {
        icerik_red_++;
    }
}

const GuvenlikCikis &GuvenlikDugum::dongu(const GuvenlikGiris &g, uint32_t now_ms)
{
    const GuvenlikCikis &c = mantik.dongu(g, now_ms);
    Olay o;
    while (mantik.olay_al(o)) {
        olay_gonder(o, now_ms);
    }
    if (now_ms - son_durum_ms_ >= IKA_KE_GE_PERIYOT_MS) {
        son_durum_ms_ = now_ms;
        durum_gonder(now_ms);
    }
    return c;
}

void GuvenlikDugum::durum_gonder(uint32_t now_ms)
{
    ika_guvenlik_durum_t m = {};
    mantik.durum_doldur(m, now_ms);
    m.reset_nedeni = reset_nedeni_;
    m.reddedilen_paket = (uint16_t)(alici_.reddedilen + icerik_red_);
    uint8_t cerceve[IKA_CERCEVE_MAKS];
    hatta_yaz(cerceve, ika_guvenlik_durum_paketle(&m, sira_++, cerceve, sizeof(cerceve)));
}

void GuvenlikDugum::olay_gonder(const Olay &o, uint32_t now_ms)
{
    if (olay_kaydet_) {
        olay_kaydet_(o);
    }
    ika_olay_t m = {};
    m.kaynak = IKA_DUGUM_GUVENLIK_ESP;
    m.seviye = (decltype(m.seviye))o.seviye;
    m.kod = o.kod;
    m.deger = o.deger;
    m.zaman_ms = now_ms;
    uint8_t cerceve[IKA_CERCEVE_MAKS];
    hatta_yaz(cerceve, ika_olay_paketle(&m, sira_++, cerceve, sizeof(cerceve)));
}

void GuvenlikDugum::hatta_yaz(const uint8_t *cerceve, size_t boy)
{
    uint8_t hat[IKA_KODLU_MAKS];
    size_t n = ika_hatta_hazirla(cerceve, boy, hat, sizeof(hat));
    if (n && gonder_) {
        gonder_(hat, n);
    }
}

#include "grafica/regia.hpp"

#include <array>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace grafica {

using namespace nucleo;

const char* nome(Vista v) {
  static const char* N[] = {"abitacolo", "inseguimento", "cofano", "tribuna", "elicottero", "ruota", "orbita", "regista"};
  return N[static_cast<size_t>(v) % 8];
}
std::string distacco_testo(double s, int cifre) {
  char b[32];
  const double passo = cifre == 1 ? 0.05 : 0.005;
  std::snprintf(b, sizeof b, "%s%.*f s", s > -passo ? "+" : "−", cifre, std::fabs(s));
  for (char* c = b; *c; ++c) if (*c == '.') *c = ',';
  return b;
}
std::string tempo_testo(double s) {
  char b[32];
  const int c = static_cast<int>(std::floor(s * 100 + 1e-6));
  std::snprintf(b, sizeof b, "%d:%02d.%02d", c / 6000, c / 100 % 60, c % 100);
  return b;
}

namespace {
Quat verso(const Quat& a, const Quat& b, double t) {
  const double s = a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z < 0 ? -1 : 1;
  Quat q{a.w + (b.w * s - a.w) * t, a.x + (b.x * s - a.x) * t, a.y + (b.y * s - a.y) * t, a.z + (b.z * s - a.z) * t};
  q.normalizza();
  return q;
}
// vetro scuro: abbassa i toni di ciò che c'è sotto, con un filo di luce in alto
void vetro(Tela& t, int x, int y, int w, int h) {
  for (int j = std::max(0, y); j < std::min(ALTO, y + h); ++j)
    for (int i = std::max(0, x); i < std::min(LARGO, x + w); ++i) {
      auto& c = t.riga(j)[i];
      if ((j == y || j == y + h - 1) && (i == x || i == x + w - 1)) continue;
      const int l = c & 15;
      c = tono(GRIGIO, 0.9f + static_cast<float>(l) * 0.13f, i, j);
    }
  for (int i = x + 1; i < x + w - 1; ++i) t.pixel(i, y, tinta(GRIGIO, 6));
}
}  // namespace

Regia::Regia(const Pista& p, const Percorso& via, const Gara& g, const Cartella& c, const Caratteri& f, const Duello* d, const Album* album)
    : pista_(&p), via_(&via), gara_(&g), duello_(d), album_(album), f_(&f) {
  const Scheda& s = g.auto_.scheda();
  scena_ = std::make_unique<Scena>(p, via, Tavolozza::crea(p.scenario, s.colore, g.meteo()));
  vita_ = std::make_unique<Vita>(p, via, scena_->tavolozza(), c);
  carrozzeria_ = std::make_unique<Carrozzeria>(s, c.file("forme/" + s.corpo + ".txt"), Livrea{}, true, Corredo::di(c, s.corpo));
  if (d) {
    livrea_ = livrea_di(d->stile().colori, s.colore);
    const Scheda& a = d->lui.auto_.scheda();
    altra_ = std::make_unique<Carrozzeria>(a, c.file("forme/" + a.corpo + ".txt"), livrea_, true, Corredo::di(c, a.corpo));
  }
  abitacolo_ = std::make_unique<Abitacolo>(s, c.file("cruscotti/" + s.plancia + ".txt"), f);
  note_ = note_navigatore(via, g.andatura());
  for (size_t i = 0; i < via.via.size(); i += 70) {             // una postazione ogni 140 m, all'esterno della strada
    const auto& q = via.via[i];
    const Vec3 lato = normale(Vec3{q.d.x, 0, q.d.z}, {1, 0, 0});
    Vec3 b = q.c + lato * ((i / 70 % 2 ? 1 : -1) * (q.m + 6.5)) + Vec3{0, 40, 0};
    Colpo k;
    const double terra = p.maglia.raggio(b, {0, -1, 0}, 80, k) ? b.y - k.t : 0;
    b.y = std::max(terra + 2.6, q.c.y + 2.2);
    postazioni_.push_back(b);
  }
  if (postazioni_.empty())                                      // pista aperta: una postazione accanto a ogni tratto di strada
    for (const auto& r : p.tratti) if (!r.sez.empty()) {
      const auto& q = r.sez[r.sez.size() / 2];
      postazioni_.push_back(q.c + normale(Vec3{q.d.x, 0, q.d.z}, {1, 0, 0}) * (q.m + 6.5) + Vec3{0, 2.6, 0});
    }
  if (postazioni_.empty()) postazioni_.push_back(g.auto_.pos + Vec3{10, 3, 10});
  carrozzeria_->rifai(g.auto_.danni);
  if (altra_) altra_->rifai(d->lui.auto_.danni);
  azzera();
}

void Regia::azzera() { mie_ = {}; sue_ = {}; pronta_ = false; fumo_.clear(); dal_volo_ = 9; mio_.dal_cambio = suo_.dal_cambio = 1; resta_ = 0; if (gara_->fase == Fase::semaforo) { vita_->salta(); relitti_.clear(); annunci_.clear(); } }

void Regia::avanza(double dt, const Comandi& c) {
  const Veicolo& v = chi().auto_;
  tempo_ += dt;
  dal_volo_ += dt;
  dal_voto_ = lezione.finita ? dal_voto_ + dt : 0;
  dal_guaio_ = chi().fase == Fase::incidente ? dal_guaio_ + dt : 0;
  freno_ = c.freno;
  letture_.aggiorna(v, dt);
  // il volante gira col rapporto vero della scatola, e ciò che le gomme rimandano lo fa scattare fra le mani; con lo sterzo storto si va dritti a volante girato
  tira_ += (v.fatica() - tira_) * std::min(1.0, dt * 5);
  letture_.volante = (v.cremagliera - v.danni.effetti().storto) * v.scheda().rapporto_sterzo + limita((v.fatica() - tira_) * 0.022, -0.16, 0.16);
  // le braccia sentono la strada: un paio di pixel, di più nei colpi
  const Vec3 gm = v.g_auto();
  letture_.scossa_y += (limita((gm.y - 1) * 1.6, -3.5, 3.5) - letture_.scossa_y) * std::min(1.0, dt * 22);
  letture_.scossa_x += (limita(gm.x * 0.9, -2.0, 2.0) - letture_.scossa_x) * std::min(1.0, dt * 14);
  letture_.motore = v.motore_piega;
  letture_.freno_mano = c.freno_mano;
  letture_.abs = (v.aiuti.antibloccaggio || v.scheda().fre.abs) && c.freno > 0.3 && letture_.slitta && letture_.kmh > 8;
  letture_.ora = std::array{12.6, 6.3, 12.6, 19.4, 22.7}[static_cast<size_t>(gara_->meteo().ora)] + gara_->cielo() / 3600;
  // la testa segue le accelerazioni, poco e con dolcezza; il collo smorza i sobbalzi, ma sul rotto il casco balla lo stesso
  balla_ += ((gm.y - lenta_) * 0.0045 - balla_) * std::min(1.0, dt * 40);
  lenta_ += (gm.y - lenta_) * std::min(1.0, dt * 4);
  const Vec3 g = v.g_auto(), meta{limita(-g.x, -1.5, 1.5) * 0.030, limita(1 - g.y, -1.5, 1.5) * 0.016, limita(-g.z, -1.5, 1.5) * 0.036};
  testa_ += (meta - testa_) * std::min(1.0, dt * 9);
  ricorda(dt);
  Quat meta_q = v.q;
  if (v.appoggi() == 0 || norma(v.vel) > 4) {      // dietro alla direzione di marcia, non al muso
    const Vec3 dir = normale(v.vel - v.alto() * dot(v.vel, v.alto()), v.avanti());
    if (dot(dir, v.avanti()) > 0.5) meta_q = Quat::guarda(normale(v.avanti() * 0.65 + dir * 0.35), v.alto());
  }
  if (!pronta_) { qcam_ = meta_q; pcam_ = v.pos; pronta_ = true; }
  qcam_ = verso(qcam_, meta_q, 1 - std::exp(-dt * 7));
  pcam_ = v.pos;
  // postazione: la più vicina che vede l'auto, con un po' di pazienza prima di cambiare
  if (vista == Vista::tribuna || vista == Vista::regista) {
    const auto voto = [&](size_t i) {
      const Vec3 d = v.pos + Vec3{0, 0.8, 0} - postazioni_[i];
      const double n = norma(d);
      Colpo k;
      return n + (pista_->maglia.raggio(postazioni_[i], d / n, n - 1.5, k) ? 400 : 0);
    };
    double meglio = postazione_ < postazioni_.size() ? voto(postazione_) - 35 : 1e9;
    for (size_t i = 0; i < postazioni_.size(); ++i) {
      if (norma(postazioni_[i] - v.pos) > meglio) continue;
      if (const double q = voto(i); q < meglio) { meglio = q; postazione_ = i; }
    }
  }
  if (vista == Vista::regista) dirige(dt);
  insegue_fantasma(dt);
  // danni: la carrozzeria si piega, i pezzi volano
  rompi(gara_->auto_, *carrozzeria_, mio_, dt);
  if (altra_) rompi(duello_->lui.auto_, *altra_, suo_, dt);
  detriti(dt);
  striscia(gara_->auto_, mie_);
  if (duello_) striscia(duello_->lui.auto_, sue_);
  goccia(dt);
  vita_->avanza(dt, gara_->cielo(), *gara_, duello_ ? &duello_->lui : nullptr);
  // fumo, polvere e spruzzi
  emette_ += dt;
  if (emette_ > 1.0 / 60) {
    emette_ = 0;
    fuma(gara_->auto_); perdite(gara_->auto_);
    if (duello_ && (segue_lui || norma(duello_->lui.auto_.pos - v.pos) < 150)) { fuma(duello_->lui.auto_); perdite(duello_->lui.auto_); }
    while (fumo_.size() > (duello_ ? 420u : 260u) * (nuvole == 2 ? 2 : 1)) fumo_.pop_front();
  }
  for (auto& q : fumo_) { q.eta += dt; q.p += q.v * dt; q.v *= std::exp(-dt * 1.6); q.v.y += 0.5 * dt; }
  while (!fumo_.empty() && fumo_.front().eta > fumo_.front().vita) fumo_.pop_front();
}

void Regia::fuma(const Veicolo& v) {
    const double vel = norma(v.vel);
    for (size_t i = 0; i < 4; ++i) {
      const Ruota& r = v.ruote[i];
      if (!r.contatto || r.carico < 200) continue;
      if (r.acqua > 0.06 && vel > 7 && !(r.fondo == Fondo::erba)) {      // la scia d'acqua: alta e larga, e chi sta dietro non vede più niente
        ++seme_;
        const auto b = [&](std::uint32_t k) { return a_caso(static_cast<int>(seme_ & 0xffff), static_cast<int>(k), 78) - 0.5; };
        const double q = limita(r.acqua / 1.2, 0, 1.6) * limita((vel - 7) / 32, 0, 1);
        if (q > 0.04) fumo_.push_back({r.punto + Vec3{b(1) * 0.3, 0.15, b(2) * 0.3}, v.vel * 0.42 + r.normale * (0.8 + 2.2 * q * (0.6 + b(3))) + v.destra() * ((i % 2 ? 1 : -1) * 0.8 * q + b(4) * 0.6), 0, 0.45 + 0.5 * (b(6) + 0.5) + 0.25 * q, 0.26 + 0.30 * q, std::min(0.62, 0.10 + 0.42 * q), VETRO, 12.4, seme_});
      }
      const bool sciolto = r.fondo == Fondo::terra || r.fondo == Fondo::erba || r.fondo == Fondo::neve || r.fondo == Fondo::ghiaccio || r.fondo == Fondo::acqua;
      const double striscia = std::fabs(r.omega * 0.3 - v.velocita());
      double denso = 0;
      Rampa ra = GRIGIO; double li = 11;
      if (sciolto) {
        denso = limita(vel / 60 + striscia / 14, 0, 0.75) * (i >= 2 ? 1 : 0.5);
        if (r.fondo == Fondo::terra) { ra = SUOLO; li = 10.5; } else if (r.fondo == Fondo::erba) { ra = pista_->scenario == 0 ? PRATO : SUOLO; li = 9; denso *= 0.7; } else if (r.fondo == Fondo::acqua) { ra = VETRO; li = 13; } else { ra = GRIGIO; li = 14.5; }
      } else if (r.rho > 1.25 && vel + striscia > 6) denso = limita((r.rho - 1.25) * 0.35 + striscia / 30, 0, 0.6);
      if (denso < 0.05) continue;
      ++seme_;
      if (nuvole == 0 && seme_ % 3) continue;
      const auto a = [&](std::uint32_t k) { return a_caso(static_cast<int>(seme_ & 0xffff), static_cast<int>(k), 77) - 0.5; };
      fumo_.push_back({r.punto + Vec3{a(1) * 0.4, 0.12, a(2) * 0.4}, v.vel * 0.18 + r.normale * (0.7 + a(3)) + Vec3{a(4), 0, a(5)}, 0, (0.7 + 0.6 * (a(6) + 0.5)) * (nuvole == 2 ? 1.7 : 1), sciolto ? 0.42 : 0.30, denso, ra, li, seme_});
    }
}

Camera Regia::camera() const {
  const Veicolo& v = chi().auto_;
  Camera c;
  const Vec3 base{0, -v.altezza_baricentro(), -v.scheda().dim.passo * (v.scheda().massa.anteriore - 0.5)};
  switch (inquadratura()) {
    case Vista::abitacolo:
      if (gira_la_testa()) {                       // la plancia resta fuori dal quadro; dietro si guarda dal lunotto
        const bool dietro = std::fabs(sguardo) > 2.4;
        c.pos = dietro ? v.pos + v.q.ruota({0, 0.75, -v.scheda().dim.passo * 0.5 - 1.6}) : v.pos + v.q.ruota(base + la_sua().occhi() + testa_ * occhi.testa);
        c.q = v.q * Quat::asse({0, 1, 0}, Fianco::angolo(sguardo)) * Quat::asse({1, 0, 0}, Fianco::china(sguardo)); c.campo = 80 + occhi.campo; c.orizzonte = 0.46;
        break;
      }
      c.pos = v.pos + v.q.ruota(base + la_sua().occhi() + (testa_ - Vec3{0, limita(balla_, -0.03, 0.03), 0}) * occhi.testa);
      c.q = v.q * Quat::asse({1, 0, 0}, 0.035 + (limita(balla_, -0.03, 0.03) * 0.10 - testa_.z * 0.25) * occhi.testa) * Quat::asse({0, 0, 1}, -testa_.x * 0.35 * occhi.testa);
      c.campo = 80 + occhi.campo; c.h = 520; c.orizzonte = 218.0 / 520;
      break;
    case Vista::cofano:
      c.pos = v.pos + v.q.ruota(base + Vec3{0, 0.62 + 0.30 * (v.scheda().dim.altezza - 1), v.scheda().dim.passo / 2 + 0.55});
      c.q = v.q * Quat::asse({0, 1, 0}, sguardo); c.campo = 82 + occhi.campo; c.orizzonte = 0.46;
      break;
    case Vista::tribuna: {
      const Vec3 d = v.pos + v.vel * 0.06 - postazioni_[postazione_];
      c.pos = postazioni_[postazione_];
      c.q = Quat::guarda(d, {0, 1, 0});
      c.campo = limita(2 * std::atan(5.2 / std::max(4.0, norma(d))) * 180 / PI, 9, 74);
      break;
    }
    case Vista::elicottero: {
      const Vec3 f = normale(Vec3{qcam_.ruota({0, 0, 1}).x, 0, qcam_.ruota({0, 0, 1}).z}, {0, 0, 1});
      c.pos = v.pos - f * 17 + Vec3{0, 14, 0};
      c.q = Quat::guarda(v.pos + f * 7 - c.pos, {0, 1, 0}); c.campo = 62;
      break;
    }
    case Vista::ruota: {                           // appena fuori dalla fiancata: la ruota sale e scende nel quadro, la scocca sta ferma
      const int i = ruota & 3;
      const double s = i % 2 ? 1 : -1, dietro = i < 2 ? -1 : 1;
      Vec3 h = v.mozzo_auto(i); h.y = v.mozzo_auto(i).y - v.sale(i);
      const Vec3 da = h + Vec3{s * 1.15, 0.34, dietro * 1.25}, a = h + Vec3{s * -0.05, 0.10, dietro * -0.55};
      c.pos = v.pos + v.q.ruota(da);
      c.q = Quat::guarda(v.q.ruota(a - da), v.alto()); c.campo = 74;
      break;
    }
    case Vista::orbita: {
      const Vec3 centro_ = pcam_ + Vec3{0, 0.35, 0}, verso_{std::sin(orbita.giro) * std::cos(orbita.alza), std::sin(orbita.alza), std::cos(orbita.giro) * std::cos(orbita.alza)};
      double lontano = orbita.lontano;
      Colpo k;
      if (pista_->maglia.raggio(centro_, verso_, lontano + 0.4, k)) lontano = std::max(1.2, k.t - 0.4);
      c.pos = centro_ + verso_ * lontano;
      c.q = Quat::guarda(-verso_, {0, 1, 0}); c.campo = 58;
      break;
    }
    default: {
      const double vel = norma(v.vel), lontano = (4.9 + v.scheda().dim.lunghezza * 0.22 + vel * 0.012) * occhi.distanza;
      const Vec3 su = qcam_.ruota({0, 1, 0}), av = (Quat::asse(qcam_.ruota({0, 1, 0}), sguardo) * qcam_).ruota({0, 0, 1}), bersaglio = pcam_ + su * 0.75;
      Vec3 p = pcam_ - av * lontano + su * ((1.25 + v.scheda().dim.altezza * 0.62) * occhi.quota);
      const Vec3 d = p - bersaglio;
      const double n = norma(d);
      Colpo k;
      if (pista_->maglia.raggio(bersaglio, d / n, n + 0.4, k)) p = bersaglio + d / n * std::max(1.6, k.t - 0.4);
      c.pos = p; c.q = Quat::guarda(bersaglio + av * 5 - p, su); c.campo = 66 + occhi.campo + std::min(12.0, vel * 0.13); c.orizzonte = 0.47;
    }
  }
  if (basso > 0 && inquadratura() != Vista::abitacolo) c.orizzonte -= 0.5 * basso / ALTO;      // il centro del quadro è quello della parte che si vede
  return c;
}

void Regia::disegna(Tela& t) {
  const Veicolo& v = chi().auto_;
  const Vista ora = inquadratura();
  const bool lui = lui_in_quadro();                // si guarda l'altro: le parti si scambiano
  std::vector<Istanza> is;
  const bool dentro = ora == Vista::abitacolo && !gira_la_testa(), muso = ora == Vista::cofano || (ora == Vista::abitacolo && !dentro);
  const bool mie = freno_ > 0.05, sue = duello_ && (duello_->comandi_suoi().freno > 0.05 || duello_->lui.fase == Fase::arrivo);
  if (!muso) la_sua().istanze(v, is, lui ? sue : mie, fari(), dentro);
  std::vector<Ombra> om{la_sua().ombra(v)}, om_altra;
  std::vector<Istanza> is_altra;                   // l'altra auto da sola: serve anche allo specchietto
  if (altra_) {
    const Veicolo& w = lui ? gara_->auto_ : duello_->lui.auto_;
    const Carrozzeria& q = lui ? *carrozzeria_ : *altra_;
    if (norma(w.pos - v.pos) < 900) {
      q.istanze(w, is_altra, lui ? mie : sue, fari());
      om_altra.push_back(q.ombra(w));
      is.insert(is.end(), is_altra.begin(), is_altra.end());
      om.insert(om.end(), om_altra.begin(), om_altra.end());
    }
  }
  if (!relitti_.empty()) for (const auto& q : relitti_) if (norma(q.p - v.pos) < 400) is.push_back({q.m.get(), q.p, q.q});
  const Camera c = camera();
  if (fant_ && mostra_fantasma && !lui) {          // sfuma quando lo si attraversa e quando sta davanti all'obiettivo
    const double d = std::min(norma(fant_v_->pos - v.pos) * (ora == Vista::abitacolo || ora == Vista::cofano ? 0.55 : 1.0), norma(fant_v_->pos - c.pos) * 0.8 - 1);
    const int rado = static_cast<int>(34 * liscia((d - 0.6) / 4.5));
    if (rado > 1) {
      const size_t da = is.size();
      fant_c_->istanze(*fant_v_, is, fant_freno_, false);
      for (size_t i = da; i < is.size(); ++i) is[i].rado = static_cast<std::uint8_t>(rado);
    }
  }
  const bool guai = !v.danni.intatta();
  std::vector<Sbuffo> sb;
  for (const auto& q : fumo_) { const double e = q.eta / q.vita; if (ora == Vista::abitacolo) { const Vec3 l = v.q.antiruota(q.p - v.pos); if (norma(l) < 4 && (l.z < 0.8 || l.y < 0.1 || !dentro)) continue; } sb.push_back({q.p, q.r * (1 + 3.2 * e), q.denso * (1 - e) * std::min(1.0, e * 8), q.rampa, q.livello, q.seme}); }
  atmosfera(c);
  vita_->mostra(c, *scena_, scena_->aria, is, om);
  scena_->disegna(t, c, tempo_, is, om, dentro && !altra_ && !guai && v.clima.film <= 0 ? std::vector<Sbuffo>{} : sb, dentro ? abitacolo_->maschera() : nullptr);
  if (dentro) {
    parabrezza(t);
    crepe(t);
    const auto& tav = scena_->tavolozza();
    const float entra = tav.meteo.solito() && !tav.luna ? 1.0f : std::min(1.0f, 1.0f - 0.66f * static_cast<float>(satura((tav.buio - 0.2) / 0.6)) + scena_->aria.lampo * 0.5f);
    abitacolo_->disegna(t, letture_, entra);
    int x, y, w, h;
    if (abitacolo_->specchio(x, y, w, h)) {
      t.rettangolo(x - 4, y - 4, w + 8, h + 8, tinta(GRIGIO, 1)); t.cornice(x - 4, y - 4, w + 8, h + 8, tinta(GRIGIO, 4)); t.rettangolo(x - 3, y - 4, w + 6, 1, tinta(GRIGIO, 8));
      if (specchietto) {
        Camera s;
        s.x = x; s.y = y; s.w = w; s.h = h; s.campo = 46;
        s.pos = v.pos + v.q.ruota({0, 0.75, -v.scheda().dim.passo * 0.5 - 1.6});
        s.q = v.q * Quat::asse({0, 1, 0}, PI) * Quat::asse({1, 0, 0}, 0.06);
        scena_->aria.precipita = false;
        scena_->aria.aloni.clear();
        vita_->mostra(s, *scena_, scena_->aria, is_altra, om_altra);
        scena_->disegna(t, s, tempo_, is_altra, om_altra);
        for (int j = y; j < y + h; ++j) std::reverse(t.riga(j) + x, t.riga(j) + x + w);
      } else t.rettangolo(x, y, w, h, tinta(GRIGIO, 5));
    }
  }
  if (ora == Vista::abitacolo && !dentro && std::fabs(sguardo) < 2.4) {
    const std::vector<std::uint8_t> prima(t.dati(), t.dati() + static_cast<size_t>(LARGO) * ALTO);
    abitacolo_->fianco().disegna(t, carrozzeria_->occhi(), sguardo);
    if (scena_->tavolozza().buio > 0.6f) Abitacolo::oscura(t, prima, 0.34f);
  }
  if (pulita) return;
  if (informazioni) { informa(t); if (mostra.cielo) che_tempo_fa(t); }
  if (duello_) { if (informazioni && mostra.frecce) vicinanza(t); rivale(t); }
  if (informazioni && mostra.spettacolo) spettacolo(t);
  if (lezione.attiva && !replay && gara_->fase == Fase::arrivo) voto(t); else if (duello_ && !replay && gara_->fase == Fase::arrivo) verdetto(t); else centro(t);
  if (lezione.attiva && !replay && gara_->fase != Fase::arrivo) in_lezione(t, 190);
  if (mostra.spettacolo) giudizio(t);
  segnali(t);
  if (informazioni && mostra.guasti) stato_danni(t);
  if (rapporto == 1) scheda_danni(t); else if (rapporto == 2) scheda_telaio(t);
}

void Regia::mappa(Tela& t, int x, int y, int lato) const {
  Tavola& q = tavola_;
  if (q.punti.empty()) {
    double a = 1e9, b = 1e9, c = -1e9, d = -1e9;
    std::vector<Vec3> strada;                      // il giro; se la pista è aperta, tutte le strade che ci sono
    for (const auto& p : via_->via) strada.push_back(p.c);
    if (strada.empty()) for (const auto& r : pista_->tratti) for (const auto& s : r.sez) strada.push_back(s.c);
    if (strada.empty()) return;
    for (const auto& p : strada) { a = std::min(a, p.x); c = std::max(c, p.x); b = std::min(b, p.z); d = std::max(d, p.z); }
    q.k = (lato - 18) / std::max({c - a, d - b, 1.0});
    q.x0 = (lato - (c - a) * q.k) / 2 - a * q.k; q.y0 = (lato + (d - b) * q.k) / 2 + b * q.k;
    for (const auto& p : strada) {
      const std::pair<int, int> e{static_cast<int>(q.x0 + p.x * q.k), static_cast<int>(q.y0 - p.z * q.k)};
      if (q.punti.empty() || q.punti.back() != e) q.punti.push_back(e);
    }
  }
  vetro(t, x, y, lato, lato);
  for (const auto& p : q.punti) t.rettangolo(x + p.first - 1, y + p.second - 1, 4, 4, tinta(GRIGIO, 1));
  for (const auto& p : q.punti) t.rettangolo(x + p.first, y + p.second, 2, 2, tinta(GRIGIO, 12));
  const auto via = q.punti.front();
  if (!via_->via.empty()) t.rettangolo(x + via.first - 2, y + via.second - 2, 6, 6, tinta(VERDE, 11));
  if (duello_) {
    const Vec3& r = duello_->lui.auto_.pos;
    const double rx = x + q.x0 + r.x * q.k + 1, ry = y + q.y0 - r.z * q.k + 1;
    t.disco(rx, ry, 4.4, tinta(GRIGIO, livrea_.rampa == GRIGIO && livrea_.chiaro < 5 ? 15 : 0)); t.disco(rx, ry, 3.2, tinta(livrea_.rampa, static_cast<int>(livrea_.chiaro)));
  }
  if (fant_ && mostra_fantasma) {
    const Vec3& r = fant_v_->pos;
    const double rx = x + q.x0 + r.x * q.k + 1, ry = y + q.y0 - r.z * q.k + 1;
    t.disco(rx, ry, 4.4, tinta(GRIGIO, 0)); t.disco(rx, ry, 3.2, tinta(VETRO, 14));
  }
  const Vec3& p = gara_->auto_.pos;
  const double px = x + q.x0 + p.x * q.k + 1, py = y + q.y0 - p.z * q.k + 1;
  t.disco(px, py, 4.4, tinta(GRIGIO, 0)); t.disco(px, py, 3.2, tinta(ROSSO, 11));
}

void Regia::nota(Tela& t) const {
  // la prossima nota entro il tempo di reagire: qualche secondo avanti, mai meno di 90 m
  const size_t n = via_->via.size();
  const double v = std::max(0.0, gara_->auto_.velocita()), avanti = std::clamp(v * 5.0, 90.0, 320.0);
  const Nota* q = nullptr;
  double dist = 1e9;
  for (const auto& k : note_) {
    const double d = static_cast<double>((k.indice + n - gara_->indice) % n) * PASSO_VIA;
    if (d < dist && d <= avanti) { dist = d; q = &k; }
  }
  if (!q) return;
  const bool difficile = q->minima > 0;
  const double km = v * 3.6;
  const std::string testo = q->testo;
  std::string limite;
  if (q->minima > 0) limite = std::to_string(static_cast<int>(q->minima / 5 + 0.99) * 5) + (q->massima > 0 && q->massima < 330 ? "–" + std::to_string(static_cast<int>(q->massima / 5) * 5) : "+") + " km/h";
  else if (q->massima > 0 && q->massima < 300) limite = std::to_string(static_cast<int>(q->massima / 5) * 5) + " km/h";
  const int w = std::max({f_->grande.misura(testo), f_->medio.misura(limite) + 20, 120}) + 62, x = LARGO / 2 - w / 2, y = inquadratura() == Vista::abitacolo ? 66 : 14;
  vetro(t, x, y, w, 48);
  const int cx = x + 24, cy = y + 23;
  const bool sin = testo.find("sinistra") != std::string::npos, des = testo.find("destra") != std::string::npos;
  const std::uint8_t c = difficile ? tinta(ARANCIO, 12) : tinta(GRIGIO, 14);
  if (sin || des) {                                // freccia che piega
    const int s = sin ? -1 : 1;
    const bool stretta = testo.find("stretta") != std::string::npos;
    t.rettangolo(cx - 2 - s * 6, cy - 2, 5, 16, c);
    if (stretta) { t.linea(cx - s * 6, cy - 2, cx + s * 4, cy - 8, c, 5); t.poligono({{cx + s * 2.0, cy - 16.0}, {cx + s * 14.0, cy - 8.0}, {cx + s * 2.0, cy + 1.0}}, c); }
    else { t.linea(cx - s * 6, cy, cx + s * 3, cy - 9, c, 5); t.poligono({{cx - s * 3.0, cy - 13.0}, {cx + s * 11.0, cy - 16.0}, {cx + s * 7.0, cy - 2.0}}, c); }
  } else if (difficile) { t.poligono({{cx + 0.0, cy - 15.0}, {cx + 15.0, cy + 12.0}, {cx - 15.0, cy + 12.0}}, c); t.rettangolo(cx - 1, cy - 6, 3, 10, tinta(GRIGIO, 0)); t.rettangolo(cx - 1, cy + 6, 3, 3, tinta(GRIGIO, 0)); }
  else { t.rettangolo(cx - 2, cy - 6, 5, 20, c); t.poligono({{cx + 0.5, cy - 16.0}, {cx + 9.0, cy - 4.0}, {cx - 8.0, cy - 4.0}}, c); }
  f_->grande.disegna(t, x + 48, y + 7, testo, tinta(GRIGIO, 15), Allinea::sinistra, tinta(GRIGIO, 0));
  std::uint8_t cl = tinta(GRIGIO, 11);
  if (q->minima > 0 && km < q->minima - 2) cl = tinta(ARANCIO, 11);
  else if (q->massima > 0 && km > q->massima + 4) cl = tinta(ROSSO, 11);
  else if (q->minima > 0) cl = tinta(VERDE, 12);
  if (!limite.empty()) f_->medio.disegna(t, x + 48, y + 28, limite, cl, Allinea::sinistra, tinta(GRIGIO, 0));
  const int pieno = static_cast<int>((w - 6) * std::clamp(1 - dist / avanti, 0.0, 1.0));
  t.rettangolo(x + 3, y + 45, w - 6, 2, tinta(GRIGIO, 2)); t.rettangolo(x + 3, y + 45, pieno, 2, c);
}

void Regia::informa(Tela& t) const {
  const Gara& g = chi();
  const Veicolo& v = g.auto_;
  const bool in_auto = inquadratura() == Vista::abitacolo;
  const std::uint8_t bianco = tinta(GRIGIO, 15), nero = tinta(GRIGIO, 0);
  // cronometro
  if (mostra.cronometro) {
    vetro(t, 12, 14, 176, 52);
    f_->titolo.disegna(t, 24, 22, tempo_testo(g.fase == Fase::arrivo ? g.tempo_finale : g.tempo), bianco, Allinea::sinistra, nero);
  if (g.penalita > 0) f_->piccolo.disegna(t, 24, 53, "penalità +" + std::to_string(static_cast<int>(g.penalita)) + " s", tinta(ROSSO, 11));
  else if (migliore > 0) f_->piccolo.disegna(t, 24, 53, "migliore " + tempo_testo(migliore), tinta(ARANCIO, 12));
  else f_->piccolo.disegna(t, 24, 53, pista_->nome, tinta(GRIGIO, 10));
  }
  if (ritmo != 100) f_->piccolo.disegna(t, 180, 53, std::to_string(ritmo) + "%", tinta(ritmo < 100 ? VETRO : ARANCIO, 13), Allinea::destra);      // sempre: chi guarda deve saperlo
  if (mostra.mappa) {
  mappa(t, LARGO - 132, 14, 120);
  const int av = static_cast<int>(116 * satura(g.avanzamento()));
  t.rettangolo(LARGO - 130, 138, 116, 3, tinta(GRIGIO, 1)); t.rettangolo(LARGO - 130, 138, av, 3, tinta(VERDE, 11));
  }
  if (fant_ && mostra_fantasma && !duello_ && mostra.distacco) pannello_fantasma(t);
  if (mostra.cronometro && campionato && !posto.empty()) {
    vetro(t, 192, 14, 128, 52);
    f_->titolo.disegna(t, 256, 22, posto, tinta(posto_bene ? VERDE : ARANCIO, 13), Allinea::centro, nero);
    f_->piccolo.disegna(t, 256, 53, posto_da, bianco, Allinea::centro);
  }
  if (note && !replay && g.fase != Fase::arrivo && g.fase != Fase::incidente) nota(t);
  if (!in_auto && mostra.tachimetro) {             // contagiri ad arco, marcia e velocità
    const int cx = LARGO - 92, cy = ALTO - 86 - basso;
    vetro(t, cx - 82, cy - 74, 164, 150);
    const double lim = v.scheda().mot.limitatore, fondo = std::ceil(lim / 1000 + 0.4) * 1000, rosso = v.scheda().giri_potenza() * 1.03;
    for (int i = 0; i < 46; ++i) {
      const double q = (i + 0.5) / 46, a = -2.25 + 4.5 * q, r0 = 56, r1 = q * fondo > rosso ? 69 : 66;
      const bool on = letture_.giri / fondo > q;
      const Rampa r = q * fondo > rosso ? ROSSO : q * fondo > rosso * 0.85 ? ARANCIO : VERDE;
      t.linea(cx + std::sin(a) * r0, cy - std::cos(a) * r0, cx + std::sin(a) * r1, cy - std::cos(a) * r1, tinta(r, on ? 12 : 3), 3);
    }
    for (int k = 0; k <= static_cast<int>(fondo / 1000); k += fondo > 9000 ? 2 : 1) { const double a = -2.25 + 4.5 * k * 1000 / fondo; f_->piccolo.disegna(t, static_cast<int>(cx + std::sin(a) * 46), static_cast<int>(cy - std::cos(a) * 46) - 3, std::to_string(k), tinta(GRIGIO, 10), Allinea::centro); }
    const std::string m = v.marcia < 0 ? "R" : v.marcia == 0 ? "N" : std::to_string(v.marcia);
    f_->titolo.disegna(t, cx, cy - 26, m, v.cambiata > 0 ? tinta(ARANCIO, 12) : bianco, Allinea::centro, nero);
    f_->titolo.disegna(t, cx, cy + 14, std::to_string(static_cast<int>(letture_.kmh + 0.5)), bianco, Allinea::centro, nero);
    f_->piccolo.disegna(t, cx, cy + 44, "km/h", tinta(GRIGIO, 9), Allinea::centro);
  }
  // accelerazioni: dove spinge l'auto
  if (!mostra.spinte) return;
  if ((duello_ || (fant_ && mostra_fantasma)) && in_auto && mostra.distacco) return;        // lì c'è il riquadro del distacco
  const int gx = 52, gy = in_auto ? 104 : ALTO - 52 - basso;
  vetro(t, gx - 36, gy - 36, 72, 72);
  t.anello(gx, gy, 29, 30, tinta(GRIGIO, 6)); t.anello(gx, gy, 14.5, 15.5, tinta(GRIGIO, 4)); t.linea(gx - 29, gy, gx + 29, gy, tinta(GRIGIO, 4)); t.linea(gx, gy - 29, gx, gy + 29, tinta(GRIGIO, 4));
  const Vec3 a = v.g_auto();
  const double scala = std::max(1.0, std::hypot(a.x, a.z) / 1.9);
  t.disco(gx - a.x / scala * 15, gy + a.z / scala * 15, 3.6, nero); t.disco(gx - a.x / scala * 15, gy + a.z / scala * 15, 2.6, tinta(ARANCIO, 13));
  f_->cifre.disegna(t, gx - 32, gy + 27, std::to_string(static_cast<int>(std::hypot(a.x, a.z) * 10) / 10) + "." + std::to_string(static_cast<int>(std::hypot(a.x, a.z) * 10) % 10) + "g", tinta(GRIGIO, 12));
}

void Regia::centro(Tela& t) const {
  const Gara& g = *gara_;
  const std::uint8_t bianco = tinta(GRIGIO, 15), nero = tinta(GRIGIO, 0);
  const int cx = LARGO / 2;
  if (g.fase == Fase::semaforo) {
    const int accese = std::clamp(3 - static_cast<int>(std::ceil(g.conto - 1e-9)) + 1, 1, 3);
    t.rettangolo(cx - 92, 126, 184, 62, tinta(GRIGIO, 1)); t.cornice(cx - 92, 126, 184, 62, tinta(GRIGIO, 5));
    for (int i = 0; i < 3; ++i) { t.disco(cx - 58 + i * 58, 157, 23, nero); t.disco(cx - 58 + i * 58, 157, 20, tinta(ROSSO, i < accese ? 9 : 2)); if (i < accese) t.disco(cx - 64 + i * 58, 150, 6, tinta(ROSSO, 13)); }
  } else if (g.fase == Fase::corsa && g.tempo < 1.2 && g.rimesse == 0) {
    t.rettangolo(cx - 92, 126, 184, 62, tinta(GRIGIO, 1)); t.cornice(cx - 92, 126, 184, 62, tinta(GRIGIO, 5));
    for (int i = 0; i < 3; ++i) { t.disco(cx - 58 + i * 58, 157, 23, nero); t.disco(cx - 58 + i * 58, 157, 20, tinta(VERDE, 11)); t.disco(cx - 64 + i * 58, 150, 6, tinta(VERDE, 15)); }
  } else if (replay) return;
  else if (g.fase == Fase::incidente) {
    const std::string m = g.causa.empty() ? "incidente" : g.causa;
    Danni prova = g.auto_.danni;                   // quanto ci metteranno i meccanici
    const double officina = prova.ripara();
    char costo[96];
    std::snprintf(costo, sizeof costo, officina > 0.05 ? "penalità +5 s   officina +%.1f s" : "penalità +5 s", officina);
    for (char* c = costo; *c; ++c) if (*c == '.') *c = ',';
    const int w = std::max(f_->titolo.misura(m), 340) + 48;
    vetro(t, cx - w / 2, 150, w, 96);
    f_->medio.disegna(t, cx, 222, costo, tinta(ARANCIO, 12), Allinea::centro, nero);
    f_->titolo.disegna(t, cx, 160, m, tinta(ROSSO, 12), Allinea::centro, nero);
    f_->medio.disegna(t, cx, 200, scritte.conferma + ": di nuovo in pista     " + scritte.danni + ": danni     " + (scritte.pad ? scritte.pausa : scritte.indietro) + ": menu", bianco, Allinea::centro, nero);
  } else if (g.fase == Fase::arrivo) {
    vetro(t, cx - 210, 120, 420, 210);
    f_->titolo.disegna(t, cx, 134, "TRAGUARDO", tinta(ARANCIO, 12), Allinea::centro, nero);
    f_->titolo.disegna(t, cx, 170, tempo_testo(g.tempo_finale), bianco, Allinea::centro, nero);
    char b[160];
    const double media = via_->lunghezza / std::max(1.0, g.tempo_finale) * 3.6;
    std::snprintf(b, sizeof b, "media %.0f km/h   massima %.0f km/h", media, g.velocita_massima);
    f_->medio.disegna(t, cx, 210, b, bianco, Allinea::centro);
    std::snprintf(b, sizeof b, "salti %d   volo più lungo %.1f s   rimesse %d", g.salti, g.volo_piu_lungo, g.rimesse);
    for (char* c = b; *c; ++c) if (*c == '.') *c = ',';
    f_->medio.disegna(t, cx, 230, b, bianco, Allinea::centro);
    std::string col_fantasma;                      // di quanto lo si è battuto, o quanto è mancato
    if (fant_noto_ && mostra_fantasma) col_fantasma = "     fantasma " + distacco_testo(fant_distacco_, 2);
    if (migliore > 0) f_->medio.disegna(t, cx, 250, (g.tempo_finale <= migliore + 1e-9 ? "nuovo miglior tempo" : "migliore " + tempo_testo(migliore)) + col_fantasma, tinta(g.tempo_finale <= migliore + 1e-9 ? VERDE : GRIGIO, 12), Allinea::centro);
    else if (!col_fantasma.empty()) f_->medio.disegna(t, cx, 250, col_fantasma.substr(5), tinta(VETRO, 13), Allinea::centro);
    const Danni& d = g.auto_.danni;
    if (d.intatta()) std::snprintf(b, sizeof b, "auto intatta");
    else std::snprintf(b, sizeof b, "carrozzeria %.0f%%   meccanica %.0f%%   officina %.1f s", d.carrozzeria() * 100, d.meccanica() * 100, g.officina);
    for (char* c = b; *c; ++c) if (*c == '.') *c = ',';
    f_->medio.disegna(t, cx, 272, b, d.intatta() ? tinta(VERDE, 12) : tinta(ARANCIO, 12), Allinea::centro);
    f_->medio.disegna(t, cx, 300, scritte.conferma + (campionato ? ": ordine d'arrivo     " : ": ancora     ") + (rivedibile ? scritte.rivedi + ": rivedi     " : "") + scritte.danni + ": danni" + (campionato ? "" : "     " + scritte.indietro + ": menu"), tinta(GRIGIO, 11), Allinea::centro);
  }
}

void Regia::segnali(Tela& t) const {
  const std::uint8_t bianco = tinta(GRIGIO, 15), nero = tinta(GRIGIO, 0);
  const int cx = LARGO / 2;
  if (dimostrazione && static_cast<int>(tempo_ * 1.4) % 2) f_->medio.disegna(t, cx, ALTO - 24, "DIMOSTRAZIONE", tinta(ARANCIO, 13), Allinea::centro, nero);
  if (!avviso.empty()) { const int w = f_->medio.misura(avviso) + 28; vetro(t, cx - w / 2, 322, w, 26); f_->medio.disegna(t, cx, 330, avviso, bianco, Allinea::centro, nero); }
}

void Regia::rivale(Tela& t) const {
  const Duello& d = *duello_;
  const std::uint8_t bianco = tinta(GRIGIO, 15), nero = tinta(GRIGIO, 0);
  const std::string& id = d.stile().id;
  if (informazioni && mostra.distacco) {           // chi è, e quanto manca: verde se si è davanti
    vetro(t, 12, 70, 176, 46);
    t.rettangolo(13, 72, 7, 42, tinta(GRIGIO, 8)); t.rettangolo(14, 73, 5, 40, tinta(livrea_.rampa, static_cast<int>(livrea_.chiaro)));
    f_->medio.disegna(t, 24, 76, d.stile().nome, bianco, Allinea::sinistra, nero);
    if (d.lui.fase == Fase::arrivo) f_->medio.disegna(t, 24, 95, "arrivo " + tempo_testo(d.lui.tempo_finale), tinta(ARANCIO, 12), Allinea::sinistra, nero);
    else if (d.distacco_noto()) {
      const double q = std::fabs(d.distacco()) < 0.05 ? 0 : d.distacco();
      char b[32];
      std::snprintf(b, sizeof b, "%s%.1f s", q >= 0 ? "+" : "−", std::fabs(q));
      for (char* c = b; *c; ++c) if (*c == '.') *c = ',';
      f_->grande.disegna(t, 24, 93, b, tinta(q >= 0 ? VERDE : ROSSO, 12), Allinea::sinistra, nero);
      f_->piccolo.disegna(t, 180, 97, q >= 0 ? "avanti" : "indietro", tinta(GRIGIO, 10), Allinea::destra);
      if (d.scia_mia() > 0.25) f_->piccolo.disegna(t, 180, 78, "scia", tinta(VETRO, 13), Allinea::destra);
    } else f_->piccolo.disegna(t, 24, 97, "\"" + d.stile().soprannome + "\"", tinta(GRIGIO, 10));
  }
  const double da = d.ora - d.detto_a;
  if (!mostra.radio || da > 3.8 || gara_->fase == Fase::arrivo) return;
  // la radio: il volto e una riga, entra e esce di lato
  const Immagine* m = album_ ? album_->piccolo(id, d.detto == Momento::incidente ? "cupo" : d.detto == Momento::sorpassa ? "lieto" : "neutro") : nullptr;
  const std::string& frase = d.battuta();
  const int volto = m ? m->w : 0, lato_y = 62, w = std::max(f_->medio.misura(frase), 120) + volto + 26;
  const int x = 12 - static_cast<int>((1 - satura(da / 0.18) * satura((3.8 - da) / 0.18)) * (w + 14)), y = 122;
  vetro(t, x, y, w, lato_y);
  if (m) { m->disegna(t, x + 3, y + 3, (m->h - (lato_y - 6)) / 3, lato_y - 6); t.cornice(x + 2, y + 2, volto + 2, lato_y - 4, tinta(GRIGIO, 6)); }
  const int tx = x + volto + 14;
  f_->piccolo.disegna(t, tx, y + 10, d.stile().nome, tinta(ARANCIO, 12));
  f_->medio.disegna(t, tx, y + 28, frase, bianco, Allinea::sinistra, nero);
  for (int i = 0; i < 9; ++i) { const double h = 2 + 5 * std::fabs(std::sin(tempo_ * 9 + i * 1.7) * std::sin(tempo_ * 5.3 + i)); t.rettangolo(tx + i * 5, y + 54 - static_cast<int>(h), 3, static_cast<int>(h), tinta(VERDE, da < 3 ? 11 : 5)); }
}

void Regia::vicinanza(Tela& t) const {
  const Veicolo &a = gara_->auto_, &b = duello_->lui.auto_;
  if (gara_->fase != Fase::corsa) return;
  const Vec3 r = a.q.antiruota(b.pos - a.pos);
  // accanto o appena dietro: dal posto di guida non si vede
  if (r.z > 2.2 || r.z < -9 || std::fabs(r.x) > 6 || std::fabs(r.y) > 3 || (r.z < -4.8 && std::fabs(r.x) < 1.1)) return;
  const int s = r.x > 0 ? 1 : -1, x = s > 0 ? LARGO - 34 : 34, y = 250;
  const float l = static_cast<float>(13 - limita((std::fabs(r.z) - 1) * 0.9, 0, 6));
  for (int k = 0; k < 2; ++k) {
    const double px = x - s * k * 13.0;
    t.poligono({{px + s * 15.0, y + 0.0}, {px - s * 1.0, y - 21.0}, {px - s * 9.0, y - 21.0}, {px + s * 6.0, y + 0.0}, {px - s * 9.0, y + 21.0}, {px - s * 1.0, y + 21.0}}, tinta(GRIGIO, 0));
    t.poligono({{px + s * 13.0, y + 0.0}, {px - s * 2.0, y - 19.0}, {px - s * 7.0, y - 19.0}, {px + s * 8.0, y + 0.0}, {px - s * 7.0, y + 19.0}, {px - s * 2.0, y + 19.0}}, tinta(ARANCIO, static_cast<int>(l) - k * 3));
  }
}

void Regia::verdetto(Tela& t) const {
  const Duello& d = *duello_;
  const std::uint8_t bianco = tinta(GRIGIO, 15), nero = tinta(GRIGIO, 0), grigio = tinta(GRIGIO, 11);
  const Esito e = d.esito();
  const int cx = LARGO / 2, x = cx - 270, y = 96, w = 540, h = 268;
  vetro(t, x, y, w, h);
  const char* titolo = campionato && !posto_bene ? "TRAGUARDO" : e == Esito::vinta ? "HAI VINTO" : e == Esito::persa ? "HAI PERSO" : e == Esito::pari ? "PARI AL CENTESIMO" : "TRAGUARDO";
  f_->titolo.disegna(t, cx, y + 14, titolo, tinta(campionato && !posto_bene ? ARANCIO : e == Esito::vinta ? VERDE : e == Esito::persa ? ROSSO : ARANCIO, 12), Allinea::centro, nero);
  const Immagine* m = album_ ? album_->piccolo(d.stile().id, e == Esito::vinta ? "cupo" : e == Esito::persa ? "lieto" : "neutro") : nullptr;
  int tx = x + 24;
  if (m) { m->disegna(t, x + 22, y + 58); t.cornice(x + 21, y + 57, m->w + 2, m->h + 2, tinta(GRIGIO, 7)); tx = x + m->w + 42; }
  const int dx = x + w - 24;
  const auto riga = [&](int yy, const std::string& chi, const Gara& g, bool arrivato, bool primo) {
    f_->grande.disegna(t, tx, yy, chi, primo ? tinta(ARANCIO, 12) : bianco, Allinea::sinistra, nero);
    f_->titolo.disegna(t, dx, yy - 5, tempo_testo(arrivato ? g.tempo_finale : g.tempo), primo ? tinta(ARANCIO, 12) : arrivato ? bianco : grigio, Allinea::destra, nero);
    char b[160];
    std::snprintf(b, sizeof b, "%s   massima %.0f km/h   rimesse %d", g.auto_.scheda().breve.c_str(), g.velocita_massima, g.rimesse);
    std::string rotta;
    if (!g.auto_.danni.intatta()) rotta = "   danni " + std::to_string(static_cast<int>(std::lround((1 - 0.5 * (g.auto_.danni.carrozzeria() + g.auto_.danni.meccanica())) * 100))) + "%";
    f_->piccolo.disegna(t, tx, yy + 22, arrivato ? b + rotta : "ancora in pista, " + std::to_string(static_cast<int>(100 * satura(g.avanzamento()))) + "%", grigio);
  };
  riga(y + 62, "Tu", *gara_, true, e == Esito::vinta);
  riga(y + 106, d.stile().nome, d.lui, d.lui.fase == Fase::arrivo, e == Esito::persa);
  char b[200];
  if (d.lui.fase == Fase::arrivo) {
    std::snprintf(b, sizeof b, "distacco %.2f s   contatti %d   sorpassi %d a %d", std::fabs(d.distacco()), d.contatti, d.sorpassi_miei, d.sorpassi_suoi);
    for (char* c = b; *c; ++c) if (*c == '.') *c = ',';
    f_->medio.disegna(t, tx, y + 154, b, bianco);
  }
  if (e != Esito::in_corso) f_->medio.disegna(t, tx, y + 176, "\"" + d.stile().battuta(e == Esito::vinta ? "perde" : "vince", static_cast<unsigned>(d.detti)) + "\"", tinta(ROSA, 13));
  std::string sotto = bilancio;
  if (!assetto.empty()) sotto += (sotto.empty() ? "" : "     ") + ("assetto " + assetto);
  if (migliore > 0) sotto += (sotto.empty() ? "" : "     ") + (gara_->tempo_finale <= migliore + 1e-9 ? std::string("nuovo miglior tempo") : "migliore " + tempo_testo(migliore));
  f_->medio.disegna(t, cx, y + 212, sotto, gara_->tempo_finale <= migliore + 1e-9 ? tinta(VERDE, 12) : grigio, Allinea::centro);
  f_->medio.disegna(t, cx, y + 240, scritte.conferma + (campionato ? ": ordine d'arrivo     " : ": rivincita     ") + (rivedibile ? scritte.rivedi + ": rivedi     " : "") + scritte.danni + ": danni" + (campionato ? "" : "     " + scritte.indietro + ": menu"), grigio, Allinea::centro);
}

}  // namespace grafica

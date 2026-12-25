#include "nucleo/duello.hpp"

#include <algorithm>
#include <cmath>

namespace nucleo {
namespace {
constexpr double TRATTO = 10;                      // m fra due rilevamenti del tempo
constexpr double SCIA = 0.24;                      // parte della velocità di chi precede che l'aria conserva appena dietro il paraurti
constexpr double LAMIERA = 0.28;                   // attrito fra due carrozzerie
constexpr double RIMBALZO = 0.14;

struct Cassa { Vec3 c, asse[3]; double h[3]; };     // la scocca fino alla cintura: è lì che due auto si toccano
Cassa cassa(const Veicolo& v) {
  const auto& d = v.scheda().dim;
  const double basso = d.luce - v.altezza_baricentro(), alto = basso + (d.altezza - d.luce) * 0.66;
  // il baricentro non è a metà dell'auto: il centro della scocca sta sul centro del passo
  const double avanti = -d.passo * (v.scheda().massa.anteriore - 0.5);
  Cassa k;
  k.c = v.pos + v.q.ruota({0, (basso + alto) / 2, avanti});
  k.asse[0] = v.destra(); k.asse[1] = v.alto(); k.asse[2] = v.avanti();
  k.h[0] = d.larghezza / 2; k.h[1] = (alto - basso) / 2; k.h[2] = d.lunghezza / 2;
  return k;
}
double raggio_su(const Cassa& k, const Vec3& n) { return k.h[0] * std::fabs(dot(k.asse[0], n)) + k.h[1] * std::fabs(dot(k.asse[1], n)) + k.h[2] * std::fabs(dot(k.asse[2], n)); }
}  // namespace

bool incrocio(const Veicolo& va, const Veicolo& vb, Incrocio& e) {
  const double lontano = (va.scheda().dim.lunghezza + vb.scheda().dim.lunghezza) / 2 + 2;
  const Vec3 fra = va.pos - vb.pos;
  if (dot(fra, fra) > lontano * lontano) return false;
  const Cassa a = cassa(va), b = cassa(vb);
  const Vec3 d = a.c - b.c;
  double meglio = 1e9;
  Vec3 n;
  const auto prova = [&](Vec3 asse, double penalita) {        // falso se questo asse le separa
    const double l = norma(asse);
    if (l < 1e-6) return true;
    asse = asse / l;
    const double x = dot(d, asse), fondo = raggio_su(a, asse) + raggio_su(b, asse) - std::fabs(x);
    if (fondo <= 0) return false;
    if (fondo * penalita < meglio) { meglio = fondo * penalita; n = asse * segno(x); e.fondo = fondo; }
    return true;
  };
  for (int i = 0; i < 3; ++i) if (!prova(a.asse[i], 1) || !prova(b.asse[i], 1)) return false;
  for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) if (!prova(cross(a.asse[i], b.asse[j]), 1.15)) return false;     // gli spigoli solo se convengono davvero
  e.normale = n;
  // il punto: la media degli spigoli di ciascuna che stanno dentro l'altra; due fiancate parallele danno così il centro del tratto comune
  Vec3 somma;
  int quanti = 0;
  const auto dentro = [&](const Cassa& x, const Cassa& y) {
    for (int s = 0; s < 8; ++s) {
      const Vec3 p = x.c + x.asse[0] * (s & 1 ? x.h[0] : -x.h[0]) + x.asse[1] * (s & 2 ? x.h[1] : -x.h[1]) + x.asse[2] * (s & 4 ? x.h[2] : -x.h[2]);
      const Vec3 r = p - y.c;
      bool in = true;
      for (int k = 0; k < 3; ++k) in &= std::fabs(dot(r, y.asse[k])) <= y.h[k] + 0.03;
      if (in) { somma += p; ++quanti; }
    }
  };
  dentro(a, b); dentro(b, a);
  if (quanti) e.punto = somma / quanti;
  else {                                           // spigolo contro spigolo: a metà fra i due punti più sporgenti
    const auto sporge = [](const Cassa& k, const Vec3& v) { Vec3 p = k.c; for (int i = 0; i < 3; ++i) { const double x = dot(k.asse[i], v); if (std::fabs(x) > 1e-3) p += k.asse[i] * (x > 0 ? k.h[i] : -k.h[i]); } return p; };
    e.punto = (sporge(a, -n) + sporge(b, n)) * 0.5;
  }
  return true;
}

const char* nome(Momento m) {
  static const char* N[] = {"via", "sorpassa", "superato", "contatto", "incidente", "vince", "perde"};
  return N[static_cast<size_t>(m) % 7];
}

static Regole da_duello(Regole r) { r.aspetta = false; return r; }

Duello::Duello(const Pista& p, const Percorso& via, const Scheda& mia, const Scheda& sua, const Stile& stile, unsigned seme, Regole r)
    : io(p, via, mia, da_duello(r)), lui(p, via, sua, da_duello(r)), via_(&via), stile_(std::make_shared<const Stile>(stile)) {
  io.posto = -2.7;
  lui.posto = 2.7;
  ricomincia(seme);
}

void Duello::ricomincia(unsigned seme) {
  if (!via_->via.empty()) pilota_.emplace(*via_, lui.auto_.scheda(), *stile_, seme, lui.meteo());
  io.ricomincia();
  lui.ricomincia();
  miei_.assign(static_cast<size_t>(via_->lunghezza / TRATTO) + 6, -1.0);
  suoi_ = miei_;
  contatti = sorpassi_miei = sorpassi_suoi = 0;
  urto = {};
  distacco_ = scia_mia_ = fermo_ = meglio_ = bloccato_ = gia_avanti_ = 0;
  dal_contatto_ = 9;
  noto_ = chiuso_ = partito_ = false;
  prima_ = Fase::semaforo;
  seme_ = seme;
  ora = 0; detti = 0; detto_a = -1e9;
  sosta_mia_ = sosta_sua_ = 0; tappo_io_ = tappo_lui_ = false;
  suoi_c_ = {};
}

void Duello::dice(Momento m, double pausa) {
  if (ora - detto_a < pausa) return;
  detto = m; detto_a = ora; ++detti;
}

Vicino Duello::visto_da(const Gara& chi, const Gara& altro) const {
  Vicino r;
  if (via_->via.empty()) return r;
  const auto& q = via_->via[altro.indice];
  const size_t n = via_->via.size();
  double d = static_cast<double>(altro.indice) - static_cast<double>(chi.indice);
  if (d > static_cast<double>(n) / 2) d -= static_cast<double>(n);
  if (d < -static_cast<double>(n) / 2) d += static_cast<double>(n);
  const Vec3 da_qui = altro.auto_.pos - chi.auto_.pos;
  if (non_conta(altro)) return r;
  // su un'altra strada, sopra o sotto, non è un vicino
  if (std::fabs(d) * PASSO_VIA < 40 && std::fabs(dot(da_qui, chi.auto_.alto())) > 4) return r;
  r.presente = true;
  r.avanti = std::fabs(d) < 12 ? dot(da_qui, chi.auto_.avanti()) : d * PASSO_VIA;
  r.lato = dot(altro.auto_.pos - q.c, q.d);
  r.velocita = dot(altro.auto_.vel, q.v);
  r.lunghezza = altro.auto_.scheda().dim.lunghezza;
  r.larghezza = altro.auto_.scheda().dim.larghezza;
  return r;
}

// La scia: dietro a un'auto l'aria si muove con lei, sempre meno con la distanza e di lato. Vale anche per la portanza: chi segue frena e curva peggio.
double Duello::scia(const Veicolo& a, Veicolo& b) const {
  b.aria = {};
  const double va = norma(a.vel);
  if (va < 8) return 0;
  const Vec3 dir = a.vel / va, r = b.pos - a.pos;
  const double dietro = -dot(r, dir) - (a.scheda().dim.lunghezza + b.scheda().dim.lunghezza) / 2;
  if (dietro < -0.5 || dietro > 70) return 0;
  const Vec3 fuori = r + dir * -dot(r, dir);
  const double largo = 0.9 + 0.035 * std::max(0.0, dietro), l = norma(fuori) / largo;
  const double k = std::exp(-std::max(0.0, dietro) / 16) * std::exp(-l * l * 0.5) * std::sqrt(a.scheda().aero.cx * a.scheda().aero.area / 0.70);
  b.aria = a.vel * (SCIA * std::min(1.2, k));
  return std::min(1.0, k);
}

// Un'auto ferma in un tubo o in un giro della morte non si può evitare: relitto o sosta voluta, lì non conta.
// Altrimenti basterebbe fermarsi all'imbocco per far prendere all'altro una penalità dopo l'altra.
bool Duello::non_conta(const Gara& g) const {
  return (&g == &io ? tappo_io_ : tappo_lui_) || (g.fase == Fase::incidente && pilota_ && pilota_->stretta(g.indice));
}

void Duello::sosta(const Gara& g, const Gara& altra, double& da, bool& tappo) const {
  const bool ferma = g.fase == Fase::corsa && pilota_ && pilota_->stretta(g.indice) && norma(g.auto_.vel) < 2;
  da = ferma ? da + PASSO : 0;
  if (da > 1.5) tappo = true;
  // torna solida quando riparte, ma non mentre l'altra le sta passando attraverso
  else if (tappo && !ferma && norma(g.auto_.pos - altra.auto_.pos) > (g.auto_.scheda().dim.lunghezza + altra.auto_.scheda().dim.lunghezza) / 2 + 2) tappo = false;
}

void Duello::contatto() {
  dal_contatto_ += PASSO;
  if (non_conta(io) || non_conta(lui)) return;
  Incrocio e;
  if (!incrocio(io.auto_, lui.auto_, e)) return;
  Veicolo &a = io.auto_, &b = lui.auto_;
  const Vec3 ra = e.punto - a.pos, rb = e.punto - b.pos, vr = a.velocita_di(ra) - b.velocita_di(rb);
  const double vn = dot(vr, e.normale);
  if (vn < 0) {
    const double jn = -(1 + (vn < -1.5 ? RIMBALZO : 0.0)) * vn / (a.cedevolezza(ra, e.normale) + b.cedevolezza(rb, e.normale));
    Vec3 j = e.normale * jn;
    const Vec3 vt = vr - e.normale * vn;
    double striscio = 0;
    if (const double st = norma(vt); st > 1e-6) { const Vec3 t = vt / st; const double jt = std::min(LAMIERA * jn, st / (a.cedevolezza(ra, t) + b.cedevolezza(rb, t))); j -= t * jt; striscio = jt * st; }
    // l'energia che non torna indietro finisce in lamiera: di più in quella più tenera, come due molle in fila
    const double persa = 0.5 * vn * vn * (1 - (vn < -1.5 ? RIMBALZO * RIMBALZO : 0.0)) / (a.cedevolezza(ra, e.normale) + b.cedevolezza(rb, e.normale));
    const Vec3 na = a.q.antiruota(e.normale), nb = b.q.antiruota(-e.normale);
    const double ka = a.danni.rigidezza(a.dal_muso(ra), {na.x, na.y, -na.z}), kb = b.danni.rigidezza(b.dal_muso(rb), {nb.x, nb.y, -nb.z}), mia = kb / (ka + kb);
    a.colpisci(ra, j, persa * mia, striscio / 2);
    b.colpisci(rb, -j, persa * (1 - mia), striscio / 2);
    const double forza = jn / std::min(a.massa(), b.massa());
    if (forza > 0.25) {
      if (dal_contatto_ > 1.0) ++contatti;
      if (dal_contatto_ > 0.3 || forza > urto.forza) urto = {e.punto, forza, io.orologio()};
      dal_contatto_ = 0;
      if (forza > 0.8) dice(Momento::contatto, 7);
    }
  }
  // le lamiere non si attraversano: si allontanano in proporzione alle masse
  const double fuori = std::max(0.0, e.fondo - 0.01) * 0.12, qa = b.massa() / (a.massa() + b.massa());
  a.pos += e.normale * (fuori * qa);
  b.pos -= e.normale * (fuori * (1 - qa));
}

void Duello::segna(const Gara& g, std::vector<double>& t) const {
  const long k = static_cast<long>(g.percorsi / TRATTO);
  for (long i = std::min(k, static_cast<long>(t.size()) - 1); i >= 0 && t[static_cast<size_t>(i)] < 0; --i) t[static_cast<size_t>(i)] = g.orologio();
}

void Duello::passo(const Comandi& miei) {
  ora += PASSO;
  scia_mia_ = scia(lui.auto_, io.auto_);
  scia(io.auto_, lui.auto_);
  Comandi suoi;
  if (pilota_) {
    suoi = pilota_->guida(lui.auto_, lui.indice, visto_da(lui, io));
    if (lui.fase == Fase::semaforo || lui.orologio() < stile_->reazione) { suoi = {}; suoi.freno_mano = true; suoi.gas = lui.fase == Fase::semaforo ? 0.35 : 0.6; }
    if (lui.fase == Fase::arrivo) { suoi.gas = 0; suoi.freno = 0.3; }
  }
  suoi_c_ = suoi;
  io.passo(miei);
  lui.passo(suoi);
  sosta(io, lui, sosta_mia_, tappo_io_);
  sosta(lui, io, sosta_sua_, tappo_lui_);
  contatto();
  if (!partito_ && lui.fase == Fase::corsa) { partito_ = true; dice(Momento::via, 0); }
  if (lui.fase == Fase::incidente && prima_ == Fase::corsa) dice(Momento::incidente, 3);
  prima_ = lui.fase;
  if (lui.fase == Fase::semaforo || via_->via.empty()) return;

  // il rivale ha le regole del giocatore: chi si ferma o si perde torna in pista con la penalità
  if (std::fabs(lui.percorsi - meglio_) > 15) { meglio_ = lui.percorsi; bloccato_ = 0; } else if (lui.fase == Fase::corsa) bloccato_ += PASSO;
  fermo_ = lui.fase == Fase::incidente ? fermo_ + PASSO : 0;
  if (fermo_ > 1.6 || (lui.fase == Fase::corsa && (bloccato_ > 14 || pilota_->si_arrende()))) {
    lui.rimetti(&io.auto_.pos);
    pilota_->ripresa();
    fermo_ = bloccato_ = 0;
  }

  if (io.fase != Fase::arrivo) segna(io, miei_);
  if (lui.fase != Fase::arrivo) segna(lui, suoi_);
  // distacco: quando chi sta dietro passa dove l'altro è già passato si confrontano gli orologi, più le penalità
  if (io.fase == Fase::arrivo && lui.fase == Fase::arrivo) distacco_ = lui.tempo_finale - io.tempo_finale;
  else {
    const double comune = std::min(io.percorsi, lui.percorsi);
    const size_t k = static_cast<size_t>(std::max(0.0, comune) / TRATTO);
    if (comune > 30 && k < miei_.size()) {
      const double a = miei_[k], b = suoi_[k];
      if (a >= 0 && b >= 0) { distacco_ = b + lui.penalita - a - io.penalita; noto_ = true; }
    }
  }
  // sorpassi sul terreno
  const double avanti = io.percorsi - lui.percorsi, lontani = norma(io.auto_.pos - lui.auto_.pos);
  if (std::fabs(avanti) > 6 && lontani < 40) {
    const double chi = avanti > 0 ? 1 : -1;
    if (gia_avanti_ != 0 && chi != gia_avanti_ && io.fase != Fase::arrivo && lui.fase != Fase::arrivo) { ++(chi > 0 ? sorpassi_miei : sorpassi_suoi); dice(chi > 0 ? Momento::superato : Momento::sorpassa, 6); }
    gia_avanti_ = chi;
  } else if (lontani >= 40) gia_avanti_ = avanti > 0 ? 1 : -1;
  if (!chiuso_ && io.fase == Fase::arrivo && esito() != Esito::in_corso) { chiuso_ = true; dice(esito() == Esito::persa ? Momento::vince : Momento::perde, 0); }
}

Esito Duello::esito() const {
  const bool a = io.fase == Fase::arrivo, b = lui.fase == Fase::arrivo;
  if (a && b) return io.tempo_finale < lui.tempo_finale - 0.005 ? Esito::vinta : io.tempo_finale > lui.tempo_finale + 0.005 ? Esito::persa : Esito::pari;
  if (a && lui.tempo > io.tempo_finale) return Esito::vinta;
  if (b && io.tempo > lui.tempo_finale) return Esito::persa;
  return Esito::in_corso;
}

unsigned long long Duello::impronta() const {
  Impronta h;
  io.auto_.impronta(h);
  lui.auto_.impronta(h);
  h.aggiungi(io.tempo); h.aggiungi(lui.tempo); h.aggiungi(static_cast<double>(contatti));
  return h.valore();
}

}  // namespace nucleo

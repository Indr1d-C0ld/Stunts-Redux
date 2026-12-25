#include "gioco_schermo_campionato.hpp"

#include <algorithm>
#include <cmath>
#include <random>

#include "cornici.hpp"
#include "grafica/regia.hpp"
#include "grafica/trame.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;
using comandi::Fonte;

namespace {
constexpr int RIGHE = 7;                           // campionati in vista
std::uint8_t metallo(int posto) { return posto == 1 ? tinta(ARANCIO, 13) : posto == 2 ? tinta(GRIGIO, 13) : posto == 3 ? tinta(ARANCIO, 9) : SPENTO; }
std::string ordinale(int n) { return std::to_string(n) + "º"; }
std::string distacco(double s) { return s >= 60 ? "+" + tempo_testo(s) : "+" + virgola(s, 2) + " s"; }
const Rampa DI_CHE[] = {ARANCIO, GRIGIO, GRIGIO, BLU, BLU, BLU, VETRO, BLU, VETRO, ARANCIO};
}  // namespace

Medaglia trofeo_di(int posto) { Medaglia m; m.forma = "scudo"; m.trama = "raggi"; m.smalto = posto == 1 ? ROSSO : posto == 2 ? BLU : posto == 3 ? VERDE : GRIGIO; m.grado = posto == 1 ? 2 : posto == 2 ? 1 : 0; return m; }

void disegna_volto(Tela& t, const Album& album, Icone& ic, const std::string& p, int x, int y, int alta, const char* aria) {
  if (const Immagine* m = p.empty() ? nullptr : album.piccolo(p, aria)) { t.rettangolo(x, y, m->w, std::min(alta, m->h), NERO); m->disegna(t, x, y, std::max(0, (m->h - alta) / 3), std::min(alta, m->h)); return; }
  t.sfuma(x, y, 72, alta, p.empty() ? ARANCIO : GRIGIO, 6, 2);      // chi gioca non ha un volto: ha il casco
  Medaglia nuda; nuda.forma = "quadrato"; nuda.trama = "punti"; nuda.smalto = GRIGIO; nuda.grado = 0;
  // l'oggetto da solo: ciò che non cambia cambiando lo smalto dietro
  static std::vector<std::uint8_t> casco;
  if (casco.empty()) {
    const auto a = ic.icona("casco:rosso", nuda, 48).p;
    Medaglia altra = nuda; altra.smalto = BLU;
    const auto& b = ic.icona("casco:rosso", altra, 48).p;
    casco = a;
    for (size_t i = 0; i < casco.size(); ++i) if (a[i] != b[i] || i % 48 < 9 || i % 48 > 38 || i / 48 < 9 || i / 48 > 38) casco[i] = Icone::VUOTO;
  }
  const int k = alta >= 60 ? 2 : 1;
  for (int j = 0; j < 48 * k; ++j) for (int i = 0; i < 48 * k; ++i) if (const auto c = casco[static_cast<size_t>(j / k * 48 + i / k)]; c != Icone::VUOTO) if (const int yy = y + (alta - 48 * k) / 2 + j, xx = x + 36 - 24 * k + i; yy >= y && yy < y + alta && xx >= x && xx < x + 72) t.pixel(xx, yy, p.empty() ? c : tinta(GRIGIO, c & 15));
}

void disegna_pianta(Tela& t, const Anteprima& a, int mx, int my, int lato, double tempo) {
  t.rettangolo(mx - 2, my - 2, lato + 4, lato + 4, tinta(GRIGIO, 5));
  if (a.terreni.size() < static_cast<size_t>(LATO * LATO)) return;
  for (int j = 0; j < lato; ++j) for (int i = 0; i < lato; ++i) {
    const int te = a.terreni[static_cast<size_t>((LATO - 1 - j * LATO / lato) * LATO + i * LATO / lato)];
    t.pixel(mx + i, my + j, tono(te >= 1 && te <= 5 ? BLU : VERDE, te == 0 ? 4.2f : te <= 5 ? 5.0f : te == 6 ? 7.0f : 5.8f, mx + i, my + j));
  }
  const auto pt = [&](size_t i) { return std::pair{mx + a.via[i].first * static_cast<float>(lato), my + static_cast<float>(lato) - a.via[i].second * static_cast<float>(lato)}; };
  for (const int s : {3, 1}) for (size_t i = 0; i < a.via.size(); ++i) t.rettangolo(static_cast<int>(pt(i).first) - s / 2, static_cast<int>(pt(i).second) - s / 2, s, s, s == 3 ? NERO : BIANCO);
  if (a.via.empty()) return;
  const auto k = static_cast<size_t>(tempo * 60) % a.via.size();
  t.disco(pt(0).first, pt(0).second, 3.4, NERO); t.disco(pt(0).first, pt(0).second, 2.4, tinta(VERDE, 12));
  t.disco(pt(k).first, pt(k).second, 3.4, NERO); t.disco(pt(k).first, pt(k).second, 2.4, tinta(ROSSO, 12));
}

// ---- ciò che si sa del gioco ---------------------------------------------------------------------------------------
int SchermoCampionato::pista(const std::string& n) const { for (size_t i = 0; i < m_.piste->size(); ++i) if (maiuscole((*m_.piste)[i].nome) == maiuscole(n)) return static_cast<int>(i); return -1; }
int SchermoCampionato::auto_(const std::string& id) const { for (size_t i = 0; i < m_.garage->size(); ++i) if ((*m_.garage)[i].id == id) return static_cast<int>(i); return -1; }
std::string SchermoCampionato::nome_pilota(const std::string& id) const { if (id.empty()) return "Tu"; for (const auto& p : *m_.piloti) if (p.id == id) return p.nome; return id; }
std::string SchermoCampionato::breve(const std::string& id) const { const int i = auto_(id); return i < 0 ? id : (*m_.garage)[static_cast<size_t>(i)].breve; }
std::vector<std::string> SchermoCampionato::piloti_iscritti() const { std::vector<std::string> v; for (const auto& p : *m_.piloti) if (v.size() < 11) v.push_back(p.id); return v; }
std::string SchermoCampionato::difetto(const Campionato& c) const {
  for (const auto& t : c.tappe) { if (pista(t.pista) < 0) return c.mio || !c.origine.empty() ? "manca la pista " + t.pista : "vuole le piste originali del 1990"; if (!t.auto_.empty() && auto_(t.auto_) < 0) return "manca l'auto " + t.auto_; }
  if (!c.auto_.empty() && std::none_of(c.auto_.begin(), c.auto_.end(), [&](const std::string& a) { return auto_(a) >= 0; })) return "manca l'auto " + c.auto_.front();
  return "";
}
std::string SchermoCampionato::detto_auto(const Campionato& c) const {
  if (c.auto_.empty()) return "qualunque";
  std::string s;
  for (size_t i = 0; i < c.auto_.size() && i < 6; ++i) s += (i ? ", " : "") + breve(c.auto_[i]);
  return s;
}

void SchermoCampionato::apri() { vai(Foglio::elenco); aspetta_ = premia_ = false; for (size_t i = 0; i < c_.tutti().size(); ++i) if (c_.tutti()[i].chiave == chiave_) scelto_ = i; scelto_ = std::min(scelto_, c_.tutti().size()); if (!c_.guaio().empty()) di(c_.guaio(), 8); }
void SchermoCampionato::attesa(const std::string& k) { chiave_ = k; aspetta_ = true; vai(Foglio::arrivo); }
void SchermoCampionato::apri_stagione(const std::string& k, bool arrivata) {
  const Stagione* s = c_.stagione(k);
  if (!s) { apri(); return; }
  if (chiave_ != k || arrivata) accanto_ = -1;
  chiave_ = k; aspetta_ = premia_ = false;
  if (s->finita()) { ultima_ = *s; premia_ = true; }      // resta da vedere anche quando sarà nell'albo
  vai(arrivata && !s->fatte.empty() ? Foglio::arrivo : Foglio::stagione);
}
std::string SchermoCampionato::accanto() const {
  const Stagione* s = const_cast<Campionati&>(c_).stagione(chiave_);
  if (!s || accanto_ == 0) return "";
  if (accanto_ > 0 && static_cast<size_t>(accanto_) <= s->piloti.size()) return s->piloti[static_cast<size_t>(accanto_ - 1)];
  return s->diretto();
}

// ---- i comandi -----------------------------------------------------------------------------------------------------
SchermoCampionato::Esito SchermoCampionato::passo(const Tasti& t, double dt) {
  tempo_ += dt; da_ += dt; detto_t_ = std::max(0.0, detto_t_ - dt);
  for (size_t i = 0; i < m_.piste->size(); ++i) {   // le piante che servono, una per quadro
    const Stagione* s = c_.stagione(chiave_);
    const Campionato* c = foglio_ == Foglio::tavolo ? &b_ : foglio_ == Foglio::elenco ? (scelto_ < c_.tutti().size() ? &c_.tutti()[scelto_] : nullptr) : s ? &s->c : nullptr;
    if (!c) break;
    bool fatta = false;
    for (const auto& q : c->tappe) if (const int k = pista(q.pista); k >= 0 && !m_.pronta(static_cast<size_t>(k))) { m_.anteprima(static_cast<size_t>(k)); fatta = true; break; }
    (void)fatta; break;
  }
  if (t.su || t.giu || t.sinistra || t.destra) sicuro_ = 0;
  switch (foglio_) {
    case Foglio::elenco: {
      const size_t n = c_.tutti().size() + 1;
      if (t.su) scelto_ = (scelto_ + n - 1) % n;
      if (t.giu) scelto_ = (scelto_ + 1) % n;
      const Campionato* c = scelto_ < c_.tutti().size() ? &c_.tutti()[scelto_] : nullptr;
      if (t.battuto("A") || t.colpo(Fonte::nord)) { albo_ = 0; vai(Foglio::albo); break; }
      if (c && (t.battuto("E") || t.colpo(Fonte::ovest))) {      // se ne fa uno proprio a partire da questo
        b_ = *c;
        if (!c->mio) { b_.chiave.clear(); b_.titolo = c->titolo + " bis"; if (b_.titolo.size() > 40) b_.titolo = "Mio campionato"; b_.origine.clear(); b_.motto.clear(); }
        riga_ = 0; vai(Foglio::tavolo); break;
      }
      if (c && c->mio && t.battuto("Delete")) { if (sicuro_ != 3) { sicuro_ = 3; di("ancora Canc: il campionato va nel cestino"); } else { c_.togli_mio(c->chiave); scelto_ = std::min(scelto_, c_.tutti().size()); sicuro_ = 0; di("è nel cestino, in campionati/cestino"); } break; }
      if (t.conferma) {
        if (!c) { b_ = Campionato{}; b_.titolo = "Mio campionato"; b_.motto = ""; b_.icona = "trofeo"; b_.tappe.clear(); for (size_t i = 0; i < 6; ++i) nuova_tappa(i); riga_ = 0; vai(Foglio::tavolo); break; }
        if (const std::string d = difetto(*c); !d.empty()) { di(d); break; }
        chiave_ = c->chiave;
        if (c_.stagione(chiave_)) apri_stagione(chiave_);
        else { quale_auto_ = 0; vai(Foglio::iscrizione); }
      } else if (t.indietro) return Esito::esci;
      break;
    }
    case Foglio::iscrizione: {
      const int i = c_.trova(chiave_);
      if (i < 0) { apri(); break; }
      const Campionato& c = c_.tutti()[static_cast<size_t>(i)];
      std::vector<size_t> v;
      for (size_t k = 0; k < m_.garage->size(); ++k) if (c.ammessa((*m_.garage)[k].id)) v.push_back(k);
      if (v.empty()) { apri(); break; }
      if (t.sinistra) quale_auto_ = (quale_auto_ + v.size() - 1) % v.size();
      if (t.destra) quale_auto_ = (quale_auto_ + 1) % v.size();
      quale_auto_ = std::min(quale_auto_, v.size() - 1);
      if (t.conferma) { c_.iscrivi(m_.iscrivi(c, (*m_.garage)[v[quale_auto_]].id)); m_.conta("campionati/iscritti", 1); apri_stagione(chiave_); }
      else if (t.indietro) vai(Foglio::elenco);
      break;
    }
    case Foglio::stagione: {
      Stagione* s = c_.stagione(chiave_);
      if (!s) { apri(); break; }
      const int n = static_cast<int>(s->piloti.size()) + 2;      // il più vicino, nessuno, e i piloti
      if (t.sinistra) accanto_ = (accanto_ + 1 + n - 1) % n - 1;
      if (t.destra) accanto_ = (accanto_ + 1 + 1) % n - 1;
      if (t.conferma) {
        const std::string d = difetto(s->c);
        if (d.empty() && s->si_parte()) return Esito::corri;
        if (sicuro_ != 1) { sicuro_ = 1; di((d.empty() ? std::string("non restano ripartenze") : d) + ": ancora " + "conferma e la tappa è persa", 6); break; }
        sicuro_ = 0;
        return Esito::ritiro;
      }
      if (t.battuto("P") || t.colpo(Fonte::nord)) return Esito::prova;
      if ((t.battuto("A") || t.colpo(Fonte::ovest)) && s->c.assetto) return Esito::assetto;
      if (t.battuto("R")) { if (sicuro_ != 1) { sicuro_ = 1; di("ancora R: tappa lasciata, zero punti"); } else { sicuro_ = 0; return Esito::ritiro; } }
      if (t.battuto("Delete")) { if (sicuro_ != 2) { sicuro_ = 2; di("ancora Canc: la stagione finisce qui e non va nell'albo"); } else { c_.lascia(chiave_); apri(); di("stagione abbandonata"); } }
      else if (t.indietro) apri();
      break;
    }
    case Foglio::arrivo:
      if (aspetta_) break;                         // gli altri stanno ancora arrivando
      if (t.conferma || t.indietro) { if (da_ < 1.8 && t.conferma) da_ = 9; else if (premia_) vai(Foglio::finale); else vai(Foglio::stagione); }
      break;
    case Foglio::finale: if (t.conferma || t.indietro) { if (da_ < 1.5) da_ = 9; else apri(); } break;
    case Foglio::albo: {
      const size_t n = c_.albo().size();
      if (n && t.su) albo_ = albo_ ? albo_ - 1 : 0;
      if (n && t.giu) albo_ = std::min(albo_ + 1, n - 1);
      if (t.indietro || t.conferma) vai(Foglio::elenco);
      break;
    }
    case Foglio::tavolo: return passo_tavolo(t);
  }
  return Esito::resta;
}

// ---- il tavolo -----------------------------------------------------------------------------------------------------
namespace {
enum Riga { R_TITOLO, R_AUTO, R_RIVALI, R_ASSETTO, R_RIPARTENZE, R_PUNTI, R_PULITA, R_LIVELLO, R_PRIME };
struct Gruppo { const char* nome; std::vector<std::string> a; };
const std::vector<Gruppo>& gruppi() { static const std::vector<Gruppo> G = {{"tutte", {}}, {"gran turismo", {"COUN", "FGTO", "PC04", "ANSX", "VETT"}}, {"trazione integrale", {"AUDI", "LANC", "LM02"}}, {"da corsa", {"P962", "JAGU", "PMIN"}}}; return G; }
struct Punteggio { const char* nome; std::vector<int> p; };
const std::vector<Punteggio>& punteggi() { static const std::vector<Punteggio> P = {{"classico", {10, 7, 5, 4, 3, 2, 1}}, {"anni ottanta", {9, 6, 4, 3, 2, 1, 0}}, {"moderno", {25, 18, 15, 12, 10, 8, 6}}, {"fitto", {7, 6, 5, 4, 3, 2, 1}}, {"tutto al primo", {1, 0, 0, 0, 0, 0, 0}}}; return P; }
unsigned dado() { static std::mt19937 g{std::random_device{}()}; return static_cast<unsigned>(g()); }
}  // namespace

void SchermoCampionato::nuova_tappa(size_t dove) {
  if (b_.tappe.size() >= Campionato::MASSIMO || m_.piste->empty()) return;
  Tappa t;
  for (int k = 0; k < 40; ++k) {                   // una che ancora non c'è, se si può
    t.pista = (*m_.piste)[dado() % m_.piste->size()].nome;
    if (std::none_of(b_.tappe.begin(), b_.tappe.end(), [&](const Tappa& q) { return q.pista == t.pista; })) break;
  }
  b_.tappe.insert(b_.tappe.begin() + static_cast<std::ptrdiff_t>(std::min(dove, b_.tappe.size())), t);
}

SchermoCampionato::Esito SchermoCampionato::passo_tavolo(const Tasti& t) {
  if (scrive_) {
    const auto togli = [&] { auto& s = b_.titolo; while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back(); if (!s.empty()) s.pop_back(); };
    if (!t.testo.empty()) { if (intatto_) b_.titolo.clear(); intatto_ = false; if (b_.titolo.size() + t.testo.size() <= 40) b_.titolo += t.testo; }
    if (t.battuto("Backspace")) { if (intatto_) b_.titolo.clear(); else togli(); intatto_ = false; }
    if (t.conferma || t.indietro) { scrive_ = false; if (s_.scrittura) s_.scrittura(false); while (!b_.titolo.empty() && b_.titolo.back() == ' ') b_.titolo.pop_back(); if (b_.titolo.empty()) b_.titolo = "Mio campionato"; }
    return Esito::resta;
  }
  const size_t n = R_PRIME + b_.tappe.size();
  if (t.su) riga_ = (riga_ + n - 1) % n;
  if (t.giu) riga_ = (riga_ + 1) % n;
  riga_ = std::min(riga_, n - 1);
  const int v = t.destra ? 1 : t.sinistra ? -1 : 0;
  const auto gira = [&](int x, int q) { return ((x + v) % q + q) % q; };
  if (v && riga_ < R_PRIME) switch (riga_) {
    case R_AUTO: {                                 // i gruppi, poi un'auto sola
      const auto& g = gruppi();
      const int quanti = static_cast<int>(g.size() + m_.garage->size());
      int q = 0;
      for (size_t i = 0; i < g.size(); ++i) if (g[i].a == b_.auto_) q = static_cast<int>(i);
      if (b_.auto_.size() == 1) if (const int i = auto_(b_.auto_[0]); i >= 0) q = static_cast<int>(g.size()) + i;
      q = gira(q, quanti);
      b_.auto_ = static_cast<size_t>(q) < g.size() ? g[static_cast<size_t>(q)].a : std::vector<std::string>{(*m_.garage)[static_cast<size_t>(q) - g.size()].id};
      if (!b_.uguali) { b_.uguali = true; b_.sue.clear(); }
      break;
    }
    case R_RIVALI:
      if (b_.uguali || v > 0) {                    // si estrae un'auto per ciascuno, fra quelle ammesse
        std::vector<std::string> a = b_.auto_;
        if (a.empty()) for (const auto& s : *m_.garage) a.push_back(s.id);
        std::vector<std::string> mazzo;
        b_.uguali = false; b_.sue.clear();
        for (const auto& p : piloti_iscritti()) { if (mazzo.empty()) mazzo = a; const size_t k = dado() % mazzo.size(); b_.sue[p] = mazzo[k]; mazzo.erase(mazzo.begin() + static_cast<std::ptrdiff_t>(k)); }
      } else { b_.uguali = true; b_.sue.clear(); }
      break;
    case R_ASSETTO: b_.assetto = !b_.assetto; break;
    case R_RIPARTENZE: b_.ripartenze = gira(b_.ripartenze + 1, 11) - 1; break;
    case R_PUNTI: { int q = 0; for (size_t i = 0; i < punteggi().size(); ++i) if (punteggi()[i].p == b_.punti) q = static_cast<int>(i); b_.punti = punteggi()[static_cast<size_t>(gira(q, static_cast<int>(punteggi().size())))].p; break; }
    case R_PULITA: b_.pulita = gira(std::min(b_.pulita, 5), 6); break;
    case R_LIVELLO: b_.livello = gira(b_.livello - 1, 6) + 1; break;
    default: break;
  }
  if (riga_ >= R_PRIME) {
    const size_t k = riga_ - R_PRIME;
    Tappa& q = b_.tappe[k];
    const auto scenario = [&] { const int i = pista(q.pista); return i < 0 ? 0 : m_.anteprima(static_cast<size_t>(i)).scenario; };
    if (v) { const int m = static_cast<int>(m_.piste->size()), i = std::max(0, pista(q.pista)); q.pista = (*m_.piste)[static_cast<size_t>(gira(i, m))].nome; if (!q.meteo.possibile(scenario())) q.meteo.che = Meteo::Che::sereno; }
    if (t.battuto("C") || t.colpo(Fonte::ovest)) {      // dopo l'ultimo viene la sorpresa, poi si ricomincia
      const int sc = scenario();
      if (q.sorpresa) { q.sorpresa = false; q.meteo.che = Meteo::Che::sereno; }
      else { int m = static_cast<int>(q.meteo.che); do ++m; while (m < Meteo::QUANTI && !Meteo{static_cast<Meteo::Che>(m), {}}.possibile(sc)); if (m >= Meteo::QUANTI) { q.sorpresa = true; q.meteo = {}; } else q.meteo.che = static_cast<Meteo::Che>(m); }
    }
    if ((t.battuto("O") || t.colpo(Fonte::rb)) && !q.sorpresa) q.meteo.ora = static_cast<Meteo::Ora>((static_cast<int>(q.meteo.ora) + 1) % Meteo::ORE);
    if (t.battuto("V")) { const int i = q.auto_.empty() ? -1 : auto_(q.auto_); q.auto_ = i + 1 < static_cast<int>(m_.garage->size()) ? (*m_.garage)[static_cast<size_t>(i + 1)].id : ""; }
    if (t.battuto("PageUp") && k > 0) { std::swap(b_.tappe[k], b_.tappe[k - 1]); --riga_; }
    if (t.battuto("PageDown") && k + 1 < b_.tappe.size()) { std::swap(b_.tappe[k], b_.tappe[k + 1]); ++riga_; }
    if ((t.battuto("Delete") || t.colpo(Fonte::lb)) && b_.tappe.size() > 1) { b_.tappe.erase(b_.tappe.begin() + static_cast<std::ptrdiff_t>(k)); riga_ = std::min(riga_, R_PRIME + b_.tappe.size() - 1); return Esito::resta; }
  }
  if (t.battuto("N") || t.battuto("Insert") || t.colpo(Fonte::nord)) { const size_t dove = riga_ >= R_PRIME ? riga_ - R_PRIME + 1 : b_.tappe.size(); if (b_.tappe.size() < Campionato::MASSIMO) { nuova_tappa(dove); riga_ = R_PRIME + dove; } else di("sono già sessanta tappe"); }
  if (t.battuto("R")) { const size_t q = b_.tappe.size(); b_.tappe.clear(); for (size_t i = 0; i < q; ++i) nuova_tappa(i); di("calendario nuovo"); }
  if (t.conferma && riga_ == R_TITOLO) { scrive_ = intatto_ = true; if (s_.scrittura) s_.scrittura(true); }
  else if (t.conferma || t.battuto("S")) {
    try { const bool nuovo = b_.chiave.empty(); chiave_ = c_.salva_mio(b_); if (nuovo) m_.conta("campionati/creati", 1); apri(); di(c_.scrivibile() ? "salvato in campionati/miei: il file si può mandare a un amico" : "pronto"); }
    catch (const std::exception& e) { di(e.what(), 8); }
  } else if (t.indietro) { if (sicuro_ != 4) { sicuro_ = 4; di("ancora indietro: si esce senza salvare"); } else apri(); }
  return Esito::resta;
}

// ---- disegno -------------------------------------------------------------------------------------------------------
void SchermoCampionato::piede(Tela& t, const std::string& s) {
  f_.piccolo.disegna(t, LARGO / 2, 516, s, CHIARO, Allinea::centro);
  if (detto_t_ > 0 && !detto_.empty()) { const int w = f_.medio.misura(detto_) + 32; lastra(t, LARGO / 2 - w / 2, 484, w, 26); f_.medio.disegna(t, LARGO / 2, 492, detto_, ORO, Allinea::centro, NERO); }
}

void SchermoCampionato::disegna(Tela& t, const Scritte& sc) {
  t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.6, 0.8);
  switch (foglio_) {
    case Foglio::elenco: disegna_elenco(t, sc); break;
    case Foglio::iscrizione: disegna_iscrizione(t, sc); break;
    case Foglio::stagione: disegna_stagione(t, sc); break;
    case Foglio::arrivo: disegna_arrivo(t, sc); break;
    case Foglio::finale: disegna_finale(t, sc); break;
    case Foglio::albo: disegna_albo(t, sc); break;
    case Foglio::tavolo: disegna_tavolo(t, sc); break;
  }
}

// una riga per tappa: numero, pista, quanto è lunga, che tempo fa; a destra il proprio piazzamento
void SchermoCampionato::calendario(Tela& t, const Campionato& c, const Stagione* s, int x, int y, int w, int righe, int da, int scelta) {
  const int n = static_cast<int>(c.tappe.size());
  da = std::clamp(da, 0, std::max(0, n - righe));
  for (int k = da; k < std::min(n, da + righe); ++k) {
    const Tappa& q = c.tappe[static_cast<size_t>(k)];
    const int yy = y + (k - da) * 18, i = pista(q.pista);
    const bool fatta = s && static_cast<size_t>(k) < s->tappa(), ora = s && static_cast<size_t>(k) == s->tappa();
    if (ora) t.rettangolo(x - 6, yy - 3, w + 12, 17, tinta(ARANCIO, 5));
    if (k == scelta) t.rettangolo(x - 6, yy - 3, w + 12, 17, tinta(ARANCIO, 5));
    const std::uint8_t col = ora || k == scelta ? BIANCO : fatta ? SPENTO : CHIARO;
    f_.medio.disegna(t, x + 18, yy, std::to_string(k + 1), ora ? BIANCO : SPENTO, Allinea::destra);
    f_.medio.disegna(t, x + 28, yy, (i < 0 ? q.pista : (*m_.piste)[static_cast<size_t>(i)].titolo).substr(0, 18), i < 0 ? tinta(ROSSO, 11) : col);
    if (i >= 0 && m_.pronta(static_cast<size_t>(i))) f_.piccolo.disegna(t, x + 190, yy + 2, virgola(m_.anteprima(static_cast<size_t>(i)).lunghezza / 1000, 1) + " km", ora || k == scelta ? BIANCO : SPENTO, Allinea::destra);
    std::string che = q.sorpresa && !fatta && !ora ? "a sorpresa" : q.meteo.che == Meteo::Che::sereno ? "" : nome(q.meteo.che);
    if (q.meteo.ora != Meteo::Ora::solita && !(q.sorpresa && !fatta && !ora)) che += (che.empty() ? "" : ", ") + std::string(nome(q.meteo.ora));
    f_.piccolo.disegna(t, x + 200, yy + 2, che, ora || k == scelta ? BIANCO : tinta(q.sorpresa ? ARANCIO : DI_CHE[static_cast<size_t>(q.meteo.che)], 12));
    if (!q.auto_.empty()) f_.piccolo.disegna(t, x + w - 34, yy + 2, breve(q.auto_), ora ? BIANCO : ORO, Allinea::destra);
    if (fatta) for (const auto& r : s->fatte[static_cast<size_t>(k)]) if (r.pilota.empty()) f_.medio.disegna(t, x + w, yy, r.tempo > 0 ? ordinale(r.posto) : "rit.", r.tempo > 0 ? metallo(r.posto) : tinta(ROSSO, 11), Allinea::destra);
  }
  if (da > 0) t.poligono({{x + w / 2 - 5.0, y - 6.0}, {x + w / 2 + 5.0, y - 6.0}, {x + w / 2 + 0.0, y - 11.0}}, ORO);
  if (da + righe < n) t.poligono({{x + w / 2 - 5.0, y + righe * 18 + 0.0}, {x + w / 2 + 5.0, y + righe * 18 + 0.0}, {x + w / 2 + 0.0, y + righe * 18 + 5.0}}, ORO);
}

void SchermoCampionato::disegna_elenco(Tela& t, const Scritte& sc) {
  f_.titolo.disegna(t, 32, 20, "CAMPIONATI", ORO, Allinea::sinistra, NERO);
  const auto& tutti = c_.tutti();
  const int n = static_cast<int>(tutti.size()) + 1, da = std::clamp(static_cast<int>(scelto_) - RIGHE / 2, 0, std::max(0, n - RIGHE));
  lastra(t, 24, 62, 330, RIGHE * 60 + 8);
  if (da > 0) t.poligono({{184, 60}, {194, 60}, {189, 55}}, ORO);
  if (da + RIGHE < n) t.poligono({{184, 492}, {194, 492}, {189, 497}}, ORO);
  for (int k = da; k < std::min(n, da + RIGHE); ++k) {
    const bool q = static_cast<size_t>(k) == scelto_;
    const int y = 66 + (k - da) * 60;
    if (q) t.rettangolo(30, y, 320, 58, tinta(ARANCIO, 5));
    if (k == n - 1) {
      t.anello(62, y + 29, 17, 20, q ? BIANCO : SPENTO); t.rettangolo(53, y + 28, 19, 3, q ? BIANCO : SPENTO); t.rettangolo(61, y + 20, 3, 19, q ? BIANCO : SPENTO);
      f_.grande.disegna(t, 96, y + 13, "Costruiscine uno", q ? BIANCO : CHIARO, Allinea::sinistra, NERO);
      f_.piccolo.disegna(t, 96, y + 36, "piste, tempo, auto e regole come vuoi", q ? CHIARO : SPENTO);
      continue;
    }
    const Campionato& c = tutti[static_cast<size_t>(k)];
    const int meglio = c_.migliore(c.chiave);
    if (m_.icone->difetto(c.icona).empty()) Icone::disegna(t, 38, y + 5, m_.icone->icona(c.icona, trofeo_di(meglio ? meglio : 9), 48), meglio && meglio <= 3 ? 1 : 0);
    f_.medio.disegna(t, 96, y + 8, c.titolo, q ? BIANCO : c.mio ? tinta(VERDE, 12) : !c.origine.empty() ? tinta(ARANCIO, 12) : CHIARO, Allinea::sinistra, NERO);
    f_.piccolo.disegna(t, 96, y + 26, std::to_string(c.tappe.size()) + (c.tappe.size() == 1 ? " tappa" : " tappe"), q ? CHIARO : SPENTO);
    for (int i = 0; i < 6; ++i) t.rettangolo(170 + i * 8, y + 27, 6, 7, i < c.livello ? tinta(ROSSO, q ? 12 : 10) : tinta(GRIGIO, 3));
    if (const Stagione* s = c_.stagione(c.chiave)) f_.piccolo.disegna(t, 96, y + 41, "in corso: tappa " + std::to_string(std::min(s->tappa() + 1, s->c.tappe.size())) + " di " + std::to_string(s->c.tappe.size()) + ", sei " + ordinale(s->io().posto), ORO);
    else if (meglio) f_.piccolo.disegna(t, 96, y + 41, c_.vinti(c.chiave) == 1 ? std::string("vinto una volta") : c_.vinti(c.chiave) ? "vinto " + std::to_string(c_.vinti(c.chiave)) + " volte" : "miglior piazzamento " + ordinale(meglio), metallo(meglio));
  }
  const int x = 372;
  lastra(t, x, 62, 564, 428);
  if (scelto_ >= tutti.size()) {
    insegna(t, f_.titolo, x + 282, 120, "FALLO TU", 3, ARANCIO);
    a_capo(t, f_.medio, x + 60, 232, "Quante tappe vuoi, fino a sessanta, su qualunque pista: anche quelle che hai costruito tu. Per ogni tappa scegli l'ora, il tempo e se vuoi l'auto. Poi il punteggio, le ripartenze e chi guida che cosa.", 444, CHIARO, 18);
    a_capo(t, f_.medio, x + 60, 330, "Resta un file di testo in campionati/miei: si può mandare a un amico. Chi lo riceve lo mette nella stessa cartella e corre le stesse gare.", 444, SPENTO, 18);
    piede(t, "su e giù: campionato     " + sc.conferma + ": comincia     A: albo d'oro     " + sc.indietro + ": indietro");
    return;
  }
  const Campionato& c = tutti[scelto_];
  const int meglio = c_.migliore(c.chiave);
  f_.titolo.disegna(t, x + 18, 74, maiuscole(c.titolo), ORO, Allinea::sinistra, NERO);
  const int yy = a_capo(t, f_.medio, x + 18, 108, c.motto.empty() ? (c.mio ? "Costruito da te." : "") : c.motto, 410, CHIARO, 17);
  if (m_.icone->difetto(c.icona).empty()) Icone::disegna(t, x + 450, 78, m_.icone->icona(c.icona, trofeo_di(meglio && meglio <= 3 ? meglio : 1), 96), 1);
  int y = std::max(yy + 8, 178);
  const auto riga = [&](const char* k, const std::string& v) { f_.piccolo.disegna(t, x + 18, y, k, SPENTO); f_.piccolo.disegna(t, x + 104, y, v, BIANCO); y += 14; };
  riga("auto", detto_auto(c));
  riga("i rivali", c.uguali ? "la stessa auto, di serie" : "ognuno la sua");
  riga("assetto", c.assetto ? "libero" : "tutti di serie");
  riga("ripartenze", c.ripartenze < 0 ? std::string("quante ne vuoi") : c.ripartenze == 0 ? std::string("nessuna: si parte una volta sola") : c.ripartenze == 1 ? std::string("una in tutto") : std::to_string(c.ripartenze) + " in tutto");
  { std::string p; for (size_t i = 0; i < c.punti.size() && i < 7; ++i) p += (i ? " " : "") + std::to_string(c.punti[i]); riga("punti", p); if (c.pulita) riga("corsa pulita", "+" + std::to_string(c.pulita)); }
  const Stagione* s = c_.stagione(c.chiave);
  y = std::max(y + 12, 280);
  f_.medio.disegna(t, x + 18, y, "CALENDARIO", ORO, Allinea::sinistra, NERO);
  const int righe = (482 - y - 22) / 18;
  // un calendario lungo scorre da sé
  const int troppe = std::max(0, static_cast<int>(c.tappe.size()) - righe), giro = troppe ? static_cast<int>(std::fmod(tempo_ * 0.8, troppe + 6.0)) - 3 : 0;
  calendario(t, c, s, x + 18, y + 22, 350, righe, s ? static_cast<int>(s->tappa()) - righe / 2 : giro);
  if (const int i = pista(c.tappe[static_cast<size_t>(tempo_ / 2.5) % c.tappe.size()].pista); i >= 0 && m_.pronta(static_cast<size_t>(i))) {      // le piante, una dopo l'altra
    const Anteprima& a = m_.anteprima(static_cast<size_t>(i));
    disegna_pianta(t, a, x + 392, 302, 150, tempo_);
    f_.medio.disegna(t, x + 467, 460, (*m_.piste)[static_cast<size_t>(i)].titolo, BIANCO, Allinea::centro);
    f_.piccolo.disegna(t, x + 467, 475, nome_scenario(a.scenario), SPENTO, Allinea::centro);
  }
  const std::string d = difetto(c);
  if (!d.empty()) f_.medio.disegna(t, x + 546, y, d, tinta(ROSSO, 12), Allinea::destra);
  piede(t, "su e giù: campionato     " + sc.conferma + (s ? ": continua" : ": iscriviti") + "     " + (sc.pad ? "Y" : "A") + ": albo d'oro     " + (sc.pad ? "X" : "E") + (c.mio ? ": modifica     Canc: cestino" : ": fanne uno tuo") + "     " + sc.indietro + ": indietro");
}

void SchermoCampionato::disegna_iscrizione(Tela& t, const Scritte& sc) {
  const int k = c_.trova(chiave_);
  if (k < 0) return;
  const Campionato& c = c_.tutti()[static_cast<size_t>(k)];
  std::vector<size_t> v;
  for (size_t i = 0; i < m_.garage->size(); ++i) if (c.ammessa((*m_.garage)[i].id)) v.push_back(i);
  if (v.empty()) return;
  const size_t q = v[std::min(quale_auto_, v.size() - 1)];
  const Scheda& s = (*m_.garage)[q];
  m_.mostra(t, q, 24, 62, 540, 300);
  t.cornice(23, 61, 542, 302, tinta(GRIGIO, 6));
  f_.titolo.disegna(t, 32, 20, "ISCRIZIONE", ORO, Allinea::sinistra, NERO);
  f_.medio.disegna(t, LARGO - 32, 28, c.titolo, CHIARO, Allinea::destra);
  lastra(t, 24, 372, 540, 118);
  f_.titolo.disegna(t, 40, 382, maiuscole(s.breve), ORO, Allinea::sinistra, NERO);
  f_.medio.disegna(t, 40, 414, s.nome + ", " + std::to_string(s.anno), BIANCO);
  const double cv = s.potenza_massima() / 735.5;
  f_.medio.disegna(t, 40, 436, std::to_string(static_cast<int>(cv + 0.5)) + " CV, " + std::to_string(static_cast<int>(s.massa.totale + 0.5)) + " kg, 0–100 in " + virgola(s.attese.zero_cento, 1) + " s, " + std::to_string(static_cast<int>(s.attese.velocita_massima)) + " km/h", CHIARO);
  f_.piccolo.disegna(t, 40, 460, m_.regolata(q) ? (c.assetto ? "corre col tuo assetto; si può cambiare fra una tappa e l'altra" : "qui si corre di serie: il tuo assetto resta in officina") : c.assetto ? "di serie; si può regolare fra una tappa e l'altra" : "tutti di serie", m_.regolata(q) && c.assetto ? ORO : SPENTO);
  if (v.size() > 1) { t.poligono({{34, 212}, {46, 204}, {46, 220}}, ORO); t.poligono({{554, 212}, {542, 204}, {542, 220}}, ORO); f_.piccolo.disegna(t, 548, 462, std::to_string(std::min(quale_auto_, v.size() - 1) + 1) + " di " + std::to_string(v.size()), SPENTO, Allinea::destra); }
  lastra(t, 580, 62, 356, 428);
  f_.medio.disegna(t, 598, 74, "CHI C'È", ORO, Allinea::sinistra, NERO);
  int y = 98;
  const auto p = piloti_iscritti();
  const int alta = std::min(54, 376 / std::max<int>(1, static_cast<int>(p.size()) + 1));
  Stagione finta; finta.c = c; finta.auto_ = s.id;
  for (size_t i = 0; i <= p.size(); ++i) {
    const std::string chi = i == 0 ? "" : p[i - 1];
    disegna_volto(t, *m_.album, *m_.icone, chi, 596, y, alta - 4);
    f_.medio.disegna(t, 682, y + alta / 2 - 14, nome_pilota(chi), chi.empty() ? ORO : BIANCO, Allinea::sinistra, NERO);
    f_.piccolo.disegna(t, 682, y + alta / 2 + 3, chi.empty() ? s.breve : c.tappe[0].auto_.empty() ? breve(finta.sua_auto(0, chi)) : std::string("l'auto della tappa"), CHIARO);
    y += alta;
  }
  piede(t, (v.size() > 1 ? "sinistra e destra: auto     " : "") + sc.conferma + ": iscriviti     " + sc.indietro + ": indietro");
}

void SchermoCampionato::disegna_stagione(Tela& t, const Scritte& sc) {
  const Stagione* s = c_.stagione(chiave_);
  if (!s) return;
  f_.titolo.disegna(t, 32, 20, maiuscole(s->c.titolo), ORO, Allinea::sinistra, NERO);
  f_.medio.disegna(t, LARGO - 32, 28, s->fatte.empty() ? std::string("si comincia") : s->finita() ? std::string("finita") : "tappa " + std::to_string(s->tappa() + 1) + " di " + std::to_string(s->c.tappe.size()), CHIARO, Allinea::destra);
  // la classifica
  lastra(t, 24, 62, 440, 296);
  const auto cl = s->classifica();
  const int alta = std::min(37, 266 / static_cast<int>(cl.size()));
  f_.piccolo.disegna(t, 352, 68, "vinte", SPENTO, Allinea::destra); f_.piccolo.disegna(t, 398, 68, "podi", SPENTO, Allinea::destra); f_.piccolo.disegna(t, 450, 68, "punti", SPENTO, Allinea::destra);
  for (size_t i = 0; i < cl.size(); ++i) {
    const auto& p = cl[i];
    const int y = 82 + static_cast<int>(i) * alta;
    if (p.pilota.empty()) t.rettangolo(30, y - 1, 430, alta - 1, tinta(ARANCIO, 4));
    f_.grande.disegna(t, 58, y + alta / 2 - 9, std::to_string(p.posto), metallo(p.posto), Allinea::destra, NERO);
    if (p.prima && p.prima != p.posto) { const bool su = p.posto < p.prima; const double m = y + alta / 2.0 - 1; t.poligono({{64, m + (su ? 3 : -3)}, {72, m + (su ? 3 : -3)}, {68, m - (su ? 4 : -4)}}, tinta(su ? VERDE : ROSSO, 11)); }
    disegna_volto(t, *m_.album, *m_.icone, p.pilota, 80, y, alta - 3);
    f_.medio.disegna(t, 164, y + alta / 2 - 13, nome_pilota(p.pilota), p.pilota.empty() ? ORO : BIANCO, Allinea::sinistra, NERO);
    f_.piccolo.disegna(t, 164, y + alta / 2 + 3, s->finita() ? "" : breve(p.pilota.empty() ? s->mia_auto(s->tappa()) : s->sua_auto(s->tappa(), p.pilota)), p.pilota.empty() ? CHIARO : SPENTO);
    f_.medio.disegna(t, 352, y + alta / 2 - 8, std::to_string(p.vittorie), p.vittorie ? BIANCO : SPENTO, Allinea::destra);
    f_.medio.disegna(t, 398, y + alta / 2 - 8, std::to_string(p.podi), p.podi ? BIANCO : SPENTO, Allinea::destra);
    f_.grande.disegna(t, 450, y + alta / 2 - 10, std::to_string(p.punti), BIANCO, Allinea::destra, NERO);
  }
  // il calendario
  lastra(t, 480, 62, 456, 296);
  f_.medio.disegna(t, 498, 72, "CALENDARIO", ORO, Allinea::sinistra, NERO);
  calendario(t, s->c, s, 498, 98, 420, 14, static_cast<int>(s->tappa()) - 6);
  // la prossima
  lastra(t, 24, 366, 912, 126);
  if (s->finita()) { f_.grande.disegna(t, LARGO / 2, 420, "la stagione è finita", ORO, Allinea::centro, NERO); piede(t, sc.indietro + ": indietro"); return; }
  const Tappa& q = s->prossima();
  const int i = pista(q.pista);
  if (i >= 0 && m_.pronta(static_cast<size_t>(i))) disegna_pianta(t, m_.anteprima(static_cast<size_t>(i)), 38, 376, 106, tempo_);
  f_.piccolo.disegna(t, 164, 376, "TAPPA " + std::to_string(s->tappa() + 1) + " DI " + std::to_string(s->c.tappe.size()), SPENTO);
  f_.titolo.disegna(t, 164, 390, i < 0 ? q.pista : (*m_.piste)[static_cast<size_t>(i)].titolo, BIANCO, Allinea::sinistra, NERO);
  if (i >= 0 && m_.pronta(static_cast<size_t>(i))) {
    const Anteprima& a = m_.anteprima(static_cast<size_t>(i));
    std::string d = virgola(a.lunghezza / 1000, 1) + " km";
    if (a.salti) d += ", " + std::to_string(a.salti) + (a.salti == 1 ? " salto" : " salti");
    if (a.giri) d += ", " + std::to_string(a.giri) + (a.giri == 1 ? " giro della morte" : " giri della morte");
    f_.medio.disegna(t, 164, 422, d, CHIARO);
    f_.medio.disegna(t, 164, 440, std::string(nome_scenario(a.scenario)) + ", " + nome(q.meteo.che) + (q.meteo.ora == Meteo::Ora::solita ? std::string() : std::string(", ") + nome(q.meteo.ora)), q.meteo.asciutto() ? CHIARO : tinta(VETRO, 13));
  }
  f_.medio.disegna(t, 164, 464, "la tua auto: " + breve(s->mia_auto(s->tappa())), CHIARO);
  // chi si ha accanto
  const std::string chi = accanto();
  f_.piccolo.disegna(t, 500, 376, "IN PISTA CON TE", SPENTO);
  const int dopo = 584 + 8;
  if (chi.empty()) f_.grande.disegna(t, 500, 408, "nessuno: corrono tutti per conto loro", BIANCO, Allinea::sinistra, NERO);
  else {
    disegna_volto(t, *m_.album, *m_.icone, chi, 512, 390, 66);
    f_.grande.disegna(t, dopo, 396, nome_pilota(chi), BIANCO, Allinea::sinistra, NERO);
    f_.piccolo.disegna(t, dopo, 420, accanto_ < 0 ? (s->fatte.empty() ? "per cominciare" : "il più vicino in classifica") : "scelto da te", accanto_ < 0 ? CHIARO : ORO);
    f_.piccolo.disegna(t, dopo, 436, "gli altri corrono la stessa tappa mentre guidi", SPENTO);
  }
  t.poligono({{500, 422}, {507, 416}, {507, 428}}, ORO); t.poligono({{920, 422}, {913, 416}, {913, 428}}, ORO);
  const std::string rip = s->ripartenze < 0 ? "ripartenze libere" : s->ripartenze == 0 ? "nessuna ripartenza" : s->ripartenze == 1 ? "resta una ripartenza" : "restano " + std::to_string(s->ripartenze) + " ripartenze";
  f_.medio.disegna(t, 500, 468, s->partenze == 0 ? rip : s->si_parte() ? "già partito: costa una ripartenza (" + rip + ")" : "già partito, e non restano ripartenze", s->partenze == 0 ? CHIARO : tinta(ARANCIO, 12));
  piede(t, sc.conferma + ": corri     sinistra e destra: chi hai accanto     " + (sc.pad ? "Y" : "P") + ": prova la pista" + (s->c.assetto ? std::string("     ") + (sc.pad ? "X" : "A") + ": assetto" : std::string()) + (sc.pad ? "" : "     R: lascia la tappa     Canc: abbandona") + "     " + sc.indietro + ": indietro");
}

void SchermoCampionato::disegna_arrivo(Tela& t, const Scritte& sc) {
  if (aspetta_) {
    insegna(t, f_.titolo, LARGO / 2, 190, "ARRIVANO GLI ALTRI", 1, ARANCIO);
    for (int i = 0; i < 12; ++i) t.disco(LARGO / 2 - 66 + i * 12, 306, 3.4, tinta(ARANCIO, static_cast<int>(tempo_ * 12) % 12 == i ? 13 : 4));
    f_.medio.disegna(t, LARGO / 2, 326, "ognuno sta finendo la sua corsa", SPENTO, Allinea::centro);
    return;
  }
  const Stagione* v = premia_ ? &ultima_ : c_.stagione(chiave_);
  if (!v || v->fatte.empty()) return;
  const Stagione& s = *v;
  const size_t k = s.fatte.size() - 1;
  const auto& r = s.fatte[k];
  const int i = pista(s.c.tappe[k].pista);
  const std::string dove = i < 0 ? s.c.tappe[k].pista : (*m_.piste)[static_cast<size_t>(i)].titolo;
  f_.titolo.disegna(t, 32, 20, "ORDINE D'ARRIVO", ORO, Allinea::sinistra, NERO);
  f_.medio.disegna(t, LARGO - 32, 28, dove + ", tappa " + std::to_string(k + 1) + " di " + std::to_string(s.c.tappe.size()), CHIARO, Allinea::destra);
  lastra(t, 24, 62, 560, 428);
  const int n = static_cast<int>(r.size()), alta = std::min(58, 416 / std::max(1, n));
  for (int j = 0; j < n; ++j) {                    // compaiono dall'ultimo al primo
    const double q = (da_ - 0.22 * (n - 1 - j)) / 0.25;
    if (q <= 0) continue;
    const auto& x = r[static_cast<size_t>(j)];
    const int y = 68 + j * alta, dx = 30 + static_cast<int>((1 - std::min(1.0, q)) * 40), cy = y + alta / 2;
    if (x.pilota.empty()) t.rettangolo(30, y, 550, alta - 3, tinta(ARANCIO, 4));
    f_.titolo.disegna(t, dx + 34, cy - 13, x.tempo > 0 ? std::to_string(x.posto) : "–", x.tempo > 0 ? metallo(x.posto) : SPENTO, Allinea::destra, NERO);
    disegna_volto(t, *m_.album, *m_.icone, x.pilota, dx + 46, y + 2, alta - 7, x.tempo <= 0 ? "cupo" : x.posto <= 2 ? "lieto" : j == n - 1 ? "cupo" : "neutro");
    f_.medio.disegna(t, dx + 132, cy - 15, nome_pilota(x.pilota), x.pilota.empty() ? ORO : BIANCO, Allinea::sinistra, NERO);
    f_.piccolo.disegna(t, dx + 132, cy + 3, breve(x.auto_) + (x.tempo <= 0 ? "" : x.rimesse == 0 ? ", corsa pulita" : x.rimesse == 1 ? ", una rimessa" : ", " + std::to_string(x.rimesse) + " rimesse"), x.pulita() ? tinta(VERDE, 11) : SPENTO);
    f_.grande.disegna(t, dx + 420, cy - 10, x.tempo <= 0 ? std::string("ritirato") : j == 0 ? tempo_testo(x.tempo) : distacco(x.tempo - r[0].tempo), x.tempo <= 0 ? tinta(ROSSO, 11) : j == 0 ? BIANCO : CHIARO, Allinea::destra, NERO);
    f_.titolo.disegna(t, dx + 536, cy - 13, x.punti ? "+" + std::to_string(x.punti) : "0", x.punti ? tinta(VERDE, 12) : SPENTO, Allinea::destra, NERO);
  }
  // il giornale del giorno dopo
  std::map<std::string, std::string> nomi;
  for (const auto& p : s.piloti) nomi[p] = nome_pilota(p);
  const Giornale g = giornale(s, nomi, dove);
  const int x = 600, w = 336;
  t.sfuma(x, 62, w, 428, LEGNO, 14.4, 13.4);
  for (int y = 62; y < 490; ++y) for (int u = x; u < x + w; ++u) if (a_caso(u, y, 5) > 0.985f) t.pixel(u, y, tinta(LEGNO, 12));
  t.cornice(x, 62, w, 428, tinta(LEGNO, 9));
  const std::uint8_t inchiostro = tinta(GRIGIO, 1), grigio = tinta(GRIGIO, 5);
  f_.grande.disegna(t, x + w / 2, 74, "IL GIORNALE DELLO STUNTMAN", inchiostro, Allinea::centro);
  t.rettangolo(x + 14, 94, w - 28, 2, inchiostro); t.rettangolo(x + 14, 98, w - 28, 1, inchiostro);
  f_.piccolo.disegna(t, x + 16, 103, s.c.titolo, grigio); f_.piccolo.disegna(t, x + w - 16, 103, "tappa " + std::to_string(k + 1), grigio, Allinea::destra);
  t.rettangolo(x + 14, 114, w - 28, 1, grigio);
  int y = a_capo(t, f_.grande, x + 18, 124, g.titolo, w - 36, inchiostro, 20) + 6;
  if (!r.empty() && r[0].tempo > 0) {              // la foto del vincitore
    const int fy = y;
    t.rettangolo(x + 17, fy - 1, 76, 94, inchiostro);
    disegna_volto(t, *m_.album, *m_.icone, r[0].pilota, x + 19, fy + 1, 90, "lieto");
    f_.piccolo.disegna(t, x + 104, fy + 4, r[0].pilota.empty() ? "chi ha vinto: tu" : "chi ha vinto: " + nome_pilota(r[0].pilota), grigio);
    f_.grande.disegna(t, x + 104, fy + 20, tempo_testo(r[0].tempo), inchiostro);
    f_.piccolo.disegna(t, x + 104, fy + 42, breve(r[0].auto_), grigio);
    f_.piccolo.disegna(t, x + 104, fy + 56, std::string(nome(s.c.tappe[k].meteo.che)) + (s.c.tappe[k].meteo.ora == Meteo::Ora::solita ? std::string() : std::string(", ") + nome(s.c.tappe[k].meteo.ora)), grigio);
    y = fy + 104;
  }
  for (const auto& q : g.righe) y = a_capo(t, f_.medio, x + 18, y, q, w - 36, inchiostro, 16) + 6;
  // in fondo alla pagina, la classifica
  const auto cl = s.classifica();
  int cy = 478 - static_cast<int>(cl.size()) * 13;
  if (y < cy - 22) {
    t.rettangolo(x + 14, cy - 18, w - 28, 1, grigio);
    f_.piccolo.disegna(t, x + 18, cy - 12, "LA CLASSIFICA", grigio); f_.piccolo.disegna(t, x + w - 18, cy - 12, "punti", grigio, Allinea::destra);
    for (const auto& q : cl) {
      const std::uint8_t c = q.pilota.empty() ? tinta(ROSSO, 7) : inchiostro;
      f_.piccolo.disegna(t, x + 30, cy + 2, std::to_string(q.posto), c, Allinea::destra); f_.piccolo.disegna(t, x + 40, cy + 2, nome_pilota(q.pilota), c);
      if (q.prima && q.prima != q.posto) f_.piccolo.disegna(t, x + 200, cy + 2, q.posto < q.prima ? "sale" : "scende", grigio);
      f_.piccolo.disegna(t, x + w - 18, cy + 2, std::to_string(q.punti), c, Allinea::destra);
      cy += 13;
    }
  }
  piede(t, sc.conferma + (premia_ ? ": premiazione" : ": classifica"));
}

void SchermoCampionato::disegna_finale(Tela& t, const Scritte& sc) {
  const Stagione& s = ultima_;
  const auto cl = s.classifica();
  if (cl.empty()) return;
  const Posto io = s.io();
  const bool campione = io.posto == 1;
  t.sfuma(0, 0, LARGO, 540, campione ? ARANCIO : BLU, 3.2, 0.6);
  for (int k = 0; k < 9; ++k) {                    // riflettori
    const double a = -0.9 + k * 0.225 + std::sin(tempo_ * 0.35 + k) * 0.07, x0 = LARGO / 2 + a * 380;
    for (int j = 0; j < 420; j += 1) for (int i = -static_cast<int>(8 + j * 0.10); i <= 8 + j * 0.10; ++i) { const int x = static_cast<int>(x0 + a * j * 0.5) + i; if (x >= 0 && x < LARGO && ((x + j) & 1) == 0 && ((x ^ j) & 2) == 0) { auto& c = t.riga(j)[x]; c = static_cast<std::uint8_t>((c & 0xF0) | std::min(15, (c & 15) + 2)); } }
  }
  if (campione) for (int k = 0; k < 130; ++k) {    // coriandoli
    const double v = 40 + 50 * a_caso(k, 1, 3), y = std::fmod(a_caso(k, 2, 3) * 560 + tempo_ * v, 560.0), x = a_caso(k, 3, 3) * LARGO + std::sin(tempo_ * 2 + k) * 9;
    static constexpr Rampa C[] = {ROSSO, ARANCIO, VERDE, BLU, ROSA, GRIGIO};
    t.rettangolo(static_cast<int>(x), static_cast<int>(y), 3, 2 + (static_cast<int>(tempo_ * 6 + k) & 1) * 2, tinta(C[k % 6], 12));
  }
  insegna(t, f_.titolo, LARGO / 2, 24, campione ? "CAMPIONE" : io.posto <= 3 ? "SUL PODIO" : "FINE DEL CAMPIONATO", campione ? 3 : 2, campione ? ARANCIO : GRIGIO);
  f_.grande.disegna(t, LARGO / 2, campione ? 108 : 86, s.c.titolo, BIANCO, Allinea::centro, NERO);
  // il podio
  static constexpr int PX[] = {260, 140, 380}, PH[] = {150, 112, 84};
  for (size_t i = 0; i < 3 && i < cl.size(); ++i) {
    const double q = std::clamp((da_ - 0.5 * static_cast<double>(2 - i)) / 0.5, 0.0, 1.0);
    const int h = static_cast<int>(PH[i] * q), x = PX[i] - 58, y = 470 - h;
    t.sfuma(x, y, 116, h, GRIGIO, 11, 5); t.rettangolo(x, y, 116, 3, metallo(static_cast<int>(i) + 1)); t.cornice(x, y, 116, h, NERO);
    if (h > 40) f_.titolo.disegna(t, PX[i], y + 14, std::to_string(i + 1), metallo(static_cast<int>(i) + 1), Allinea::centro, NERO);
    if (q < 1) continue;
    t.rettangolo(PX[i] - 38, y - 98, 76, 96, metallo(static_cast<int>(i) + 1));
    disegna_volto(t, *m_.album, *m_.icone, cl[i].pilota, PX[i] - 36, y - 96, 92, "lieto");
    f_.medio.disegna(t, PX[i], y + 44, nome_pilota(cl[i].pilota), cl[i].pilota.empty() ? ORO : BIANCO, Allinea::centro, NERO);
    f_.piccolo.disegna(t, PX[i], y + 62, std::to_string(cl[i].punti) + " punti", BIANCO, Allinea::centro, NERO);
  }
  // il trofeo e i conti
  lastra(t, 500, 138, 430, 340);
  if (m_.icone->difetto(s.c.icona).empty()) {
    const auto& d = m_.icone->icona(s.c.icona, trofeo_di(io.posto), 96);
    Icone::disegna(t, 518, 156, d, io.posto <= 3 ? 1 : 0);
  }
  f_.titolo.disegna(t, 634, 160, ordinale(io.posto) + " su " + std::to_string(cl.size()), metallo(io.posto), Allinea::sinistra, NERO);
  f_.medio.disegna(t, 634, 196, campione ? "il trofeo d'oro è in bacheca" : io.posto == 2 ? "il trofeo d'argento è in bacheca" : io.posto == 3 ? "il trofeo di bronzo è in bacheca" : "niente trofeo, questa volta", CHIARO);
  f_.medio.disegna(t, 634, 216, breve(s.auto_), ORO);
  int y = 272;
  const auto riga = [&](const char* k, const std::string& v) { f_.medio.disegna(t, 520, y, k, SPENTO); f_.medio.disegna(t, 912, y, v, BIANCO, Allinea::destra); y += 20; };
  int pulite = 0; for (const auto& f : s.fatte) for (const auto& r : f) pulite += r.pilota.empty() && r.pulita();
  riga("punti", std::to_string(io.punti)); riga("vittorie", std::to_string(io.vittorie) + " su " + std::to_string(s.c.tappe.size())); riga("podi", std::to_string(io.podi)); riga("corse pulite", std::to_string(pulite)); riga("tempo totale", tempo_testo(io.tempo));
  y += 6;
  for (size_t i = 3; i < cl.size() && i < 7; ++i) { f_.piccolo.disegna(t, 520, y, ordinale(static_cast<int>(i) + 1) + "  " + nome_pilota(cl[i].pilota), cl[i].pilota.empty() ? ORO : CHIARO); f_.piccolo.disegna(t, 912, y, std::to_string(cl[i].punti), CHIARO, Allinea::destra); y += 14; }
  piede(t, sc.conferma + ": campionati");
}

void SchermoCampionato::disegna_albo(Tela& t, const Scritte& sc) {
  f_.titolo.disegna(t, 32, 20, "ALBO D'ORO", ORO, Allinea::sinistra, NERO);
  // la bacheca: un trofeo per campionato, quello del piazzamento migliore
  const int file = std::clamp((static_cast<int>(c_.tutti().size()) + 11) / 12, 1, 2), giu = 62 + file * 76 + 20;      // quante file di trofei
  lastra(t, 24, 62, 912, file * 76 + 10);
  int x = 64, y = 74;
  for (const auto& c : c_.tutti()) {
    if (x > 860) { x = 64; y += 76; if (y > 160) break; }
    const int m = c_.migliore(c.chiave);
    if (m_.icone->difetto(c.icona).empty()) Icone::disegna(t, x, y, m_.icone->icona(c.icona, trofeo_di(m ? m : 9), 48), m && m <= 3 ? 1 : 0);
    if (const int v = c_.vinti(c.chiave); v > 1) f_.piccolo.disegna(t, x + 24, y + 52, "×" + std::to_string(v), ORO, Allinea::centro);
    x += 72;
  }
  lastra(t, 24, giu, 912, 490 - giu);
  const auto& a = c_.albo();
  if (a.empty()) f_.grande.disegna(t, LARGO / 2, 350, "ancora nessun campionato finito", SPENTO, Allinea::centro);
  const int n = static_cast<int>(a.size()), vis = (490 - giu - 32) / 19, da = std::clamp(static_cast<int>(albo_) - vis / 2, 0, std::max(0, n - vis));
  static constexpr int X[] = {44, 160, 440, 620, 700, 780, 916};
  const char* T[] = {"iscrizione", "campionato", "auto", "posto", "punti", "vittorie", "rimesse"};
  if (n) for (int i = 0; i < 7; ++i) f_.piccolo.disegna(t, X[i], giu + 8, T[i], SPENTO, i >= 3 ? Allinea::destra : Allinea::sinistra);
  for (int k = da; k < std::min(n, da + vis); ++k) {
    const auto& q = a[static_cast<size_t>(n - 1 - k)];      // dal più recente
    const int yy = giu + 26 + (k - da) * 19;
    if (static_cast<size_t>(k) == albo_) t.rettangolo(30, yy - 3, 900, 18, tinta(ARANCIO, 5));
    f_.medio.disegna(t, X[0], yy, q.quando.substr(0, 10), CHIARO); f_.medio.disegna(t, X[1], yy, q.titolo.substr(0, 34), BIANCO); f_.medio.disegna(t, X[2], yy, breve(q.auto_), CHIARO);
    f_.medio.disegna(t, X[3], yy, ordinale(q.posto), metallo(q.posto), Allinea::destra); f_.medio.disegna(t, X[4], yy, std::to_string(q.punti), BIANCO, Allinea::destra);
    f_.medio.disegna(t, X[5], yy, std::to_string(q.vittorie) + "/" + std::to_string(q.tappe), CHIARO, Allinea::destra); f_.medio.disegna(t, X[6], yy, std::to_string(q.rimesse), CHIARO, Allinea::destra);
  }
  piede(t, "su e giù: scorri     " + sc.indietro + ": indietro");
}

void SchermoCampionato::disegna_tavolo(Tela& t, const Scritte& sc) {
  f_.titolo.disegna(t, 32, 20, b_.chiave.empty() ? "UN CAMPIONATO NUOVO" : "MODIFICA IL CAMPIONATO", ORO, Allinea::sinistra, NERO);
  lastra(t, 24, 62, 400, 428);
  int y = 76;
  const auto riga = [&](int k, const char* n, const std::string& v, bool scritto = false) {
    const bool q = riga_ == static_cast<size_t>(k);
    if (q) t.rettangolo(30, y - 5, 390, 34, tinta(ARANCIO, 5));
    f_.piccolo.disegna(t, 44, y - 2, n, q ? CHIARO : SPENTO);
    if (scritto) { const Testi::Fatto fatto; f_.medio.disegna(t, 44, y + 11, v, BIANCO); } else f_.medio.disegna(t, 44, y + 11, v, BIANCO);
    if (q && k != R_TITOLO) { t.poligono({{396, y + 12.0}, {404, y + 7.0}, {404, y + 17.0}}, ORO); t.poligono({{416, y + 12.0}, {408, y + 7.0}, {408, y + 17.0}}, ORO); }
    y += 42;
  };
  if (scrive_ && intatto_) t.rettangolo(42, 85, f_.medio.misura(b_.titolo) + 4, 14, tinta(BLU, 7));
  riga(R_TITOLO, "nome", b_.titolo + (scrive_ && std::fmod(tempo_, 0.9) < 0.5 ? "_" : ""), true);
  std::string g = detto_auto(b_);
  for (const auto& q : gruppi()) if (q.a == b_.auto_) g = q.nome;
  riga(R_AUTO, "auto ammesse", b_.auto_.size() == 1 ? "solo " + breve(b_.auto_[0]) : g);
  std::string r = "la stessa di chi gioca";
  if (!b_.uguali) { r.clear(); for (const auto& [p, a] : b_.sue) r += (r.empty() ? "" : "  ") + p + " " + a; }
  riga(R_RIVALI, "l'auto dei rivali", r);
  riga(R_ASSETTO, "assetto", b_.assetto ? "libero" : "tutti di serie");
  riga(R_RIPARTENZE, "ripartenze", b_.ripartenze < 0 ? std::string("quante si vuole") : std::to_string(b_.ripartenze));
  { std::string p = "su misura:"; for (const auto& q : punteggi()) if (q.p == b_.punti) p = std::string(q.nome) + ":"; for (size_t i = 0; i < b_.punti.size() && i < 7; ++i) p += " " + std::to_string(b_.punti[i]); riga(R_PUNTI, "punti", p); }
  riga(R_PULITA, "punti in più per una corsa pulita", std::to_string(b_.pulita));
  riga(R_LIVELLO, "difficoltà dichiarata", std::to_string(b_.livello) + " su 6");
  lastra(t, 440, 62, 496, 428);
  const int n = static_cast<int>(b_.tappe.size()), qui = riga_ >= R_PRIME ? static_cast<int>(riga_ - R_PRIME) : -1;
  double km = 0; bool tutte = true;
  for (const auto& q : b_.tappe) if (const int i = pista(q.pista); i >= 0 && m_.pronta(static_cast<size_t>(i))) km += m_.anteprima(static_cast<size_t>(i)).lunghezza / 1000; else tutte = false;
  f_.medio.disegna(t, 458, 72, "CALENDARIO", ORO, Allinea::sinistra, NERO);
  f_.piccolo.disegna(t, 920, 74, std::to_string(n) + (n == 1 ? " tappa" : " tappe") + (tutte ? ", " + virgola(km, 0) + " km" : ""), CHIARO, Allinea::destra);
  const int vis = qui >= 0 ? 14 : 21, da = std::clamp(qui - vis / 2, 0, std::max(0, n - vis));
  calendario(t, b_, nullptr, 458, 98, 462, vis, da, qui);
  if (qui >= 0) {
    const int i = pista(b_.tappe[static_cast<size_t>(qui)].pista);
    if (i >= 0 && m_.pronta(static_cast<size_t>(i))) {
      const Anteprima& a = m_.anteprima(static_cast<size_t>(i));
      disegna_pianta(t, a, 458, 368, 112, tempo_);
      f_.grande.disegna(t, 588, 368, (*m_.piste)[static_cast<size_t>(i)].titolo, BIANCO, Allinea::sinistra, NERO);
      f_.medio.disegna(t, 588, 390, std::string(nome_scenario(a.scenario)) + ", " + virgola(a.lunghezza / 1000, 1) + " km", CHIARO);
      f_.piccolo.disegna(t, 588, 410, "salti " + std::to_string(a.salti) + "   giri della morte " + std::to_string(a.giri) + "   avvitamenti " + std::to_string(a.viti), SPENTO);
      if (!a.difetto.empty()) f_.medio.disegna(t, 588, 426, "percorso aperto: qui non si può gareggiare", tinta(ROSSO, 12));
      f_.piccolo.disegna(t, 588, 446, (sc.pad ? "X: tempo     " + std::string("RB: ora") : std::string("C: tempo     O: ora     V: auto imposta")), CHIARO);
      f_.piccolo.disegna(t, 588, 462, sc.pad ? "LB: togli" : "PagSu e PagGiù: sposta     Canc: togli", CHIARO);
    }
  }
  piede(t, (sc.pad ? "Y" : "N") + std::string(": nuova tappa     ") + (sc.pad ? "" : "R: calendario a caso     ") + (riga_ == R_TITOLO ? sc.conferma + ": scrivi il nome     S: salva" : sc.conferma + ": salva") + "     " + sc.indietro + ": lascia perdere");
}

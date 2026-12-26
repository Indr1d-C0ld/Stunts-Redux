// La scuola vista dal gioco: si parte per una lezione, la si giudica mentre si guida, e alla fine il voto va nel quaderno.
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "cornici.hpp"
#include "gioco.hpp"
#include "gioco_schermo_scuola.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;

// ---- il quaderno ---------------------------------------------------------------------------------------------------
Quaderno::Quaderno(std::string file) : file_(std::move(file)) {
  std::ifstream f(file_);
  std::string riga;
  while (std::getline(f, riga)) {
    std::istringstream r(riga);
    std::string k; Voto v;
    if (r >> k >> v.medaglia >> v.misura >> v.volte && k.size() < 200 && v.medaglia >= -1 && v.medaglia < 4 && std::isfinite(v.misura) && v.misura >= 0 && v.volte >= 0) { std::getline(r >> std::ws, v.quando); v_[k] = v; }
  }
}
bool Quaderno::segna(const std::string& k, const Lezione& l, int m, double misura, const std::string& quando) {
  Voto& v = v_[k];
  const bool primato = m >= 0 && l.meglio(misura, v.misura);
  ++v.volte;
  if (primato) { v.misura = misura; v.quando = quando; }
  v.medaglia = std::max(v.medaglia, m);
  if (file_.empty()) return primato;
  const std::string prov = file_ + ".nuovo";
  { std::ofstream f(prov); f.precision(10); for (const auto& [c, q] : v_) f << c << ' ' << q.medaglia << ' ' << q.misura << ' ' << q.volte << ' ' << q.quando << '\n'; if (!f) return primato; }
  std::error_code e;
  std::filesystem::rename(prov, file_, e);
  return primato;
}

const std::vector<Patente>& patenti() {
  static const std::vector<Patente> P = {{"Passeggero", 0}, {"Foglio rosa", 0.08}, {"Patente", 0.25}, {"Acrobata", 0.5}, {"Controfigura", 0.7}, {"Istruttore", 0.88}, {"Maestro", 1}};
  return P;
}
size_t patente(int stelle, int tutte) {
  size_t g = 0;
  for (size_t i = 0; i < patenti().size(); ++i) if (tutte > 0 && stelle >= std::ceil(patenti()[i].quota * tutte - 1e-9)) g = i;
  return g;
}

// ---- la schermata --------------------------------------------------------------------------------------------------
// Con che nome si conserva il voto: la chiave, se lezione, auto, pista, avversario e giuria sono quelli del gioco.
std::string Gioco::chiave_lezione(const Lezione& l) const {
  std::string q;
  if (const auto i = di_serie_.find("scuola/" + l.chiave); i == di_serie_.end() || i->second != l.impronta()) q += l.impronta();
  for (const auto& s : garage_) if (s.id == l.auto_ || (!l.rivale.empty() && s.id == l.sua)) if (const std::string k = chiave_auto(s); k != s.id) q += k;
  if (!l.rivale.empty()) for (const auto& p : piloti_) if (p.id == l.rivale) if (const std::string k = chiave_pilota(p); k != p.id) q += k;
  if (const std::string f = Scuola::pista(strati_, l.pista); f.rfind(dati_ + "/", 0) != 0) { std::ifstream i(f, std::ios::binary); std::ostringstream o; o << i.rdbuf(); q += impronta_breve(o.str()); }
  if (l.misura == "spettacolo" || l.misura == "serie") q += listino_mod_;
  return q.empty() ? l.chiave : l.chiave + "~" + impronta_breve(q);
}

void Gioco::apri_scuola(const std::string& chiave) {
  if (!schermo_scuola_) schermo_scuola_ = std::make_unique<SchermoScuola>(f_, SchermoScuola::Mondo{&scuola_, &garage_, &piloti_,
    [this](const std::string& p) -> const Anteprima& { auto& a = piante_scuola_[p]; if (!a.pronta) { a = fai_anteprima(Scuola::pista(strati_, p), p); } return a; },
    [this](const Lezione& l) { return quaderno_.di(chiave_lezione(l)); },
    [this](const Lezione& l) -> std::string {
      if (Scuola::pista(strati_, l.pista).empty()) return "manca la pista " + l.pista;
      if (std::none_of(garage_.begin(), garage_.end(), [&](const Scheda& s) { return s.id == l.auto_; })) return "manca l'auto " + l.auto_;
      if (!l.sua.empty() && std::none_of(garage_.begin(), garage_.end(), [&](const Scheda& s) { return s.id == l.sua; })) return "manca l'auto " + l.sua;
      if (!l.rivale.empty() && std::none_of(piloti_.begin(), piloti_.end(), [&](const Stile& s) { return s.id == l.rivale; })) return "manca l'avversario " + l.rivale;
      return "";
    },
    [this](Tela& t, size_t i, int x, int y, int w, int h) { mostra(t, garage_[i], x, y, w, h); }});
  schermo_scuola_->apri(chiave);
  vai(Dove::scuola);
}

void Gioco::fai_lezione(const std::string& chiave, bool maestro) {
  const int i = scuola_.trova(chiave);
  if (i < 0) throw std::runtime_error("nessuna lezione di nome " + chiave);
  const Lezione& l = scuola_.lezioni()[static_cast<size_t>(i)];
  const std::string f = Scuola::pista(strati_, l.pista);
  if (f.empty()) throw std::runtime_error("manca la pista " + l.pista);
  Avvio a;
  a.trk = Archivio::apri(f).trk(); a.nome = l.titolo; a.auto_ = l.auto_; a.pilota = l.rivale; a.sua = l.sua; a.demo = maestro; a.meteo = l.meteo; a.di_serie = true;
  a.lezione = std::make_shared<const Lezione>(l);
  if (chiave_lezione(l) == l.chiave) registro_.conta(maestro ? "scuola/guardate" : "scuola/prove");      // le lezioni di una mod non fanno carriera
  lancia(a);
}

void Gioco::passo_scuola(const Tasti& t, double dt) {
  using E = SchermoScuola::Esito;
  const E e = schermo_scuola_->passo(t, dt);
  if (e == E::esci) torna_titolo_scuola();
  else if (e == E::corri || e == E::guarda) fai_lezione(std::string(schermo_scuola_->lezione()->chiave), e == E::guarda);
}

// ---- la corsa ------------------------------------------------------------------------------------------------------
void Gioco::prepara_lezione() {                    // la corsa è pronta: il pannello, il maestro
  Corsa& c = *corsa_;
  const Lezione& l = *c.lezione;
  if (demo_) { c.maestro = std::make_unique<Maestro>(c.via, c.gara->auto_.scheda(), l); c.gara->severita(Severita::reali); if (c.duello) c.duello->lui.severita(Severita::reali); }
  c.voto = false; c.sempre.assign(l.serve.size(), -1); c.da_giudizio = 9;
  auto& p = c.regia->lezione;
  const auto v = quaderno_.di(chiave_lezione(l));
  p = {};
  p.attiva = true; p.maestro = demo_; p.titolo = l.titolo; p.dice = l.dice; p.aveva = v.medaglia;
  for (size_t i = 0; i < 4; ++i) p.gradi[i] = l.numero(l.gradi[i]);
  for (const auto& q : l.serve) p.serve.push_back({q.testo, 0});
  if (v.misura > 0) p.migliore = l.numero(v.misura);
  const int k = scuola_.trova(l.chiave);
  p.dopo = k >= 0 && static_cast<size_t>(k) + 1 < scuola_.lezioni().size();
  giudica_lezione(1);
}

void Gioco::giudica_lezione(double dt) {
  Corsa& c = *corsa_;
  const Lezione& l = *c.lezione;
  auto& p = c.regia->lezione;
  if (c.voto || !c.regia->giuria) { if (!c.regia->giuria) p.ripresa = true; return; }      // ripresa da un replay: si prova e basta
  const Gara& g = *c.gara;
  const bool arrivo = g.fase == Fase::arrivo && (!c.duello || lui_finito());
  if ((c.da_giudizio += dt) < 0.1 && !arrivo) return;
  c.da_giudizio = 0;
  Referto r = referto();
  c.giuria.referto(r);
  for (size_t i = 0; i < l.serve.size(); ++i) {
    bool si = true;
    for (const auto& q : l.serve[i].se) si &= q.vale(&r, {});
    if (c.sempre[i] < 0) c.sempre[i] = si;         // ciò che è vero alla partenza si può solo perdere
    p.serve[i].second = si ? 1 : arrivo || c.sempre[i] == 1 ? 2 : 0;
  }
  const double v = r.num(l.misura);
  p.misura = v > 0 ? l.numero(v) : "-";
  p.medaglia = l.grado(v);
  if (l.sotto) p.prossima = p.medaglia;            // il tempo passa: la medaglia che si può ancora prendere, e fino a quando
  else p.prossima = p.medaglia < 3 ? p.medaglia + 1 : -1;
  if (!arrivo) return;
  c.voto = p.finita = true;
  p.passata = l.passata(r);
  p.medaglia = l.medaglia(r);
  if (demo_) return;
  p.lenta = rallentata();
  if (!p.passata || p.lenta || !c.vale) return;
  const std::string k = chiave_lezione(l), quando = Registro::adesso();
  p.primato = quaderno_.segna(k, l, p.medaglia, v, quando);
  if (k != l.chiave) return;                       // con una mod di mezzo il voto resta, ma la carriera no
  const auto prima = [&](const std::string& che) { if (registro_.contatori().count(che)) return false; registro_.segna(che); return true; };
  registro_.conta("scuola/superate");
  if (p.medaglia >= 0 && prima("scuola/medaglia/lezione:" + l.chiave)) registro_.conta("scuola/capitolo:" + l.capitolo);
  if (p.medaglia >= 2) prima("scuola/oro/lezione:" + l.chiave);
  if (p.medaglia >= 3) prima("scuola/platino/lezione:" + l.chiave);
  int stelle = 0;
  for (const auto& q : scuola_.lezioni()) if (q.origine.empty()) stelle += quaderno_.di(chiave_lezione(q)).medaglia + 1;
  if (const double era = nucleo::valore(registro_.contatori(), "scuola/stelle"); stelle > era) registro_.conta("scuola/stelle", stelle - era);
}

void Gioco::dopo_lezione() {                       // la lezione che viene
  const int i = scuola_.trova(corsa_->lezione->chiave);
  if (i < 0 || static_cast<size_t>(i) + 1 >= scuola_.lezioni().size()) return;
  const std::string k = scuola_.lezioni()[static_cast<size_t>(i) + 1].chiave;
  sicuro(); corsa_.reset();
  apri_scuola(k);
}

Aiuti Gioco::aiuti_ora() const { const Aiuti a = demo_ ? Aiuti{} : aiuti_; return corsa_ && corsa_->lezione ? corsa_->lezione->aiuti(a) : a; }

#include "nucleo/spettacolo.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "nucleo/strati.hpp"

namespace nucleo {
namespace {
constexpr const char* CHIAVI[FIGURE] = {"salto", "capriola", "giro", "vite", "parete", "slalom", "deriva", "piroetta", "due_ruote", "sorpasso"};
std::string pulita(const std::string& s) { const auto a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r"); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }
double numero(const std::string& s, const char* che, double da, double a) {
  char* fine = nullptr;
  const double v = std::strtod(s.c_str(), &fine);
  if (s.empty() || *fine || !std::isfinite(v)) throw std::runtime_error(std::string(che) + ": \"" + s.substr(0, 24) + "\" non è un numero");
  if (v < da || v > a) { char b[80]; std::snprintf(b, sizeof b, ": fra %g e %g", da, a); throw std::runtime_error(che + std::string(b)); }
  return v;
}
size_t figura(const std::string& s) {
  for (size_t i = 0; i < FIGURE; ++i) if (s == CHIAVI[i]) return i;
  std::string t; for (const char* c : CHIAVI) t += (t.empty() ? "" : ", ") + std::string(c);
  throw std::runtime_error("figura non conosciuta: " + s.substr(0, 24) + "; ci sono " + t);
}
size_t n_di(Figura f) { return static_cast<size_t>(f); }
// quanto bisogna essere andati avanti dall'ultima volta che quella figura è stata pagata, m
constexpr double AVANTI[FIGURE] = {5, 5, 20, 20, 10, 10, 5, 40, 5, 100};
}  // namespace

const char* chiave(Figura f) { return CHIAVI[n_di(f)]; }

Listino Listino::leggi(const std::string& file) {
  std::ifstream f(file);
  if (!f) throw std::runtime_error(file + ": non si apre");
  Listino l;
  std::array<bool, FIGURE> c_e{};
  std::string riga;
  int n = 0;
  while (std::getline(f, riga)) {
    ++n;
    try {
      if (n > 2000 || riga.size() > 500) throw std::runtime_error("troppo lungo");
      riga = pulita(riga);
      if (riga.empty() || riga[0] == '#') continue;
      const size_t i = riga.find(' ');
      const std::string k = riga.substr(0, i), v = i == std::string::npos ? "" : pulita(riga.substr(i + 1));
      std::vector<std::string> p;
      { std::istringstream q(v); std::string x; while (std::getline(q, x, '|')) p.push_back(pulita(x)); }
      const auto nome = [&](const std::string& s) { if (s.empty() || s.size() > 32) throw std::runtime_error("un nome va da 1 a 32 lettere"); return s; };
      if (k == "figura") {
        if (p.size() != 6) throw std::runtime_error("si scrive: figura chiave | Nome | punti di base | punti per unità | unità | tetto");
        const size_t q = figura(p[0]);
        l.voci[q] = {nome(p[1]), p[4], numero(p[2], "punti di base", 0, 100000), numero(p[3], "punti per unità", 0, 10000), numero(p[5], "tetto", 1, 1000000)};
        c_e[q] = true;
      } else if (k == "firma") {
        if (p.size() != 4) throw std::runtime_error("si scrive: firma AUTO | figura | quante volte vale | Nome");
        if (p[0].empty() || p[0].size() > 8) throw std::runtime_error("la sigla dell'auto va da 1 a 8 lettere");
        l.firme[p[0]] = {static_cast<Figura>(figura(p[1])), numero(p[2], "quante volte", 1, 5), nome(p[3])};
      } else if (k == "respiro") l.respiro = numero(v, "respiro", 1, 30);
      else if (k == "scatto") l.scatto = numero(v, "scatto", 0, 5);
      else if (k == "massimo") l.massimo = numero(v, "massimo", 1, 20);
      else throw std::runtime_error("parola non capita: " + k.substr(0, 24));
    } catch (const std::runtime_error& e) { throw std::runtime_error(file + ":" + std::to_string(n) + ": " + e.what()); }
  }
  for (size_t i = 0; i < FIGURE; ++i) if (!c_e[i]) throw std::runtime_error(file + ": manca la figura " + CHIAVI[i]);
  return l;
}
double Listino::punti(Figura f, double misura) const { const auto& v = voci[n_di(f)]; return std::min(v.base + v.per * std::max(0.0, misura), v.tetto); }
std::string Listino::impronta() const {
  std::string s;
  const auto metti = [&](double v) { char b[32]; std::snprintf(b, sizeof b, "%.6g ", v); s += b; };
  for (const auto& v : voci) { metti(v.base); metti(v.per); metti(v.tetto); }
  for (const auto& [a, q] : firme) { s += a + " " + chiave(q.f) + " "; metti(q.volte); }
  metti(respiro); metti(scatto); metti(massimo);
  return impronta_breve(s);
}

// Quello che la pista offre a chi la percorre bene: ogni elemento al suo valore di tutti i giorni, più qualche traverso per chilometro.
std::array<double, 4> soglie_spettacolo(const Percorso& p, const Listino& l) {
  const double strada = p.lunghezza / 1000 * l.punti(Figura::deriva, 25);
  double q = 0;
  for (const auto& s : p.salti) q += l.punti(Figura::salto, s.vuoto + 12);
  Tipo t = Tipo::rettilineo;
  for (const auto& x : p.via) {
    if (x.tipo == t) continue;
    t = x.tipo;
    if (t == Tipo::giro_della_morte) q += l.punti(Figura::giro, 85);
    if (t == Tipo::avvitamento) q += l.punti(Figura::vite, 70);
    if (t == Tipo::slalom) q += l.punti(Figura::slalom, 70);
    if (t == Tipo::tubo_ostruito) q += l.punti(Figura::parete, 1);
  }
  // le figure della pista le fa chiunque arrivi in fondo: il bronzo. Dall'argento in su servono traversi e serie lunghe
  std::array<double, 4> a{0.5 * (strada + q), 1.2 * (strada + q), 2.5 * strada + 1.9 * q, 4.5 * strada + 3.2 * q};
  for (auto& v : a) v = std::max(1.0, std::round(v / 100)) * 100;
  for (size_t i = 1; i < 4; ++i) a[i] = std::max(a[i], a[i - 1] + 100);
  return a;
}
int medaglia(const std::array<double, 4>& s, double v) { int m = -1; for (size_t i = 0; i < 4; ++i) if (v >= s[i]) m = static_cast<int>(i); return m; }

std::string Giuria::nome(const Colpo& c) const {
  if (c.firma) for (const auto& [a, q] : l_.firme) if (a == auto_) return q.nome;
  return l_.voci[n_di(c.f)].nome;
}

void Giuria::zitta() {
  in_aria_ = false; posa_ = -1; volo_ = 0; intero_ = rovescia_ = false; dentro_ = Tipo::rettilineo;
  parete_ = due_ = deriva_s_ = deriva_m_ = deriva_a_ = dritta_ = giro_ = 0; angolo_ = 0;
}
void Giuria::rimessa() { chiudi(Fine::persa); zitta(); botta_ = 0; in_botta_ = false; fase_ = Fase::corsa; }

void Giuria::chiudi(Fine come) {
  if (serie_ <= 0) return;
  const double v = std::round(come == Fine::persa ? 0 : come == Fine::botta ? serie_ : serie_ * volte_);
  valeva_ = come == Fine::persa ? std::round(serie_ * volte_) : v;
  perse_ += come == Fine::persa;
  totale_ += v; migliore_ = std::max(migliore_, v);
  come_ = come; finita_ = ora_;
  serie_ = respiro_ = 0; volte_ = 1; in_serie_.fill(false);
}

bool Giuria::paga(const Gara& g, Figura f, double misura, double stile, bool pulito) {
  const size_t k = n_di(f);
  if (g.percorsi < pagato_[k] + AVANTI[k]) return false;
  pagato_[k] = g.percorsi;
  const auto q = l_.firme.find(g.auto_.scheda().id);
  const bool firma = q != l_.firme.end() && q->second.f == f;
  const double v = std::round(l_.punti(f, misura) * stile * (firma ? q->second.volte : 1) / 10) * 10;
  if (v <= 0) return false;
  serie_ += v; in_serie_[k] = true;
  const auto diverse = static_cast<int>(std::count(in_serie_.begin(), in_serie_.end(), true));
  diverse_max_ = std::max(diverse_max_, diverse);
  volte_ = std::min(l_.massimo, 1 + l_.scatto * (diverse - 1));
  respiro_ = l_.respiro;
  ultimo_ = {f, misura, v, ora_, firma, pulito};
  ++figure_; ++quante_[k]; firme_ += firma; puliti_ += pulito;
  return true;
}

void Giuria::passo(const Campo& c) {
  const Gara& g = c.io();
  const Veicolo& a = g.auto_;
  ora_ += PASSO;
  if (auto_.empty()) auto_ = a.scheda().id;
  if (g.fase != fase_) {
    fase_ = g.fase;
    if (g.fase == Fase::incidente) { chiudi(Fine::persa); zitta(); }
    if (g.fase == Fase::arrivo) {
      if (posa_ >= 0 && a.alto().y > 0.5) paga(g, Figura::salto, volo_m_);      // il salto sul traguardo vale
      chiudi(Fine::incassata); zitta();
    }
  }
  if (g.fase != Fase::corsa || g.via().via.empty()) return;
  const double v = norma(a.vel), su = a.alto().y;
  const int n = a.appoggi();
  const auto& q = g.via().via[g.indice];
  bool a_meta = false;                             // finché una figura è in corso il respiro si trattiene

  // una botta vera: la serie si incassa così com'è
  botta_ = std::max(0.0, botta_ - PASSO * 6) + a.urto();
  if (botta_ > 3) { if (!in_botta_) { in_botta_ = true; chiudi(Fine::botta); } } else if (botta_ < 0.5) in_botta_ = false;

  // voli: si pagano quando l'auto è di nuovo in piedi sulle ruote
  if (n == 0 && a.urto() == 0) {
    if (!in_aria_) {
      in_aria_ = true;
      if (posa_ < 0) { volo_ = 0; stacco_ = a.pos; gira_[0] = gira_[1] = 0; volo_m_ = capriola_ = struscia_ = 0; }      // un rimbalzo è ancora lo stesso salto
    }
    volo_ += PASSO; gira_[0] += a.rot.x * PASSO; gira_[1] += a.rot.z * PASSO;
  } else if (in_aria_) {
    in_aria_ = false;
    if (posa_ < 0 && volo_ > 0.25) {
      volo_m_ = std::hypot(a.pos.x - stacco_.x, a.pos.z - stacco_.z);
      if (volo_m_ >= 8) posa_ = 0;
    }
    if (posa_ >= 0) capriola_ = std::max(std::fabs(gira_[0]), std::fabs(gira_[1])) * 180 / PI;
  }
  if (in_aria_ && volo_ > 0.25) a_meta = true;
  if (posa_ >= 0) {
    a_meta = true;
    posa_ += PASSO; struscia_ += a.urto();
    if (posa_ > 0.45 && n >= 3 && su > 0.5) {
      const bool pulito = struscia_ < 0.3;
      paga(g, Figura::salto, volo_m_, pulito ? 1.25 : 1, pulito);
      if (capriola_ > 200) paga(g, Figura::capriola, capriola_);
      posa_ = -1;
    } else if (posa_ > 2.5) posa_ = -1;
  }

  // elementi della pista: da un capo all'altro
  Tipo t = q.tipo;
  if (t == Tipo::imbocco_tubo || t == Tipo::tubo_ostruito) t = Tipo::tubo;
  if (t != dentro_) {
    if (intero_ && dentro_s_ > 0) {
      if (dentro_ == Tipo::giro_della_morte && rovescia_) paga(g, Figura::giro, kmh_);
      if (dentro_ == Tipo::avvitamento && rovescia_) paga(g, Figura::vite, kmh_);
      if (dentro_ == Tipo::slalom) paga(g, Figura::slalom, dentro_m_ / dentro_s_ * 3.6);
    }
    dentro_ = t; intero_ = true; rovescia_ = false; kmh_ = dentro_s_ = dentro_m_ = 0;
  }
  dentro_s_ += PASSO; dentro_m_ += v * PASSO;
  const bool acrobatico = t == Tipo::giro_della_morte || t == Tipo::avvitamento;
  if (acrobatico) { a_meta = true; if (su < -0.5 && n >= 2) { rovescia_ = true; kmh_ = std::max(kmh_, a.kmh()); } }
  // sulla parete: di tubi e sopraelevate, non dentro giri e avvitamenti
  if (!acrobatico && n >= 2 && su < 0.62 && v > 8) { parete_ += PASSO; a_meta = true; }
  else if (parete_ > 0 && (acrobatico || su > 0.8)) { if (parete_ > 0.4 && !acrobatico && n >= 2) paga(g, Figura::parete, parete_); parete_ = 0; }

  // su due ruote dalla stessa parte, tornando giù in piedi
  const bool s = a.ruote[0].contatto && a.ruote[2].contatto, d = a.ruote[1].contatto && a.ruote[3].contatto;
  if (n == 2 && s != d && v > 5 && su > 0.3) { due_ += PASSO; a_meta |= due_ > 0.5; }
  else if (n >= 3) { if (due_ > 0.6 && su > 0.5) paga(g, Figura::due_ruote, due_); due_ = 0; }

  // di traverso, sulla strada: i metri si contano finché l'auto va anche avanti
  const double av = dot(a.vel, a.avanti()), la = dot(a.vel, a.destra()), angolo = std::atan2(std::fabs(la), av) * 180 / PI;
  const bool strada = std::fabs(dot(a.pos - q.c, q.d)) < q.m + 2;
  if (n >= 3 && v > 9 && strada && !acrobatico && angolo > 11 && angolo < 80) {
    if (deriva_s_ <= 0) deriva_da_ = g.percorsi;
    deriva_s_ += PASSO; deriva_m_ += v * PASSO; deriva_a_ += angolo * PASSO; dritta_ = 0; a_meta |= deriva_s_ > 0.5;
  } else if (deriva_s_ > 0 && (dritta_ += PASSO) > 0.35) {      // passando da un lato all'altro la derapata continua
    const double m = std::min(deriva_m_, (g.percorsi - deriva_da_) * 1.2), medio = deriva_a_ / deriva_s_;
    if (deriva_s_ > 0.6 && m >= 12 && angolo < 80 && v > 5) paga(g, Figura::deriva, m, limita(medio / 20, 0.6, 1.6));
    deriva_s_ = deriva_m_ = deriva_a_ = dritta_ = 0;
  }

  // il testacoda completo: 360 gradi, e via
  if (v > 4 && n >= 2 && !acrobatico && su > 0.6) {
    const double b = std::atan2(la, av);
    double e = b - angolo_;
    if (e > PI) e -= 2 * PI;
    if (e < -PI) e += 2 * PI;
    angolo_ = b; giro_ += e;
    if (std::fabs(b) < 0.25) {                     // di nuovo col muso avanti
      if (std::fabs(giro_) > 300 * PI / 180) paga(g, Figura::piroetta, std::fabs(giro_) * 180 / PI);
      giro_ = b;
    } else a_meta |= std::fabs(giro_) > 1.6;
  } else { giro_ = angolo_ = 0; }

  if (const Duello* due = c.due) {
    if (due->sorpassi_miei > sorpassi_) paga(g, Figura::sorpasso, 1);
    sorpassi_ = due->sorpassi_miei;
  }
  if (serie_ > 0 && !a_meta && (respiro_ -= PASSO) <= 0) chiudi(Fine::incassata);
}

void Giuria::referto(Referto& r) const {
  const auto metti = [&](const std::string& k, double v) { if (v != 0) r.n[k] = v; };
  metti("spettacolo", totale_); metti("serie", migliore_); metti("figure", figure_); metti("diverse", diverse_max_); metti("serie_perse", perse_); metti("puliti", puliti_); metti("firme", firme_);
  for (size_t i = 0; i < FIGURE; ++i) metti(std::string("figura:") + CHIAVI[i], quante_[i]);
}

}  // namespace nucleo

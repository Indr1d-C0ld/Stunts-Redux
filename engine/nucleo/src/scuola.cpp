#include "nucleo/scuola.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace nucleo {
namespace {
std::string pulita(const std::string& s) { const auto a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r"); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }
std::vector<std::string> pezzi(const std::string& s) { std::vector<std::string> v; std::istringstream f(s); std::string x; while (std::getline(f, x, '|')) v.push_back(pulita(x)); return v; }
bool sigla(const std::string& s) { return !s.empty() && s.size() <= 40 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-'; }); }
bool nome_file(const std::string& s) { return !s.empty() && s.size() <= 64 && s[0] != '.' && s.find_first_of("/\\\t ") == std::string::npos; }
double numero(const std::string& s, const std::string& che, double da, double a) {
  char* fine = nullptr;
  const double v = std::strtod(s.c_str(), &fine);
  if (s.empty() || *fine || !std::isfinite(v) || v < da || v > a) { char b[80]; std::snprintf(b, sizeof b, ": atteso un numero da %g a %g", da, a); throw std::runtime_error(che + b); }
  return v;
}
std::string corto(const std::string& v, const std::string& k, size_t n) { if (v.empty() || v.size() > n) throw std::runtime_error(k + ": da 1 a " + std::to_string(n) + " caratteri"); return v; }

void finita(const Lezione& l) {
  const auto manca = [&](bool c, const char* m) { if (c) throw std::runtime_error(l.chiave + ": " + m); };
  manca(l.titolo.empty(), "manca il titolo");
  manca(l.pista.empty(), "manca la pista");
  manca(l.auto_.empty(), "manca l'auto");
  manca(l.testo.empty(), "manca la riga \"insegna\"");
  manca(l.misura.empty(), "manca la riga \"misura\"");
  manca(l.gradi[0] <= 0 || l.gradi[3] <= 0, "manca la riga \"medaglie\"");
  for (size_t i = 1; i < 4; ++i) manca(l.sotto ? l.gradi[i] >= l.gradi[i - 1] : l.gradi[i] <= l.gradi[i - 1], "le medaglie devono andare tutte nello stesso verso");
}

void voce(Lezione& l, const std::string& k, const std::string& v) {
  std::istringstream f(v);
  std::string q;
  if (k == "titolo") l.titolo = corto(v, k, 40);
  else if (k == "pista") { if (!nome_file(v)) throw std::runtime_error("pista: il nome del file, senza estensione"); l.pista = v; }
  else if (k == "auto") { if (!nome_file(v)) throw std::runtime_error("auto: la sigla di un'auto"); l.auto_ = v; }
  else if (k == "rivale") { f >> l.rivale >> l.sua; if (!nome_file(l.rivale) || (!l.sua.empty() && !nome_file(l.sua))) throw std::runtime_error("rivale: la sigla dell'avversario, e se serve quella della sua auto"); }
  else if (k == "cielo") { l.meteo = {}; while (f >> q) if (!nucleo::leggi(q, l.meteo.che) && !nucleo::leggi(q, l.meteo.ora)) throw std::runtime_error("cielo: non conosco \"" + q.substr(0, 24) + "\""); }
  else if (k == "senza") {
    while (f >> q) {
      if (q == "cambio") l.senza_cambio = true; else if (q == "abs") l.senza_abs = true; else if (q == "trazione") l.senza_trazione = true; else if (q == "sterzo") l.senza_sterzo = true;
      else throw std::runtime_error("senza: cambio, abs, trazione, sterzo");
    }
  }
  else if (k == "insegna") l.testo = corto(v, k, 400);
  else if (k == "consiglio") { if (l.consigli.size() >= 4) throw std::runtime_error("al massimo quattro consigli"); l.consigli.push_back(corto(v, k, 200)); }
  else if (k == "serve") {                         // serve rimesse = 0 | Senza rimesse in pista
    const auto p = pezzi(v);
    if (p.size() != 2) throw std::runtime_error("si scrive: serve CONDIZIONE | come si dice");
    if (l.serve.size() >= 5) throw std::runtime_error("al massimo cinque righe \"serve\"");
    l.serve.push_back({leggi_condizioni(p[0]), corto(p[1], k, 60)});
  }
  else if (k == "misura") {                        // misura volo_metri | Il salto più lungo | m | 1
    const auto p = pezzi(v);
    if (p.size() < 2 || p.size() > 4 || p[0].empty() || p[0].find(' ') != std::string::npos) throw std::runtime_error("si scrive: misura CAMPO | come si chiama | unità | cifre");
    l.misura = p[0]; l.dice = corto(p[1], k, 40); l.unita = p.size() > 2 ? p[2] : ""; l.cifre = p.size() > 3 ? static_cast<int>(numero(p[3], "cifre", 0, 3)) : 0;
  }
  else if (k == "medaglie") {
    for (auto& g : l.gradi) { if (!(f >> q)) throw std::runtime_error("medaglie: quattro numeri, dal bronzo al platino"); g = numero(q, k, 1e-6, 1e9); }
    if (f >> q) throw std::runtime_error("medaglie: quattro numeri, dal bronzo al platino");
    l.sotto = l.gradi[3] < l.gradi[0];
  }
  else if (k == "maestro") l.margine = numero(v, k, 0.3, 1.0);
  else if (k == "gesto") {                         // gesto 420 0,8 mano sterzo=1 gas=0
    if (l.gesti.size() >= 60) throw std::runtime_error("al massimo sessanta gesti");
    Gesto g;
    std::string m, s;
    if (!(f >> m >> s)) throw std::runtime_error("si scrive: gesto METRI SECONDI, poi mano, gas=, freno=, sterzo=");
    g.metri = numero(m, "metri", 0, 1e5); g.secondi = numero(s, "secondi", 0.01, 30);
    if (!l.gesti.empty() && g.metri < l.gesti.back().metri) throw std::runtime_error("i gesti vanno in ordine di strada");
    while (f >> q) {
      if (q == "mano") g.mano = true;
      else if (q.rfind("gas=", 0) == 0) g.gas = numero(q.substr(4), "gas", 0, 1);
      else if (q.rfind("freno=", 0) == 0) g.freno = numero(q.substr(6), "freno", 0, 1);
      else if (q.rfind("sterzo=", 0) == 0) g.sterzo = numero(q.substr(7), "sterzo", -1, 1);
      else if (q.rfind("traverso=", 0) == 0) g.traverso = numero(q.substr(9), "traverso", -70, 70);
      else if (q.rfind("bilico=", 0) == 0) g.bilico = numero(q.substr(7), "bilico", -60, 60);
      else if (q == "piroetta=destra") g.piroetta = 1;
      else if (q == "piroetta=sinistra") g.piroetta = -1;
      else throw std::runtime_error("gesto: mano, gas=, freno=, sterzo=, traverso=, bilico=, piroetta=destra o sinistra");
    }
    l.gesti.push_back(g);
  }
  else throw std::runtime_error("parola non capita: " + k.substr(0, 24));
}
}  // namespace

// ---- una lezione ---------------------------------------------------------------------------------------------------
Aiuti Lezione::aiuti(Aiuti a) const {
  a.cambio_automatico &= !senza_cambio; a.antibloccaggio &= !senza_abs; a.antislittamento &= !senza_trazione; a.sterzo_assistito &= !senza_sterzo;
  return a;
}
bool Lezione::passata(const Referto& r) const {
  if (!r.arrivata()) return false;
  for (const auto& q : serve) for (const auto& c : q.se) if (!c.vale(&r, {})) return false;
  return true;
}
int Lezione::grado(double v) const {
  if (v <= 0) return -1;
  int m = -1;
  for (size_t i = 0; i < 4; ++i) if (sotto ? v <= gradi[i] + 1e-9 : v >= gradi[i] - 1e-9) m = static_cast<int>(i);
  return m;
}
int Lezione::medaglia(const Referto& r) const { return passata(r) ? grado(r.num(misura)) : -1; }
std::string Lezione::numero(double v) const {
  char b[48];
  if (unita == "tempo") {                          // come sul cronometro: troncato al centesimo
    const long long c = static_cast<long long>(std::floor(v * 100 + 1e-6));
    std::snprintf(b, sizeof b, "%lld:%02lld.%02lld", c / 6000, c / 100 % 60, c % 100);
    return b;
  }
  const double k = std::pow(10, cifre);            // mai arrotondare a favore: si leggerebbe una medaglia che non c'è
  std::snprintf(b, sizeof b, "%.*f", cifre, sotto ? std::ceil(v * k - 1e-6) / k : std::floor(v * k + 1e-6) / k);
  std::string s = b;
  for (auto& c : s) if (c == '.') c = ',';
  return unita.empty() ? s : s + " " + unita;
}
std::string Lezione::impronta() const {
  std::ostringstream s;
  s << pista << ' ' << auto_ << ' ' << rivale << ' ' << sua << ' ' << nucleo::chiave(meteo.che) << ' ' << senza_cambio << senza_abs << senza_trazione << senza_sterzo << ' ' << misura;
  for (const double g : gradi) s << ' ' << g;
  for (const auto& q : serve) for (const auto& c : q.se) { s << ' ' << c.campo << c.op << c.n; for (const auto& t : c.testi) s << ',' << t; }
  return impronta_breve(s.str());
}

// ---- i file --------------------------------------------------------------------------------------------------------
void Scuola::leggi(const std::string& file, const std::string& origine) {
  std::ifstream f(file);
  if (!f) throw std::runtime_error(file + ": non si apre");
  std::string riga, ultimo;
  int n = 0, inizio = 0;
  Lezione l;
  bool aperta = false;
  const auto chiudi = [&] {
    if (!aperta) return;
    aperta = false;
    try { finita(l); } catch (const std::exception& e) { throw std::runtime_error(file + ":" + std::to_string(inizio) + ": " + e.what()); }
    if (const int i = trova(l.chiave); i >= 0) l_[static_cast<size_t>(i)] = l; else l_.push_back(l);      // una mod può rifare una lezione del gioco
  };
  while (std::getline(f, riga)) {
    ++n;
    if (n == 1 && riga.rfind("\xEF\xBB\xBF", 0) == 0) riga.erase(0, 3);
    const std::string r = pulita(riga);
    if (r.empty() || r[0] == '#') continue;
    const size_t s = r.find_first_of(" \t");
    const std::string k = r.substr(0, s), v = s == std::string::npos ? "" : pulita(r.substr(s));
    if (k == "lezione" || k == "capitolo") chiudi();
    try {
      if (n > 5000 || riga.size() > 2000) throw std::runtime_error("troppo lungo");
      if (k == "capitolo") {                       // capitolo CHIAVE | Titolo | una frase
        const auto p = pezzi(v);
        if (p.empty() || !sigla(p[0]) || (p.size() != 1 && p.size() != 3)) throw std::runtime_error("un capitolo si scrive: capitolo chiave | Titolo | una frase");
        ultimo = p[0];
        const auto c = std::find_if(c_.begin(), c_.end(), [&](const Capitolo& x) { return x.chiave == p[0]; });
        if (p.size() == 1) { if (c == c_.end() && origine.empty()) throw std::runtime_error("il capitolo " + p[0] + " non c'è"); continue; }
        const Capitolo q{p[0], corto(p[1], k, 40), corto(p[2], k, 120), origine};
        if (c == c_.end()) c_.push_back(q); else *c = q;
      } else if (k == "lezione") {
        if (!sigla(v)) throw std::runtime_error("dopo \"lezione\" serve una sigla: minuscole, cifre e trattini bassi");
        if (ultimo.empty()) throw std::runtime_error("prima serve una riga \"capitolo\"");
        if (l_.size() >= 400) throw std::runtime_error("al massimo quattrocento lezioni");
        l = {}; l.chiave = v; l.capitolo = ultimo; l.origine = origine; aperta = true; inizio = n;
      } else if (!aperta) throw std::runtime_error("prima serve una riga \"lezione\"");
      else voce(l, k, v);
    } catch (const std::exception& e) { throw std::runtime_error(file + ":" + std::to_string(n) + ": " + e.what()); }
  }
  chiudi();
}

Scuola::Scuola(const Strati& dati) {
  for (const auto& s : dati.tutti()) for (const auto& f : Strati(s.cartella).elenco("scuola", ".txt")) leggi(f.percorso, s.id);
  std::vector<Lezione> v;                          // in ordine di capitolo, e dentro come sono scritte
  for (const auto& c : c_) for (const auto& l : l_) if (l.capitolo == c.chiave) v.push_back(l);
  for (const auto& l : l_) if (std::none_of(c_.begin(), c_.end(), [&](const Capitolo& c) { return c.chiave == l.capitolo; })) v.push_back(l);
  l_ = std::move(v);
}
Scuola Scuola::prova(const std::string& file, const std::string& origine) { Scuola s; s.leggi(file, origine); return s; }
int Scuola::trova(const std::string& k) const { for (size_t i = 0; i < l_.size(); ++i) if (l_[i].chiave == k) return static_cast<int>(i); return -1; }
std::string Scuola::pista(const Strati& s, const std::string& nome) {
  for (const char* d : {"scuola/piste/", "piste/"}) if (s.ha(d + nome + ".TRK")) return s.file(d + nome + ".TRK");
  return "";
}

// ---- il maestro ----------------------------------------------------------------------------------------------------
Maestro::Maestro(const Percorso& via, const Scheda& s, const Lezione& l) : p_(via, s, l.margine, l.meteo), g_(l.gesti) {}

bool Maestro::reagisce(const Veicolo& a, const Gesto& q, Comandi& c) {
  const double v = norma(a.vel), lato = q.piroetta ? q.piroetta : segno(q.traverso + q.bilico), lock = a.scheda().angolo_sterzo;
  resta_ = std::max(PASSO, resta_ - PASSO);        // resta qualcosa finché il gesto non dice basta
  const bool scaduto = resta_ <= PASSO;
  if (scaduto) fuori_ += PASSO;
  if (v < 3 || fuori_ > 2) return false;
  if (q.bilico != 0) {                             // sterzando da una parte l'auto si inclina dall'altra: si sterza verso dove cade
    const double r = std::asin(limita(a.destra().y, -1, 1)) * lato, vai = q.bilico * lato * PI / 180;      // positivo: su le ruote del lato giusto
    if (r > vai * 0.45) partita_ = true;
    if (scaduto && r < 0.1) return false;
    c.freno = 0; c.gas = q.gas >= 0 ? q.gas : 0.35;
    const double su = partita_ ? (r - era_) / PASSO : 0;
    era_ = r;
    c.sterzo = lato * (!partita_ ? 1.0 : limita(((scaduto ? 0 : vai) - r) * 3.0 - su * 0.9, -1, 1));
    return true;
  }
  const double b = std::atan2(-dot(a.vel, a.destra()), dot(a.vel, a.avanti()));      // il muso, rispetto a dove si va: positivo a destra
  double d = b - era_;
  if (d > PI) d -= 2 * PI;
  if (d < -PI) d += 2 * PI;
  const bool primo = !partita_ && girato_ == 0 && fuori_ == 0 && resta_ > q.secondi - 1.5 * PASSO;
  era_ = b; if (!primo) girato_ += d * lato;
  const double su = primo ? 0 : d / PASSO;
  const auto tieni = [&](double x) { return limita(-b / lock + (x - b) * 1.6 - su * 0.22, -1, 1); };      // le ruote dove si va, e un po' di più
  c.freno = 0;
  if (q.piroetta) {
    if (girato_ < 5.2 - limita(su * lato * 0.12, 0, 0.8) && !scaduto) {
      // fino a un quarto di giro il volante spinge il muso dentro; oltre si va all'indietro, e a spingerlo è il volante dall'altra parte
      c.sterzo = girato_ < 1.5 ? lato : girato_ < 3.8 ? -lato : 0; c.freno_mano = girato_ < 3.0; c.gas = girato_ > 3.4 ? (q.gas >= 0 ? q.gas : 0.6) : 0;
      return true;
    }
    c.freno_mano = false; c.sterzo = tieni(0); c.gas = std::fabs(b) < 0.6 ? 0.6 : 0.1;
    fuori_ += scaduto ? 0 : PASSO;
    return std::fabs(b) > 0.1 || std::fabs(su) > 0.6;
  }
  const double vai = q.traverso * PI / 180;
  if (!partita_ && b * lato > std::fabs(vai) * 0.55) partita_ = true;
  if (!partita_ && !scaduto) { c.sterzo = lato; c.gas = 0; c.freno_mano = q.secondi - resta_ < 1.0; return true; }
  if (scaduto) { c.sterzo = tieni(0); c.gas = 0.35; return std::fabs(b) > 0.12; }
  c.sterzo = tieni(vai);
  c.gas = limita((q.gas >= 0 ? q.gas : 0.6) + (std::fabs(vai) - b * lato) * 1.8, 0.05, 1);
  return true;
}

Comandi Maestro::guida(const Gara& g, const Vicino& altro) {
  const Veicolo& a = g.auto_;
  Comandi c = p_.guida(a, g.indice, altro);
  if (g.fase == Fase::corsa) {
    if (resta_ <= 0 && quale_ < g_.size() && g.percorsi >= g_[quale_].metri) { resta_ = g_[quale_++].secondi; era_ = girato_ = fuori_ = 0; partita_ = false; }
    if (resta_ > 0) {
      const Gesto& q = g_[quale_ - 1];
      if (q.gas >= 0) c.gas = q.gas;
      if (q.freno >= 0) c.freno = q.freno;
      if (q.sterzo <= 1) c.sterzo = q.sterzo;
      c.freno_mano = q.mano;
      if (q.traverso == 0 && q.bilico == 0 && q.piroetta == 0) resta_ -= PASSO;
      else if (!reagisce(a, q, c)) resta_ = 0;
    }
  }
  if (!a.aiuti.cambio_automatico && g.fase == Fase::corsa) {      // cambia a mano, senza fretta
    cambiato_ += PASSO;
    const int alte = static_cast<int>(a.scheda().tra.marce.size());
    if (cambiato_ > 0.6 && a.marcia >= 1) {
      if (a.marcia < alte && a.giri() > a.picco_giri_su(a.marcia) * 0.985) { c.cambio = 1; cambiato_ = 0; }
      else if (a.marcia > 1 && a.giri() < a.picco_giri_su(a.marcia - 1) * 0.55) { c.cambio = -1; cambiato_ = 0; }
    }
  }
  return c;
}

// ---- il banco ------------------------------------------------------------------------------------------------------
Palco allestisci(const Lezione& l, const Strati& dati) {
  const std::string f = Scuola::pista(dati, l.pista);
  if (f.empty()) throw std::runtime_error(l.chiave + ": manca la pista " + l.pista);
  const auto auto_di = [&](const std::string& id) { if (!dati.ha("auto/" + id + ".toml")) throw std::runtime_error(l.chiave + ": manca l'auto " + id); return leggi_scheda(dati.file("auto/" + id + ".toml")); };
  Palco s{Pista::leggi(f), {}, auto_di(l.auto_), {}, {}, !l.rivale.empty()};
  s.via = Percorso::traccia(s.pista);
  if (!s.via.chiuso) throw std::runtime_error(l.chiave + ": la pista " + l.pista + " non si chiude");
  if (s.in_due) {
    s.sua = l.sua.empty() ? s.auto_ : auto_di(l.sua);
    const auto p = leggi_piloti(dati);
    const auto i = std::find_if(p.begin(), p.end(), [&](const Stile& x) { return x.id == l.rivale; });
    if (i == p.end()) throw std::runtime_error(l.chiave + ": nessun avversario ha la sigla " + l.rivale);
    s.rivale = *i;
  }
  return s;
}

Referto esegue(const Lezione& l, const Palco& s, const Listino& li, unsigned seme) {
  Regole regole;
  regole.meteo = l.meteo;
  std::unique_ptr<Gara> sola;
  std::unique_ptr<Duello> due;
  if (s.in_due) due = std::make_unique<Duello>(s.pista, s.via, s.auto_, s.sua, s.rivale, seme, regole); else sola = std::make_unique<Gara>(s.pista, s.via, s.auto_, regole);
  Campo c; c.sola = sola.get(); c.due = due.get();
  Gara& g = due ? due->io : *sola;
  g.auto_.aiuti = l.aiuti(Aiuti{});
  Ripresa nastro(c);                               // come in gioco: i comandi passano dal nastro, e sono quelli che si possono rifare
  Maestro m(s.via, g.auto_.scheda(), l);
  Cronista cr;
  Giuria gi(li);
  double fermo = 0, limite = std::max(300.0, s.via.lunghezza / 8);
  while (g.fase != Fase::arrivo && g.tempo < limite && g.rimesse < 8) {
    if (g.fase == Fase::incidente ? (fermo += PASSO) > 0.5 : m.si_arrende()) { nastro.rimetti(); cr.rimessa(); gi.rimessa(); m.ripresa(); fermo = 0; }
    const Comandi u = nastro.passo(due ? m.guida(g, due->visto_da(due->io, due->lui)) : m.guida(g));
    cr.passo(c, u); gi.passo(c);
  }
  while (due && due->lui.fase != Fase::arrivo && due->lui.tempo < limite) { const Comandi u = nastro.passo({0, 0.35, 0, false, 0}); cr.passo(c, u); }
  Referto r = cr.referto(c);
  gi.referto(r);
  return r;
}

}  // namespace nucleo

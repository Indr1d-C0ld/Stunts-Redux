#include "nucleo/scheda.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <optional>
#include <set>
#include <stdexcept>

#include "nucleo/assetto.hpp"
#include "nucleo/mate.hpp"
#include "toml.hpp"

namespace nucleo {
namespace {

// Quanto può valere ogni numero. Sono larghi: un kart e un autocarro ci stanno; un refuso da uno zero di troppo, no.
struct Limite { const char *sez, *chiave; double da, a; };
constexpr Limite LIMITI[] = {
    {"identita", "anno", 1880, 2100},
    {"attese", "zero_cento", 0.8, 200}, {"attese", "velocita_massima", 15, 650}, {"attese", "quattrocento_metri", 4, 90}, {"attese", "frenata_100", 10, 250}, {"attese", "laterale", 0.15, 8},
    {"massa", "totale", 120, 20000}, {"massa", "anteriore", 0.2, 0.8}, {"massa", "baricentro", 0.12, 2.0},
    {"dimensioni", "lunghezza", 1.2, 9}, {"dimensioni", "larghezza", 0.7, 3.2}, {"dimensioni", "altezza", 0.4, 4}, {"dimensioni", "passo", 0.8, 7},
    {"dimensioni", "carreggiata_ant", 0.5, 2.9}, {"dimensioni", "carreggiata_post", 0.5, 2.9}, {"dimensioni", "luce", 0.02, 0.8},
    {"aerodinamica", "cx", 0.05, 2}, {"aerodinamica", "area", 0.2, 10}, {"aerodinamica", "cz_ant", -5, 1}, {"aerodinamica", "cz_post", -5, 1},
    {"motore", "cilindrata", 20, 60000}, {"motore", "minimo", 200, 5000}, {"motore", "limitatore", 1200, 25000}, {"motore", "inerzia", 0.004, 8},
    {"turbo", "soglia", 300, 20000}, {"turbo", "piena", 400, 22000}, {"turbo", "ritardo", 0.02, 5}, {"turbo", "base", 0.05, 1}, {"turbo", "pressione", 0.05, 6},
    {"trasmissione", "retromarcia", 0.3, 20}, {"trasmissione", "finale", 0.5, 20}, {"trasmissione", "rendimento", 0.4, 1}, {"trasmissione", "cambiata", 0, 2},
    {"trasmissione", "quota_ant", 0, 1}, {"trasmissione", "blocco_ant", 0, 1}, {"trasmissione", "blocco_centro", 0, 1}, {"trasmissione", "blocco_post", 0, 1},
    {"gomme", "raggio_ant", 0.11, 1}, {"gomme", "raggio_post", 0.11, 1}, {"gomme", "mu", 0.2, 3}, {"gomme", "sensibilita", 0, 0.5}, {"gomme", "deriva_picco", 2, 20}, {"gomme", "deriva_picco_post", 2, 20},
    {"gomme", "scorrimento_picco", 0.03, 0.4}, {"gomme", "sterrato", 0.05, 1.5}, {"gomme", "ghiaccio", 0.01, 1}, {"gomme", "erba", 0.05, 1.5}, {"gomme", "pressione", 0.3, 9}, {"gomme", "bagnato", 0.2, 1}, {"gomme", "drena", 0, 12},
    {"sospensioni", "frequenza_ant", 0.8, 6}, {"sospensioni", "frequenza_post", 0.8, 6}, {"sospensioni", "smorzamento", 0.1, 1.2}, {"sospensioni", "corsa", 0.02, 0.8}, {"sospensioni", "antirollio", 0, 3}, {"sospensioni", "antirollio_ant", 0, 1}, {"sospensioni", "ritorno", 0.4, 5}, {"sospensioni", "digressivo", 0.1, 1},
    {"geometria", "campanatura", -8, 6}, {"geometria", "recupero", -40, 160}, {"geometria", "convergenza", -2, 2}, {"geometria", "sterzo_corsa", -40, 40}, {"geometria", "centro_rollio", -0.3, 0.8}, {"geometria", "anti", -0.5, 1.2},
    {"geometria", "cedevolezza", -0.4, 0.4}, {"geometria", "non_sospese", 2, 800}, {"geometria", "gomma", 25, 4000}, {"geometria", "incidenza", -4, 16}, {"geometria", "torsione", 400, 400000},
    {"freni", "coppia_massima", 50, 80000}, {"freni", "ripartizione", 0, 1}, {"freni", "capacita_termica", 0.5, 300},
    {"sterzo", "angolo_massimo", 5, 60}, {"sterzo", "rapporto", 3, 40}, {"sterzo", "servo", 0, 1},
    {"struttura", "muso", 0.05, 3},
    {"liquidi", "acqua", 0.2, 200}, {"liquidi", "olio", 0.1, 200}, {"liquidi", "benzina", 0.5, 1500}, {"liquidi", "margine", 0.2, 3},
    {"luci", "portata", 8, 200}, {"luci", "apertura", 0.05, 1.5}, {"luci", "quota", 0.1, 2.5},
    {"suono", "basso", 30, 400}, {"suono", "squillo", 0.2, 3}, {"suono", "irregolare", 0, 1},
};

struct Lettore {
  const toml::table& t;
  const std::string& file;
  mutable std::set<std::string> viste;             // ciò che si è letto: il resto è una parola che non si conosce

  std::runtime_error guaio(const toml::node* n, const std::string& m) const { return std::runtime_error(file + (n ? ":" + std::to_string(n->source().begin.line) : std::string()) + ": " + m); }
  const toml::node* nodo(const char* sez, const char* chiave) const { viste.insert(std::string(sez) + " " + chiave); return t[sez][chiave].node(); }
  static std::string numero(double v) { char b[32]; std::snprintf(b, sizeof b, "%.6g", v); return b; }
  double entro(const toml::node* n, const std::string& che, double v, double da, double a) const {
    if (!(v >= da && v <= a)) throw guaio(n, che + " = " + numero(v) + ": deve stare fra " + numero(da) + " e " + numero(a));      // scritto così rifiuta anche "nan"
    return v;
  }
  double limitato(const toml::node* n, const char* sez, const char* chiave, double v) const {
    for (const auto& l : LIMITI) if (!std::strcmp(l.sez, sez) && !std::strcmp(l.chiave, chiave)) return entro(n, std::string("[") + sez + "] " + chiave, v, l.da, l.a);
    return entro(n, std::string("[") + sez + "] " + chiave, v, -1e6, 1e6);
  }
  template <class T>
  T chiedi(const char* sez, const char* chiave) const {
    const auto* n = nodo(sez, chiave);
    const auto v = n ? n->value<T>() : std::nullopt;
    if (!v) throw guaio(n ? n : t.get(sez), std::string(n ? "ha il tipo sbagliato" : "manca") + " [" + sez + "] " + chiave);
    return *v;
  }
  double n(const char* s, const char* c) const { const double v = chiedi<double>(s, c); return limitato(t[s][c].node(), s, c, v); }
  double n(const char* s, const char* c, double riserva) const { return nodo(s, c) ? n(s, c) : riserva; }
  std::string s(const char* a, const char* c, size_t massimo = 160) const {
    const std::string v = chiedi<std::string>(a, c);
    const auto* q = t[a][c].node();
    if (v.empty() || v.size() > massimo) throw guaio(q, std::string("[") + a + "] " + c + ": da 1 a " + std::to_string(massimo) + " lettere");
    for (const char k : v) if (static_cast<unsigned char>(k) < 32) throw guaio(q, std::string("[") + a + "] " + c + ": contiene caratteri che non si vedono");
    return v;
  }
  void parola(const char* a, const char* c, const std::string& v, std::initializer_list<const char*> buone) const {
    std::string e;
    for (const char* b : buone) { if (v == b) return; e += (e.empty() ? "" : ", ") + std::string(b); }
    throw guaio(t[a][c].node(), std::string("[") + a + "] " + c + ": \"" + v + "\" non va; può essere " + e);
  }
};

bool codice(const std::string& s, size_t massimo) { return !s.empty() && s.size() <= massimo && std::all_of(s.begin(), s.end(), [](char c) { return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }); }

// Di che cosa è fatta l'auto: struttura, pannelli, componenti, ruote, liquidi. Una parola sconosciuta è un errore, non un silenzio.
Robustezza leggi_robustezza(const Lettore& l) {
  Robustezza r;
  const auto male = [&](const std::string& che) { return l.guaio(nullptr, che); };
  const auto lista = [&](const char* sez, const char* chiave, size_t quanti) {
    const auto* a = l.t[sez][chiave].as_array();
    std::vector<double> v;
    const auto* n = l.nodo(sez, chiave);
    if (a) for (const auto& x : *a) if (const auto d = x.value<double>()) v.push_back(l.entro(&x, std::string("[") + sez + "] " + chiave, *d, 0, 50000));
    if (v.size() != quanti) throw l.guaio(n ? n : l.t.get(sez), std::string("[") + sez + "] " + chiave + ": servono " + std::to_string(quanti) + " numeri");
    return v;
  };
  const auto parte = [&](Pezzo p) -> Robustezza::Parte& { return r.parti[n_di(p)]; };
  r.telaio = l.s("struttura", "telaio");
  r.muso = l.n("struttura", "muso");
  { const auto c = lista("struttura", "cabina", 4); for (size_t i = 0; i < 4; ++i) { r.cabina[i] = c[i]; if (i && c[i] <= c[i - 1]) throw l.guaio(l.nodo("struttura", "cabina"), "[struttura] cabina: i quattro numeri devono crescere"); } if (c[3] > l.n("dimensioni", "lunghezza")) throw l.guaio(l.nodo("struttura", "cabina"), "[struttura] cabina: finisce oltre la coda"); }
  for (const auto& [k, q] : {std::pair<const char*, Robustezza::Rigida*>{"ant", &r.ant}, {"fianco", &r.fianco}, {"post", &r.post}, {"tetto", &r.tetto}, {"fondo", &r.fondo}}) { const auto c = lista("struttura", k, 2); if (c[0] < 1 || c[1] < 5) throw l.guaio(l.nodo("struttura", k), std::string("[struttura] ") + k + ": troppo molle; almeno [1, 5]"); *q = {c[0] * 1000, c[1] * 1000}; }

  static const std::pair<const char*, std::vector<Pezzo>> PANNELLI[] = {
      {"muso", {Pezzo::muso}}, {"cofano", {Pezzo::cofano}}, {"parafanghi_ant", {Pezzo::parafango_as, Pezzo::parafango_ad}}, {"porte", {Pezzo::porta_s, Pezzo::porta_d}}, {"fiancate", {Pezzo::fiancata_ps, Pezzo::fiancata_pd}},
      {"cofano_post", {Pezzo::cofano_post}}, {"coda", {Pezzo::coda}}, {"tetto", {Pezzo::tetto}}, {"fondo", {Pezzo::fondo}}, {"parabrezza", {Pezzo::parabrezza}}, {"lunotto", {Pezzo::lunotto}}, {"vetri", {Pezzo::vetro_s, Pezzo::vetro_d}},
      {"fari", {Pezzo::faro_s, Pezzo::faro_d}}, {"fanali", {Pezzo::fanale_s, Pezzo::fanale_d}}, {"specchi", {Pezzo::specchio_s, Pezzo::specchio_d}}, {"ala_ant", {Pezzo::ala_ant}}, {"ala_post", {Pezzo::ala_post}}};
  static const std::pair<const char*, Pezzo> MECCANICA[] = {{"motore", Pezzo::motore}, {"raffreddamento", Pezzo::raffreddamento}, {"lubrificazione", Pezzo::lubrificazione}, {"turbo", Pezzo::turbo}, {"scarico", Pezzo::scarico}, {"frizione", Pezzo::frizione},
      {"cambio", Pezzo::cambio}, {"trasmissione", Pezzo::trasmissione}, {"sterzo", Pezzo::sterzo}, {"serbatoio", Pezzo::serbatoio}, {"impianto", Pezzo::impianto}};
  static const std::pair<const char*, Pezzo> RUOTE[] = {{"sospensioni", Pezzo::sosp_as}, {"freni", Pezzo::freno_as}, {"cerchi", Pezzo::cerchio_as}, {"gomme", Pezzo::gomma_as}};
  const auto sezione = [&](const char* sez) -> const toml::table& { const auto* t = l.t[sez].as_table(); if (!t) throw male(std::string("manca la sezione [") + sez + "]"); l.viste.insert(std::string(sez) + " *"); return *t; };
  // un numero facoltativo dentro una tabella in linea: se c'è dev'essere un numero, e starci
  const auto forse = [&](const toml::table& q, const std::string& dove, const char* k, double riserva, double da, double a) {
    const auto* x = q.get(k);
    if (!x) return riserva;
    const auto v = x->value<double>();
    if (!v) throw l.guaio(x, dove + " " + k + ": serve un numero");
    return l.entro(x, dove + " " + k, *v, da, a);
  };
  const auto soltanto = [&](const toml::table& q, const std::string& dove, std::initializer_list<const char*> note) { for (const auto& [k, x] : q) if (std::none_of(note.begin(), note.end(), [&](const char* w) { return k.str() == w; })) throw l.guaio(&x, dove + ": non conosco \"" + std::string(k.str()) + "\""); };

  for (const auto& [chiave, v] : sezione("pannelli")) {
    const auto k = std::find_if(std::begin(PANNELLI), std::end(PANNELLI), [&](const auto& q) { return chiave == q.first; });
    const auto* a = v.as_array();
    if (k == std::end(PANNELLI) || !a || a->size() != 2) throw l.guaio(&v, "[pannelli] " + std::string(chiave.str()) + ": non capito; serve [\"materiale\", millimetri]");
    const std::string di = (*a)[0].value_or(std::string());
    size_t m = 0;
    while (m < 10 && di != nome(static_cast<Materia>(m)) && !(m == static_cast<size_t>(Materia::stratificato) && di == "stratificato") && !(m == static_cast<size_t>(Materia::temprato) && di == "temprato")) ++m;
    if (m == 10) throw l.guaio(&v, "[pannelli] " + std::string(chiave.str()) + ": materiale sconosciuto \"" + di + "\"; può essere acciaio, alluminio, vetroresina, kevlar, carbonio, plastica, stratificato, temprato, plexiglas, vetro");
    const auto grosso = (*a)[1].value<double>();
    if (!grosso) throw l.guaio(&v, "[pannelli] " + std::string(chiave.str()) + ": lo spessore è un numero, in millimetri");
    l.entro(&v, "[pannelli] " + std::string(chiave.str()) + ", spessore", *grosso, 0.1, 60);
    for (const Pezzo p : k->second) { auto& q = parte(p); q.presente = true; q.di = static_cast<Materia>(m); q.mm = std::max(0.1, *grosso); }
  }
  for (const Pezzo p : {Pezzo::muso, Pezzo::coda, Pezzo::fondo}) if (!parte(p).presente) throw male("[pannelli]: muso, coda e fondo ci vogliono sempre");

  for (const auto& [chiave, v] : sezione("meccanica")) {
    const auto k = std::find_if(std::begin(MECCANICA), std::end(MECCANICA), [&](const auto& q) { return chiave == q.first; });
    const auto* t = v.as_table();
    const auto* d = t ? (*t)["dove"].as_array() : nullptr;
    if (k == std::end(MECCANICA) || !d || d->empty() || d->size() > 8) throw l.guaio(&v, "[meccanica] " + std::string(chiave.str()) + ": non capito; serve { dove = [x, y, dal_muso], regge = cm, strappo = m/s }");
    auto& q = parte(k->second);
    const std::string chi = "[meccanica] " + std::string(chiave.str());
    soltanto(*t, chi, {"dove", "regge", "strappo"});
    const auto punto = [&](const toml::array* a) {
      std::array<double, 3> c{};
      if (!a || a->size() != 3) throw l.guaio(&v, chi + ": dove vuole tre numeri, o un elenco di terne");
      static constexpr const char* ASSI[] = {", traverso", ", altezza", ", dal muso"};
      const double da[] = {-2, 0, -0.5}, fino[] = {2, 4, 9.5};
      for (size_t i = 0; i < 3; ++i) { const auto w = (*a)[i].value<double>(); if (!w) throw l.guaio(&v, chi + ": dove vuole tre numeri"); c[i] = l.entro(&v, chi + ASSI[i], *w, da[i], fino[i]); }
      q.dove.push_back({c[0], c[1], c[2]});
    };
    if ((*d)[0].is_array()) for (const auto& x : *d) punto(x.as_array()); else punto(d);
    q.presente = true; q.regge = std::max(0.01, forse(*t, chi, "regge", 0.0, 0, 200) / 100); q.strappo = forse(*t, chi, "strappo", 14.0, 1, 200);
  }
  for (const auto& [k, p] : MECCANICA) if (p != Pezzo::turbo && !parte(p).presente) throw male(std::string("[meccanica]: manca ") + k);

  for (const auto& [k, primo] : RUOTE) {
    const auto* t = l.t["ruote"][k].as_table();
    if (!t) throw l.guaio(l.t.get("ruote"), std::string("[ruote]: manca ") + k);
    l.nodo("ruote", k);
    const std::string chi = std::string("[ruote] ") + k;
    soltanto(*t, chi, {"regge", "strappo", "botta", "limite", "a_terra", "usura"});
    const double regge = forse(*t, chi, "regge", 12.0, 0, 200), strappo = forse(*t, chi, "strappo", 16.0, 1, 200);
    for (size_t i = 0; i < 4; ++i) { auto& q = parte(di_ruota(primo, i)); q.presente = true; q.regge = std::max(0.01, regge / 100); q.strappo = strappo; }
  }
  const auto ruota = [&](const char* k, const char* che, double riserva, double da, double a) { return forse(*l.t["ruote"][k].as_table(), std::string("[ruote] ") + k, che, riserva, da, a); };
  r.botta_sospensione = ruota("sospensioni", "botta", 9.0, 0.5, 60); r.botta_cerchio = ruota("cerchi", "botta", 10.0, 0.5, 60); r.botta_gomma = ruota("gomme", "botta", 11.0, 0.5, 60);
  r.a_terra = ruota("gomme", "a_terra", 1.0, 0, 3); r.usura_gomma = ruota("gomme", "usura", 60.0, 1, 5000) * 1e6; r.limite_freno = ruota("freni", "limite", 700.0, 150, 2500);
  if (const auto* x = l.nodo("liquidi", "aria")) { if (!x->is_boolean()) throw l.guaio(x, "[liquidi] aria: true o false"); r.ad_aria = x->value_or(false); }
  r.litri_acqua = r.ad_aria ? 0 : l.n("liquidi", "acqua"); r.litri_olio = l.n("liquidi", "olio"); r.litri_benzina = l.n("liquidi", "benzina"); r.margine_termico = l.n("liquidi", "margine", 1.0);
  return r;
}

// Le sospensioni. La sezione è facoltativa, e lo è ogni sua voce: ciò che manca si ricava dalla massa e dal tipo d'auto.
void leggi_geometria(const Lettore& l, Scheda& a) {
  auto& g = a.geo;
  const bool corsa = a.categoria == "endurance" || a.categoria == "monoposto";
  const auto coppia = [&](const char* chiave, double ant, double post, double k, double (&dove)[2]) {
    double v[2] = {ant, post};
    if (const auto* n = l.t.contains("geometria") ? l.nodo("geometria", chiave) : nullptr) {
      const auto* q = n->as_array();
      const auto x = q && q->size() == 2 ? (*q)[0].value<double>() : std::nullopt, y = q && q->size() == 2 ? (*q)[1].value<double>() : std::nullopt;
      if (!x || !y) throw l.guaio(n, std::string("[geometria] ") + chiave + ": servono due numeri, [davanti, dietro]");
      v[0] = l.limitato(n, "geometria", chiave, *x); v[1] = l.limitato(n, "geometria", chiave, *y);
    }
    dove[0] = v[0] * k; dove[1] = v[1] * k;
  };
  const double gradi = PI / 180, peso[2] = {a.massa.totale * a.massa.anteriore / 2, a.massa.totale * (1 - a.massa.anteriore) / 2};
  g.schema[0] = g.schema[1] = "quadrilateri";
  if (const auto* n = l.t.contains("geometria") ? l.nodo("geometria", "schema") : nullptr) {
    const auto* q = n->as_array();
    static constexpr const char* NOTI[] = {"quadrilateri", "mcpherson", "bracci_obliqui", "multilink", "semiassi", "ponte_rigido"};
    for (size_t i = 0; i < 2; ++i) {
      const auto v = q && q->size() == 2 ? (*q)[i].value<std::string>() : std::nullopt;
      if (!v || std::none_of(std::begin(NOTI), std::end(NOTI), [&](const char* k) { return *v == k; })) throw l.guaio(n, "[geometria] schema: due parole, [\"davanti\", \"dietro\"], fra quadrilateri, mcpherson, bracci_obliqui, multilink, semiassi, ponte_rigido");
      g.schema[i] = *v;
    }
  }
  coppia("campanatura", corsa ? -2.0 : -0.5, corsa ? -1.2 : -0.8, gradi, g.campanatura);
  coppia("recupero", corsa ? 26 : 18, corsa ? 18 : 18, gradi, g.recupero);
  coppia("convergenza", 0, 0.1, gradi, g.convergenza);
  coppia("sterzo_corsa", corsa ? 0 : -1.5, 0.3, gradi, g.sterzo_corsa);
  coppia("centro_rollio", corsa ? 0.03 : 0.05, corsa ? 0.05 : 0.08, 1, g.centro_rollio);
  coppia("anti", 0.15, 0.20, 1, g.anti);
  coppia("cedevolezza", corsa ? 0.008 : 0.06, corsa ? 0.004 : 0.01, gradi / 1000, g.cedevolezza);
  coppia("non_sospese", 7 + 0.09 * peso[0], 7 + 0.09 * peso[1], 1, g.non_sospesa);
  coppia("gomma", peso[0] * 9.81 / 0.0155 / 1000, peso[1] * 9.81 / 0.0155 / 1000, 1000, g.gomma);
  g.incidenza = (l.t.contains("geometria") ? l.n("geometria", "incidenza", 5.0) : 5.0) * gradi;
  g.torsione = (l.t.contains("geometria") ? l.n("geometria", "torsione", corsa ? 18000.0 : 8000.0) : corsa ? 18000.0 : 8000.0) / gradi;
  for (int i = 0; i < 2; ++i) if (g.non_sospesa[i] > peso[i] * 0.45) throw l.guaio(l.t.get("geometria"), "[geometria] non_sospese: ruote, freni e mozzi pesano quasi quanto il resto dell'auto");
}

// Che cosa si può regolare. Tutto è facoltativo: ciò che manca ha i campi soliti di quel tipo d'auto.
void leggi_officina(const Lettore& l, Scheda& a) {
  const auto* t = l.t["assetto"].as_table();
  if (!t) { if (const auto* n = l.t.get("assetto")) throw l.guaio(n, "[assetto] è una sezione"); return; }
  l.viste.insert("assetto *");
  const auto parola = [&](const toml::table& q, const std::string& dove, const char* k, size_t massimo, bool serve) {
    const auto* x = q.get(k);
    if (!x) { if (serve) throw l.guaio(&q, dove + ": manca " + k); return std::string(); }
    const auto v = x->value<std::string>();
    if (!v || v->empty() || v->size() > massimo) throw l.guaio(x, dove + " " + k + ": da 1 a " + std::to_string(massimo) + " lettere");
    for (const char c : *v) if (static_cast<unsigned char>(c) < 32) throw l.guaio(x, dove + " " + k + ": contiene caratteri che non si vedono");
    return *v;
  };
  const auto due = [&](const toml::node& x, const std::string& che) {
    const auto* q = x.as_array();
    const auto v = q && q->size() == 2 ? (*q)[0].value<double>() : std::nullopt, w = q && q->size() == 2 ? (*q)[1].value<double>() : std::nullopt;
    if (!v || !w) throw l.guaio(&x, che + ": servono due numeri, quanto in meno e quanto in più della serie; oppure false se su quest'auto non si regola");
    if (*v > 0 || *w < 0 || *v < -1000 || *w > 1000) throw l.guaio(&x, che + ": il primo numero va da -1000 a 0, il secondo da 0 a 1000");
    return std::pair{*v, *w};
  };
  const auto soltanto = [&](const toml::table& q, const std::string& dove, std::initializer_list<const char*> note) { for (const auto& [k, x] : q) if (std::none_of(note.begin(), note.end(), [&](const char* w) { return k.str() == w; })) throw l.guaio(&x, dove + ": non conosco \"" + std::string(k.str()) + "\""); };
  const auto nuovo = [](const std::string& s) { return !s.empty() && s.size() <= 20 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; }); };
  static constexpr const char* EFFETTI[] = {"coppia", "coppia_alta", "cx", "cz_ant", "cz_post", "massa", "finale", "ammortizzatori", "blocco_ant", "blocco_centro", "blocco_post", "fino_a", "ritardo", "limitatore", "cambiata", "abs", "presa", "terra", "neve", "erba", "usura", "raffredda", "fondo", "bagnato", "drena", "da_pioggia", "da_neve"};
  static constexpr double DA[] = {0.2, 0.2, -1, -4, -4, -500, 0.3, 0.2, 0, 0, 0, 5, 0.1, 0.4, 0.2, 0, 0.3, 0.3, 0.2, 0.3, 0.1, 0.3, 0.3, 0.3, -8, 0, 0}, FINO[] = {2.5, 2.5, 1, 4, 4, 800, 4, 4, 1, 2, 1, 300, 5, 1.4, 3, 1, 1.5, 2.5, 4, 2.5, 5, 3, 5, 3.5, 10, 1, 1};
  static_assert(std::size(EFFETTI) == std::size(DA) && std::size(DA) == std::size(FINO));
  for (const auto& [k, x] : *t) {
    const std::string id(k.str()), che = "[assetto] " + id;
    if (id == "scelta" || id == "pronto") continue;
    const bool ala = id == "ala_ant" || id == "ala_post";
    // "molle" vale per davanti e dietro insieme; "molle_ant" e "molle_post" per uno solo
    const bool coppia = !voce_nota(id) && voce_nota(id + "_ant");
    if (!voce_nota(id) && !coppia) throw l.guaio(&x, "[assetto]: non conosco \"" + id + "\"");
    std::pair<double, double> campo{0, 0};
    if (x.is_boolean()) { if (*x.value<bool>()) throw l.guaio(&x, che + ": solo false, se su quest'auto non si regola; altrimenti due numeri"); }
    else if (ala) {
      const auto* q = x.as_table();
      if (!q || !q->get("gradi")) throw l.guaio(&x, che + ": serve { gradi = [meno, più], cz = per grado, cx = per grado }");
      soltanto(*q, che, {"gradi", "cz", "cx"});
      campo = due(*q->get("gradi"), che + " gradi");
      const size_t e = id == "ala_post";
      for (const auto& [n, dove, da, fino] : {std::tuple{"cz", &a.officina.ala_cz[e], -0.3, 0.0}, {"cx", &a.officina.ala_cx[e], 0.0, 0.1}}) { const auto* y = q->get(n); const auto v = y ? y->value<double>() : std::nullopt; if (!v) throw l.guaio(&x, che + ": manca " + n); *dove = l.entro(y, che + " " + n, *v, da, fino); }
    } else campo = due(x, che);
    if (coppia) for (const char* e : {"_ant", "_post"}) a.officina.campi.insert(a.officina.campi.begin(), {id + e, campo.first, campo.second});      // chi dice "_ant" vince
    else a.officina.campi.push_back({id, campo.first, campo.second});
  }
  const auto tabelle = [&](const char* k) {
    std::vector<const toml::table*> v;
    if (const auto* x = t->get(k)) { const auto* q = x->as_array(); if (!q) throw l.guaio(x, std::string("[[assetto.") + k + "]]: servono le doppie quadre"); for (const auto& y : *q) { if (!y.as_table()) throw l.guaio(&y, std::string("[[assetto.") + k + "]]: non capito"); v.push_back(y.as_table()); } }
    if (v.size() > 12) throw l.guaio(v[12], std::string("[[assetto.") + k + "]]: al massimo 12");
    return v;
  };
  for (const auto* q : tabelle("scelta")) {
    const std::string che = "[[assetto.scelta]]";
    soltanto(*q, che, {"id", "nome", "nota", "posizioni", "effetti"});
    Scheda::Officina::Scelta c;
    c.id = parola(*q, che, "id", 20, true); c.nome = parola(*q, che, "nome", 28, true); c.nota = parola(*q, che, "nota", 240, false);
    if (!nuovo(c.id) || voce_nota(c.id) || std::any_of(a.officina.scelte.begin(), a.officina.scelte.end(), [&](const auto& y) { return y.id == c.id; })) throw l.guaio(q->get("id"), che + " id: lettere minuscole, cifre e _, e diverso da tutte le altre voci");
    const auto *p = q->get_as<toml::array>("posizioni"), *e = q->get_as<toml::array>("effetti");
    if (!p || !e || p->size() != e->size() || p->size() < 2 || p->size() > 8) throw l.guaio(q, che + " " + c.id + ": servono da 2 a 8 posizioni e altrettanti effetti; la prima posizione è quella di serie, col suo effetto vuoto {}");
    for (const auto& y : *p) { const auto v = y.value<std::string>(); if (!v || v->empty() || v->size() > 24) throw l.guaio(&y, che + " posizioni: da 1 a 24 lettere"); c.posizioni.push_back(*v); }
    for (const auto& y : *e) {
      const auto* w = y.as_table();
      if (!w) throw l.guaio(&y, che + " effetti: ognuno è una tabella, come { cx = 0.03 }");
      auto& f = c.effetti.emplace_back();
      for (const auto& [n, z] : *w) {
        size_t i = 0;
        while (i < std::size(EFFETTI) && n.str() != EFFETTI[i]) ++i;
        const auto v = z.value<double>();
        if (i == std::size(EFFETTI) || !v) { std::string note; for (const char* k : EFFETTI) note += (note.empty() ? "" : ", ") + std::string(k); throw l.guaio(&z, che + " effetti: \"" + std::string(n.str()) + "\" non va; possono essere " + note); }
        f.emplace_back(EFFETTI[i], l.entro(&z, che + " " + EFFETTI[i], *v, DA[i], FINO[i]));
      }
    }
    if (!c.effetti[0].empty()) throw l.guaio(q, che + " " + c.id + ": la prima posizione è quella di serie, e il suo effetto dev'essere vuoto {}");
    a.officina.scelte.push_back(std::move(c));
  }
  for (const auto* q : tabelle("pronto")) {
    const std::string che = "[[assetto.pronto]]";
    soltanto(*q, che, {"nome", "nota", "voci"});
    Scheda::Officina::Pronto p;
    p.nome = parola(*q, che, "nome", 24, true); p.nota = parola(*q, che, "nota", 240, false);
    const auto* w = q->get_as<toml::table>("voci");
    if (!w || w->empty()) throw l.guaio(q, che + " " + p.nome + ": mancano le voci, come voci = { molle_ant = 20 }");
    std::map<std::string, double> m;
    for (const auto& [n, z] : *w) { const auto v = z.value<double>(); if (!v) throw l.guaio(&z, che + " " + p.nome + ": " + std::string(n.str()) + " vuole un numero"); p.voci.emplace_back(std::string(n.str()), *v); m[std::string(n.str())] = *v; }
    std::vector<std::string> fuori;
    da_misure(a, m, &fuori);
    if (!fuori.empty()) throw l.guaio(q, che + " " + p.nome + ": " + fuori.front());
    a.officina.pronti.push_back(std::move(p));
  }
}

}  // namespace

Scheda leggi_scheda(const std::string& percorso, std::vector<std::string>* avvisi) {
  toml::table t;
  try {
    t = toml::parse_file(percorso);
  } catch (const toml::parse_error& e) {
    throw std::runtime_error(percorso + ":" + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
  }
  const Lettore l{t, percorso, {}};
  Scheda a;
  a.id = l.s("identita", "id");
  if (!codice(a.id, 8)) throw l.guaio(l.nodo("identita", "id"), "[identita] id: da 1 a 8 lettere maiuscole, cifre o _");
  a.nome = l.s("identita", "nome", 64);
  a.breve = l.s("identita", "breve", 20);
  a.anno = static_cast<int>(l.n("identita", "anno"));
  a.categoria = l.s("identita", "categoria");
  l.parola("identita", "categoria", a.categoria, {"stradale", "rally", "fuoristrada", "endurance", "monoposto"});
  a.motore = l.s("identita", "motore");
  a.descrizione = l.s("identita", "scheda");
  a.attese = {l.n("attese", "zero_cento"), l.n("attese", "velocita_massima"), l.n("attese", "quattrocento_metri"),
              l.n("attese", "frenata_100"), l.n("attese", "laterale")};
  a.massa = {l.n("massa", "totale"), l.n("massa", "anteriore"), l.n("massa", "baricentro")};
  a.dim = {l.n("dimensioni", "lunghezza"), l.n("dimensioni", "larghezza"), l.n("dimensioni", "altezza"), l.n("dimensioni", "passo"),
           l.n("dimensioni", "carreggiata_ant"), l.n("dimensioni", "carreggiata_post"), l.n("dimensioni", "luce")};
  a.aero = {l.n("aerodinamica", "cx"), l.n("aerodinamica", "area"), l.n("aerodinamica", "cz_ant"), l.n("aerodinamica", "cz_post")};
  a.mot.cilindrata = l.n("motore", "cilindrata");
  a.mot.sovralimentato = l.chiedi<bool>("motore", "sovralimentato");
  a.mot.minimo = l.n("motore", "minimo");
  a.mot.limitatore = l.n("motore", "limitatore");
  a.mot.inerzia = l.n("motore", "inerzia");
  const auto* nc = l.nodo("motore", "coppia");
  const auto* curva = nc ? nc->as_array() : nullptr;
  if (!curva || curva->size() < 2 || curva->size() > 64) throw l.guaio(nc ? nc : t.get("motore"), "[motore] coppia: servono da 2 a 64 punti [giri, Nm]");
  for (const auto& p : *curva) {
    const auto* c = p.as_array();
    const auto g = c && c->size() == 2 ? (*c)[0].value<double>() : std::nullopt, q = c && c->size() == 2 ? (*c)[1].value<double>() : std::nullopt;
    if (!g || !q) throw l.guaio(&p, "[motore] coppia: ogni punto è [giri, Nm]");
    l.entro(&p, "[motore] coppia, giri", *g, 1, 30000); l.entro(&p, "[motore] coppia, Nm", *q, 0, 20000);
    if (!a.mot.coppia.empty() && *g <= a.mot.coppia.back().first) throw l.guaio(&p, "[motore] coppia: i giri devono crescere da un punto all'altro");
    a.mot.coppia.emplace_back(*g, *q);
  }
  if (std::none_of(a.mot.coppia.begin(), a.mot.coppia.end(), [](const auto& q) { return q.second > 1; })) throw l.guaio(nc, "[motore] coppia: il motore non spinge mai");
  if (a.mot.limitatore < a.mot.minimo + 500) throw l.guaio(l.nodo("motore", "limitatore"), "[motore] limitatore: almeno 500 giri sopra il minimo");
  a.mot.turbo = t.contains("turbo");
  if (a.mot.turbo) {
    a.mot.soglia = l.n("turbo", "soglia");
    a.mot.piena = l.n("turbo", "piena");
    a.mot.ritardo = l.n("turbo", "ritardo");
    a.mot.base = l.n("turbo", "base");
    a.mot.pressione = l.n("turbo", "pressione", 0.8);
    if (a.mot.piena <= a.mot.soglia) throw l.guaio(l.nodo("turbo", "piena"), "[turbo] piena: deve stare sopra la soglia");
  }
  a.tra.integrale = l.s("trasmissione", "trazione") == "integrale";
  l.parola("trasmissione", "trazione", l.s("trasmissione", "trazione"), {"posteriore", "integrale"});
  const auto* nm = l.nodo("trasmissione", "marce");
  const auto* marce = nm ? nm->as_array() : nullptr;
  if (!marce || marce->empty() || marce->size() > 12) throw l.guaio(nm ? nm : t.get("trasmissione"), "[trasmissione] marce: servono da 1 a 12 rapporti");
  for (const auto& m : *marce) {
    const auto v = m.value<double>();
    if (!v) throw l.guaio(&m, "[trasmissione] marce: solo numeri");
    l.entro(&m, "[trasmissione] marce", *v, 0.2, 20);
    if (!a.tra.marce.empty() && *v >= a.tra.marce.back()) throw l.guaio(&m, "[trasmissione] marce: ogni rapporto dev'essere più lungo, cioè più piccolo, di quello prima");
    a.tra.marce.push_back(*v);
  }
  a.tra.retromarcia = l.n("trasmissione", "retromarcia");
  a.tra.finale = l.n("trasmissione", "finale");
  a.tra.rendimento = l.n("trasmissione", "rendimento");
  a.tra.cambiata = l.n("trasmissione", "cambiata");
  a.tra.quota_ant = l.n("trasmissione", "quota_ant");
  a.tra.blocco_ant = l.n("trasmissione", "blocco_ant");
  a.tra.blocco_centro = l.n("trasmissione", "blocco_centro");
  a.tra.blocco_post = l.n("trasmissione", "blocco_post");
  a.gom = {l.s("gomme", "ant"), l.s("gomme", "post"), l.n("gomme", "raggio_ant"), l.n("gomme", "raggio_post"), l.n("gomme", "mu"),
           l.n("gomme", "sensibilita"), l.n("gomme", "deriva_picco") * PI / 180, l.n("gomme", "scorrimento_picco"),
           l.n("gomme", "sterrato"), l.n("gomme", "ghiaccio"), l.n("gomme", "erba"), 0, {}};
  a.luci.portata = l.n("luci", "portata", a.luci.portata); a.luci.apertura = l.n("luci", "apertura", a.luci.apertura); a.luci.quota = l.n("luci", "quota", a.luci.quota);
  {                                                // sul bagnato: facoltative
    const bool liscia_ = a.categoria == "endurance" || a.categoria == "monoposto";
    a.gom.dette = l.nodo("gomme", "bagnato") || l.nodo("gomme", "drena");
    a.gom.bagnato = l.n("gomme", "bagnato", liscia_ ? 0.40 : a.categoria == "rally" ? 0.78 : 0.75);
    a.gom.drena = l.n("gomme", "drena", liscia_ ? 0.1 : a.categoria == "fuoristrada" ? 4.5 : a.categoria == "rally" ? 2.8 : 2.4);
  }
  a.gom.deriva_picco_post = l.n("gomme", "deriva_picco_post", l.n("gomme", "deriva_picco") * 0.86) * PI / 180;   // facoltativa
  {                                                // pressioni di fabbrica: facoltative
    const double solita = a.categoria == "endurance" || a.categoria == "monoposto" ? 1.8 : 2.3;
    a.gom.bar[0] = a.gom.bar[1] = solita;
    if (const auto* n = l.nodo("gomme", "pressione")) {
      const auto* q = n->as_array();
      for (size_t i = 0; i < 2; ++i) { const auto v = q && q->size() == 2 ? (*q)[i].value<double>() : std::nullopt; if (!v) throw l.guaio(n, "[gomme] pressione: servono due numeri, [davanti, dietro], in bar"); a.gom.bar[i] = l.limitato(n, "gomme", "pressione", *v); }
    }
  }
  a.sos = {l.n("sospensioni", "frequenza_ant"), l.n("sospensioni", "frequenza_post"), l.n("sospensioni", "smorzamento"),
           l.n("sospensioni", "corsa"), l.n("sospensioni", "antirollio"), l.n("sospensioni", "antirollio_ant"), l.n("sospensioni", "ritorno", 1.67), l.n("sospensioni", "digressivo", 0.7)};
  leggi_geometria(l, a);
  a.fre.coppia_massima = l.n("freni", "coppia_massima");
  a.fre.ripartizione = a.fre.dischi = l.n("freni", "ripartizione");
  a.fre.abs = l.chiedi<bool>("freni", "abs");
  a.fre.capacita_termica = l.n("freni", "capacita_termica") * 1000;
  a.angolo_sterzo = l.n("sterzo", "angolo_massimo") * PI / 180;
  a.rapporto_sterzo = l.n("sterzo", "rapporto", 16.0);
  a.servo = l.n("sterzo", "servo", 0.5);
  a.motore_trasverso = l.nodo("motore", "trasverso") ? l.chiedi<bool>("motore", "trasverso") : a.descrizione.find("trasversale") != std::string::npos;
  a.colore = l.s("aspetto", "colore");
  if (!(a.colore.size() == 7 && a.colore[0] == '#' && std::all_of(a.colore.begin() + 1, a.colore.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); })))
    l.parola("aspetto", "colore", a.colore, {"rosso", "bianco", "nero", "argento", "giallo", "blu", "verde", "oppure una tinta come #c0201c"});
  a.forma = l.s("aspetto", "forma");
  a.corpo = a.plancia = a.id;                      // di norma ognuna ha i suoi; una variante può prendere in prestito quelli di un'altra
  for (const auto& [k, dove] : {std::pair<const char*, std::string*>{"corpo", &a.corpo}, {"cruscotto", &a.plancia}})
    if (l.nodo("aspetto", k)) { *dove = l.s("aspetto", k); if (!codice(*dove, 8)) throw l.guaio(l.nodo("aspetto", k), std::string("[aspetto] ") + k + ": il codice di un'altra auto"); }
  if (t.contains("suono")) {                       // facoltativa: senza, il carattere si ricava dal nome del motore
    if (const auto* q = l.nodo("suono", "accensioni")) {
      const auto* v = q->as_array();
      if (!v || v->empty() || v->size() > 16) throw l.guaio(q, "[suono] accensioni: da 1 a 16 angoli di manovella, da 0 a 720");
      for (const auto& x : *v) { const auto g = x.value<double>(); if (!g) throw l.guaio(&x, "[suono] accensioni: solo numeri"); l.entro(&x, "[suono] accensioni", *g, 0, 719.9); if (!a.suono.accensioni.empty() && *g <= a.suono.accensioni.back()) throw l.guaio(&x, "[suono] accensioni: gli angoli devono crescere"); a.suono.accensioni.push_back(*g); }
    }
    a.suono.basso = l.n("suono", "basso", 0); a.suono.squillo = l.n("suono", "squillo", 0); a.suono.irregolare = l.n("suono", "irregolare", -1);
  }
  a.rob = leggi_robustezza(l);
  if (a.mot.turbo != a.rob.parti[n_di(Pezzo::turbo)].presente) throw l.guaio(t.get("meccanica"), "[meccanica]: turbo deve esserci se e solo se c'è la sezione [turbo]");
  // misure che da sole vanno bene ma insieme no
  if (a.dim.passo > a.dim.lunghezza) throw l.guaio(l.nodo("dimensioni", "passo"), "[dimensioni] passo: più lungo dell'auto intera");
  if (a.rob.muso + a.dim.passo > a.dim.lunghezza + 0.3) throw l.guaio(l.nodo("struttura", "muso"), "[struttura] muso: con quel passo le ruote posteriori finiscono oltre la coda");
  if (a.massa.baricentro > a.dim.altezza) throw l.guaio(l.nodo("massa", "baricentro"), "[massa] baricentro: più alto del tetto");
  if (a.dim.luce >= a.dim.altezza * 0.8) throw l.guaio(l.nodo("dimensioni", "luce"), "[dimensioni] luce: non resta posto per la scocca");
  for (const double c : {a.dim.carreggiata_ant, a.dim.carreggiata_post}) if (c > a.dim.larghezza + 0.4) throw l.guaio(t.get("dimensioni"), "[dimensioni]: carreggiata più larga dell'auto");
  leggi_officina(l, a);
  if (avvisi) for (const auto& [sez, v] : t) {
    const auto* q = v.as_table();
    if (!q) { avvisi->push_back(l.guaio(&v, "non conosco \"" + std::string(sez.str()) + "\"").what()); continue; }
    if (l.viste.count(std::string(sez.str()) + " *")) continue;                                    // già controllata voce per voce
    for (const auto& [k, x] : *q) if (!l.viste.count(std::string(sez.str()) + " " + std::string(k.str()))) avvisi->push_back(l.guaio(&x, "[" + std::string(sez.str()) + "]: non conosco \"" + std::string(k.str()) + "\"").what());
  }
  return a;
}

std::vector<Scheda> leggi_garage(const std::string& cartella) {
  std::vector<std::string> file;
  for (const auto& e : std::filesystem::directory_iterator(cartella))
    if (e.path().extension() == ".toml") file.push_back(e.path().string());
  std::sort(file.begin(), file.end());
  std::vector<Scheda> v;
  for (const auto& f : file) v.push_back(leggi_scheda(f));
  if (v.empty()) throw std::runtime_error(cartella + ": nessuna scheda d'auto");
  return v;
}
std::vector<Scheda> leggi_garage(const Strati& dati) {
  std::vector<Scheda> v;
  for (const auto& f : dati.elenco("auto", ".toml")) { v.push_back(leggi_scheda(f.percorso)); v.back().origine = f.di; }
  if (v.empty()) throw std::runtime_error(dati.base() + "/auto: nessuna scheda d'auto");
  return v;
}

// Tutto ciò che la fisica e i danni leggono, e niente altro: nome, colore, forma e suono non cambiano l'impronta.
std::string Scheda::impronta() const {
  std::string d;
  const auto n = [&](double v) { char b[32]; std::snprintf(b, sizeof b, "%.9g ", v); d += b; };
  for (const double v : {massa.totale, massa.anteriore, massa.baricentro, dim.lunghezza, dim.larghezza, dim.altezza, dim.passo, dim.carreggiata_ant, dim.carreggiata_post, dim.luce, aero.cx, aero.area, aero.cz_ant, aero.cz_post, effetto_suolo(),
                         mot.cilindrata, mot.minimo, mot.limitatore, mot.inerzia, mot.soglia, mot.piena, mot.ritardo, mot.base, tra.retromarcia, tra.finale, tra.rendimento, tra.cambiata, tra.quota_ant, tra.blocco_ant, tra.blocco_centro, tra.blocco_post,
                         gom.raggio_ant, gom.raggio_post, gom.mu, gom.sensibilita, gom.deriva_picco, gom.deriva_picco_post, gom.scorrimento_picco, gom.sterrato, gom.ghiaccio, gom.erba, sos.frequenza_ant, sos.frequenza_post, sos.smorzamento, sos.corsa, sos.antirollio, sos.antirollio_ant,
                         fre.coppia_massima, fre.ripartizione, fre.capacita_termica, angolo_sterzo, rob.muso, rob.litri_acqua, rob.litri_olio, rob.litri_benzina, rob.margine_termico, rob.botta_sospensione, rob.botta_cerchio, rob.botta_gomma, rob.a_terra, rob.usura_gomma, rob.limite_freno}) n(v);
  for (const double v : {sos.ritorno, sos.digressivo, geo.incidenza, geo.torsione, rapporto_sterzo, servo}) n(v);
  for (int i = 0; i < 2; ++i) for (const double v : {geo.campanatura[i], geo.recupero[i], geo.convergenza[i], geo.sterzo_corsa[i], geo.centro_rollio[i], geo.anti[i], geo.cedevolezza[i], geo.non_sospesa[i], geo.gomma[i]}) n(v);
  n(motore_trasverso);
  n(mot.turbo); n(tra.integrale); n(fre.abs); n(rob.ad_aria);
  for (const auto& [g, c] : mot.coppia) { n(g); n(c); }
  for (const double m : tra.marce) n(m);
  for (const double c : rob.cabina) n(c);
  for (const auto& q : {rob.ant, rob.fianco, rob.post, rob.tetto, rob.fondo}) { n(q.a); n(q.b); }
  for (const auto& p : rob.parti) { n(p.presente); if (!p.presente) continue; n(static_cast<double>(p.di)); n(p.mm); n(p.regge); n(p.strappo); for (const auto& q : p.dove) { n(q.x); n(q.y); n(q.z); } }
  if (gom.dette) { n(gom.bagnato); n(gom.drena); }      // chi non le scrive ha l'impronta di sempre
  // ciò che ha cambiato l'assetto: di serie non aggiunge niente, e l'impronta resta quella di sempre
  if (!(reg == Regolata{}) || fre.dischi != fre.ripartizione || rob.partenza != 0.5 || rob.potenza_serie > 0) {
    for (int i = 0; i < 2; ++i) for (const double v : {reg.comprime[i], reg.estende[i], reg.alza[i], reg.gonfia[i], reg.campanatura[i]}) n(v);
    for (const double v : {reg.incrocio, fre.dischi, rob.partenza, rob.potenza_serie}) n(v);
    if (reg.fino_a > 0) for (const double v : {reg.fino_a, reg.oltre[0], reg.oltre[1], reg.oltre[2]}) n(v);
  }
  return impronta_breve(d);
}

double Scheda::coppia_a(double giri) const {
  const auto& c = mot.coppia;
  if (giri <= c.front().first) return c.front().second * satura(giri / c.front().first);
  for (size_t i = 1; i < c.size(); ++i)
    if (giri <= c[i].first)
      return mescola(c[i - 1].second, c[i].second, (giri - c[i - 1].first) / (c[i].first - c[i - 1].first));
  return c.back().second * satura(1 - (giri - c.back().first) / 600);
}

double Scheda::potenza_massima() const {
  const double g = giri_potenza();
  return coppia_a(g) * g * PI / 30;
}

std::vector<double> Scheda::giri_di_cambiata() const {
  std::vector<double> su;
  for (size_t g = 0; g < tra.marce.size(); ++g) {
    double giri = mot.limitatore * 0.985;
    if (g + 1 < tra.marce.size()) {
      const double k = tra.marce[g + 1] / tra.marce[g];
      for (double r = giri_potenza() * 0.85; r < giri; r += 20)
        if (coppia_a(r * k) * k > coppia_a(r)) { giri = r; break; }
    }
    su.push_back(giri);
  }
  return su;
}

double Scheda::giri_potenza() const {
  double meglio = 0, giri = 0;
  for (double g = mot.minimo; g <= mot.limitatore; g += 25)
    if (const double p = coppia_a(g) * g; p > meglio) { meglio = p; giri = g; }
  return giri;
}

}  // namespace nucleo

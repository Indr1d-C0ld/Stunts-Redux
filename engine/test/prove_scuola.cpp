// La scuola: ciò che si chiede si può fare (il maestro prende almeno l'argento), il voto è quello del banco, e una lezione non tocca né primati né registro.
#include "doctest.h"

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <thread>

#include "gioco.hpp"
#include "gioco_mod.hpp"
#include "gioco_schermo_scuola.hpp"
#include "gioco_scuola.hpp"
#include "grafica/icone.hpp"
#include "grafica/testi.hpp"
#include "nucleo/obiettivi.hpp"
#include "nucleo/scuola.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
const Strati& dati() { static const Strati d{std::string(STUNTS_DATI)}; return d; }
struct Casa {
  fs::path p = fs::temp_directory_path() / ("stunts_scuola_" + std::to_string(std::random_device{}()));
  Casa() { fs::create_directories(p); }
  ~Casa() { std::error_code e; fs::remove_all(p, e); }
};
void aspetta(Gioco& g) { while (g.dove() == Gioco::Dove::carico) { g.passo({}, 1.0 / 60); std::this_thread::sleep_for(std::chrono::milliseconds(3)); } }
const grafica::Regia::Lezione_& pannello(const Gioco& g) { return g.regia()->lezione; }
std::string errore(const fs::path& f, const std::string& testo) {
  { std::ofstream(f) << testo; }
  try { Scuola::prova(f.string(), ""); } catch (const std::exception& e) { return e.what(); }
  return "";
}
const char* BUONA = "capitolo uno | Uno | Una frase.\nlezione prima\ntitolo Prima\nauto VETT\npista OVALE\ninsegna Qualcosa.\nserve rimesse = 0 | Mai rimesso\nmisura tempo | Tempo | tempo\nmedaglie 90 80 70 60\n";
}  // namespace

TEST_CASE("scuola: trentasei lezioni in sette capitoli, ognuna con auto, pista e misura che ci sono, e per ogni auto quella del suo mestiere") {
  const Scuola s(dati());
  CHECK(s.capitoli().size() == 7); CHECK(s.lezioni().size() == 36);
  std::set<std::string> chiavi, titoli, impronte, auto_;
  for (const auto& l : s.lezioni()) {
    INFO(l.chiave);
    CHECK(chiavi.insert(l.chiave).second); CHECK(titoli.insert(l.titolo).second); CHECK(impronte.insert(l.impronta()).second);
    CHECK(l.origine.empty()); CHECK_FALSE(l.serve.empty()); CHECK_FALSE(l.consigli.empty());
    CHECK_FALSE(Scuola::pista(dati(), l.pista).empty()); CHECK(dati().ha("auto/" + l.auto_ + ".toml"));
    CHECK(l.grado(l.gradi[0]) == 0); CHECK(l.grado(l.gradi[3]) == 3);
    if (l.capitolo == "auto") auto_.insert(l.auto_);
  }
  CHECK(auto_.size() == 11);
}

TEST_CASE("scuola: il maestro prende almeno l'argento in ogni lezione, con la stessa fisica di chi gioca") {
  const Scuola s(dati());
  const Listino li = Listino::leggi(dati().file("spettacolo/listino.txt"));
  std::vector<int> m(s.lezioni().size(), -2);
  std::vector<double> v(m.size());
  std::atomic<size_t> k{0};
  std::vector<std::thread> t;
  for (int j = 0; j < 8; ++j) t.emplace_back([&] { for (size_t i; (i = k++) < m.size();) { const auto& l = s.lezioni()[i]; const Referto r = esegue(l, allestisci(l, dati()), li); m[i] = l.medaglia(r); v[i] = r.num(l.misura); } });
  for (auto& x : t) x.join();
  for (size_t i = 0; i < m.size(); ++i) CHECK_MESSAGE(m[i] >= 1, (s.lezioni()[i].chiave + ": " + s.lezioni()[i].numero(v[i])));
}

TEST_CASE("scuola: gli errori dicono file e riga; una mod rifà una lezione o ne aggiunge, e il voto resta suo") {
  Casa c;
  const fs::path f = c.p / "x.txt";
  CHECK(errore(f, BUONA) == "");
  const auto cambia = [&](const std::string& a, const std::string& b) { std::string s = BUONA; s.replace(s.find(a), a.size(), b); return errore(f, s); };
  CHECK(cambia("auto VETT\n", "").find("x.txt:2: ") != std::string::npos);
  CHECK(cambia("medaglie 90 80 70 60", "medaglie 90 80 85 60").find("stesso verso") != std::string::npos);
  CHECK(cambia("medaglie 90 80 70 60", "medaglie 90 80 70").find("x.txt:9: ") != std::string::npos);
  CHECK(cambia("rimesse = 0 |", "rimesse ~ 0 |").find("x.txt:7: ") != std::string::npos);
  CHECK(cambia("pista OVALE", "pista ../../etc").find("x.txt:5: ") != std::string::npos);
  CHECK(cambia("capitolo uno | Uno | Una frase.\n", "").find("capitolo") != std::string::npos);
  CHECK(errore(f, std::string(BUONA) + "gesto 100 1 traverso=90\n").find("traverso") != std::string::npos);
  CHECK(errore(f, std::string(BUONA) + "gesto 100 1 traverso=30 gas=0.5\ngesto 200 3 piroetta=destra\ngesto 300 2 bilico=-20\n") == "");
  CHECK(errore(f, std::string(BUONA) + "gesto 200 1 mano\ngesto 100 1 mano\n").find("ordine") != std::string::npos);

  // una mod: una lezione sua e una del gioco resa più facile
  fs::create_directories(c.p / "mod/lezioni/scuola");
  { std::ofstream(c.p / "mod/lezioni/mod.toml") << "[mod]\nformato = 1\nid = \"lezioni\"\nnome = \"Lezioni\"\nautore = \"prova\"\nversione = \"1.0\"\n"; }
  { std::ofstream(c.p / "mod/lezioni/scuola/mie.txt") << BUONA << "capitolo volante\nlezione primo_giro\ntitolo Allacciare le cinture\nauto AUDI\npista OVALE\ninsegna Facile.\nserve rimesse = 0 | Mai rimesso in pista\nmisura tempo | Tempo | tempo\nmedaglie 400 300 200 150\n"; }
  Gioco g(STUNTS_DATI, "", (c.p / "primati.txt").string());
  const int i = g.catalogo().trova("lezioni");
  REQUIRE(i >= 0);
  const Mod& m = g.catalogo().mod()[static_cast<size_t>(i)];
  CHECK_MESSAGE(m.errori.empty(), (m.errori.empty() ? "" : m.errori[0])); CHECK(m.quante("scuola") == 1);
  const auto chiave = [&](const char* k) { return g.chiave_lezione(g.scuola().lezioni()[static_cast<size_t>(g.scuola().trova(k))]); };
  CHECK(chiave("primo_giro") == "primo_giro");
  g.catalogo().accendi(static_cast<size_t>(i), true); g.ricarica();
  CHECK(g.scuola().lezioni().size() == 37);
  CHECK(chiave("primo_giro").rfind("primo_giro~", 0) == 0); CHECK(chiave("prima").rfind("prima~", 0) == 0); CHECK(chiave("vite") == "vite");
  // e una rotta si ferma al controllo
  { std::ofstream(c.p / "mod/lezioni/scuola/mie.txt") << "capitolo uno | Uno | Frase.\nlezione prima\ntitolo Prima\nauto NESSUNA\npista OVALE\ninsegna X.\nmisura tempo | Tempo | tempo\nmedaglie 9 8 7 6\n"; }
  Gioco h(STUNTS_DATI, "", (c.p / "primati.txt").string());
  const Mod& r = h.catalogo().mod()[static_cast<size_t>(h.catalogo().trova("lezioni"))];
  REQUIRE_FALSE(r.errori.empty()); CHECK(r.errori[0].find("NESSUNA") != std::string::npos);
}

TEST_CASE("scuola: in gioco il maestro fa vedere, poi tocca a chi gioca; il voto si salva, primati e corse no") {
  Casa c;
  const std::string primati = (c.p / "primati.txt").string();
  const Strati s = dati();
  double fatto = 0;
  const auto corre = [&](Gioco& g) {               // chi gioca guida come il maestro
    const Lezione l = g.scuola().lezioni()[static_cast<size_t>(g.scuola().trova("primo_giro"))];
    Maestro m(g.gara()->via(), g.gara()->auto_.scheda(), l);
    for (int i = 0; i < 300 * 60 && g.gara()->fase != Fase::arrivo; ++i) { Tasti k; for (int j = 0; j < 8; ++j) k.guida = m.guida(*g.gara()); g.passo(k, 1.0 / 60); }      // il maestro conta i passi della fisica: otto per quadro
    REQUIRE(g.gara()->fase == Fase::arrivo);
    g.passo({}, 1.0 / 60);
    CHECK(pannello(g).finita);
  };
  {
    Gioco g(STUNTS_DATI, "", primati);
    Tasti conferma; conferma.conferma = true;
    g.fai_lezione("primo_giro", true); aspetta(g);
    REQUIRE(g.gara());
    CHECK(pannello(g).attiva); CHECK(pannello(g).maestro);
    for (int i = 0; i < 120 * 60 && !pannello(g).finita; ++i) g.passo({}, 1.0 / 60);
    REQUIRE(pannello(g).finita); CHECK(pannello(g).medaglia >= 1);
    CHECK(g.quaderno().tutti().empty());           // il voto del maestro non è di chi gioca
    CHECK(valore(g.registro().contatori(), "scuola/guardate") == 1);
    for (int i = 0; i < 90; ++i) g.passo({}, 1.0 / 60);
    g.passo(conferma, 1.0 / 60); aspetta(g);
    REQUIRE(g.gara()); CHECK_FALSE(pannello(g).maestro);
    corre(g);
    fatto = g.gara()->tempo;
    CHECK(pannello(g).primato);
    const auto v = g.quaderno().di("primo_giro");
    CHECK(v.medaglia >= 0); CHECK(v.misura == doctest::Approx(fatto)); CHECK(v.volte == 1);
    CHECK(valore(g.registro().contatori(), "scuola/superate") == 1); CHECK(valore(g.registro().contatori(), "scuola/capitolo:volante") == 1); CHECK(valore(g.registro().contatori(), "scuola/stelle") == v.medaglia + 1);
    CHECK(valore(g.registro().contatori(), "corse") == 0); CHECK(valore(g.registro().contatori(), "arrivi") == 0);
    CHECK_FALSE(fs::exists(primati));
  }
  { std::ofstream(c.p / "scuola.txt", std::ios::app) << "riga rovinata\nvite 9 -3 1 mai\n"; }
  Gioco g(STUNTS_DATI, "", primati);
  CHECK(g.quaderno().di("primo_giro").misura == doctest::Approx(fatto)); CHECK(g.quaderno().di("vite").medaglia == -1);
  // al rallentatore si impara, ma il voto non si segna
  g.imposta(impostazioni::V::velocita, 50);
  g.fai_lezione("primo_giro"); aspetta(g);
  corre(g);
  CHECK(pannello(g).lenta); CHECK(g.quaderno().di("primo_giro").volte == 1);
}

TEST_CASE("scuola: ciò che la lezione spegne resta spento, e le scelte di chi gioca non cambiano") {
  Casa c;
  Gioco g(STUNTS_DATI, "", (c.p / "primati.txt").string());
  const bool prima = g.scelte().si(impostazioni::V::cambio);
  REQUIRE(prima);
  g.fai_lezione("a_mano"); aspetta(g);
  REQUIRE(g.gara());
  CHECK_FALSE(g.gara()->auto_.aiuti.cambio_automatico); CHECK(g.gara()->auto_.aiuti.antibloccaggio);
  Tasti t; t.cambio_auto = true; g.passo(t, 1.0 / 60);
  CHECK_FALSE(g.gara()->auto_.aiuti.cambio_automatico); CHECK(g.scelte().si(impostazioni::V::cambio) == prima);
  g.fai_lezione("primo_giro"); aspetta(g);
  CHECK(g.gara()->auto_.aiuti.cambio_automatico);
}

TEST_CASE("scuola: la schermata scorre capitoli e lezioni, il grado cresce con le stelle, e in inglese c'è tutto") {
  Gioco g(STUNTS_DATI, "", "");
  g.apri_scuola("giro");
  REQUIRE(g.schermo_scuola()); REQUIRE(g.schermo_scuola()->lezione());
  CHECK(g.schermo_scuola()->lezione()->chiave == "giro");
  Tasti destra, giu; destra.destra = true; giu.giu = true;
  g.passo(destra, 1.0 / 60); CHECK(g.schermo_scuola()->lezione()->chiave == "coda");
  g.passo(giu, 1.0 / 60); CHECK(g.schermo_scuola()->lezione()->chiave == "sterrato");
  auto tela = std::make_unique<grafica::Tela>();
  for (const auto& l : g.scuola().lezioni()) { g.apri_scuola(l.chiave); g.disegna(*tela); }
  CHECK(patente(0, 144) == 0); CHECK(patente(143, 144) == patenti().size() - 2); CHECK(patente(144, 144) == patenti().size() - 1);

  std::ifstream f(std::string(STUNTS_MOD) + "/english/testi/english.txt");
  const std::string en = "\n" + std::string(std::istreambuf_iterator<char>(f), {});
  const auto c_e = [&](const std::string& x) { CHECK_MESSAGE(en.find("\n" + x + " = ") != std::string::npos, x); };
  for (const auto& k : g.scuola().capitoli()) { c_e(k.titolo); c_e(k.motto); }
  for (const auto& l : g.scuola().lezioni()) { c_e(l.titolo); c_e(l.testo); c_e(l.dice); for (const auto& x : l.consigli) c_e(x); for (const auto& x : l.serve) c_e(x.testo); }
  for (const auto& p : patenti()) c_e(p.nome);
  const Obiettivi ob(dati());
  for (const auto& o : ob.tutti()) if (o.categoria == "scuola") { for (const auto& n : o.nomi) c_e(n); c_e(o.dice); }
  CHECK(fs::exists(std::string(STUNTS_MOD) + "/english/guida/scuola.txt"));
}

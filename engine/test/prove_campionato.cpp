// Prove del campionato: le regole e i conti, i file, le gare di chi corre in disparte, e una stagione vera corsa dentro il gioco.
#include "doctest.h"
#include "originali.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <random>
#include <set>
#include <thread>

#include "gioco.hpp"
#include "gioco_classifiche.hpp"
#include "gioco_schermo_campionato.hpp"
#include "nucleo/campionato.hpp"
#include "nucleo/pilota.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
const std::vector<Scheda>& garage() { static const auto g = leggi_garage(Strati(STUNTS_DATI)); return g; }
const std::vector<Stile>& piloti() { static const auto g = leggi_piloti(Strati(STUNTS_DATI)); return g; }
const Scheda& auto_(const std::string& id) { return *std::find_if(garage().begin(), garage().end(), [&](const Scheda& s) { return s.id == id; }); }
const Stile& stile(const std::string& id) { return *std::find_if(piloti().begin(), piloti().end(), [&](const Stile& s) { return s.id == id; }); }
std::string grande(std::string s) { for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); return s; }
const std::string TUTTE = std::string(STUNTS_DATI) + "/piste|" + STUNTS_PISTE;      // le nostre e quelle del 1990
std::string file_pista(const std::string& nome) { for (const auto& f : Pista::elenco(TUTTE)) if (grande(fs::path(f).stem().string()) == grande(nome)) return f; return ""; }
struct Strada { Pista p; Percorso v; explicit Strada(const std::string& n) : p(Pista::leggi(file_pista(n))), v(Percorso::traccia(p)) {} };
std::string casa(const std::string& n) {
  const char* t = std::getenv("TMPDIR");
  const fs::path d = fs::path(t ? t : "/tmp") / ("stunts_camp_" + n);
  std::error_code e; fs::remove_all(d, e); fs::create_directories(d);
  return d.string();
}
Campionato breve() { return leggi_campionato("titolo Prova\nlivello 2\nauto JAGU\nrivali uguali\nripartenze 2\npunti 10 7 5\npulita 1\ntappa EXERCISE\ntappa CLEANER\n", "prova", "prova.txt"); }
Stagione stagione(const Campionato& c, std::vector<std::string> p) { Stagione s; s.c = c; s.auto_ = "JAGU"; s.quando = "2026-12-24 10:00:00"; s.piloti = std::move(p); s.seme = 7; s.ripartenze = c.ripartenze; return s; }
// con STUNTS_FOTO=cartella le schermate si guardano
void foto(Gioco& g, const std::string& nome) {
  static grafica::Tela t;
  g.disegna(t);
  if (const char* d = std::getenv("STUNTS_FOTO")) {
    std::ofstream f(std::string(d) + "/" + nome + ".ppm", std::ios::binary);
    f << "P6 " << grafica::LARGO << ' ' << grafica::ALTO << " 255\n";
    for (int i = 0; i < grafica::LARGO * grafica::ALTO; ++i) { const auto c = g.tavolozza().rgb[t.dati()[i]]; const char q[3] = {static_cast<char>(c >> 16), static_cast<char>(c >> 8), static_cast<char>(c)}; f.write(q, 3); }
  }
}
}  // namespace

TEST_CASE("campionato: quelli del gioco si leggono, si corrono e si riscrivono uguali" VUOLE_IL_1990) {
  const auto tutti = leggi_campionati(Strati(STUNTS_DATI));
  REQUIRE(tutti.size() >= 11);
  const grafica::Icone icone{Strati(STUNTS_DATI)};
  std::set<std::string> titoli;
  std::map<std::string, int> scenario;
  for (const auto& f : Pista::elenco(TUTTE)) scenario[grande(fs::path(f).stem().string())] = Pista::leggi(f).scenario;
  int prima = 0;
  for (const auto& c : tutti) {
    CAPTURE(c.chiave);
    CHECK(titoli.insert(c.titolo).second); CHECK_FALSE(c.motto.empty()); CHECK(c.livello >= prima); prima = c.livello;
    CHECK(icone.difetto(c.icona) == "");
    for (const auto& a : c.auto_) CHECK(std::any_of(garage().begin(), garage().end(), [&](const Scheda& s) { return s.id == a; }));
    if (!c.uguali) for (const auto& p : piloti()) { REQUIRE(c.sue.contains(p.id)); CHECK(c.ammessa(c.sue.at(p.id))); }
    for (const auto& t : c.tappe) { CAPTURE(t.pista); REQUIRE(scenario.contains(t.pista)); CHECK(t.meteo.possibile(scenario[t.pista])); }
    Campionato d = leggi_campionato(scrivi_campionato(c), c.chiave, "copia");
    CHECK(d.tappe == c.tappe); CHECK(d.titolo == c.titolo); CHECK(d.motto == c.motto); CHECK(d.punti == c.punti); CHECK(d.auto_ == c.auto_); CHECK(d.sue == c.sue); CHECK(d.uguali == c.uguali); CHECK(d.ripartenze == c.ripartenze); CHECK(d.pulita == c.pulita); CHECK(d.assetto == c.assetto); CHECK(d.icona == c.icona);
  }
}

TEST_CASE("campionato: un file sbagliato dice dove e perché") {
  for (const char* s : {"", "titolo X\n", "tappa\n", "titolo X\ntappa DEFAULT grandine\n", "titolo X\nlivello 9\ntappa DEFAULT\n", "titolo X\ntappa ../../etc\n", "titolo X\npippo 3\ntappa DEFAULT\n", "titolo X\nrivali BR\ntappa DEFAULT\n", "titolo X\nripartenze -4\ntappa DEFAULT\n"}) {
    CAPTURE(s);
    try { leggi_campionato(s, "x", "x.txt"); FAIL("accettato"); } catch (const std::runtime_error& e) { CHECK(std::string(e.what()).find("x.txt") != std::string::npos); }
  }
  std::string lungo = "titolo X\n"; for (int i = 0; i < 61; ++i) lungo += "tappa DEFAULT\n";
  CHECK_THROWS(leggi_campionato(lungo, "x", "x.txt"));
}

TEST_CASE("campionato: punti, pari merito, ritiri e ripartenze") {
  Stagione s = stagione(breve(), {"BR", "SV"});
  CHECK(s.diretto() == "BR"); CHECK_FALSE(s.deciso());
  CHECK(s.si_parte()); s.parte(); CHECK(s.ripartenze == 2);      // la prima partenza è gratis
  s.parte(); s.parte(); CHECK(s.ripartenze == 0); CHECK_FALSE(s.si_parte());
  s.chiudi({{"", "JAGU", 60, 1}, {"BR", "JAGU", 70, 0}, {"SV", "JAGU", 50, 0}});
  CHECK(s.partenze == 0); CHECK(s.si_parte());     // alla tappa dopo si parte comunque
  auto v = s.classifica();
  CHECK(v[0].pilota == "SV"); CHECK(v[0].punti == 11); CHECK(v[1].pilota == ""); CHECK(v[1].punti == 7); CHECK(v[2].punti == 6);
  CHECK(s.diretto() == "BR");                      // un punto contro quattro
  s.chiudi({{"SV", "JAGU", 0, 15}, {"BR", "JAGU", 80, 0}, {"", "JAGU", 80, 0}});
  CHECK(s.finita());
  CHECK(s.fatte[1][0].pilota.empty());             // a pari tempo passa chi gioca
  CHECK(s.fatte[1][2].punti == 0);
  v = s.classifica();
  CHECK(v[0].pilota.empty()); CHECK(v[0].punti == 18); CHECK(v[0].prima == 2); CHECK(s.io().posto == 1);
  s.chiudi({{"", "JAGU", 1, 0}}); CHECK(s.fatte.size() == 2);
  // riletta è la stessa
  const Stagione q = leggi_stagione(scrivi_stagione(s), "x");
  CHECK(scrivi_stagione(q) == scrivi_stagione(s)); CHECK(q.classifica()[0].punti == 18); CHECK(q.seme_di(1, "BR") == s.seme_di(1, "BR")); CHECK(q.seme_di(0, "BR") != q.seme_di(1, "BR"));
  const std::string testo = scrivi_stagione(s);
  for (size_t n = 0; n < testo.size(); n += 37) try { leggi_stagione(testo.substr(0, n), "x"); } catch (const std::runtime_error&) {} catch (const std::exception&) {}      // troncata: un errore, mai un disastro
  // pari punti: decidono le vittorie
  Stagione p = stagione(leggi_campionato("titolo X\npunti 4 2 2\npulita 0\ntappa EXERCISE\ntappa CLEANER\n", "x", "x"), {"BR", "SV"});
  p.chiudi({{"BR", "JAGU", 10, 0}, {"", "JAGU", 11, 0}, {"SV", "JAGU", 12, 0}});
  p.c.punti = {2, 4, 0};
  p.chiudi({{"SV", "JAGU", 10, 0}, {"", "JAGU", 11, 0}, {"BR", "JAGU", 12, 0}});
  CHECK(p.classifica()[0].pilota.empty());
}

TEST_CASE("campionato: chi corre in disparte fa una gara vera, e sempre la stessa" VUOLE_IL_1990) {
  const Strada w("CLEANER");
  const auto a = corre(w.p, w.v, auto_("JAGU"), stile("SV"), 11, {}), b = corre(w.p, w.v, auto_("JAGU"), stile("SV"), 11, {}), c = corre(w.p, w.v, auto_("JAGU"), stile("BR"), 11, {});
  REQUIRE(a.arrivata); REQUIRE(c.arrivata);
  CHECK(a.tempo == b.tempo); CHECK(a.ogni == b.ogni); CHECK(a.tempo < c.tempo);
  CHECK(std::is_sorted(a.ogni.begin(), a.ogni.end())); CHECK(a.a(0) == 0); CHECK(a.a(525) > a.a(500)); CHECK(a.a(1e6) == -1); CHECK(a.a(w.v.lunghezza - 60) <= a.tempo);
  // la griglia, su più thread, dà gli stessi numeri; e si può interrompere
  std::ifstream f(file_pista("CLEANER"), std::ios::binary);
  const std::vector<std::uint8_t> trk{std::istreambuf_iterator<char>(f), {}};
  Griglia g(trk, {{stile("SV"), auto_("JAGU"), 11}, {stile("BR"), auto_("JAGU"), 11}}, {});
  g.aspetta(); REQUIRE(g.pronta()); CHECK(g.esito(0).tempo == a.tempo); CHECK(g.esito(1).tempo == c.tempo);
  const auto da = std::chrono::steady_clock::now();
  { std::ifstream h(file_pista("HELL2"), std::ios::binary); Griglia lunga({std::istreambuf_iterator<char>(h), {}}, {{stile("BR"), auto_("LM02"), 1}}, {}); }
  CHECK(std::chrono::duration<double>(std::chrono::steady_clock::now() - da).count() < 30);
  Griglia rotta({1, 2, 3}, {{stile("SV"), auto_("JAGU"), 1}}, {}); rotta.aspetta(); CHECK_FALSE(rotta.esito(0).arrivata);
}

TEST_CASE("campionato: i tempi delle classifiche sono corsi davvero" VUOLE_IL_1990) {
  const TempiRivali t = TempiRivali::leggi(std::string(STUNTS_DATI) + "/tempi/rivali.txt");
  REQUIRE(t.per_pista.size() == 41 + 16);
  for (const auto& [p, v] : t.per_pista) { CAPTURE(p); CHECK_FALSE(file_pista(p).empty()); CHECK(v.size() >= 36); }
  for (const auto& [pista, a, chi] : {std::tuple{"CLEANER", "PMIN", "SV"}, {"DEFAULT", "COUN", "BR"}, {"EXERCISE", "LM02", "HW"}}) {      // qualcuno rifatto adesso
    const Strada w(pista);
    const auto e = corre(w.p, w.v, auto_(a), stile(chi), 1, {});
    double scritto = 0;
    for (const auto& q : t.per_pista.at(pista)) if (q.auto_ == a && q.pilota == chi) scritto = q.tempo;
    CAPTURE(pista);
    #ifdef _WIN32
    CHECK(e.tempo == doctest::Approx(scritto).epsilon(3e-3));      // la libreria matematica di Windows arrotonda in altro modo: i tempi li ha corsi Linux
#else
    CHECK(e.tempo == doctest::Approx(scritto).epsilon(1e-5));
#endif
  }
}

TEST_CASE("classifiche: ognuno col suo tempo migliore, e assetti e mod restano fuori") {
  Classifiche c;
  c.rivali.per_pista["A"] = {{"SV", "COUN", 50, 0}, {"SV", "JAGU", 40, 0}, {"BR", "COUN", 60, 1}};
  c.rivali.per_pista["A B"] = {{"SV", "COUN", 1, 0}};
  c.miei = {{"A COUN", 55}, {"A JAGU*", 10}, {"A JAGU~12ab", 9}, {"AA COUN", 1}};
  auto v = c.di("A");
  REQUIRE(v.size() == 3); CHECK(v[0].pilota == "SV"); CHECK(v[0].auto_ == "JAGU"); CHECK(v[1].pilota.empty()); CHECK(v[1].tempo == 55); CHECK(v[1].posto == 2);
  v = c.di("A", "JAGU"); REQUIRE(v.size() == 1); CHECK(v[0].pilota == "SV");
  const auto g = c.generale({"A"});
  REQUIRE(g.size() == 3); CHECK(g[0].pilota == "SV"); CHECK(g[0].punti == 10); CHECK(g[1].pilota.empty()); CHECK(g[1].punti == 7); CHECK(g[1].piste == 1);
  CHECK(c.generale({}).size() == 1);
}

TEST_CASE("campionati di chi gioca: si salvano, si rileggono, e un file guasto non porta via gli altri") {
  const std::string d = casa("archivio");
  Campionati a(d); a.rileggi(Strati(STUNTS_DATI));
  const size_t n = a.tutti().size();
  Campionato c = breve(); c.chiave.clear(); c.titolo = "È già ora!";
  const std::string k = a.salva_mio(c), k2 = a.salva_mio(c);
  CHECK(k.rfind("mio_", 0) == 0); CHECK(k != k2); CHECK(a.tutti().size() == n + 2);
  a.iscrivi(stagione(a.tutti()[static_cast<size_t>(a.trova(k))], {"BR"}));
  { std::ofstream(d + "/campionati/miei/ROTTO.txt") << "titolo\n"; std::ofstream(d + "/campionati/in_corso/rotta.txt") << "quando x\n"; std::ofstream(d + "/campionati/albo.txt") << "spazzatura\n"; }
  Campionati b(d); b.rileggi(Strati(STUNTS_DATI));
  CHECK(b.tutti().size() == n + 2); CHECK_FALSE(b.guaio().empty()); REQUIRE(b.stagione(k)); CHECK(b.stagione(k)->c.mio);
  auto* s = b.stagione(k);
  s->chiudi({{"", "JAGU", 1, 0}, {"BR", "JAGU", 2, 0}}); s->chiudi({{"", "JAGU", 1, 0}, {"BR", "JAGU", 2, 0}});
  b.archivia(k);
  CHECK_FALSE(b.stagione(k)); CHECK(b.migliore(k) == 1); CHECK(b.vinti(k) == 1);
  Campionati e(d); e.rileggi(Strati(STUNTS_DATI)); CHECK(e.vinti(k) == 1); CHECK_FALSE(e.stagione(k));
  e.togli_mio(k); CHECK(e.trova(k) < 0); CHECK(fs::exists(d + "/campionati/cestino/" + k.substr(4) + ".txt"));
}

TEST_CASE("una stagione vera nel gioco: si parte, si ricomincia, ci si ritira, si arriva e si finisce nell'albo" VUOLE_IL_1990) {
  const std::string d = casa("gioco");
  fs::create_directories(d + "/campionati/miei");
  { std::ofstream f(d + "/campionati/miei/PROVA.txt"); f << scrivi_campionato(breve()) << "tappa CLEANER\n"; }
  auto g = std::make_unique<Gioco>(STUNTS_DATI, STUNTS_PISTE, d + "/primati.txt");
  const auto fai = [&](auto f) { Tasti k; f(k); g->passo(k, 1.0 / 60); };
  const auto attendi = [&](auto finche) { for (int i = 0; i < 60000 && !finche(); ++i) { g->passo({}, 0.02); std::this_thread::sleep_for(std::chrono::milliseconds(2)); } REQUIRE(finche()); };
  const auto si = [](Tasti& k) { k.conferma = true; };
  const auto premi = [&](const char* q) { fai([&](Tasti& k) { k.battuti.push_back(q); }); };
  const auto guida = [&] {
    Pilota p(g->gara()->via(), g->scheda(), 0.8);
    for (int i = 0; i < 400 * 60 && g->gara()->fase != Fase::arrivo; ++i) fai([&](Tasti& k) { k.guida = p.guida(g->gara()->auto_, g->gara()->indice); if (g->gara()->fase == Fase::incidente || p.si_arrende()) { k.conferma = k.rimetti = true; p.ripresa(); } });
    REQUIRE(g->gara()->fase == Fase::arrivo);
  };
  auto* c = &g->campionati();
  const int i = c->trova("mio_PROVA");
  REQUIRE(i >= 0);
  // dal titolo all'iscrizione
  fai([](Tasti& k) { k.giu = true; }); fai([](Tasti& k) { k.giu = true; }); fai(si);
  REQUIRE(g->dove() == Gioco::Dove::campionato);
  for (int k = 0; k < i; ++k) fai([](Tasti& q) { q.giu = true; });
  foto(*g, "elenco");
  fai(si); REQUIRE(g->schermo_campionato()->foglio() == SchermoCampionato::Foglio::iscrizione); foto(*g, "iscrizione");
  fai(si); REQUIRE(g->schermo_campionato()->foglio() == SchermoCampionato::Foglio::stagione); foto(*g, "stagione");
  REQUIRE(c->stagione("mio_PROVA")); CHECK(c->stagione("mio_PROVA")->auto_ == "JAGU"); CHECK(c->stagione("mio_PROVA")->piloti.size() == 6);
  // la prova libera non conta
  premi("P"); attendi([&] { return g->dove() == Gioco::Dove::gara; });
  CHECK_FALSE(g->duello()); CHECK(c->stagione("mio_PROVA")->partenze == 0);
  fai([](Tasti& k) { k.pausa = true; }); fai([](Tasti& k) { k.su = true; }); fai(si);
  REQUIRE(g->dove() == Gioco::Dove::campionato);
  // la prima tappa, con uno accanto; si ricomincia una volta
  fai(si); attendi([&] { return g->dove() == Gioco::Dove::gara; });
  REQUIRE(g->duello()); CHECK(g->duello()->stile().id == "BR"); CHECK(c->stagione("mio_PROVA")->partenze == 1); CHECK(c->stagione("mio_PROVA")->ripartenze == 2);
  fai([](Tasti& k) { k.pausa = true; }); fai([](Tasti& k) { k.giu = true; }); foto(*g, "pausa"); fai(si);
  CHECK(g->dove() == Gioco::Dove::gara); CHECK(c->stagione("mio_PROVA")->ripartenze == 1);
  attendi([&] { return g->griglia()->pronta(); });
  CHECK(g->griglia()->chi().size() == 6);
  guida();
  CHECK_FALSE(g->regia()->posto.empty()); foto(*g, "arrivo_in_pista");
  const double mio = g->gara()->tempo_finale;
  { const auto& v = g->registro().corse(); REQUIRE_FALSE(v.empty()); const auto& q = v.back();      // chi è ancora in pista è indietro di qualcosa, non di zero
    if (q.num("vinta") > 0) { CHECK(q.num("distacco") > 0.2); }
    else { CHECK(q.num("persa") > 0); CHECK(q.num("distacco") < 0); } }
  fai(si); REQUIRE(g->dove() == Gioco::Dove::campionato);
  attendi([&] { return !g->gara(); });
  const auto* s = c->stagione("mio_PROVA");
  REQUIRE(s->fatte.size() == 1); REQUIRE(s->fatte[0].size() == 7);
  double miei = 0; std::set<std::string> visti;
  for (const auto& r : s->fatte[0]) { visti.insert(r.pilota); if (r.pilota.empty()) miei = r.tempo; else CHECK(r.tempo > 0); }
  CHECK(visti.size() == 7); CHECK(miei == mio);
  CHECK(valore(g->registro().contatori(), "camp/gare") == 1);
  for (int k = 0; k < 200; ++k) g->passo({}, 0.02);
  foto(*g, "giornale"); fai(si); foto(*g, "stagione_2");
  CHECK(g->schermo_campionato()->foglio() == SchermoCampionato::Foglio::stagione);
  // seconda tappa: ritiro dalla pausa, che si conferma due volte
  fai(si); attendi([&] { return g->dove() == Gioco::Dove::gara; });
  fai([](Tasti& k) { k.pausa = true; }); fai([](Tasti& k) { k.su = true; }); fai([](Tasti& k) { k.su = true; });
  fai(si); CHECK(g->dove() == Gioco::Dove::pausa); foto(*g, "ritiro"); fai(si);
  attendi([&] { return c->stagione("mio_PROVA")->fatte.size() == 2; });
  CHECK(c->stagione("mio_PROVA")->fatte[1].back().pilota.empty()); CHECK(c->stagione("mio_PROVA")->fatte[1].back().punti == 0);
  // si chiude il gioco a metà della terza: riaprendo, la partenza è costata
  g->apri_campionato("mio_PROVA"); fai(si); attendi([&] { return g->dove() == Gioco::Dove::gara; });
  g = std::make_unique<Gioco>(STUNTS_DATI, STUNTS_PISTE, d + "/primati.txt"); c = &g->campionati();
  REQUIRE(c->stagione("mio_PROVA")); CHECK(c->stagione("mio_PROVA")->partenze == 1); CHECK(c->stagione("mio_PROVA")->tappa() == 2);
  // terza e ultima, senza nessuno accanto; dopo l'arrivo si chiude la finestra: il risultato c'è lo stesso
  g->apri_campionato("mio_PROVA"); fai([](Tasti& k) { k.destra = true; }); CHECK(g->schermo_campionato()->accanto().empty());
  fai(si); attendi([&] { return g->dove() == Gioco::Dove::gara; });
  CHECK_FALSE(g->duello()); CHECK(c->stagione("mio_PROVA")->ripartenze == 0);
  guida(); foto(*g, "arrivo_da_soli");
  g.reset();
  g = std::make_unique<Gioco>(STUNTS_DATI, STUNTS_PISTE, d + "/primati.txt"); c = &g->campionati();
  CHECK_FALSE(c->stagione("mio_PROVA")); REQUIRE(c->albo().size() == 1); CHECK(c->albo()[0].tappe == 3); CHECK(c->albo()[0].su == 7);
  CHECK(valore(g->registro().contatori(), "camp/finiti") == 1); CHECK(valore(g->registro().contatori(), "camp/ritiri") == 1); CHECK(valore(g->registro().contatori(), "titoli") == 0);
}

TEST_CASE("campionato: nessun tasto fa cadere le schermate") {
  const std::string d = casa("caso");
  Gioco g(STUNTS_DATI, STUNTS_PISTE, d + "/primati.txt");
  static grafica::Tela t;
  std::mt19937 caso(3);
  static constexpr const char* L[] = {"A", "E", "Delete", "P", "R", "N", "C", "O", "V", "S", "PageUp", "PageDown", "Tab", "Backspace"};
  for (int i = 0; i < 1500; ++i) {
    if (g.dove() == Gioco::Dove::titolo) { if (caso() % 2) g.apri_campionato(); else g.apri_classifiche(); }
    if (g.dove() != Gioco::Dove::campionato && g.dove() != Gioco::Dove::classifiche) { for (int k = 0; k < 20000 && g.dove() == Gioco::Dove::carico; ++k) { g.passo({}, 0.02); std::this_thread::sleep_for(std::chrono::milliseconds(2)); } g.apri_campionato(); }
    Tasti k;
    switch (caso() % 9) { case 0: k.su = true; break; case 1: case 2: k.giu = true; break; case 3: k.sinistra = true; break; case 4: k.destra = true; break; case 5: k.conferma = caso() % 3 == 0; break; case 6: k.indietro = caso() % 2; break; case 7: k.testo = "x"; break; default: k.battuti.push_back(L[caso() % std::size(L)]); }
    g.passo(k, 0.05);
    if (i % 6 == 0) g.disegna(t);
  }
  CHECK(true);
}

TEST_CASE("mod: un campionato si controlla e si aggiunge a quelli del gioco") {
  const std::string d = casa("mod");
  fs::create_directories(d + "/mod/coppa/campionati");
  const auto scrivi = [&](const std::string& s) { std::ofstream(d + "/mod/coppa/campionati/coppa_mia.txt") << s; };
  { std::ofstream(d + "/mod/coppa/mod.toml") << "[mod]\nid = \"coppa\"\nnome = \"Coppa\"\nversione = \"1.0\"\nautore = \"io\"\n"; }
  const auto errori = [&](const std::string& s) { scrivi(s); Catalogo c(STUNTS_DATI, "", d, false); const int i = c.trova("coppa"); REQUIRE(i >= 0); Mod m = c.mod()[static_cast<size_t>(i)]; Catalogo::controlla(m, Strati(STUNTS_DATI)); return m.errori.size() * 100 + m.avvisi.size(); };
  CHECK(errori("titolo Coppa mia\nmotto Due piste\ntappa DEFAULT\ntappa ctrack01 pioggia\n") == 0);
  CHECK(errori("titolo Coppa mia\nmotto X\nauto ZZZZ\ntappa DEFAULT\n") >= 100);
  CHECK(errori("titolo Coppa mia\nmotto X\nicona drago_volante\ntappa DEFAULT\n") >= 100);
  CHECK(errori("titolo Coppa mia\nmotto X\ntappa DEFAULT\ntappa NON_C_E\n") == 1);      // manca una pista: si avvisa
  scrivi("titolo Coppa mia\nmotto X\ntappa DEFAULT\n");
  Strati s(STUNTS_DATI); s.sopra("coppa", d + "/mod/coppa");
  const auto v = leggi_campionati(s);
  const auto i = std::find_if(v.begin(), v.end(), [](const Campionato& c) { return c.chiave == "coppa_mia"; });
  REQUIRE(i != v.end()); CHECK(i->origine == "coppa"); CHECK(v.size() == leggi_campionati(Strati(STUNTS_DATI)).size() + 1);
  scrivi("guasto\n");                              // non passa dal controllo: il gioco va avanti coi suoi
  Campionati c(d); c.rileggi(s); CHECK(c.tutti().size() == leggi_campionati(Strati(STUNTS_DATI)).size()); CHECK_FALSE(c.guaio().empty());
}

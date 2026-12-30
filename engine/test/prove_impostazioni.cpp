// Impostazioni, schermo, velocità di gioco, e la seconda parte delle mod: opzioni, gruppi, cestino, studio dei file.
#include "doctest.h"
#include "originali.hpp"

#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <sstream>
#include <thread>

#include "gioco.hpp"
#include "gioco_impostazioni.hpp"
#include "gioco_mod.hpp"
#include "gioco_schermo_mod.hpp"
#include "grafica/testi.hpp"
#include "piattaforma/quadro.hpp"
#include "piattaforma/sintesi.hpp"

using namespace nucleo;
using namespace impostazioni;
namespace fs = std::filesystem;

namespace {
struct Casa {
  fs::path p = fs::temp_directory_path() / ("stunts_imp_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "_" + std::to_string(std::random_device{}()));
  Casa() { fs::create_directories(p); }
  ~Casa() { std::error_code e; fs::remove_all(p, e); }
};
std::string leggi(const fs::path& f) { std::ifstream i(f, std::ios::binary); return {std::istreambuf_iterator<char>(i), {}}; }
void scrivi(const fs::path& f, const std::string& s) { fs::create_directories(f.parent_path()); std::ofstream(f, std::ios::binary) << s; }
size_t di(const Catalogo& c, const std::string& id) { const int i = c.trova(id); REQUIRE(i >= 0); return static_cast<size_t>(i); }
struct Prova {                                     // un gioco intero, coi tasti finti
  Casa c;
  Gioco g{STUNTS_DATI, STUNTS_PISTE, (c.p / "primati.txt").string(), nullptr, Servizi{}, {STUNTS_MOD}};
  grafica::Tela t;
  template <class F> void fai(F f, double dt = 0.05) { Tasti k; k.mappati = true; f(k); g.passo(k, dt); g.disegna(t); }
  void batti(const char* q) { fai([&](Tasti& k) { k.battuti.push_back(q); }); }
  void ok() { fai([](Tasti& k) { k.conferma = true; }); }
  void giu(int n = 1) { while (n--) fai([](Tasti& k) { k.giu = true; }); }
  void esc() { fai([](Tasti& k) { k.indietro = true; }); }
  void in_pista() { giu(); ok(); for (int i = 0; i < 6000 && g.dove() != Gioco::Dove::gara; ++i) { fai([](Tasti&) {}, 0.01); std::this_thread::sleep_for(std::chrono::milliseconds(10)); } REQUIRE(g.dove() == Gioco::Dove::gara); }
};
}  // namespace

TEST_CASE("lo schermo: l'immagine riempie la finestra, in tutti e tre i modi") {
  // la finestra ingrandita su un monitor 1920x1080 perde la barra: prima restava 960x540 al centro
  for (const auto& [w, h] : {std::pair{1920, 1043}, {1920, 1080}, {2560, 1440}, {1366, 768}, {1280, 1024}, {3440, 1440}, {700, 500}}) {
    const Quadro p = Quadro::disponi(w, h, Quadro::proporzione), s = Quadro::disponi(w, h, Quadro::stirata), i = Quadro::disponi(w, h, Quadro::intera);
    const float pw = 960 * p.sx, ph = 540 * p.sy;
    CHECK(p.sx == p.sy); CHECK(std::max(pw / w, ph / h) == doctest::Approx(1)); CHECK(pw <= w + 0.01f); CHECK(ph <= h + 0.01f);      // tocca due bordi, e non esce
    CHECK(960 * s.sx == doctest::Approx(w)); CHECK(540 * s.sy == doctest::Approx(h)); CHECK(s.x == doctest::Approx(0)); CHECK(s.y == doctest::Approx(0));
    if (w >= 960 && h >= 540) CHECK(i.sx == std::floor(i.sx));
    for (const Quadro& q : {p, s, i}) { int x = 0, y = 0; q.su_tela(q.x + 480.5f * q.sx, q.y + 270.5f * q.sy, x, y); CHECK(x == 480); CHECK(y == 270); }      // il mouse cade dove si vede
  }
  const Quadro vecchio = Quadro::disponi(1920, 1043, Quadro::intera), nuovo = Quadro::disponi(1920, 1043, Valori{}.di(V::quadro));
  CHECK(vecchio.sx == 1); CHECK(nuovo.sx > 1.9f);
}

TEST_CASE("i colori: di serie non cambiano, e regolati restano colori") {
  std::mt19937 caso(3);
  Ritocco r; CHECK(r.niente());
  for (int i = 0; i < 500; ++i) { const std::uint32_t c = caso() & 0xffffff; CHECK(r.di(c) == c); }
  r.saturazione = 0; const auto g = r.di(0xc04020); CHECK((g & 255) == (g >> 8 & 255)); CHECK((g & 255) == (g >> 16 & 255));
  r = {}; r.luce = 1.3; CHECK((r.di(0x404040) & 255) > 0x40); CHECK(r.di(0) == 0u);
  // chi confonde rosso e verde deve trovarli più lontani di prima, sugli assi che vede: qui il blu
  for (int o = 1; o <= 2; ++o) { r = {}; r.occhi = o; const auto a = r.di(0xb03030), b = r.di(0x308030); CHECK(std::abs(static_cast<int>(a & 255) - static_cast<int>(b & 255)) > 25); }
}

TEST_CASE("le impostazioni si scrivono e si rileggono; ciò che è sbagliato non passa") {
  for (size_t i = 0; i < QUANTE; ++i) {
    const Riga& r = riga(static_cast<V>(i));
    CAPTURE(r.nome);
    CHECK(static_cast<size_t>(r.v) == i); CHECK(std::string(r.spiega).size() > 10); CHECK(r.serie >= r.da); CHECK(r.serie <= std::max(r.a, r.da)); CHECK(r.pagina >= 0); CHECK(r.pagina < static_cast<int>(PAGINE.size()));
  }
  Valori a;
  std::mt19937 caso(5);
  for (const auto& r : righe()) if (r.chiave[0] && !r.azione) a.metti(r.v, r.da + static_cast<int>(caso() % static_cast<unsigned>(r.a - r.da + 1)));
  a.tasti.metti(T::gas, 0, "Left Shift"); a.tasti.metti(T::freno, 1, "Keypad 5");
  Valori b;
  std::istringstream f(a.scrivi());
  for (std::string l; std::getline(f, l);) CHECK(b.leggi(l));
  for (const auto& r : righe()) if (r.chiave[0]) { CAPTURE(r.chiave); CHECK(a.di(r.v) == b.di(r.v)); }
  CHECK(a.tasti == b.tasti);
  CHECK_FALSE(b.leggi("vita 1")); CHECK_FALSE(b.leggi("")); CHECK_FALSE(b.leggi("# video.luce 3"));
  b.leggi("video.luce 99999"); CHECK(b.di(V::luce) <= riga(V::luce).a);
  b.leggi("video.luce pippo"); CHECK(b.di(V::luce) >= riga(V::luce).da);
  Valori c; CHECK(c.volume(V::motore) == 1.0f); c.metti(V::motore, 0); CHECK(c.volume(V::motore) == 0.0f);
}

TEST_CASE("un tasto fa una cosa sola: assegnarlo lo toglie a chi l'aveva") {
  Tastiera k;
  const std::string g = k.di(T::gas)[0];
  CHECK(k.usa(T::gas, g));
  CHECK(k.metti(T::freno, 0, g) == T::gas); CHECK(k.usa(T::freno, g)); CHECK_FALSE(k.usa(T::gas, g));
  CHECK(k.metti(T::mano, 1, "J") == T::quante);
  for (const auto& a : azioni()) for (const auto& b : azioni()) if (a.t != b.t) for (const char* q : {a.primo, a.secondo}) if (*q) { CHECK(std::string(q) != b.primo); CHECK(std::string(q) != b.secondo); }
  CHECK(riservato("Escape")); CHECK_FALSE(riservato("J"));
}

TEST_CASE("i volumi: di serie il suono è identico, a zero ogni famiglia tace") {
  const auto s = leggi_scheda(std::string(STUNTS_DATI) + "/auto/COUN.toml");
  const auto forza = [&](const Suoni& m, const Misto& v) { Sintesi q(s); q.misto = v; std::vector<float> b(24000); q.riempi(b.data(), 24000, m); q.riempi(b.data(), 24000, m); double e = 0; for (const float x : b) e += static_cast<double>(x) * x; return std::sqrt(e / 24000); };
  Suoni m; m.acceso = true; m.giri = 420; m.gas = 0.8f;
  Misto zitto; zitto.motore = 0;
  CHECK(forza(m, {}) > 0.01); CHECK(forza(m, zitto) < forza(m, {}) * 0.2);
  Suoni n; n.acceso = false; n.pioggia = 0.9f;
  Misto asciutto; asciutto.pioggia = 0; Misto senza_motore; senza_motore.motore = 0;
  CHECK(forza(n, asciutto) < forza(n, {}) * 0.2); CHECK(forza(n, senza_motore) == doctest::Approx(forza(n, {})).epsilon(0.05));
}

TEST_CASE("la schermata: si apre dal titolo e dalla pausa, vale subito e resta scritta") {
  Prova p;
  p.giu(9); p.ok();
  REQUIRE(p.g.dove() == Gioco::Dove::impostazioni);
  auto& s = *p.g.schermo_impostazioni();
  REQUIRE(s.scegli(V::quadro));
  const int era = p.g.valore(V::quadro);
  p.fai([](Tasti& k) { k.destra = true; });
  CHECK(p.g.valore(V::quadro) == era + 1); CHECK(leggi(p.c.p / "opzioni.txt").find("video.quadro 1") != std::string::npos);
  REQUIRE(s.scegli(V::danni)); const int d = p.g.valore(V::danni);
  p.fai([](Tasti& k) { k.sinistra = true; }); CHECK(p.g.valore(V::danni) == d - 1);
  REQUIRE(s.scegli(V::lingua)); p.fai([](Tasti& k) { k.destra = true; });
  CHECK(grafica::Testi::di("Garage e piste") == "Garage and tracks"); CHECK(p.g.valore(V::lingua) == 1);
  p.g.schermo_impostazioni()->scegli(V::lingua); p.fai([](Tasti& k) { k.sinistra = true; }); CHECK(grafica::Testi::di("Garage e piste") == "Garage e piste");
  // un tasto nuovo per il gas
  REQUIRE(p.g.schermo_impostazioni()->scegli(T::gas)); p.ok(); CHECK(p.g.schermo_impostazioni()->ascolta());
  p.batti("I"); CHECK_FALSE(p.g.schermo_impostazioni()->ascolta()); CHECK(p.g.scelte().tasti.usa(T::gas, "I"));
  p.esc(); CHECK(p.g.dove() == Gioco::Dove::titolo);
  // un altro avvio le ritrova
  const Gioco q(STUNTS_DATI, STUNTS_PISTE, (p.c.p / "primati.txt").string(), nullptr, Servizi{}, {STUNTS_MOD});
  CHECK(q.valore(V::quadro) == era + 1); CHECK(q.valore(V::danni) == d - 1); CHECK(q.scelte().tasti.usa(T::gas, "I"));
}

TEST_CASE("in pista: gli strumenti si spengono uno a uno, la vista e la pausa seguono le impostazioni") {
  Prova p;
  p.in_pista();
  auto& r = *p.g.regia();
  CHECK(r.mostra.mappa); p.g.imposta(V::mappa, 0); CHECK_FALSE(r.mostra.mappa);
  p.g.imposta(V::campo, 10); CHECK(r.occhi.campo == 10);
  p.g.imposta(V::vista, 1); CHECK(static_cast<int>(r.vista) == 1);
  p.fai([](Tasti& k) { k.note = true; }); CHECK_FALSE(r.note); CHECK(p.g.valore(V::note) == 0);
  p.fai([](Tasti& k) { k.pausa = true; }); REQUIRE(p.g.dove() == Gioco::Dove::pausa);
  p.g.apri_impostazioni(); CHECK(p.g.dove() == Gioco::Dove::impostazioni);
  p.g.imposta(V::lingua, 1); CHECK(p.g.valore(V::lingua) == 0);      // con una corsa in pista le mod non si toccano
  p.esc(); CHECK(p.g.dove() == Gioco::Dove::pausa);
}

TEST_CASE("la velocità di gioco: stessi passi, solo più o meno in fretta, e sotto il cento per cento si gioca a parte") {
  const auto corri = [](int velocita, double secondi) {
    auto p = std::make_unique<Prova>();
    p->g.imposta(V::velocita, velocita);
    p->in_pista();
    for (double t = 0; t < secondi - 1e-9; t += 0.02) p->fai([](Tasti& k) { k.guida.gas = 1; }, 0.02);
    return p;
  };
  auto piano = corri(50, 16), normale = corri(100, 8), svelto = corri(200, 4);
  const Gara &a = *piano->g.gara(), &b = *normale->g.gara(), &c = *svelto->g.gara();
  CHECK(b.tempo > 1);
  CHECK(a.tempo == doctest::Approx(b.tempo).epsilon(0.05)); CHECK(c.tempo == doctest::Approx(b.tempo).epsilon(0.05));      // lo stesso tempo di corsa
  CHECK(std::fabs(a.auto_.velocita() - b.auto_.velocita()) < 2.5); CHECK(std::fabs(c.auto_.velocita() - b.auto_.velocita()) < 2.5);
  CHECK(piano->g.rallentata()); CHECK_FALSE(normale->g.rallentata()); CHECK_FALSE(svelto->g.rallentata());
  // tornare al cento per cento non cancella ciò che è stato
  piano->g.imposta(V::velocita, 100); piano->fai([](Tasti&) {}); CHECK(piano->g.rallentata());
}

TEST_CASE("una mod può lasciare una scelta: le varianti stanno sopra di lei") {
  Casa c;
  { Catalogo k(STUNTS_DATI, STUNTS_MOD, c.p.string());
    const size_t i = di(k, "notte");
    REQUIRE(k.mod()[i].errori.empty()); REQUIRE(k.mod()[i].carta.opzioni.size() == 1); CHECK(k.mod()[i].scelte == std::vector<int>{0});
    k.accendi(i, true); CHECK(k.attive() == 1); CHECK(k.strati().tutti().size() == 2);
    const std::string prima = k.in_uso();
    k.scegli_opzione(i, 0, 1); CHECK(k.strati().tutti().size() == 3); CHECK(k.attive() == 1); CHECK(k.in_uso() != prima);
    CHECK(k.strati().tutti().back().cartella.find("varianti/piena") != std::string::npos);
    k.scegli_opzione(i, 0, -1); CHECK(k.mod()[i].scelte[0] == 2); }
  { const Catalogo k(STUNTS_DATI, STUNTS_MOD, c.p.string()); CHECK(k.mod()[di(k, "notte")].scelte[0] == 2); CHECK(k.strati().tutti().size() == 3); }      // se ne ricorda
  { const std::string f = (c.p / "mod/opzioni.txt").string(); std::ifstream i(f); const std::string era(std::istreambuf_iterator<char>(i), {}); i.close(); scrivi(f, "rotta davvero no\n" + era); }
  { const Catalogo k(STUNTS_DATI, STUNTS_MOD, c.p.string()); CHECK(k.mod()[di(k, "notte")].scelte[0] == 2); }      // anche dopo una riga che non si legge
  const std::string testa = "[mod]\nid = \"x-mod\"\nnome = \"X\"\nautore = \"io\"\nversione = \"1\"\n";
  const auto guaio = [&](const std::string& o) { scrivi(c.p / "m.toml", testa + o); try { leggi_carta((c.p / "m.toml").string()); } catch (const std::exception& e) { return std::string(e.what()); } return std::string(); };
  CHECK(guaio("[opzioni.a1]\nnome = \"A\"\nscelte = [\"uno\", \"due\"]\ncartelle = [\"\", \"due\"]\n").empty());
  { const CartaMod q = leggi_carta((c.p / "m.toml").string()); scrivi(c.p / "n.toml", scrivi_carta(q)); const CartaMod w = leggi_carta((c.p / "n.toml").string()); REQUIRE(w.opzioni.size() == 1); CHECK(w.opzioni[0].cartelle == q.opzioni[0].cartelle); }
  CHECK_FALSE(guaio("[opzioni.a1]\nnome = \"A\"\nscelte = [\"uno\", \"due\"]\ncartelle = [\"\"]\n").empty());
  CHECK_FALSE(guaio("[opzioni.a1]\nnome = \"A\"\nscelte = [\"uno\", \"due\"]\ncartelle = [\"\", \"../fuori\"]\n").empty());
  CHECK_FALSE(guaio("[opzioni]\na1 = 3\n").empty());
  // un errore dentro una variante ferma la mod, e dice dove
  scrivi(c.p / "mod/storta/mod.toml", "[mod]\nid = \"storta\"\nnome = \"Storta\"\nautore = \"io\"\nversione = \"1\"\n[opzioni.a1]\nnome = \"A\"\nscelte = [\"uno\", \"due\"]\ncartelle = [\"\", \"due\"]\n");
  scrivi(c.p / "mod/storta/varianti/due/scenari/deserto.txt", "cielo verde\n");
  const Catalogo k(STUNTS_DATI, STUNTS_MOD, c.p.string());
  REQUIRE(k.mod()[di(k, "storta")].errori.size() == 1); CHECK(k.mod()[di(k, "storta")].errori[0].find("varianti/due/scenari/deserto.txt") != std::string::npos);
}

TEST_CASE("gruppi e cestino") {
  Casa c;
  { Catalogo k(STUNTS_DATI, STUNTS_MOD, c.p.string());
    k.accendi(di(k, "notte"), true); REQUIRE(k.salva_gruppo("Di notte"));
    k.accendi(di(k, "notte"), false); k.accendi(di(k, "zanzara"), true); k.sposta(di(k, "zanzara"), -1); REQUIRE(k.salva_gruppo("Colli e ronzii"));
    k.usa_gruppo(0); CHECK(k.attive() == 1); CHECK(k.mod()[di(k, "notte")].attiva); CHECK_FALSE(k.mod()[di(k, "zanzara")].accesa); }
  Catalogo k(STUNTS_DATI, STUNTS_MOD, c.p.string());
  REQUIRE(k.gruppi().size() == 2); CHECK(k.gruppi()[1].nome == "Colli e ronzii"); CHECK(k.mod()[di(k, "notte")].attiva);
  k.usa_gruppo(1); CHECK(k.mod()[di(k, "zanzara")].attiva); CHECK_FALSE(k.mod()[di(k, "notte")].attiva); CHECK(k.mod().size() == 4);
  // un file del gioco copiato in una mod nuova, tolto, ripreso
  const std::string id = k.crea({"", "I miei colori", "io", "file", "scenari/deserto.txt"});
  CHECK(fs::exists(c.p / "mod" / id / "scenari/deserto.txt")); CHECK(k.mod()[di(k, id)].errori.empty());
  k.crea({id, "", "", "file", "forme/COUN.txt"}); CHECK(leggi(c.p / "mod" / id / "forme/COUN.txt") == leggi(std::string(STUNTS_DATI) + "/forme/COUN.txt")); CHECK(k.strati().di("forme/COUN.txt") == id);
  CHECK_THROWS(k.crea({id, "", "", "file", "../../fuori.txt"}));
  // chi copre chi: la seconda mod che rifà la stessa forma vince, e la prima lo dice
  const std::string altra = k.crea({"", "Altra forma", "io", "file", "forme/COUN.txt"});
  { bool detto = false; for (const auto& q : k.mod()[di(k, id)].cose) if (q.tipo == "forma") detto = q.coperta == "Altra forma"; CHECK(detto); }
  REQUIRE(k.cestina(di(k, id))); CHECK(k.trova(id) < 0);
  const auto b = k.cestino(); REQUIRE(b.size() == 1); CHECK(b[0].nome == "I miei colori"); CHECK(b[0].quando > 1700000000);
  CHECK(k.riprendi(b[0]) == id); CHECK(k.trova(id) >= 0); CHECK(k.cestino().empty()); CHECK(fs::exists(c.p / "mod" / id / "forme/COUN.txt"));
}

TEST_CASE("studiare il gioco: ogni genere ha la sua guida, i file si leggono e si copiano in una mod") {
  Prova p;
  p.giu(10); p.ok(); REQUIRE(p.g.dove() == Gioco::Dove::mod);
  auto& m = *p.g.schermo_mod();
  p.batti("Tab"); REQUIRE(m.foglio() == SchermoMod::Foglio::elenco);
  p.giu(); p.ok(); REQUIRE(m.foglio() == SchermoMod::Foglio::studia);
  for (int i = 0; i < 19; ++i) { CAPTURE(i); CHECK(m.pagina().size() > 3); p.giu(); }
  for (const auto& f : fs::directory_iterator(std::string(STUNTS_DATI) + "/guida")) CHECK(fs::exists(fs::path(STUNTS_MOD) / "english/guida" / f.path().filename()));
  for (int i = 0; i < 19; ++i) { m.studia(i); p.fai([](Tasti&) {}); p.fai([](Tasti& k) { k.destra = true; }); CAPTURE(i); CHECK_FALSE(m.pagina().empty()); p.batti("End"); p.fai([](Tasti& k) { k.giu = true; }); }
  m.studia(2); p.fai([](Tasti&) {}); p.fai([](Tasti& k) { k.destra = true; });
  p.ok(); REQUIRE(m.foglio() == SchermoMod::Foglio::elenco); p.esc(); CHECK(m.foglio() == SchermoMod::Foglio::studia); p.ok();
  p.ok(); REQUIRE(p.g.scrive()); p.fai([](Tasti& k) { k.testo = "Prova mia"; }); p.ok();
  CHECK(m.foglio() == SchermoMod::Foglio::lista); CHECK(fs::exists(p.c.p / "mod/prova-mia/forme/ANSX.txt"));
  // cercare
  p.batti("F"); REQUIRE(p.g.scrive()); p.fai([](Tasti& k) { k.testo = "fonda"; }); p.ok(); CHECK(m.visibili().size() == 1);
  p.esc(); CHECK(m.visibili().size() == 5); CHECK(p.g.dove() == Gioco::Dove::mod);
  p.esc(); CHECK(p.g.dove() == Gioco::Dove::titolo);
}

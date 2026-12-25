// Il cantiere: archivio dei file, schermata dell'editor guidata da tasti, mouse e gamepad, prova in pista e ritorno.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <thread>

#include "doctest.h"
#include "originali.hpp"

#include "gioco.hpp"
#include "gioco_editor.hpp"
#include "grafica/plastico.hpp"

using namespace nucleo;
using comandi::Fonte;
namespace fs = std::filesystem;

namespace {
const std::string STAMPI_ = std::string(STUNTS_DATI) + "/stampi";
struct Casa {
  fs::path p;
  explicit Casa(const char* n) : p(fs::temp_directory_path() / (std::string("stunts_cantiere_") + n)) { fs::remove_all(p); fs::create_directories(p); }
  ~Casa() { std::error_code e; fs::remove_all(p, e); }
};
std::vector<Cella> anello(int x0, int z0, int x1, int z1) {
  std::vector<Cella> v;
  for (int z = z0; z < z1; ++z) v.push_back({x0, z});
  for (int x = x0; x < x1; ++x) v.push_back({x, z1});
  for (int z = z1; z > z0; --z) v.push_back({x1, z});
  for (int x = x1; x >= x0; --x) v.push_back({x, z0});
  return v;
}
Bozza pista_semplice() { Bozza b; b.strada(anello(4, 4, 10, 9), 0, true); b.posa(0x01, 4, 6); b.titolo = "Anello di prova"; b.autore = "Io"; return b; }
Tasti tasto(const char* n, bool ctrl = false) { Tasti t; t.battuti = {n}; t.ctrl = ctrl; return t; }
}  // namespace

TEST_CASE("archivio: salva, rilegge, esporta, importa, cestina, e non tocca mai le piste originali" VUOLE_IL_1990) {
  const Casa casa("archivio"), altra("archivio_altri");
  Archivio a(STUNTS_PISTE, casa.p.string(), STAMPI_);
  const size_t originali = a.voci().size();
  CHECK(originali == Pista::elenco(STUNTS_PISTE).size()); CHECK(a.stampi().size() >= 13);
  Bozza b = pista_semplice();
  const std::string f = a.salva(b, "Più forte!");
  CHECK(fs::path(f).filename() == "PIU_FORTE.TRK"); CHECK(fs::file_size(f) == 1802); CHECK_FALSE(b.modificata());
  CHECK(a.voci().size() == originali + 1); CHECK(a.voci()[0].mia); CHECK(a.voci()[0].titolo == "Anello di prova");
  CHECK(Archivio::apri(f).firma() == b.firma()); CHECK(Archivio::apri(f).autore == "Io");
  const std::string chiave = a.voci()[0].chiave;
  // cambiare la strada cambia la chiave dei primati; la versione di prima resta nel cestino
  b.togli(7, 9); a.salva(b, "PIU_FORTE");
  CHECK(a.voci()[0].chiave != chiave); CHECK(fs::exists(casa.p / "piste/cestino/PIU_FORTE-prima.TRK"));
  CHECK_THROWS(a.salva(b, "DEFAULT")); CHECK_FALSE(a.cestina("DEFAULT"));
  CHECK(a.nome_libero("DEFAULT") == "DEFAULT_2");
  // esportata: il TRK per il gioco del 1990 e il testo da dare a un amico
  b = pista_semplice();
  const std::string c = a.esporta(b, "PIU_FORTE");
  CHECK(fs::file_size(fs::path(c) / "PIU_FORT.TRK") == 1802); CHECK(fs::exists(fs::path(c) / "PIU_FORTE.pista"));
  Archivio q(STUNTS_PISTE, altra.p.string(), STAMPI_);
  const std::string n = q.importa_file((fs::path(c) / "PIU_FORTE.pista").string());
  CHECK(q.trova(n) >= 0); CHECK(Archivio::apri(q.voci()[static_cast<size_t>(q.trova(n))].file).firma() == b.firma()); CHECK(q.voci()[static_cast<size_t>(q.trova(n))].autore == "Io");
  CHECK(q.importa_testo("prova questa: " + b.codice() + " :)") == n);          // è già qui: non si duplica
  CHECK(q.importa_file((fs::path(c) / "PIU_FORT.TRK").string()) == n);
  CHECK_THROWS(q.importa_testo("niente")); CHECK_THROWS(q.importa_file("/non/esiste.trk"));
  { std::ofstream x(altra.p / "finta.trk", std::ios::binary); x << "corta"; }
  CHECK_THROWS(q.importa_file((altra.p / "finta.trk").string()));
  { std::ofstream x(altra.p / "piste/ROTTA.TRK", std::ios::binary); x << "corta"; }
  q.rileggi(); CHECK(q.voci().size() == originali + 1);
  CHECK(q.cestina(n)); CHECK(q.trova(n) < 0); CHECK(!fs::is_empty(altra.p / "piste/cestino"));
  // stampi propri
  CHECK(a.salva_stampo(b.copia(4, 4, 6, 9, false), "Il mio angolo"));
  CHECK(a.stampi()[0].mio); CHECK(a.stampi()[0].r.nome == "Il mio angolo"); CHECK(a.cestina_stampo(0)); CHECK_FALSE(a.cestina_stampo(0));
  // la bozza in corso sopravvive a una chiusura
  b.note = "due parole"; a.ricovera(b, "PIU_FORTE");
  const auto r = Archivio(STUNTS_PISTE, casa.p.string(), STAMPI_).ricoverata();
  REQUIRE(r); CHECK(r->first == "PIU_FORTE"); CHECK(r->second.firma() == b.firma()); CHECK(r->second.note == "due parole");
  a.dimentica(); CHECK_FALSE(a.ricoverata());
  CHECK(Archivio::nome_di_file("../../etc/passwd") == "ETCPASSWD"); CHECK(Archivio::nome_di_file("  ") == "PISTA"); CHECK(Archivio::nome_di_file("con") == "CON_1");
  Archivio muto(STUNTS_PISTE, "", STAMPI_); CHECK_THROWS(muto.salva(b, "X")); CHECK(muto.voci().size() == originali);
}

TEST_CASE("stampi: quelli di libreria sono interi, e i loro soli capi liberi sono l'entrata e l'uscita") {
  const Archivio a(STUNTS_PISTE, "", STAMPI_);
  for (const auto& s : a.stampi()) {
    Ritaglio r = s.r;
    for (int k = 0; k < 8; ++k) {
      Bozza b;
      CHECK_MESSAGE(b.incolla(r, 8, 8) == 0, r.nome);
      int liberi = 0;
      for (const auto& g : b.guai()) if (g.dove.x >= 0) { ++liberi; CHECK_MESSAGE(g.testo.find("finisce qui") != std::string::npos, r.nome << ": " << g.testo); }
      CHECK_MESSAGE(liberi == (r.nome == "Paesino" ? 0 : 2), r.nome);
      r.gira(); if (k == 3) r.specchia();
    }
  }
}

TEST_CASE("plastico: la pianta cambia solo se cambia la pista, e ogni pezzo ha la sua icona") {
  grafica::Plastico p(4);
  grafica::Tela t, u;
  Bozza b = pista_semplice();
  t.pulisci(0); u.pulisci(0);
  p.pianta(t, b, {0, 0, 480, 480, 16, 0, 0}, true); p.pianta(u, b, {0, 0, 480, 480, 16, 0, 0}, true);
  CHECK(std::equal(t.dati(), t.dati() + 960 * 540, u.dati()));
  b.togli(4, 6); p.pianta(u, b, {0, 0, 480, 480, 16, 0, 0}, true);
  int diversi = 0;
  for (int i = 0; i < 960 * 540; ++i) diversi += t.dati()[i] != u.dati()[i];
  CHECK(diversi > 20); CHECK(diversi < 900);       // la cella tolta e la sua ombra, nient'altro
  std::set<std::vector<std::uint8_t>> figure;
  int quante = 0;
  for (const auto& m : mattoni()) {
    t.pulisci(0); p.icona(t, m.codici[0][0], 0, 0, 72, 59);
    std::vector<std::uint8_t> v; for (int y = 0; y < 59; ++y) for (int x = 0; x < 72; ++x) v.push_back(t.leggi(x, y));
    CHECK_MESSAGE(std::count(v.begin(), v.end(), 0) < 72 * 59 * 3 / 4, m.nome);
    figure.insert(v); ++quante;
  }
  CHECK(static_cast<int>(figure.size()) >= quante - 1);         // il tubo ostruito, da fuori, è un tubo
}

TEST_CASE("cantiere: si costruisce, si annulla, si salva e si riapre, con mouse, tastiera e gamepad" VUOLE_IL_1990) {
  const Casa casa("editor");
  Archivio a(STUNTS_PISTE, casa.p.string(), STAMPI_);
  const auto f = grafica::Caratteri::carica(std::string(STUNTS_DATI) + "/caratteri");
  const auto garage = leggi_garage(std::string(STUNTS_DATI) + "/auto");
  comandi::Banco banco(std::string(STUNTS_DATI) + "/gamepad", "");
  std::string appunti;
  Servizi s; s.copia = [&](const std::string& x) { appunti = x; }; s.incolla = [&] { return appunti; };
  grafica::Tela t;
  {
    SchermoEditor e(a, f, garage, banco, s);
    const auto mouse = [&](int x, int z, bool premi, bool tieni, bool lascia, bool destro = false) { Tasti k; k.mouse.x = 4 + x * 16 + 8; k.mouse.y = 26 + 479 - (z * 16 + 8); k.mouse.mosso = true; k.mouse.premuto = premi; k.mouse.tenuto = tieni; k.mouse.lasciato = lascia; k.mouse.destro = destro; e.passo(k, 0.02); };
    // la penna, col mouse
    e.passo(tasto("W"), 0.02); CHECK(e.attrezzo() == SchermoEditor::Attrezzo::penna);
    mouse(4, 4, true, true, false);
    for (const auto& c : anello(4, 4, 12, 10)) mouse(c.x, c.z, false, true, false);
    mouse(4, 4, false, false, true);
    CHECK(e.bozza().quanti(1, 0x21) == 20);
    // un traguardo, con la tastiera: scheda strada, secondo pezzo, fin lì con le frecce
    e.passo(tasto("1"), 0.02); e.passo(tasto("E"), 0.02);
    Tasti su; su.su = true;
    for (int i = 0; i < 3; ++i) e.passo(su, 0.02);
    e.passo(tasto("Return"), 0.02);
    CHECK(e.bozza().cella(4, 7) == 0x01);
    CHECK(e.bozza().guai().empty());
    for (int i = 0; i < 3000 && !e.esaminata(); ++i) { e.passo({}, 0.05); std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
    CHECK(e.chiusa());
    e.disegna(t);
    // clic destro toglie, Z rimette
    const auto firma = e.bozza().firma();
    mouse(8, 10, false, false, false, true); CHECK(e.bozza().cella(8, 10) == 0);
    e.passo(tasto("Z"), 0.02); CHECK(e.bozza().firma() == firma);
    e.passo(tasto("Y"), 0.02); CHECK(e.bozza().firma() != firma);
    e.passo(tasto("Z", true), 0.02); CHECK(e.bozza().firma() == firma);
    // salvare chiede il titolo la prima volta
    e.passo(tasto("S", true), 0.02); CHECK(e.foglio() == SchermoEditor::Foglio::scrivi);
    Tasti testo; testo.testo = "La mia pista è qui"; e.passo(testo, 0.02); e.disegna(t);
    e.passo(tasto("Backspace"), 0.02);
    Tasti ok; ok.conferma = true; ok.battuti = {"Return"}; e.passo(ok, 0.02);
    CHECK(e.foglio() == SchermoEditor::Foglio::nessuno); CHECK(e.nome() == "LA_MIA_PISTA_E_QU"); CHECK_FALSE(e.bozza().modificata()); CHECK(e.bozza().firma() == firma);
    CHECK(fs::exists(casa.p / "piste/LA_MIA_PISTA_E_QU.TRK"));
    e.passo(tasto("S", true), 0.02); CHECK(e.foglio() == SchermoEditor::Foglio::nessuno);        // il nome ormai c'è: non lo richiede
    // copia, gira, incolla
    e.passo(tasto("S"), 0.02); mouse(4, 4, true, true, false); mouse(6, 6, false, true, false); mouse(6, 6, false, false, true);
    e.passo(tasto("C", true), 0.02); e.passo(tasto("R"), 0.02); mouse(20, 20, true, true, false); mouse(20, 20, false, false, true);
    CHECK(e.bozza().cella(19, 21) != 0);
    e.passo(tasto("Z"), 0.02); CHECK(e.bozza().firma() == firma);
    // un codice dagli appunti: prima chiede che fare della bozza, se è cambiata
    Tasti menu; menu.indietro = true;
    for (int i = 0; i < 6 && e.foglio() == SchermoEditor::Foglio::nessuno; ++i) e.passo(menu, 0.02);
    CHECK(e.foglio() == SchermoEditor::Foglio::menu); e.disegna(t);
    e.passo(menu, 0.02);
    // ogni foglio si apre e si disegna
    for (const char* k : {"F1", "F7"}) { e.passo(tasto(k), 0.02); e.disegna(t); e.passo(menu, 0.02); }
    e.passo(tasto("O", true), 0.02); CHECK(e.foglio() == SchermoEditor::Foglio::apri); e.disegna(t); e.passo(menu, 0.02);
    for (const char* k : {"2", "3", "4", "5", "6", "7", "8"}) { e.passo(tasto(k), 0.02); e.disegna(t); }
    e.passo(menu, 0.02);
    // il gamepad: croce, A, X
    e.passo(tasto("1"), 0.02);
    banco.pad.push_back({"finto", "finto", "", 0x2563, 0x0526}); banco.pad[0].profilo = banco.libreria.trova("muta"); banco.attivo = 0; banco.in_uso = true;
    Tasti destra; destra.destra = true;
    for (int i = 0; i < 3; ++i) e.passo(destra, 0.02);
    const int prima = e.bozza().quanti(1, 0xB5);
    banco.stato.di(Fonte::sud) = 1; e.passo({}, 0.02); banco.stato.di(Fonte::sud) = 0; e.passo({}, 0.02);
    CHECK(e.bozza().quanti(1, 0xB5) != prima);
    Tasti x; x.pad[static_cast<size_t>(Fonte::ovest)] = true; e.passo(x, 0.02);
    Tasti y; y.pad[static_cast<size_t>(Fonte::nord)] = true; e.passo(y, 0.02); e.disegna(t);
    banco.in_uso = false;
  }
  CHECK(a.ricoverata());                           // chiuso senza salvare le ultime mosse: la bozza aspetta
  SchermoEditor e(a, f, garage, banco, s);
  CHECK(e.nome() == "LA_MIA_PISTA_E_QU"); CHECK(e.bozza().modificata());
  CHECK(e.apri("DEFAULT")); CHECK(e.nome().empty()); CHECK(e.bozza().trk() == Archivio::apri(Pista::trova(STUNTS_PISTE, "DEFAULT")).trk());
  CHECK_FALSE(e.apri("NON_C_E"));
  // il titolo proposto è selezionato: la prima lettera lo sostituisce
  e.passo(tasto("S", true), 0.02); REQUIRE(e.foglio() == SchermoEditor::Foglio::scrivi);
  Tasti nuovo; nuovo.testo = "Lungolago"; e.passo(nuovo, 0.02);
  Tasti si; si.conferma = true; e.passo(si, 0.02);
  CHECK(e.nome() == "LUNGOLAGO"); CHECK(e.bozza().titolo == "Lungolago");
}

TEST_CASE("cantiere: si prova la pista dal punto voluto, si torna dov'è l'auto, e il primato resta fuori") {
  const Casa casa("prova");
  Gioco g(STUNTS_DATI, STUNTS_PISTE, (casa.p / "primati.txt").string());
  g.costruisci();
  g.editor()->carica(pista_semplice(), "");
  const auto aspetta = [&](Gioco::Dove d) { for (int i = 0; i < 12000 && g.dove() != d; ++i) { g.passo({}, 0.01); std::this_thread::sleep_for(std::chrono::milliseconds(5)); } return g.dove() == d; };
  Tasti qui = tasto("F6");
  for (int i = 0; i < 6; ++i) { Tasti s; s.sinistra = true; g.passo(s, 0.02); }
  g.passo(qui, 0.02);
  REQUIRE(aspetta(Gioco::Dove::gara));
  CHECK(g.gara()->conto <= 0.8);
  const Vec3 p = g.gara()->auto_.pos;
  CHECK(std::hypot(p.x - 9.5 * CELLA, p.z - 9.5 * CELLA) < CELLA);             // è partita dalla strada più vicina al cursore
  grafica::Tela t; g.disegna(t);
  g.passo(tasto("Tab"), 0.02);
  CHECK(g.dove() == Gioco::Dove::cantiere);
  g.disegna(t);
  // dal via e fino in fondo, col pilota automatico al posto delle mani
  g.passo(tasto("F5"), 0.02);
  REQUIRE(aspetta(Gioco::Dove::gara));
  Pilota pil(g.gara()->via(), g.scheda());
  for (int i = 0; i < 60 * 240 && g.gara()->fase != Fase::arrivo; ++i) { Tasti k; k.guida = pil.guida(g.gara()->auto_, g.gara()->indice); g.passo(k, 1.0 / 60); }
  REQUIRE(g.gara()->fase == Fase::arrivo);
  const double tempo = g.gara()->tempo_finale;
  g.passo(tasto("Tab"), 0.02);
  CHECK(g.editor()->bozza().tempo_autore == doctest::Approx(tempo)); CHECK_FALSE(fs::exists(casa.p / "primati.txt"));
  // una strada aperta si può guidare lo stesso
  Bozza b; b.strada({{10, 10}, {10, 11}, {10, 12}, {10, 13}}, 0, false);
  g.editor()->carica(b, "");
  g.passo(tasto("F5"), 0.02); CHECK(g.dove() == Gioco::Dove::cantiere);        // senza traguardo non si parte dal via
  g.passo(tasto("F6"), 0.02);
  REQUIRE(aspetta(Gioco::Dove::gara));
  for (int i = 0; i < 120; ++i) { Tasti k; k.guida.gas = 1; g.passo(k, 1.0 / 60); if (i == 60) g.disegna(t); }
  g.passo(tasto("Tab"), 0.02); CHECK(g.dove() == Gioco::Dove::cantiere);
}

TEST_CASE("cantiere: il collaudo fa girare tutte le auto") {
  const Casa casa("collaudo");
  Gioco g(STUNTS_DATI, STUNTS_PISTE, (casa.p / "primati.txt").string());
  g.costruisci();
  auto& e = *g.editor();
  e.carica(pista_semplice(), "");
  for (int i = 0; i < 6000 && !e.esaminata(); ++i) { g.passo({}, 0.05); std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
  REQUIRE(e.chiusa());
  g.passo(tasto("F7"), 0.02);
  CHECK(e.foglio() == SchermoEditor::Foglio::collaudo);
  for (int i = 0; i < 12000 && !e.collaudata(); ++i) { g.passo({}, 0.01); std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
  CHECK(e.collaudata());
  grafica::Tela t; g.disegna(t);
}

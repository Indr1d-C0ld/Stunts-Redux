// Il replay e il fantasma come li usa chi gioca: dalla corsa, dalla pausa, dall'elenco; e ciò che finisce nella sua cartella.
#include "doctest.h"
#include "originali.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <thread>

#include "gioco.hpp"
#include "gioco_elenco.hpp"
#include "gioco_replay.hpp"

using namespace nucleo;
namespace fs = std::filesystem;
using comandi::Fonte;

namespace {
struct Casa { fs::path p; Casa() { static int n = 0; p = fs::temp_directory_path() / ("stunts_prove_rivedere_" + std::to_string(reinterpret_cast<std::uintptr_t>(&n)) + "_" + std::to_string(n++)); fs::create_directories(p); } ~Casa() { std::error_code e; fs::remove_all(p, e); } std::string primati() const { return (p / "primati.txt").string(); } };
grafica::Tela& tela() { static grafica::Tela t; return t; }
struct Mano {                                      // chi gioca
  Gioco& g;
  template <class F> void fai(F f, double dt = 1.0 / 60) { Tasti k; f(k); g.passo(k, dt); }
  void batti(const char* q) { fai([&](Tasti& k) { k.battuti.push_back(q); }); g.disegna(tela()); }
  void conferma() { fai([](Tasti& k) { k.conferma = true; }); }
  void indietro() { fai([](Tasti& k) { k.indietro = true; }); }
  void aspetta() {                                 // a orologio: su una macchina carica, o con i controlli di memoria, ci vuole molto di più
    const auto da = std::chrono::steady_clock::now();
    const auto passati = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - da).count(); };
    while (g.dove() == Gioco::Dove::carico && passati() < 240) { fai([](Tasti&) {}); std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
    if (passati() > 20) MESSAGE("attesa lunga: " << passati() << " s");
  }
  void guarda(double s) { for (int i = 0; i < static_cast<int>(s * 60); ++i) fai([](Tasti&) {}); g.disegna(tela()); }
  std::unique_ptr<Pilota> pil;
  void corri(double s, double margine = 0.82) {    // guida bene, fino al traguardo o per tanti secondi
    if (!pil) pil = std::make_unique<Pilota>(g.gara()->via(), g.scheda(), margine);
    for (int i = 0; i < static_cast<int>(s * 60) && g.gara() && g.gara()->fase != Fase::arrivo; ++i)
      fai([&](Tasti& k) { const Duello* d = g.duello(); k.guida = d ? pil->guida(g.gara()->auto_, g.gara()->indice, d->visto_da(d->io, d->lui)) : pil->guida(g.gara()->auto_, g.gara()->indice); if (g.gara()->fase == Fase::incidente) { k.conferma = true; pil->ripresa(); } });
  }
};
unsigned long long impronta(const Gioco& g) { return g.duello() ? g.duello()->impronta() : g.gara()->impronta(); }
size_t quanti(const fs::path& p) { std::error_code e; size_t n = 0; for (const auto& f : fs::directory_iterator(p, e)) n += f.path().extension() == ".replay"; return n; }
}  // namespace

TEST_CASE("la corsa migliore si conserva da sola, e la volta dopo corre accanto" VUOLE_IL_1990) {
  Casa c;
  double primo = 0;
  {
    Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
    Mano m{g, {}};
    g.parti("EXERCISE", "COUN", false); m.aspetta();
    CHECK(g.regia()->fantasma() == nullptr);       // la prima volta non c'è nessuno
    m.corri(400, 0.74);
    REQUIRE(g.gara()->fase == Fase::arrivo);
    primo = g.gara()->tempo_finale;
    m.guarda(1);
    CHECK(quanti(c.p / "replay/primati") == 0);    // il nastro gira ancora
    m.guarda(8);
    CHECK_FALSE(g.ripresa()->gira());
    g.nastri().aspetta();
    CHECK(fs::exists(g.nastri().primato("EXERCISE", "COUN")));
    REQUIRE(g.regia()->fantasma()); CHECK(g.regia()->fantasma()->finale() == primo);      // e «ancora» la sfida subito
    m.conferma(); m.pil.reset();
    m.corri(400, 0.82);
    REQUIRE(g.gara()->fase == Fase::arrivo);
    CHECK(g.gara()->tempo_finale < primo);
    m.guarda(0.1);
    CHECK(g.regia()->distacco_noto()); CHECK(g.regia()->distacco() == doctest::Approx(primo - g.gara()->tempo_finale).epsilon(0.001));
    primo = g.gara()->tempo_finale;
    m.indietro();                                  // si va via subito: si conserva lo stesso
    CHECK(g.dove() == Gioco::Dove::avversario);
  }
  {
    Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
    Mano m{g, {}};
    CHECK(quanti(c.p / "replay/primati") == 1);
    CHECK(g.nastri().tempo(g.nastri().primato("EXERCISE", "COUN")) == doctest::Approx(primo).epsilon(1e-5));
    g.parti("EXERCISE", "COUN", false); m.aspetta();
    REQUIRE(g.regia()->fantasma()); CHECK(g.regia()->fantasma()->finale() == doctest::Approx(primo).epsilon(1e-5));
    CHECK(g.regia()->mostra_fantasma); m.batti("F"); CHECK_FALSE(g.regia()->mostra_fantasma); m.batti("F"); CHECK(g.regia()->mostra_fantasma);
    m.corri(12); g.disegna(tela());
    CHECK(g.regia()->distacco_noto()); CHECK(std::fabs(g.regia()->distacco()) < 0.2);      // stessa guida, stesso passo
    // con un'altra auto non c'è; chiedendo il più veloce della pista sì
    g.parti("EXERCISE", "PMIN", false); m.aspetta(); CHECK(g.regia()->fantasma() == nullptr);
    g.contro(Gioco::Contro::pista); g.parti("EXERCISE", "PMIN", false); m.aspetta(); CHECK(g.regia()->fantasma() != nullptr);
    g.contro(Gioco::Contro::nessuno); g.parti("EXERCISE", "COUN", false); m.aspetta(); CHECK(g.regia()->fantasma() == nullptr);
    g.contro(Gioco::Contro::mio);
    g.parti("EXERCISE", "COUN", false, "SV"); m.aspetta(); CHECK(g.regia()->fantasma() == nullptr);      // in due c'è già qualcuno
    g.parti("EXERCISE", "COUN", true); m.aspetta(); CHECK(g.regia()->fantasma() == nullptr);
  }
  {                                                // rovinato: si corre senza, e il gioco lo dice
    { std::ofstream f(c.p / "replay/primati/EXERCISE__COUN.replay", std::ios::binary); f << "PK non proprio"; }
    Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
    Mano m{g, {}};
    CHECK(g.nastri().voci().empty());
    g.parti("EXERCISE", "COUN", false); m.aspetta();
    CHECK(g.dove() == Gioco::Dove::gara); CHECK(g.regia()->fantasma() == nullptr);
  }
}

TEST_CASE("rivedere e tornare al presente: la corsa non se ne accorge" VUOLE_IL_1990) {
  Casa c;
  Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
  Mano m{g, {}};
  for (const char* contro : {"", "SV"}) {
    CAPTURE(contro);
    m.pil.reset();
    g.parti("DEFAULT", "COUN", false, contro); m.aspetta();
    m.batti("T"); CHECK(g.dove() == Gioco::Dove::gara);      // non c'è ancora niente da rivedere
    m.corri(26);
    const auto adesso = impronta(g);
    const auto passi = g.ripresa()->passi();
    m.batti("T"); REQUIRE(g.dove() == Gioco::Dove::replay);
    auto& r = *g.schermo_replay();
    CHECK(g.ripresa()->ora() >= passi - 3841 - 20);
    CHECK(g.regia()->replay);
    m.batti("Home"); CHECK(g.ripresa()->ora() < 20);
    const auto prima = g.ripresa()->ora(); m.guarda(1); CHECK(std::abs(static_cast<int>(g.ripresa()->ora() - prima) - 480) < 12);      // a velocità vera
    m.batti("Space"); CHECK(r.ferma()); const auto fermo = g.ripresa()->ora(); m.guarda(0.5); CHECK(g.ripresa()->ora() == fermo); CHECK_FALSE(g.suona());
    m.batti("Space"); CHECK(g.suona());
    m.fai([](Tasti& k) { k.giu = true; }); m.fai([](Tasti& k) { k.giu = true; }); CHECK(r.velocita() == 0.25); CHECK_FALSE(g.suona());
    for (int i = 0; i < 5; ++i) m.fai([](Tasti& k) { k.su = true; });
    CHECK(r.velocita() == 8); m.guarda(1);
    m.fai([](Tasti& k) { k.sinistra = true; }); m.batti("PageDown"); m.batti("PageUp");
    for (int i = 1; i <= 8; ++i) { const char k[2] = {static_cast<char>('0' + i), 0}; m.batti(k); CHECK(static_cast<int>(g.regia()->vista) == i - 1); m.guarda(0.2); }      // tutte le telecamere
    for (int i = 0; i < 12; ++i) { m.fai([](Tasti& k) { k.vista = 9; }); g.disegna(tela()); }
    m.batti("Tab"); CHECK(g.regia()->segue_lui == (contro[0] != 0)); m.guarda(0.3); m.batti("1"); CHECK((g.regia()->inquadratura() != grafica::Vista::abitacolo) == (contro[0] != 0)); g.disegna(tela());
    for (int i = 0; i < 3; ++i) { m.fai([](Tasti& k) { k.informazioni = true; }); g.disegna(tela()); }
    for (int i = 0; i < 3; ++i) { m.fai([](Tasti& k) { k.danni = true; }); g.disegna(tela()); }
    // il mouse sulla striscia porta a quell'istante, altrove gira attorno all'auto
    m.fai([](Tasti& k) { k.mouse.x = 24 + 456; k.mouse.y = 500; k.mouse.mosso = k.mouse.premuto = k.mouse.tenuto = true; });
    CHECK(std::abs(static_cast<int>(g.ripresa()->ora()) - static_cast<int>(passi / 2)) < static_cast<int>(passi / 400)); g.disegna(tela());
    m.fai([](Tasti& k) { k.mouse.lasciato = true; });
    m.fai([](Tasti& k) { k.mouse.x = 400; k.mouse.y = 200; k.mouse.dx = 30; k.mouse.dy = 8; k.mouse.mosso = k.mouse.tenuto = true; });
    CHECK(g.regia()->vista == grafica::Vista::orbita);
    m.batti("End"); CHECK(g.ripresa()->ora() == passi); m.guarda(0.2); CHECK(r.ferma());
    m.batti("Space"); CHECK_FALSE(r.ferma()); CHECK(g.ripresa()->ora() < passi / 2);      // dalla fine si ricomincia
    m.indietro();
    CHECK(g.dove() == Gioco::Dove::gara); CHECK(impronta(g) == adesso); CHECK_FALSE(g.regia()->replay); CHECK(g.regia()->vista == grafica::Vista::abitacolo); CHECK(g.vale());
    // anche dalla pausa, e si torna alla pausa
    m.fai([](Tasti& k) { k.pausa = true; }); REQUIRE(g.dove() == Gioco::Dove::pausa); g.disegna(tela());
    m.fai([](Tasti& k) { k.giu = true; }); m.fai([](Tasti& k) { k.giu = true; }); m.conferma(); REQUIRE(g.dove() == Gioco::Dove::replay);
    m.guarda(1); m.indietro(); CHECK(g.dove() == Gioco::Dove::pausa); CHECK(impronta(g) == adesso);
    m.fai([](Tasti& k) { k.pausa = true; }); m.corri(3); CHECK(g.ripresa()->passi() > passi);
  }
}

TEST_CASE("riprendere da un replay: si guida davvero da lì, ma non vale per i primati" VUOLE_IL_1990) {
  Casa c;
  Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
  Mano m{g, {}};
  g.parti("EXERCISE", "COUN", false); m.aspetta(); m.corri(25);
  CHECK(g.vale());
  m.batti("T"); m.batti("Home"); m.batti("Space");
  for (int i = 0; i < 2; ++i) m.fai([](Tasti& k) { k.destra = true; });
  const auto li = g.ripresa()->ora();
  m.conferma(); CHECK(g.dove() == Gioco::Dove::replay);      // una volta sola non basta
  m.conferma(); REQUIRE(g.dove() == Gioco::Dove::gara);
  CHECK(g.ripresa()->passi() == li); CHECK_FALSE(g.vale());
  m.guarda(1); CHECK(g.ripresa()->passi() == li);            // prima si mettono le mani sul volante
  m.guarda(2); CHECK(g.ripresa()->passi() > li);
  m.pil.reset(); m.corri(400); REQUIRE(g.gara()->fase == Fase::arrivo); m.guarda(9);
  CHECK(g.primati().di("EXERCISE", "COUN") == 0); CHECK(quanti(c.p / "replay/primati") == 0);
  m.batti("T"); REQUIRE(g.dove() == Gioco::Dove::replay); CHECK(g.ripresa()->ora() < 20); m.batti("S"); m.indietro();
  REQUIRE(g.nastri().voci().size() == 1); CHECK(g.nastri().voci()[0].carta.ripresa);
  m.conferma(); CHECK(g.vale());                             // ricominciando dal via è una corsa come le altre
  // guardando la dimostrazione si può prendere il volante
  m.pil.reset(); g.parti("DEFAULT", "LANC", true, "OP"); m.aspetta(); m.guarda(15);
  m.batti("T"); m.conferma(); m.conferma(); REQUIRE(g.dove() == Gioco::Dove::gara); CHECK_FALSE(g.vale());
  m.guarda(2.6); const Vec3 dove = g.gara()->auto_.pos; m.corri(3); CHECK(norma(g.gara()->auto_.pos - dove) > 5);
}

TEST_CASE("l'elenco dei replay: salvare, guardare, sfidare, cambiare nome, togliere, ricevere" VUOLE_IL_1990) {
  Casa c, altra;
  std::string scritto; double tempo = 0; unsigned long long com_era = 0;
  {
    Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
    Mano m{g, {}};
    g.parti("EXERCISE", "LANC", false, "BR", "AUDI"); m.aspetta(); m.corri(400); REQUIRE(g.gara()->fase == Fase::arrivo); m.guarda(12);
    tempo = g.gara()->tempo_finale; com_era = g.ripresa()->impronta();
    m.fai([](Tasti& k) { k.pad[static_cast<size_t>(Fonte::nord)] = true; }); REQUIRE(g.dove() == Gioco::Dove::replay);      // la Y del pad
    m.batti("S"); m.batti("S");                    // la seconda volta non ne fa un'altra
    CHECK(quanti(c.p / "replay") == 1); CHECK(quanti(c.p / "replay/primati") == 1);
    m.indietro(); m.indietro(); REQUIRE(g.dove() == Gioco::Dove::avversario);
    for (int i = 0; i < 3; ++i) m.indietro();
    REQUIRE(g.dove() == Gioco::Dove::titolo);
    for (int i = 0; i < 5; ++i) m.fai([](Tasti& k) { k.giu = true; });
    m.conferma();
    REQUIRE(g.dove() == Gioco::Dove::elenco);
    auto& e = *g.schermo_elenco();
    CHECK(e.quanti() == 2); m.guarda(0.5);
    m.fai([](Tasti& k) { k.destra = true; }); CHECK(e.quanti() == 1);      // solo quelli tenuti
    m.batti("N"); REQUIRE(g.scrive()); m.fai([](Tasti& k) { k.testo = "La mia, col Bruno"; }); g.disegna(tela()); m.conferma();
    CHECK(fs::exists(c.p / "replay/LA_MIA_COL_BRUNO.replay")); CHECK(quanti(c.p / "replay") == 1);
    scritto = (c.p / "replay/LA_MIA_COL_BRUNO.replay").string();
    // guardarla: si rifà tutta e torna identica
    m.conferma(); REQUIRE(g.dove() == Gioco::Dove::carico); g.disegna(tela()); m.aspetta(); REQUIRE(g.dove() == Gioco::Dove::replay);
    CHECK(g.ripresa()->esatta()); CHECK(g.ripresa()->impronta() == com_era); CHECK(g.duello()); m.guarda(3); CHECK(g.suona());
    m.indietro(); CHECK(g.dove() == Gioco::Dove::elenco);
    // mentre si rifà ci si può ripensare
    m.conferma(); m.indietro(); m.aspetta(); CHECK((g.dove() == Gioco::Dove::elenco || g.dove() == Gioco::Dove::replay)); if (g.dove() == Gioco::Dove::replay) m.indietro();
    // sfidarla: stessa pista, stessa auto, da soli contro il fantasma
    m.batti("F"); REQUIRE(g.dove() == Gioco::Dove::carico); m.aspetta(); REQUIRE(g.regia()->fantasma()); CHECK(g.duello() == nullptr); CHECK(g.scheda().id == "LANC"); CHECK(g.regia()->fantasma()->finale() == doctest::Approx(tempo).epsilon(1e-5)); CHECK(g.vale());
  }
  {                                                // a casa di un altro: il file si trascina sulla finestra, e resta
    Gioco g(STUNTS_DATI, STUNTS_PISTE, altra.primati());
    Mano m{g, {}};
    m.fai([&](Tasti& k) { k.file.push_back(scritto); }); REQUIRE(g.dove() == Gioco::Dove::elenco); CHECK(g.schermo_elenco()->quanti() == 1);
    m.fai([&](Tasti& k) { k.file.push_back(scritto); }); CHECK(g.schermo_elenco()->quanti() == 1);      // due volte la stessa: una sola
    m.fai([&](Tasti& k) { k.file.push_back(STUNTS_PISTE "/DEFAULT.TRK"); }); CHECK(g.schermo_elenco()->quanti() == 1); CHECK_FALSE(g.schermo_elenco()->avviso().empty()); g.disegna(tela());
    CHECK(g.nastri().voci()[0].carta.nome_pilota.size() > 3); CHECK_FALSE(g.nastri().voci()[0].carta.con_pista);
    m.batti("Delete"); m.fai([](Tasti& k) { k.su = true; }); g.disegna(tela()); m.conferma(); CHECK(g.schermo_elenco()->quanti() == 0); CHECK(quanti(altra.p / "replay/cestino") == 1); g.disegna(tela());
    CHECK(fs::exists(scritto));
  }
}

TEST_CASE("le piste del 1990 non entrano mai nei replay; quelle di chi gioca sì" VUOLE_IL_1990) {
  Casa c;
  Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
  Mano m{g, {}};
  const auto salva = [&] { m.batti("T"); REQUIRE(g.dove() == Gioco::Dove::replay); m.batti("S"); m.indietro(); std::ifstream f(g.nastri().voci()[0].file, std::ios::binary); return std::string{std::istreambuf_iterator<char>(f), {}}; };
  g.parti("EXERCISE", "COUN", false); m.aspetta(); m.corri(6);
  const std::string originale = salva();
  CHECK(Replay::leggi(originale).trk.empty());
  // una copia nel cantiere è di chi gioca
  Bozza b = Archivio::apri(Pista::trova(STUNTS_PISTE, "EXERCISE")); b.titolo = "Mia";
  Archivio(STUNTS_PISTE, c.p.string(), "").salva(b, "MIA");
  Gioco h(STUNTS_DATI, STUNTS_PISTE, c.primati());
  Mano n{h, {}};
  h.parti("MIA", "COUN", false); n.aspetta(); n.corri(6);
  n.batti("T"); n.batti("S"); n.indietro();
  const Replay r = Nastri::leggi(h.nastri().voci()[0].file);
  CHECK(r.trk.size() >= 1802); CHECK(r.carta.titolo == "Mia");
  fs::remove(c.p / "piste/MIA.TRK");
  Gioco k(STUNTS_DATI, STUNTS_PISTE, c.primati());           // e si rivede anche senza più la pista
  Mano o{k, {}};
  REQUIRE(k.guarda(h.nastri().voci()[0].file)); o.aspetta(); CHECK(k.dove() == Gioco::Dove::replay); CHECK(k.ripresa()->esatta());
}

TEST_CASE("ciò che si era scelto prima del via sta nel replay: danni spenti, aiuti tolti" VUOLE_IL_1990) {
  Casa c;
  { std::ofstream f(c.p / "opzioni.txt"); f << "danni 0\nfantasma 2\n"; }
  Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
  Mano m{g, {}};
  CHECK(g.contro() == Gioco::Contro::pista);
  g.parti("EXERCISE", "COUN", false); m.aspetta(); m.fai([](Tasti& k) { k.trazione = true; }); m.fai([](Tasti& k) { k.abs = true; }); m.corri(20);
  g.parti("EXERCISE", "COUN", false); m.aspetta(); m.pil.reset(); m.corri(25);      // adesso senza aiuti fin dal primo passo
  CHECK_FALSE(g.gara()->auto_.aiuti.antislittamento); CHECK(g.gara()->auto_.danni.severita == Severita::spenti);
  const auto h = impronta(g);
  m.batti("T"); m.batti("S"); m.batti("Home"); CHECK(g.gara()->auto_.danni.severita == Severita::spenti); m.guarda(2); CHECK_FALSE(g.gara()->auto_.aiuti.antislittamento); m.indietro();
  CHECK(impronta(g) == h);
  Gioco k(STUNTS_DATI, STUNTS_PISTE, c.primati());
  Mano o{k, {}};
  k.nastri().rileggi(); REQUIRE(k.nastri().voci().size() == 1);
  REQUIRE(k.guarda(k.nastri().voci()[0].file)); o.aspetta(); REQUIRE(k.dove() == Gioco::Dove::replay); CHECK(k.ripresa()->esatta()); CHECK(k.ripresa()->impronta() == h);
  std::string righe; { std::ifstream f(c.p / "opzioni.txt"); righe.assign(std::istreambuf_iterator<char>(f), {}); } CHECK(righe.find("danni 0") != std::string::npos);
}

TEST_CASE("cento primati si elencano in fretta, e la carta letta dalla coda è quella vera" VUOLE_IL_1990) {
  Casa c;
  Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
  Mano m{g, {}};
  g.parti("DEFAULT", "COUN", false); m.aspetta(); m.corri(400); REQUIRE(g.gara()->fase == Fase::arrivo); m.indietro();
  g.nastri().aspetta();
  const std::string f = g.nastri().primato("DEFAULT", "COUN");
  REQUIRE(fs::file_size(f) > 40000);
  std::string byte; { std::ifstream q(f, std::ios::binary); byte.assign(std::istreambuf_iterator<char>(q), {}); }
  CHECK(g.nastri().carta(f)->testo() == Replay::solo_carta(byte).testo()); CHECK(fs::path(g.nastri().migliore("DEFAULT")) == fs::path(f)); CHECK(g.nastri().migliore("DEFAUL").empty());
  for (int i = 0; i < 100; ++i) fs::copy_file(f, c.p / ("replay/COPIA_" + std::to_string(i) + ".replay"));
  Nastri n(c.p.string());
  const auto da = std::chrono::steady_clock::now();
  n.rileggi();
  const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - da).count();
  CHECK(n.voci().size() == 101); MESSAGE("cento carte in " << s << " s"); CHECK(s < 2);
}

TEST_CASE("con un assetto si corre contro il fantasma con l'assetto, e il replay se lo porta dietro" VUOLE_IL_1990) {
  Casa c;
  Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
  Mano m{g, {}};
  const Scheda& serie = g.garage()[2]; REQUIRE(serie.id == "COUN");
  g.parti("EXERCISE", "COUN", false); m.aspetta(); m.corri(400); REQUIRE(g.gara()->fase == Fase::arrivo); m.guarda(8); g.nastri().aspetta();
  const double di_serie = g.gara()->tempo_finale;
  m.indietro();
  const Assetto a = da_misure(serie, {serie.officina.pronti[0].voci.begin(), serie.officina.pronti[0].voci.end()});
  g.assetti().monta(serie, a, "Prova");
  g.parti("EXERCISE", "COUN", false); m.aspetta(); REQUIRE(g.chiave_mia() == "COUN*");
  CHECK(g.regia()->fantasma() == nullptr);         // quello di serie è di un'altra classe
  m.pil.reset(); m.corri(400); REQUIRE(g.gara()->fase == Fase::arrivo); m.guarda(8); g.nastri().aspetta();
  const double regolata = g.gara()->tempo_finale;
  CHECK(fs::exists(c.p / "replay/primati/EXERCISE__COUN.replay")); CHECK(fs::exists(c.p / "replay/primati/EXERCISE__COUN+assetto.replay"));
  g.parti("EXERCISE", "COUN", false); m.aspetta(); REQUIRE(g.regia()->fantasma()); CHECK(g.regia()->fantasma()->finale() == doctest::Approx(regolata).epsilon(1e-5));
  const std::string f = g.nastri().primato("EXERCISE", "COUN*"); const auto h = Nastri::leggi(f).carta.impronta;
  g.assetti().monta(serie, {}); g.parti("EXERCISE", "COUN", false); m.aspetta(); REQUIRE(g.regia()->fantasma()); CHECK(g.regia()->fantasma()->finale() == doctest::Approx(di_serie).epsilon(1e-5));
  m.indietro(); m.guarda(0.1);
  // rivisto da un'auto tornata di serie, è ancora la corsa con l'assetto; e poi l'auto resta di serie
  REQUIRE(g.guarda(f)); m.aspetta(); REQUIRE(g.dove() == Gioco::Dove::replay); CHECK(g.ripresa()->esatta()); CHECK(g.ripresa()->impronta() == h); CHECK(g.gara()->auto_.scheda().impronta() == regola(serie, a).impronta());
  m.indietro(); CHECK(g.assetti().su(serie).a.di_serie());
}

TEST_CASE("se l'auto da allora è cambiata il replay si guarda lo stesso, dalla traccia" VUOLE_IL_1990) {
  Casa c;
  Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati());
  Mano m{g, {}};
  g.parti("EXERCISE", "COUN", false); m.aspetta(); m.corri(400); REQUIRE(g.gara()->fase == Fase::arrivo); m.guarda(8); m.indietro(); g.nastri().aspetta();
  const std::string f = g.nastri().primato("EXERCISE", "COUN"), altro = (c.p / "replay/VECCHIO.replay").string();
  REQUIRE(g.guarda(f)); m.aspetta(); REQUIRE(g.ripresa()->esatta());
  std::vector<Vec3> veri; const auto n = g.ripresa()->passi();
  for (int i = 0; i < 12; ++i) { g.schermo_replay()->vai(n / 12 * static_cast<std::uint32_t>(i)); veri.push_back(g.gara()->auto_.pos); }
  m.indietro();
  { Replay r = Nastri::leggi(f); r.carta.impronta_auto = "0badcafe"; r.carta.auto_ = "PMIN"; std::ofstream q(altro, std::ios::binary); const std::string b = r.file(); q.write(b.data(), static_cast<std::streamsize>(b.size())); }
  REQUIRE(g.guarda(altro)); m.aspetta(); REQUIRE(g.dove() == Gioco::Dove::replay); CHECK_FALSE(g.ripresa()->esatta());      // sotto quella sigla adesso c'è un'auto che va diversamente
  for (int i = 0; i < 12; ++i) { g.schermo_replay()->vai(n / 12 * static_cast<std::uint32_t>(i)); g.disegna(tela()); CHECK(norma(g.gara()->auto_.pos - veri[static_cast<size_t>(i)]) < 0.15); }
  g.schermo_replay()->vai(n / 2); m.guarda(3); CHECK(g.gara()->auto_.kmh() > 1);
  m.conferma(); m.conferma(); CHECK(g.dove() == Gioco::Dove::replay);      // riprendere la guida no: quell'auto non c'è più
  m.indietro();
}

TEST_CASE("col solo gamepad si fa tutto" VUOLE_IL_1990) {
  Casa c;
  comandi::Banco banco(std::string(STUNTS_DATI) + "/gamepad", "");
  Gioco g(STUNTS_DATI, STUNTS_PISTE, c.primati(), &banco);
  Mano m{g, {}};
  g.parti("EXERCISE", "COUN", false); m.aspetta(); m.corri(20); m.batti("T"); REQUIRE(g.dove() == Gioco::Dove::replay);
  banco.in_uso = true;
  const auto pad = [&](Fonte f) { m.fai([&](Tasti& k) { k.pad[static_cast<size_t>(f)] = true; k.conferma = f == Fonte::sud; k.indietro = f == Fonte::est; }); g.disegna(tela()); };
  auto& r = *g.schermo_replay();
  pad(Fonte::sud); CHECK(r.ferma());
  for (int i = 0; i < 6; ++i) pad(Fonte::lb);
  CHECK(g.ripresa()->ora() == 0);
  pad(Fonte::nord); pad(Fonte::ls); pad(Fonte::ls); pad(Fonte::ls); pad(Fonte::rs); pad(Fonte::back); CHECK(r.striscia() == 1); pad(Fonte::back); pad(Fonte::back); CHECK(r.striscia() == 0);
  banco.stato.v[static_cast<size_t>(Fonte::rt)] = 1; for (int i = 0; i < 30; ++i) m.fai([](Tasti&) {}); const auto avanti = g.ripresa()->ora(); CHECK(avanti > 480 * 4);
  banco.stato.v[static_cast<size_t>(Fonte::rt)] = 0; banco.stato.v[static_cast<size_t>(Fonte::lt)] = 1; for (int i = 0; i < 20; ++i) m.fai([](Tasti&) {}); CHECK(g.ripresa()->ora() < avanti); banco.stato.v[static_cast<size_t>(Fonte::lt)] = 0;
  banco.stato.v[static_cast<size_t>(Fonte::rx_piu)] = 1; m.fai([](Tasti&) {}); CHECK(g.regia()->vista == grafica::Vista::orbita); banco.stato.v[static_cast<size_t>(Fonte::rx_piu)] = 0;
  pad(Fonte::ovest); CHECK(g.nastri().voci().size() == 1);
  pad(Fonte::start); pad(Fonte::start); CHECK(g.dove() == Gioco::Dove::gara);
}

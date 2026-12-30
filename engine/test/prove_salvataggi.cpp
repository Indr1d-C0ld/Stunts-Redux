// I salvataggi: una scrittura che fallisce non tocca il file di prima, una riga guasta non porta via le altre, le foto non si sovrascrivono.
#include "doctest.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>

#include "gioco.hpp"
#include "gioco_mod.hpp"
#include "gioco_registro.hpp"
#include "nucleo/salva.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
struct Casa {
  fs::path p = fs::temp_directory_path() / ("stunts_salva_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "_" + std::to_string(std::random_device{}()));
  Casa() { fs::create_directories(p); }
  ~Casa() { std::error_code e; fs::remove_all(p, e); }
  std::string file(const std::string& n) const { return (p / n).string(); }
};
std::string leggi(const std::string& f) { std::ifstream i(f, std::ios::binary); return {std::istreambuf_iterator<char>(i), {}}; }
void metti(const std::string& f, const std::string& s) { fs::create_directories(fs::path(f).parent_path()); std::ofstream o(f, std::ios::binary); o << s; }
// Fa fallire la prossima scrittura di quel file. Su Linux come un disco pieno, che si scopre solo svuotando il buffer; altrove non si riesce nemmeno ad aprire.
void disco_pieno(const std::string& f) {
#ifdef __linux__
  fs::create_symlink("/dev/full", f + ".nuovo");
#else
  fs::create_directories(f + ".nuovo/dentro");
#endif
}
}  // namespace

TEST_CASE("salvataggi: se la scrittura fallisce il file di prima resta com'era") {
  Casa c;
  const std::string f = c.file("dentro/a.txt");
  CHECK(salva_file(f, "uno\n")); CHECK(leggi(f) == "uno\n"); CHECK(salva_file(f, "due\n", Disco::lascia)); CHECK(leggi(f) == "due\n"); CHECK_FALSE(fs::exists(f + ".nuovo"));
  disco_pieno(f);
  CHECK_FALSE(salva_file(f, "tre\n")); CHECK(leggi(f) == "due\n"); CHECK_FALSE(fs::is_symlink(f));
  disco_pieno(c.file("b.txt"));
  CHECK_THROWS_WITH(salva_o_lancia(c.file("b.txt"), "x"), "non si riesce a scrivere b.txt");
}

TEST_CASE("salvataggi: disco pieno, e tempi, sfide, spettacolo e quaderno di prima ci sono ancora") {
  Casa c;
  { Primati p(c.file("p")); p.segna("DEFAULT", "COUN", 50); disco_pieno(c.file("p")); p.segna("DEFAULT", "AUDI", 40); }
  { const Primati p(c.file("p")); CHECK(p.di("DEFAULT", "COUN") == 50); }
  { Sfide s(c.file("s")); s.segna("SV", true); disco_pieno(c.file("s")); s.segna("SV", true); }
  { const Sfide s(c.file("s")); CHECK(s.di("SV").vinte == 1); }
  { Spettacoli s(c.file("v")); s.segna("DEFAULT", "COUN", 900, 1); disco_pieno(c.file("v")); s.segna("DEFAULT", "AUDI", 1200, 2); }
  { const Spettacoli s(c.file("v")); CHECK(s.di("DEFAULT", "COUN").punti == 900); }
  Lezione l;
  { Quaderno q(c.file("q")); q.segna("base", l, 1, 12.5, "2026-12-30"); disco_pieno(c.file("q")); q.segna("altra", l, 1, 9, "2026-12-30"); }
  { const Quaderno q(c.file("q")); CHECK(q.di("base").misura == 12.5); CHECK(q.di("base").quando == "2026-12-30"); }
}

TEST_CASE("salvataggi: una riga guasta non porta via quelle dopo, e resta nel file") {
  Casa c;
  metti(c.file("p"), "AAA COUN 50.000000\r\nBBB COUN 5o,3\nCCC COUN* 70.000000\nMIA PISTA COUN 80.000000\nZZZ~ab COUN~cd 90.000000\n");
  { Primati p(c.file("p")); CHECK(p.di("AAA", "COUN") == 50); CHECK(p.di("CCC", "COUN*") == 70); CHECK(p.di("MIA+PISTA", "COUN") == 80); CHECK(p.di("ZZZ~ab", "COUN~cd") == 90); CHECK(p.segna("NUOVA", "COUN", 60)); }
  { const Primati p(c.file("p")); CHECK(p.tutti().size() == 5); CHECK(p.di("NUOVA", "COUN") == 60); CHECK(p.di("ZZZ~ab", "COUN~cd") == 90); CHECK(leggi(c.file("p")).find("BBB COUN 5o,3\n") != std::string::npos); }
  metti(c.file("s"), "SV 3 1\nOP tre 1\nBR 2 2\n");
  { Sfide s(c.file("s")); CHECK(s.di("BR").vinte == 2); s.segna("SV", false); }
  { const Sfide s(c.file("s")); CHECK(s.di("SV").perse == 2); CHECK(s.di("BR").perse == 2); CHECK(leggi(c.file("s")).find("OP tre 1\n") != std::string::npos); }
  metti(c.file("v"), "AAA COUN 900 1\nrotta\nMIA PISTA COUN 700 0\n");
  { Spettacoli s(c.file("v")); CHECK(s.di("MIA+PISTA", "COUN").punti == 700); s.segna("BBB", "AUDI", 100, -1); }
  { const Spettacoli s(c.file("v")); CHECK(s.di("AAA", "COUN").medaglia == 1); CHECK(s.di("BBB", "AUDI").punti == 100); CHECK(leggi(c.file("v")).find("rotta\n") != std::string::npos); }
  metti(c.file("z"), std::string(3000, '\0'));       // ciò che un calo di corrente può lasciare: non si legge, e non ce lo si porta dietro
  { Primati p(c.file("z")); CHECK(p.tutti().empty()); p.segna("AAA", "COUN", 50); } CHECK(leggi(c.file("z")) == "AAA COUN 50.000000\n");
}

TEST_CASE("salvataggi: una pista con lo spazio nel nome tiene i suoi tempi e quelli degli altri") {
  Casa c;
  const std::string piste = std::string(STUNTS_DATI) + "/piste";
  fs::create_directories(c.p / "orig");
  fs::copy_file(piste + "/PRIMO_GIRO.TRK", c.p / "orig/MIA PISTA.TRK");
  const Archivio a(c.file("orig"), c.file("casa"), std::string(STUNTS_DATI) + "/stampi", piste);
  const int i = a.trova("MIA PISTA");
  REQUIRE(i >= 0);
  const std::string k = a.voci()[static_cast<size_t>(i)].chiave;
  CHECK(k == "MIA+PISTA");
  metti(c.file("p"), "AAA COUN 50.000000\nZZZ COUN 60.000000\n");
  { Primati p(c.file("p")); p.segna(k, "COUN", 70); }
  { const Primati p(c.file("p")); CHECK(p.di(k, "COUN") == 70); CHECK(p.di("AAA", "COUN") == 50); CHECK(p.di("ZZZ", "COUN") == 60); }
}

TEST_CASE("salvataggi: le righe in coda non si attaccano a una rimasta a metà") {
  Casa c;
  const std::string f = c.file("r/righe.txt");
  CHECK(aggiungi_riga(f, "uno")); CHECK(aggiungi_riga(f, "due")); CHECK(leggi(f) == "uno\ndue\n");
  metti(f, "uno\nmez"); CHECK(aggiungi_riga(f, "tre")); CHECK(leggi(f) == "uno\nmez\ntre\n");
  fs::create_directories(c.p / "cartella"); CHECK_FALSE(aggiungi_riga(c.file("cartella"), "x"));
}

TEST_CASE("salvataggi: col file dei conti vuoto o illeggibile i conti si rifanno dalle corse") {
  Casa c;
  Referto q; q.t = {{"pista", "X"}, {"auto", "COUN"}}; q.n = {{"metri", 4000}, {"arrivo", 1}, {"tempo", 60}};
  { Registro r(c.file("casa")); r.chiudi(q, {}); r.chiudi(q, {}); }
  const std::string conti = c.file("casa/registro/contatori.txt");
  const auto corse = [&] { Registro r(c.file("casa")); return valore(r.contatori(), "corse"); };
  CHECK(corse() == 2);
  metti(conti, ""); CHECK(corse() == 2);
  metti(conti, std::string(500, '\0')); CHECK(corse() == 2);
  fs::remove(conti); CHECK(corse() == 2);
}

TEST_CASE("salvataggi: due giochi aperti insieme non usano la stessa cartella") {
  Casa c;
  {
    const Serratura prima(c.file("dati"));
    CHECK_FALSE(prima.occupata()); CHECK(Serratura(c.file("dati")).occupata()); CHECK_FALSE(Serratura(c.file("altri")).occupata());
  }
  CHECK_FALSE(Serratura(c.file("dati")).occupata());
}

TEST_CASE("fotografie: hanno data e ora, non se ne sovrascrive mai una, e se non riesce il gioco lo dice") {
  Casa c;
  const std::string dove = c.p.string() + "/", a = file_foto(dove, "2026-12-30 18:05:09");
  CHECK(a == dove + "foto_2026-12-30_18-05-09.bmp");
  metti(a, "x"); const std::string b = file_foto(dove, "2026-12-30 18:05:09"); CHECK(b == dove + "foto_2026-12-30_18-05-09_2.bmp");
  metti(b, "x"); CHECK(file_foto(dove, "2026-12-30 18:05:09") == dove + "foto_2026-12-30_18-05-09_3.bmp");
  Gioco g(STUNTS_DATI, "", c.file("primati.txt"));
  static grafica::Tela prima, dopo;
  const auto diverse = [&] { int n = 0; for (int y = 8; y < 34; ++y) for (int x = 300; x < 660; ++x) n += prima.riga(y)[x] != dopo.riga(y)[x]; return n; };
  g.disegna(prima); g.fotografata(true); CHECK(valore(g.registro().contatori(), "foto") == 1); g.disegna(dopo); CHECK(diverse() == 0);
  g.fotografata(false); CHECK(valore(g.registro().contatori(), "foto") == 1); g.disegna(dopo); CHECK(diverse() > 2000);
  for (int i = 0; i < 10; ++i) g.passo(Tasti{}, 0.5);
  CHECK(g.dove() == Gioco::Dove::titolo);
}

TEST_CASE("mod: l'ordine si rilegge anche se una cartella guasta ha uno spazio nel nome") {
  Casa c;
  for (const char* id : {"alfa", "beta"}) metti(c.file("mod/" + std::string(id) + "/mod.toml"), "[mod]\nid = \"" + std::string(id) + "\"\nnome = \"" + id + "\"\nautore = \"x\"\nversione = \"1.0\"\n");
  metti(c.file("mod/la mia/mod.toml"), "[mod\n");
  metti(c.file("mod/ordine.txt"), "+ la mia\n+ beta\n- alfa\n");
  const Catalogo k(STUNTS_DATI, "", c.p.string());
  REQUIRE(k.mod().size() == 3);
  CHECK(k.trova("beta") < k.trova("alfa")); CHECK(k.mod()[static_cast<size_t>(k.trova("beta"))].accesa); CHECK_FALSE(k.mod()[static_cast<size_t>(k.trova("alfa"))].accesa);
}

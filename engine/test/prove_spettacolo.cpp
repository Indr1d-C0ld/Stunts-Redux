// Lo spettacolo: la giuria legge e non tocca, paga una volta sola lo stesso pezzo di strada, e il listino dice dove sbaglia.
#include "doctest.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <thread>

#include "gioco.hpp"
#include "gioco_mod.hpp"
#include "grafica/testi.hpp"
#include "nucleo/obiettivi.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/spettacolo.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
const Strati& dati() { static const Strati d{std::string(STUNTS_DATI)}; return d; }
Listino listino() { return Listino::leggi(dati().file("spettacolo/listino.txt")); }
struct Casa {
  fs::path p = fs::temp_directory_path() / ("stunts_spettacolo_" + std::to_string(std::random_device{}()));
  Casa() { fs::create_directories(p); }
  ~Casa() { std::error_code e; fs::remove_all(p, e); }
};
struct Campo_ {
  Pista p; Percorso v; Scheda s;
  Campo_(const char* pista, const char* a) : p(Pista::leggi(Pista::trova(std::string(STUNTS_DATI) + "/piste", pista))), v(Percorso::traccia(p)), s(leggi_scheda(dati().file(std::string("auto/") + a + ".toml"))) {}
};
}  // namespace

TEST_CASE("spettacolo: il listino è completo, ogni auto ha la sua specialità, e gli errori hanno file e riga") {
  const Listino l = listino();
  for (const auto& v : l.voci) { CHECK_FALSE(v.nome.empty()); CHECK(v.tetto > 0); }
  std::set<std::string> nomi;
  for (const auto& s : leggi_garage(dati())) { REQUIRE_MESSAGE(l.firme.count(s.id), s.id); CHECK(nomi.insert(l.firme.at(s.id).nome).second); CHECK(l.firme.at(s.id).volte > 1); }
  CHECK(l.punti(Figura::salto, 1e6) == l.voci[0].tetto);
  Casa c;
  std::string buono; { std::ifstream f(dati().file("spettacolo/listino.txt")); buono.assign(std::istreambuf_iterator<char>(f), {}); }
  const auto prova = [&](const std::string& t) { const std::string f = (c.p / "listino.txt").string(); std::ofstream(f) << t; try { Listino::leggi(f); } catch (const std::exception& e) { return std::string(e.what()); } return std::string(); };
  CHECK(prova(buono).empty());
  CHECK(prova("figura volo | Volo | 1 | 1 | m | 10\n").find("listino.txt:1: figura non conosciuta: volo") != std::string::npos);
  CHECK(prova("respiro 5\n").find("manca la figura salto") != std::string::npos);
  CHECK(prova(buono + "respiro nan\n").find("respiro") != std::string::npos);
  CHECK(prova(buono + "firma COUN | deriva | 9 | X\n").find("fra 1 e 5") != std::string::npos);
  CHECK(prova(buono + "figura salto | Salto | -1 | 1 | m | 10\n").find("punti di base") != std::string::npos);
  // i nomi non cambiano l'impronta, i valori sì
  Listino a = l, b = l; a.voci[0].nome = "Hop"; b.voci[0].per += 1;
  CHECK(a.impronta() == l.impronta()); CHECK(b.impronta() != l.impronta());
}

TEST_CASE("spettacolo: legge e non tocca; giri della morte e salti si riconoscono; in fondo si incassa") {
  const Campo_ k("TRE_CORONE", "JAGU");
  Gara con(k.p, k.v, k.s), senza(k.p, k.v, k.s);
  Campo c; c.sola = &con;
  Pilota a(k.v, k.s), b(k.v, k.s);
  Giuria g(listino());
  while (con.fase != Fase::arrivo && con.tempo < 400) { con.passo(a.guida(con.auto_, con.indice)); g.passo(c); senza.passo(b.guida(senza.auto_, senza.indice)); }
  REQUIRE(con.fase == Fase::arrivo);
  CHECK(con.impronta() == senza.impronta());
  Referto r; g.referto(r);
  CHECK(r.num("figura:giro") == 3); CHECK(r.num("firme") == 3);
  CHECK(g.aperta() == 0); CHECK(g.totale() > 0); CHECK(r.num("spettacolo") == g.totale()); CHECK(g.migliore() <= g.totale());
  const auto s = soglie_spettacolo(k.v, listino());
  CHECK(medaglia(s, g.totale()) == 0);             // chi arriva in fondo guidando pulito prende il bronzo, e basta
  // ripassata da capo la giuria dà gli stessi punti
  const double prima = g.totale();
  g.da_capo(); CHECK(g.totale() == 0);
  con.ricomincia(); Pilota d(k.v, k.s);
  while (con.fase != Fase::arrivo && con.tempo < 400) { con.passo(d.guida(con.auto_, con.indice)); g.passo(c); }
  CHECK(g.totale() == prima);
}

TEST_CASE("spettacolo: una rimessa perde la serie, e lo stesso salto non paga due volte") {
  const Campo_ k("CANYON", "LANC");
  Gara g(k.p, k.v, k.s);
  Campo c; c.sola = &g;
  Pilota p(k.v, k.s);
  Giuria q(listino());
  while (q.aperta() <= 0 && g.tempo < 200) { g.passo(p.guida(g.auto_, g.indice)); q.passo(c); }
  REQUIRE(q.aperta() > 0);
  const double valeva = q.aperta();
  const double dove = g.percorsi;
  g.rimetti(); q.rimessa(); p.ripresa();
  CHECK(q.aperta() == 0); CHECK(q.totale() == 0); CHECK(q.come() == Giuria::Fine::persa); CHECK(q.valeva() == valeva);
  while (g.percorsi < dove + 1 && g.tempo < 300) { g.passo(p.guida(g.auto_, g.indice)); q.passo(c); }
  CHECK(q.aperta() == 0); CHECK(q.figure() == 1);
}

TEST_CASE("spettacolo: girare in tondo sul posto non è una miniera") {
  const Campo_ k("PRIMO_GIRO", "VETT");
  Gara g(k.p, k.v, k.s);
  g.auto_.aiuti.antislittamento = g.auto_.aiuti.sterzo_assistito = false;
  Campo c; c.sola = &g;
  Giuria q(listino());
  for (int i = 0; i < 120 * 480 && g.fase != Fase::arrivo; ++i) {
    if (g.fase == Fase::incidente) { g.rimetti(); q.rimessa(); }
    Comandi u; u.gas = 1; u.sterzo = 1; u.freno_mano = i % 960 < 200; g.passo(u); q.passo(c);
  }
  Referto r; q.referto(r);
  CHECK(r.num("figura:piroetta") <= 3); CHECK(r.num("figura:deriva") <= 4); CHECK(r.num("spettacolo") < 12000);
}

TEST_CASE("spettacolo: nessun obiettivo del gioco ne copre un altro con la stessa chiave") {
  size_t scritti = 0;
  for (const auto& f : fs::directory_iterator(std::string(STUNTS_DATI) + "/obiettivi")) {
    std::ifstream i(f.path()); std::string r;
    while (std::getline(i, r)) scritti += r.rfind("serie ", 0) == 0 || r.rfind("impresa ", 0) == 0;
  }
  CHECK(Obiettivi(dati()).tutti().size() == scritti);
}

TEST_CASE("spettacolo: le soglie crescono e valgono su ogni pista compresa") {
  const Listino l = listino();
  for (const auto& f : Pista::elenco(std::string(STUNTS_DATI) + "/piste")) {
    const auto s = soglie_spettacolo(Percorso::traccia(Pista::leggi(f)), l);
    INFO(f); CHECK(s[0] >= 100); for (size_t i = 1; i < 4; ++i) CHECK(s[i] > s[i - 1]);
    CHECK(medaglia(s, s[0] - 1) == -1); CHECK(medaglia(s, s[3]) == 3);
  }
}

TEST_CASE("spettacolo: in gioco i primati si salvano, il listino di una mod li tiene a parte, e la traduzione c'è") {
  Casa c;
  const auto arriva = [](Gioco& g) {
    g.parti("LUNGOMARE", "JAGU", false);
    while (g.dove() == Gioco::Dove::carico) { g.passo({}, 1.0 / 60); std::this_thread::sleep_for(std::chrono::milliseconds(3)); }
    REQUIRE(g.gara());
    Pilota p(g.gara()->via(), g.scheda(), 0.82);
    for (int i = 0; i < 400 * 60 && g.gara()->fase != Fase::arrivo; ++i) { Tasti k; k.guida = p.guida(g.gara()->auto_, g.gara()->indice); g.passo(k, 1.0 / 60); }
    REQUIRE(g.gara()->fase == Fase::arrivo);
    return g.giuria()->totale();
  };
  const std::string primati = (c.p / "primati.txt").string();
  double fatto = 0;
  {
    Gioco g(STUNTS_DATI, "", primati);
    fatto = arriva(g);
    CHECK(fatto > 0);
    CHECK(g.spettacoli().di("LUNGOMARE", "JAGU").punti == fatto);
    CHECK(valore(g.registro().contatori(), "spettacolo") == fatto);
  }
  { std::ofstream(c.p / "spettacolo.txt", std::ios::app) << "riga rovinata\nPISTA X -5 9\n"; }
  fs::create_directories(c.p / "mod/generosa/spettacolo");
  std::ofstream(c.p / "mod/generosa/mod.toml") << "[mod]\nformato = 1\nid = \"generosa\"\nnome = \"Giuria generosa\"\nautore = \"prova\"\nversione = \"1.0\"\n";
  { std::ifstream f(dati().file("spettacolo/listino.txt")); std::string s(std::istreambuf_iterator<char>(f), {}); std::ofstream(c.p / "mod/generosa/spettacolo/listino.txt") << s << "scatto 2\n"; }
  Gioco g(STUNTS_DATI, "", primati);
  CHECK(g.spettacoli().di("LUNGOMARE", "JAGU").punti == fatto); CHECK(g.spettacoli().migliore("LUNGOMARE").auto_ == "JAGU"); CHECK(g.spettacoli().di("PISTA", "X").punti == 0);
  const int i = g.catalogo().trova("generosa");
  REQUIRE(i >= 0);
  const Mod& m = g.catalogo().mod()[static_cast<size_t>(i)];
  CHECK_MESSAGE(m.errori.empty(), (m.errori.empty() ? "" : m.errori[0])); CHECK(m.quante("spettacolo") == 1);
  g.catalogo().accendi(static_cast<size_t>(i), true); g.ricarica();
  arriva(g);
  CHECK(g.spettacoli().di("LUNGOMARE", "JAGU").punti == fatto);      // quello di prima non si tocca
  CHECK(g.spettacoli().migliore("LUNGOMARE").punti == fatto);
  CHECK(valore(g.registro().contatori(), "spettacolo") == fatto);    // e i punti generosi non entrano nella carriera
  std::ifstream f(std::string(STUNTS_MOD) + "/english/testi/english.txt");
  const std::string en = "\n" + std::string(std::istreambuf_iterator<char>(f), {});
  const auto c_e = [&](const std::string& s) { CHECK_MESSAGE(en.find("\n" + s + " = ") != std::string::npos, s); };
  for (const auto& v : listino().voci) c_e(v.nome);
  for (const auto& [a, q] : listino().firme) c_e(q.nome);
  const Obiettivi ob(dati());
  for (const auto& o : ob.tutti()) if (o.categoria == "spettacolo") { for (const auto& n : o.nomi) c_e(n); c_e(o.dice); }
  Strati inglese = dati(); inglese.sopra("english", std::string(STUNTS_MOD) + "/english");
  grafica::Testi::carica(inglese);
  CHECK(grafica::Testi::di("oro a 3.000") == "gold at 3.000"); CHECK(grafica::Testi::di("serie migliore 1.240") == "best chain 1.240"); CHECK(grafica::Testi::di("serie incassata") == "chain banked"); CHECK(grafica::Testi::di("SPETTACOLO") == "SHOW");
  grafica::Testi::carica(dati());
}

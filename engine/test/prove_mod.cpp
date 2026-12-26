// La piattaforma mod: strati, carta d'identità, pacchi ZIP, catalogo, sicurezza, primati separati, ricarica, schermata.
#include "doctest.h"
#include "originali.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <thread>

#include "gioco.hpp"
#include "gioco_editor.hpp"
#include "gioco_mod.hpp"
#include "gioco_schermo_mod.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/testi.hpp"
#include "nucleo/collaudo.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
struct Casa {
  fs::path p = fs::temp_directory_path() / ("stunts_mod_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "_" + std::to_string(std::random_device{}()));
  Casa() { fs::create_directories(p); }
  ~Casa() { std::error_code e; fs::remove_all(p, e); }
};
std::string leggi(const fs::path& f) { std::ifstream i(f, std::ios::binary); return {std::istreambuf_iterator<char>(i), {}}; }
void scrivi(const fs::path& f, const std::string& s) { fs::create_directories(f.parent_path()); std::ofstream(f, std::ios::binary) << s; }
std::string cambia(std::string s, const std::string& a, const std::string& b) { const auto p = s.find(a); REQUIRE(p != std::string::npos); return s.replace(p, a.size(), b); }
std::string carta(const std::string& id, const std::string& altro = "", const std::string& versione = "1.0") { return "[mod]\nid = \"" + id + "\"\nnome = \"Mod " + id + "\"\nautore = \"prova\"\nversione = \"" + versione + "\"\nlicenza = \"CC0\"\ndescrizione = \"serve alle prove\"\nformato = 1\n" + altro; }
const std::string COUN = std::string(STUNTS_DATI) + "/auto/COUN.toml";
size_t di(const Catalogo& c, const std::string& id) { const int i = c.trova(id); REQUIRE(i >= 0); return static_cast<size_t>(i); }
}  // namespace

TEST_CASE("strati: vince il più alto, e gli elenchi si uniscono") {
  Casa c;
  scrivi(c.p / "a/auto/UNO.toml", "a"); scrivi(c.p / "a/auto/DUE.toml", "a"); scrivi(c.p / "b/auto/DUE.TOML", "b"); scrivi(c.p / "b/auto/TRE.toml", "b");
  Strati s((c.p / "a").string());
  s.sopra("b", (c.p / "b").string());
  const auto e = s.elenco("auto", ".toml");
  REQUIRE(e.size() == 3);
  CHECK(e[0].nome == "DUE"); CHECK(e[0].di == "b"); CHECK(e[1].nome == "TRE"); CHECK(e[2].nome == "UNO"); CHECK(e[2].di.empty());
  CHECK(leggi(s.file("auto/UNO.toml")) == "a"); CHECK(leggi(s.file("auto/TRE.toml")) == "b");
  CHECK(s.di("auto/TRE.toml") == "b"); CHECK_FALSE(s.ha("auto/QUATTRO.toml"));
}

TEST_CASE("la carta d'identità: si rilegge uguale, e se è sbagliata dice riga e motivo") {
  Casa c;
  CartaMod m;
  m.id = "prova-uno"; m.nome = "Prova \"uno\""; m.autore = "chi gioca"; m.versione = "1.2"; m.licenza = "CC0"; m.descrizione = "due\\righe"; m.richiede["zanzara"] = "1.0"; m.esclude = {"notte"};
  scrivi(c.p / "mod.toml", scrivi_carta(m));
  const CartaMod q = leggi_carta((c.p / "mod.toml").string());
  CHECK(q.id == m.id); CHECK(q.nome == m.nome); CHECK(q.descrizione == m.descrizione); CHECK(q.richiede == m.richiede); CHECK(q.esclude == m.esclude);
  const auto errore = [&](const std::string& t) { scrivi(c.p / "x.toml", t); try { leggi_carta((c.p / "x.toml").string()); } catch (const std::exception& e) { return std::string(e.what()); } return std::string(); };
  CHECK(errore(cambia(carta("va-bene"), "va-bene", "Non Va")).find("x.toml:2") != std::string::npos);
  CHECK(errore(cambia(carta("va-bene"), "va-bene", "../fuori")).find("x.toml:2") != std::string::npos);
  CHECK_FALSE(errore(cambia(carta("va-bene"), "formato = 1", "formato = 99")).empty());
  CHECK_FALSE(errore("[mod\nid=").empty());
  CHECK(confronta_versioni("1.10", "1.9") > 0); CHECK(confronta_versioni("1", "1.0.0") == 0); CHECK(confronta_versioni("0.9.9", "1.0") < 0);
  for (const char* v : {"", "1.", "a", "1.0.0.0.0", "-1", "1..2", "99999999999"}) CHECK_FALSE(versione_valida(v));
}

TEST_CASE("pacchi: andata e ritorno, e uno rovinato si rifiuta senza cadere") {
  std::mt19937 caso(7);
  Pacco p;
  std::string rumore; for (int i = 0; i < 70000; ++i) rumore += static_cast<char>(caso());
  p.voci.push_back({"a/rumore.bmp", rumore});      // in ordine di nome, come li scrive il pacco
  p.voci.push_back({"a/testo.txt", std::string(50000, 'x') + leggi(COUN)});
  p.voci.push_back({"a/vuoto.txt", ""});
  const std::string z = p.zip();
  CHECK(z.size() < 90000);
  const Pacco q = Pacco::apri(z);
  REQUIRE(q.voci.size() == 3);
  for (size_t i = 0; i < 3; ++i) { CHECK(q.voci[i].nome == p.voci[i].nome); CHECK(q.voci[i].dati == p.voci[i].dati); }
  CHECK(z == p.zip());                             // lo stesso contenuto fa sempre lo stesso file
  // nomi che uscirebbero dalla cartella
  for (const char* n : {"../x.txt", "/etc/x.txt", "a/../../x.txt", "a\\..\\x.txt", "C:/x.txt", "a//x.txt", "", "con.txt", "a/nul", "a/x.txt.", "a/ x?.txt"}) { INFO(n); CHECK_FALSE(percorso_sicuro(n)); }
  for (const char* n : {"auto/ZANZ.toml", "piloti/ritratti/PIA_grande.bmp", "piste/LE MIE.TRK"}) { INFO(n); CHECK(percorso_sicuro(n)); }
  Pacco cattivo; cattivo.voci.push_back({"../fuori.txt", "x"});
  CHECK_THROWS(Pacco::apri(cattivo.zip()));
  // una bomba: tanti zeri che dentro il file sono niente
  Pacco bomba; for (int i = 0; i < 9; ++i) bomba.voci.push_back({"b" + std::to_string(i) + ".txt", std::string(8000000, '0')});
  CHECK_THROWS(Pacco::apri(bomba.zip()));
  // tagliato o cambiato in un punto qualunque: o si rifiuta, o ciò che esce è intero; mai un errore di memoria
  int rifiutati = 0;
  for (int i = 0; i < 600; ++i) {
    std::string r = z;
    if (i % 2) r.resize(caso() % r.size()); else for (int k = 0; k < 3; ++k) r[caso() % r.size()] = static_cast<char>(caso());
    try { const Pacco w = Pacco::apri(r); for (const auto& v : w.voci) CHECK(percorso_sicuro(v.nome)); } catch (const std::runtime_error&) { ++rifiutati; }
  }
  CHECK(rifiutati > 400);
}

TEST_CASE("le mod comprese col gioco sono sane, e partono spente") {
  Casa c;
  Catalogo k(STUNTS_DATI, STUNTS_MOD, c.p.string());
  REQUIRE(k.mod().size() >= 4);
  for (const auto& m : k.mod()) { INFO(m.carta.id); for (const auto& e : m.errori) MESSAGE(e); CHECK(m.errori.empty()); CHECK(m.avvisi.empty()); CHECK(m.compresa); CHECK_FALSE(m.attiva); CHECK_FALSE(m.cose.empty()); }
  CHECK(k.attive() == 0);
  // chi ne richiede un'altra la accende con sé, e la mette sotto
  MESSAGE(k.accendi(di(k, "circolo-dei-colli"), true));
  CHECK(k.attive() == 2);
  REQUIRE(k.strati().tutti().size() == 3);
  CHECK(k.strati().tutti()[1].id == "zanzara"); CHECK(k.strati().tutti()[2].id == "circolo-dei-colli");
  // senza ciò che richiede, si ferma e dice perché
  k.accendi(di(k, "zanzara"), false);
  CHECK(k.attive() == 0);
  CHECK(k.mod()[di(k, "circolo-dei-colli")].perche.find("Zanzara") != std::string::npos);
  // e la volta dopo è tutto come lo si era lasciato
  k.accendi(di(k, "notte"), true);
  Catalogo k2(STUNTS_DATI, STUNTS_MOD, c.p.string());
  CHECK(k2.attive() == 1); CHECK(k2.mod()[di(k2, "notte")].attiva); CHECK(k2.mod()[di(k2, "circolo-dei-colli")].accesa);
}

TEST_CASE("una mod rovinata resta fuori dicendo file, riga e motivo, e non trascina le altre") {
  Casa c;
  const std::string buona = leggi(COUN);
  struct Caso { const char *file, *da, *a, *atteso; };
  const Caso casi[] = {{"auto/COUN.toml", "totale =", "totale = -3 #", "auto/COUN.toml:"}, {"auto/COUN.toml", "passo =", "passo = nan #", "auto/COUN.toml:"}, {"auto/COUN.toml", "[motore]", "[motre]", "auto/COUN.toml"},
                       {"auto/COUN.toml", "\"COUN\"", "\"CONT\"", "auto/COUN.toml"}, {"auto/COUN.toml", "limitatore =", "limitatore = \"tanti\" #", "auto/COUN.toml:"}, {"auto/COUN.toml", "id =", "id = = ", "auto/COUN.toml:"}};
  int n = 0;
  for (const auto& q : casi) { const std::string id = "rotta" + std::to_string(n++); scrivi(c.p / "mod" / id / "mod.toml", carta(id)); scrivi(c.p / "mod" / id / q.file, cambia(buona, q.da, q.a)); }
  scrivi(c.p / "mod/forma/mod.toml", carta("forma")); scrivi(c.p / "mod/forma/forme/COUN.txt", cambia(leggi(std::string(STUNTS_DATI) + "/forme/COUN.txt"), "sbalzo", "sbalso"));
  scrivi(c.p / "mod/quadro/mod.toml", carta("quadro")); scrivi(c.p / "mod/quadro/cruscotti/COUN.txt", cambia(leggi(std::string(STUNTS_DATI) + "/cruscotti/COUN.txt"), "quadrante giri", "quadrante girini"));
  scrivi(c.p / "mod/pista/mod.toml", carta("pista")); scrivi(c.p / "mod/pista/piste/CORTA.TRK", "poca roba");
  scrivi(c.p / "mod/parole/mod.toml", carta("parole")); scrivi(c.p / "mod/parole/testi/x.txt", "una riga senza uguale\n");
  scrivi(c.p / "mod/cielo/mod.toml", carta("cielo")); scrivi(c.p / "mod/cielo/scenari/marte.txt", "nome marte\n");
  scrivi(c.p / "mod/volto/mod.toml", carta("volto")); scrivi(c.p / "mod/volto/piloti/ritratti/SV_grande.bmp", "BM non sono un disegno");
  scrivi(c.p / "mod/senza/auto/COUN.toml", buona);
  scrivi(c.p / "mod/sana/mod.toml", carta("sana")); scrivi(c.p / "mod/sana/scenari/deserto.txt", "stelle 1\n");
  Catalogo k(STUNTS_DATI, "", c.p.string());
  REQUIRE(k.mod().size() == static_cast<size_t>(n + 8));
  for (size_t i = 0; i < k.mod().size(); ++i) k.accendi(i, true);
  CHECK(k.attive() == 1);
  for (const auto& m : k.mod()) { INFO(m.carta.id); if (m.carta.id == "sana") { CHECK(m.attiva); continue; } REQUIRE_FALSE(m.errori.empty()); CHECK_FALSE(m.attiva); MESSAGE(m.carta.id << ": " << m.errori[0]); CHECK(m.errori[0].find(c.p.string()) == std::string::npos); }
  for (int i = 0; i < n; ++i) CHECK(k.mod()[di(k, "rotta" + std::to_string(i))].errori[0].find(casi[i].atteso) != std::string::npos);
  CHECK(k.mod()[di(k, "forma")].errori[0].find("forme/COUN.txt:") == 0);
  CHECK(k.mod()[di(k, "quadro")].errori[0].find("cruscotti/COUN.txt:") == 0);
  CHECK(k.mod()[di(k, "parole")].errori[0].find("testi/x.txt:1") == 0);
}

TEST_CASE("installare, aggiornare, esportare e togliere") {
  Casa c, altrove;
  Catalogo k(STUNTS_DATI, STUNTS_MOD, c.p.string());
  // si esporta una mod compresa e la si reinstalla da un'altra parte
  const std::string f = k.esporta(di(k, "zanzara"));
  CHECK(fs::path(f).filename() == "zanzara-1.0.stuntsmod");
  CHECK(leggi(f).substr(0, 2) == "PK");
  Catalogo q(STUNTS_DATI, "", altrove.p.string());
  { const auto e = q.esamina(f); CHECK(e.mod.errori.empty()); CHECK(e.prima.empty()); CHECK(q.mod().empty()); CHECK(q.installa(e, true) == "zanzara"); }
  CHECK(q.attive() == 1); CHECK(q.strati().ha("auto/ZANZ.toml"));
  CHECK(leggi(altrove.p / "mod/zanzara/auto/ZANZ.toml") == leggi(fs::path(STUNTS_MOD) / "zanzara/auto/ZANZ.toml"));
  // una versione nuova prende il posto della vecchia, che resta nel cestino
  Pacco p;
  p.voci = {{"cartella qualunque/mod.toml", carta("zanzara", "", "2.0")}, {"cartella qualunque/scenari/deserto.txt", "stelle 1\n"}, {"cartella qualunque/virus.exe", "MZ"}, {"cartella qualunque/script.sh", "#!/bin/sh\n"}, {"fuori.txt", "x"}};
  scrivi(altrove.p / "due.zip", p.zip());
  const auto e = q.esamina((altrove.p / "due.zip").string());
  CHECK(e.prima == "1.0"); CHECK(e.lasciati.size() == 3);
  q.installa(e, false);
  CHECK(q.mod().size() == 1); CHECK(q.mod()[0].carta.versione == "2.0"); CHECK(q.mod()[0].accesa);
  CHECK_FALSE(fs::exists(altrove.p / "mod/zanzara/virus.exe")); CHECK_FALSE(fs::exists(altrove.p / "mod/zanzara/script.sh")); CHECK_FALSE(fs::exists(altrove.p / "mod/zanzara/auto"));
  CHECK(std::distance(fs::directory_iterator(altrove.p / "mod/cestino"), {}) == 1);
  CHECK(q.cestina(0)); CHECK(q.mod().empty()); CHECK(std::distance(fs::directory_iterator(altrove.p / "mod/cestino"), {}) == 2);
  // lasciar perdere non lascia niente in giro
  { const auto w = q.esamina(f); CHECK(fs::exists(w.attesa)); q.annulla(w); CHECK_FALSE(fs::exists(w.attesa)); }
  CHECK_THROWS(q.esamina(COUN)); CHECK_THROWS(q.esamina((altrove.p / "non c'è").string()));
  // un collegamento verso fuori non si segue
  scrivi(altrove.p / "furba/mod.toml", carta("furba")); std::error_code x; fs::create_directory_symlink("/etc", altrove.p / "furba/testi", x);
  if (!x && fs::is_symlink(altrove.p / "furba/testi")) { const auto w = q.esamina((altrove.p / "furba").string()); CHECK(w.lasciati.size() == 1); CHECK(w.mod.file == 1); q.annulla(w); }
  // quelle comprese non si toccano
  CHECK_FALSE(k.cestina(di(k, "notte"))); CHECK(fs::exists(fs::path(STUNTS_MOD) / "notte/mod.toml"));
}

TEST_CASE("ordine e conflitti: la più in basso vince, e si può cambiare") {
  Casa c;
  for (const char* id : {"alfa", "beta"}) { scrivi(c.p / "mod" / id / "mod.toml", carta(id)); scrivi(c.p / "mod" / id / "scenari/deserto.txt", std::string("nome ") + id + "\n"); }
  scrivi(c.p / "mod/gamma/mod.toml", carta("gamma", "esclude = [\"alfa\"]\n"));
  scrivi(c.p / "mod/uovo/mod.toml", carta("uovo", "[richiede]\ngallina = \"1\"\n")); scrivi(c.p / "mod/gallina/mod.toml", carta("gallina", "[richiede]\nuovo = \"1\"\n"));
  scrivi(c.p / "mod/futura/mod.toml", carta("futura", "gioco = \"99.0\"\n"));
  scrivi(c.p / "mod/esigente/mod.toml", carta("esigente", "[richiede]\nalfa = \"7.0\"\n"));
  Catalogo k(STUNTS_DATI, "", c.p.string());
  k.accendi(di(k, "alfa"), true); k.accendi(di(k, "beta"), true);
  CHECK(k.strati().di("scenari/deserto.txt") == "beta");
  CHECK(k.mod()[di(k, "beta")].cose[0].copre == "alfa");
  k.sposta(di(k, "beta"), -1);
  CHECK(k.strati().di("scenari/deserto.txt") == "alfa");
  CHECK(k.mod()[di(k, "alfa")].cose[0].copre == "beta");
  k.accendi(di(k, "gamma"), true); CHECK((k.mod()[di(k, "gamma")].attiva != k.mod()[di(k, "alfa")].attiva));
  k.accendi(di(k, "uovo"), true); CHECK_FALSE(k.mod()[di(k, "uovo")].attiva); CHECK_FALSE(k.mod()[di(k, "gallina")].attiva);
  k.accendi(di(k, "futura"), true); CHECK(k.mod()[di(k, "futura")].perche.find("99.0") != std::string::npos);
  k.accendi(di(k, "esigente"), true); CHECK(k.mod()[di(k, "esigente")].perche.find("7.0") != std::string::npos);
}

TEST_CASE("se il gioco cade caricando una mod, la volta dopo parte lo stesso") {
  Casa c;
  { Catalogo k(STUNTS_DATI, STUNTS_MOD, c.p.string()); k.accendi(di(k, "notte"), true); k.accendi(di(k, "zanzara"), true); k.rischio("una corsa"); }
  CHECK(fs::exists(c.p / "mod/in_carico.txt"));
  { Catalogo k(STUNTS_DATI, STUNTS_MOD, c.p.string()); CHECK(k.attive() == 0); CHECK(k.prudenza().find("una corsa") != std::string::npos); CHECK_FALSE(fs::exists(c.p / "mod/in_carico.txt"));
    k.accendi(di(k, "zanzara"), false); CHECK(k.attive() == 1); }
  // caduto proprio mentre ne controllava una: si ferma solo quella, e resta ferma
  scrivi(c.p / "mod/in_carico.txt", "controllo zanzara\n");
  for (int i = 0; i < 2; ++i) { Catalogo k(STUNTS_DATI, STUNTS_MOD, c.p.string()); CHECK(k.attive() == 1); CHECK(k.mod()[di(k, "zanzara")].sospesa); CHECK(k.prudenza().empty() == (i == 1)); if (i) { k.accendi(di(k, "zanzara"), true); CHECK(k.attive() == 2); } }
  { Catalogo k(STUNTS_DATI, STUNTS_MOD, c.p.string(), true); CHECK(k.attive() == 0); }
}

TEST_CASE("creare una mod dal gioco: ogni tipo nasce sano" VUOLE_IL_1990) {
  Casa c;
  Catalogo k(STUNTS_DATI, STUNTS_MOD, c.p.string());
  Archivio a(STUNTS_PISTE, c.p.string(), std::string(STUNTS_DATI) + "/stampi");
  const auto tutte = Pista::elenco(STUNTS_PISTE);
  REQUIRE_FALSE(tutte.empty());
  const struct { const char *tipo; std::string da; } R[] = {{"auto", "LM02"}, {"auto", "PMIN"}, {"pilota", "CC"}, {"pista", tutte[0]}, {"scenario", "alpino"}, {"testi", ""}, {"niente", ""}};
  for (const auto& r : R) {
    const std::string id = k.crea({"", "Prova di " + std::string(r.tipo) + " \"mia\"", "chi prova", r.tipo, r.da});
    const Mod& m = k.mod()[di(k, id)];
    INFO(id); for (const auto& e : m.errori) MESSAGE(e);
    CHECK(m.errori.empty()); CHECK(m.attiva); CHECK(fs::exists(fs::path(m.cartella) / "LEGGIMI.txt"));
  }
  // una seconda cosa nella stessa mod, e la stessa due volte
  const std::string id = k.crea({"", "Doppia", "", "auto", "COUN"});
  k.crea({id, "Altra", "", "auto", "JAGU"}); CHECK(k.mod()[di(k, id)].quante("auto") == 2);
  CHECK_THROWS(k.crea({"zanzara", "X", "", "auto", "COUN"})); CHECK_THROWS(k.crea({"", "X", "", "auto", "NIENTE"}));
  // la copia di un'auto si guida come l'originale ma non è lei
  const auto g = leggi_garage(k.strati());
  CHECK(g.size() == 11 + 4);
  const auto lm = std::find_if(g.begin(), g.end(), [](const Scheda& s) { return s.origine.find("prova-di-auto") == 0 && s.massa.totale > 2000; });
  REQUIRE(lm != g.end());
  CHECK(lm->impronta() == leggi_scheda(std::string(STUNTS_DATI) + "/auto/LM02.toml").impronta());
}

TEST_CASE("il gioco con le mod: garage, piloti, piste, colori, parole e primati a parte") {
  Casa c;
  scrivi(c.p / "primati.txt", "DEFAULT COUN 91.5\n");
  // una Countach truccata col nome di quella vera, e una solo ridipinta
  scrivi(c.p / "mod/truccata/mod.toml", carta("truccata")); scrivi(c.p / "mod/truccata/auto/COUN.toml", cambia(leggi(COUN), "mu = ", "mu = 2.0 #"));
  scrivi(c.p / "mod/verniciata/mod.toml", carta("verniciata")); scrivi(c.p / "mod/verniciata/auto/JAGU.toml", cambia(leggi(std::string(STUNTS_DATI) + "/auto/JAGU.toml"), "colore = ", "colore = \"#123456\" #"));
  scrivi(c.p / "mod/parole/mod.toml", carta("parole")); scrivi(c.p / "mod/parole/testi/en.txt", "Garage e piste = Garage and tracks\ncontro {1} su {2} = against {1} in {2}\n");
  Gioco g(STUNTS_DATI, STUNTS_PISTE, (c.p / "primati.txt").string(), nullptr, {}, {STUNTS_MOD});
  const size_t piste = g.piste().size();
  CHECK(g.garage().size() == 11); CHECK(g.piloti().size() == 6);
  auto& k = g.catalogo();
  for (const char* id : {"truccata", "verniciata", "parole", "circolo-dei-colli", "notte"}) k.accendi(di(k, id), true);
  CHECK(k.attive() == 6);
  g.ricarica();
  CHECK(g.garage().size() == 12); CHECK(g.piloti().size() == 7); CHECK(g.piste().size() == piste + 4);
  CHECK(std::string(grafica::nome_scenario(2)) == "notte fra i monti");
  CHECK(grafica::Testi::di("GARAGE E PISTE") == "GARAGE AND TRACKS"); CHECK(grafica::Testi::di("contro Bernie su Countach") == "against Bernie in Countach");
  const auto auto_ = [&](const std::string& id) { return *std::find_if(g.garage().begin(), g.garage().end(), [&](const Scheda& s) { return s.id == id; }); };
  CHECK(g.chiave_auto(auto_("COUN")).rfind("COUN~", 0) == 0);       // truccata: tempi suoi
  CHECK(g.chiave_auto(auto_("JAGU")) == "JAGU");                    // solo un altro colore: gli stessi di prima
  CHECK(g.chiave_auto(auto_("ZANZ")).rfind("ZANZ~", 0) == 0);
  Primati p((c.p / "primati.txt").string());
  p.segna("DEFAULT", g.chiave_auto(auto_("COUN")), 40);
  CHECK(p.migliore("DEFAULT").second == doctest::Approx(91.5)); CHECK(p.migliore("DEFAULT", Primati::Classe::mod).first == "COUN"); CHECK(p.migliore("DEFAULT", Primati::Classe::mod).second == doctest::Approx(40));
  // si corre sulla pista di una mod, con l'auto di una mod, contro un pilota di una mod
  g.parti("circolo-dei-colli/COLLINE_DI_PIA", "ZANZ", true, "PIA");
  CHECK(fs::exists(c.p / "mod/in_carico.txt"));
  static grafica::Tela t;
  const auto fine = std::chrono::steady_clock::now() + std::chrono::seconds(60);
  while (g.dove() == Gioco::Dove::carico && std::chrono::steady_clock::now() < fine) { g.passo({}, 0.02); std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
  REQUIRE(g.dove() == Gioco::Dove::gara);
  for (int i = 0; i < 120; ++i) g.passo({}, 0.1);
  g.disegna(t);
  CHECK(g.gara()->auto_.velocita() > 8); CHECK(g.duello()->stile().id == "PIA");
  CHECK_FALSE(fs::exists(c.p / "mod/in_carico.txt"));
  Tasti esc; esc.indietro = true; g.passo(esc, 0.1);
  Tasti su; su.su = true; g.passo(su, 0.1); Tasti ok; ok.conferma = true; g.passo(ok, 0.1);
  // e spegnendole tutto torna com'era
  for (size_t i = 0; i < k.mod().size(); ++i) k.accendi(i, false);
  g.ricarica();
  CHECK(g.garage().size() == 11); CHECK(g.piloti().size() == 6); CHECK(g.piste().size() == piste);
  CHECK(std::string(grafica::nome_scenario(2)) == "alpino"); CHECK(grafica::Testi::quanti() == 0);
  CHECK(g.chiave_auto(auto_("COUN")) == "COUN");
}

TEST_CASE("la schermata delle mod: tastiera, mouse, un pacco trascinato, una mod nuova") {
  Casa c;
  std::string cartella_aperta;
  Servizi s; s.apri_cartella = [&](const std::string& d) { cartella_aperta = d; };
  Gioco g(STUNTS_DATI, STUNTS_PISTE, (c.p / "primati.txt").string(), nullptr, s, {STUNTS_MOD});
  static grafica::Tela t;
  const auto fai = [&](auto f) { Tasti k; f(k); g.passo(k, 0.05); g.disegna(t); };
  const auto batti = [&](const char* q) { fai([&](Tasti& k) { k.battuti.push_back(q); }); };
  for (int i = 0; i < 10; ++i) fai([](Tasti& k) { k.giu = true; });
  fai([](Tasti& k) { k.conferma = true; });
  REQUIRE(g.dove() == Gioco::Dove::mod);
  auto& m = *g.schermo_mod();
  m.scegli("notte");
  fai([](Tasti& k) { k.conferma = true; });
  CHECK(g.catalogo().attive() == 1); CHECK(std::string(grafica::nome_scenario(0)) == "notte nel deserto");      // vale subito
  batti("E"); CHECK(fs::exists(c.p / "esportate/notte-1.1.stuntsmod")); CHECK(fs::path(cartella_aperta) == c.p / "esportate");
  batti("Delete"); CHECK(m.foglio() == SchermoMod::Foglio::lista);       // compresa col gioco: non si toglie
  // il pacco si trascina sulla finestra
  fai([&](Tasti& k) { k.file.push_back((c.p / "esportate/notte-1.1.stuntsmod").string()); });
  REQUIRE(m.foglio() == SchermoMod::Foglio::esame); CHECK(m.esame()->prima == "1.1");
  fai([](Tasti& k) { k.conferma = true; });
  CHECK(fs::exists(c.p / "mod/notte/mod.toml")); CHECK_FALSE(g.catalogo().mod()[m.scelta()].compresa);
  fai([&](Tasti& k) { k.file.push_back(COUN); }); CHECK(m.foglio() == SchermoMod::Foglio::lista); CHECK_FALSE(m.avviso().empty());
  // un'auto nuova, con un nome scritto a mano
  batti("N"); REQUIRE(m.foglio() == SchermoMod::Foglio::crea);
  for (int i = 0; i < 3; ++i) fai([](Tasti& k) { k.giu = true; });
  fai([](Tasti& k) { k.conferma = true; }); REQUIRE(g.scrive());
  fai([](Tasti& k) { k.testo = "Freccia"; }); fai([](Tasti& k) { k.conferma = true; }); CHECK_FALSE(g.scrive());
  for (int i = 0; i < 2; ++i) fai([](Tasti& k) { k.giu = true; });
  fai([](Tasti& k) { k.conferma = true; });
  CHECK(fs::exists(c.p / "mod/freccia/auto/FREC.toml")); CHECK(g.garage().size() == 12);
  // si rovina il file con un editor: il gioco se ne accorge da solo, e l'auto esce dal garage; poi lo si corregge
  const std::string sano = leggi(c.p / "mod/freccia/auto/FREC.toml");
  scrivi(c.p / "mod/freccia/auto/FREC.toml", cambia(sano, "totale =", "totale = 3 #"));
  for (int i = 0; i < 30; ++i) fai([](Tasti&) {});
  CHECK(g.garage().size() == 11); CHECK(g.catalogo().mod()[m.scelta()].errori.size() == 1);
  scrivi(c.p / "mod/freccia/auto/FREC.toml", sano);
  for (int i = 0; i < 30; ++i) fai([](Tasti&) {});
  CHECK(g.garage().size() == 12);
  // si toglie, col mouse sulla conferma
  batti("Delete"); REQUIRE(m.foglio() == SchermoMod::Foglio::domanda);
  fai([](Tasti& k) { k.mouse.x = 300; k.mouse.y = 290; k.mouse.mosso = k.mouse.premuto = true; });
  CHECK_FALSE(fs::exists(c.p / "mod/freccia")); CHECK(g.garage().size() == 11);
  fai([](Tasti& k) { k.indietro = true; }); CHECK(g.dove() == Gioco::Dove::titolo);
}

TEST_CASE("file scritti a caso: si rifiutano con garbo, e un'auto accettata sta in piedi") {
  Casa c;
  std::mt19937 caso(11);
  const std::string auto_ = leggi(COUN), forma = leggi(std::string(STUNTS_DATI) + "/forme/COUN.txt"), quadro = leggi(std::string(STUNTS_DATI) + "/cruscotti/COUN.txt"), pil = leggi(std::string(STUNTS_DATI) + "/piloti/SV.toml"), notte = leggi(fs::path(STUNTS_MOD) / "notte/scenari/citta.txt"), bmp = leggi(std::string(STUNTS_DATI) + "/piloti/ritratti/SV_neutro.bmp"), pista = leggi(fs::path(STUNTS_MOD) / "circolo-dei-colli/piste/TRE_CERCHI.pista"), stampo = leggi(std::string(STUNTS_DATI) + "/stampi/08_esse.txt");
  const std::pair<const char*, const std::string*> F[] = {{"auto/COUN.toml", &auto_}, {"forme/COUN.txt", &forma}, {"cruscotti/COUN.txt", &quadro}, {"piloti/SV.toml", &pil}, {"scenari/citta.txt", &notte}, {"piloti/ritratti/SV_neutro.bmp", &bmp}, {"piste/TRE.pista", &pista}, {"stampi/x.txt", &stampo}};
  int sane = 0, rotte = 0;
  const Strati fondo{std::string(STUNTS_DATI)};
  for (int giro = 0; giro < 160; ++giro) {
    const auto& [nome, testo] = F[static_cast<size_t>(giro) % std::size(F)];
    std::string s = *testo;
    for (unsigned k = 0; k <= caso() % 3; ++k) {
      const size_t p = caso() % s.size();
      switch (caso() % 5) {
        case 0: s[p] = static_cast<char>(caso()); break;
        case 1: s.erase(p, caso() % 60); break;
        case 2: s.insert(p, s.substr(caso() % s.size(), 40)); break;
        case 3: { const size_t q = s.find_first_of("0123456789", p); if (q != std::string::npos) s.replace(q, 1, std::to_string(caso() % 100000)); break; }
        default: { const size_t q = s.find_first_of("0123456789", p); if (q != std::string::npos) s.insert(q, "-"); }
      }
      if (s.empty()) s = "x";
    }
    Mod m; m.carta.id = "caso"; m.cartella = (c.p / ("g" + std::to_string(giro))).string();
    scrivi(fs::path(m.cartella) / nome, s);
    Catalogo::controlla(m, fondo);
    ++(m.errori.empty() ? sane : rotte);
  }
  MESSAGE(sane << " accettate, " << rotte << " rifiutate");
  CHECK(rotte > 60); CHECK(sane > 10);
}

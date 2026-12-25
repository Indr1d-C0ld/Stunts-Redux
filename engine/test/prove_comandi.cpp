// I gamepad: profili, riconoscimento, risposta delle levette, taratura, tremito.
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>

#include "doctest.h"

#include "comandi.hpp"
#include "piattaforma/sintesi.hpp"

using namespace comandi;
namespace fs = std::filesystem;

namespace {
const std::string CARTELLA = std::string(STUNTS_DATI) + "/gamepad";
struct Casa {                                      // una cartella di prova che sparisce da sola
  fs::path p;
  explicit Casa(const char* n) : p(fs::temp_directory_path() / (std::string("stunts_prova_") + n)) { fs::remove_all(p); fs::create_directories(p); }
  ~Casa() { std::error_code e; fs::remove_all(p, e); }
};
StatoPad con(std::initializer_list<std::pair<Fonte, float>> v) { StatoPad s; for (const auto& [f, x] : v) s.di(f) = x; return s; }
}  // namespace

TEST_CASE("gamepad: ogni profilo di libreria è completo e si rilegge identico") {
  const Libreria l(CARTELLA, "");
  CHECK(l.profili().size() >= 12);
  std::set<std::string> visti;
  for (const auto& p : l.profili()) {
    CHECK_MESSAGE(visti.insert(p.id).second, p.id);
    CHECK_MESSAGE(p.scoperte().empty(), p.id);
    CHECK(!p.nome.empty());
    CHECK(p.sterzo.morta >= 0); CHECK(p.sterzo.piena > p.sterzo.morta + 0.4);
    const Profilo q = leggi_profilo(p.testo(), p.id);
    CHECK_MESSAGE(q.testo() == p.testo(), p.id); CHECK(q.legami == p.legami); CHECK(q.famiglia == p.famiglia);
    for (int s = 0; s < SCHEMI; ++s) { Profilo r = p; r.schema(s); CHECK_MESSAGE(r.scoperte().empty(), p.id << ", " << nome_schema(s)); }
  }
  for (const char* n : {"muta", "xbox360", "xboxone", "xboxserie", "ps3", "ps4", "ps5", "switchpro", "steamdeck", "ottobitdo", "logitech", "generico"}) CHECK_MESSAGE(l.profili()[l.trova(n)].id == n, n);
  CHECK(l.profili()[l.trova("non esiste")].id == "generico");
}

TEST_CASE("gamepad: il Muta si riconosce via cavo e via Bluetooth, gli altri per codice, nome o famiglia") {
  const Libreria l(CARTELLA, "");
  const auto chi = [&](unsigned f, unsigned p, const char* n, const char* t = "") { return l.profili()[l.per("x", f, p, n, t)].id; };
  CHECK(chi(0x2563, 0x0526, "shanwan Android GamePad") == "muta");
  CHECK(chi(0x045e, 0x02e0, "Xbox Wireless Controller") == "muta");
  CHECK(chi(0x045e, 0x028e, "Microsoft X-Box 360 pad") == "xbox360");
  CHECK(chi(0x054c, 0x0268, "Sony PLAYSTATION(R)3 Controller") == "ps3");
  CHECK(chi(0x054c, 0x05c4, "Sony Interactive Entertainment Wireless Controller") == "ps4");
  CHECK(chi(0x054c, 0x0ce6, "Sony Interactive Entertainment DualSense Wireless Controller") == "ps5");
  CHECK(chi(0x1234, 0x5678, "Un pad mai visto") == "generico");
  CHECK(chi(0x1234, 0x5678, "Un pad mai visto", "ps5") == "ps5");
}

TEST_CASE("gamepad: la risposta è zero al centro, piena in fondo e non torna mai indietro") {
  for (const double curva : {0.0, 0.3, 0.55, 0.9}) for (const double morta : {0.0, 0.08, 0.25}) {
    const Risposta r{morta, 0.95, curva};
    CHECK(r.di(0) == 0); CHECK(r.di(morta * 0.99) == 0); CHECK(r.di(0.95) == doctest::Approx(1)); CHECK(r.di(1) == doctest::Approx(1));
    double prima = 0;
    for (int i = 0; i <= 200; ++i) { const double v = r.di(i / 200.0); CHECK(v >= prima - 1e-12); prima = v; }
  }
}

TEST_CASE("gamepad: dalla levetta alla guida") {
  const Libreria l(CARTELLA, "");
  const Profilo& p = l.profili()[l.trova("muta")];
  Lettore g;
  for (int i = 0; i < 60; ++i) g.aggiorna(con({{Fonte::lx_piu, 1.0f}, {Fonte::rt, 1.0f}}), p, 1.0 / 60);
  CHECK(g.sterzo == doctest::Approx(1)); CHECK(g.gas == doctest::Approx(1)); CHECK(g.freno == 0); CHECK(g.toccato);
  for (int i = 0; i < 60; ++i) g.aggiorna(con({{Fonte::lx_meno, 1.0f}, {Fonte::lt, 1.0f}}), p, 1.0 / 60);
  CHECK(g.sterzo == doctest::Approx(-1)); CHECK(g.freno == doctest::Approx(1)); CHECK(g.gas == 0);
  for (int i = 0; i < 60; ++i) g.aggiorna(con({{Fonte::lx_piu, 0.03f}}), p, 1.0 / 60);       // la deriva a riposo non sterza
  CHECK(g.sterzo == doctest::Approx(0));
  // un colpo è uno solo anche se il tasto resta giù
  Profilo q = p;
  const Fonte f = q.di(Azione::vista)[0];
  int colpi = 0;
  g.azzera();
  for (int i = 0; i < 30; ++i) colpi += g.aggiorna(con({{f, 1.0f}}), q, 1.0 / 60).di(Azione::vista);
  CHECK(colpi == 1);
  // un tasto appartiene a una sola azione
  q.lega(Azione::gas, 0, f);
  CHECK(q.di(Azione::vista)[0] != f); CHECK(q.di(Azione::vista)[1] != f); CHECK(q.di(Azione::gas)[0] == f);
}

TEST_CASE("gamepad: la taratura guidata misura la mano di chi gioca") {
  Profilo p;
  p.schema(0);
  Misura m;
  for (int i = 0; i < 60; ++i) m.fermo(con({{Fonte::lx_piu, 0.05f + 0.01f * static_cast<float>(i % 3)}}));
  CHECK(!m.completa());
  for (int i = 0; i <= 20; ++i) { const float v = static_cast<float>(i) / 20 * 0.91f; for (const Fonte f : {Fonte::lx_piu, Fonte::lx_meno, Fonte::ly_piu, Fonte::ly_meno, Fonte::lt, Fonte::rt}) m.muovi(con({{f, v}})); }
  CHECK(m.completa());
  m.applica(p);
  CHECK(p.sterzo.morta > 0.07); CHECK(p.sterzo.morta < 0.2);
  CHECK(p.sterzo.piena < 0.92); CHECK(p.sterzo.piena > 0.8);
  CHECK(p.sterzo.di(0.07) == 0); CHECK(p.sterzo.di(0.91) == doctest::Approx(1));
}

TEST_CASE("gamepad: le modifiche si salvano nella cartella di chi gioca e la libreria resta intatta") {
  const Casa casa("gamepad");
  const std::string mia = (casa.p / "gamepad").string();
  std::string com_era;
  {
    Libreria l(CARTELLA, mia);
    const size_t i = l.trova("muta");
    com_era = l.profili()[i].testo();
    l.di(i).sterzo.morta = 0.17;
    CHECK(l.salva(l.di(i)));
    const size_t c = l.copia(i);
    CHECK(l.profili()[c].id != "muta");
    l.ricorda("guid-1", l.profili()[c].id);
    l.mappa("0300,Prova,a:b0,b:b1,platform:Linux,");
  }
  Libreria l(CARTELLA, mia);
  CHECK(l.profili()[l.trova("muta")].sterzo.morta == doctest::Approx(0.17)); CHECK(l.profili()[l.trova("muta")].mio);
  CHECK(l.profili()[l.per("guid-1", 0x2563, 0x0526, "shanwan Android GamePad", "")].id != "muta");       // la scelta a mano vince
  CHECK(l.mappe().size() == 1);
  const size_t r = l.ripristina(l.trova("muta"));
  CHECK(l.profili()[r].id == "muta"); CHECK(l.profili()[r].testo() == com_era);
  // un file rovinato non fa danni
  { std::ofstream f(mia + "/rotto.txt"); f << "famiglia boh\nlega gas inesistente\nsterzo a b c\n\x01\x02"; }
  const Libreria m(CARTELLA, mia);
  CHECK(m.profili().size() >= 12);
}

TEST_CASE("gamepad: la vibrazione racconta che cosa fa l'auto e tace quando non si vuole") {
  const Libreria l(CARTELLA, "");
  Profilo p = l.profili()[l.trova("muta")];
  Tremito t;
  Suoni s;
  const auto forte = [](const Vibrazione& v) { return static_cast<double>(v.grave + v.acuta); };
  for (int i = 0; i < 30; ++i) t.di(s, p, 0, 0, 8000, 1.0 / 60);
  const double quieto = forte(t.di(s, p, 0, 0, 8000, 1.0 / 60));
  s.urto = 1;
  const double botta = forte(t.di(s, p, 0, 0, 8000, 1.0 / 60));
  CHECK(botta > quieto + 0.3);
  p.vibra = 0;
  Tremito z;
  CHECK(forte(z.di(s, p, 0, 0, 8000, 1.0 / 60)) == 0);
}

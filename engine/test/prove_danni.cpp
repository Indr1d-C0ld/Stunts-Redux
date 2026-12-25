// Il motore dei danni: di che cosa è fatta ogni auto, che cosa si rompe e che cosa cambia nella guida.
#include <algorithm>
#include <cmath>
#include <set>

#include "doctest.h"
#include "originali.hpp"
#include "grafica/caratteri.hpp"
#include "grafica/carrozzeria.hpp"
#include "grafica/tela.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/gara.hpp"
#include "nucleo/misure.hpp"
#include "piattaforma/sintesi.hpp"

using namespace nucleo;

namespace {
const std::vector<Scheda>& garage() { static const auto g = leggi_garage(std::string(STUNTS_DATI) + "/auto"); return g; }
const Scheda& di(const char* id) { for (const auto& s : garage()) if (s.id == id) return s; throw std::runtime_error(std::string("manca ") + id); }
enum Lato { davanti, angolo, fianco, dietro, sopra };
// un muro preso a tanti km/h: tutta l'energia finisce in lamiera
Danni schianto(const Scheda& s, Lato l, double kmh, Severita sv = Severita::reali) {
  Danni d(s);
  d.severita = sv;
  const double v = kmh / 3.6, L = s.dim.lunghezza, W = s.dim.larghezza, H = s.dim.altezza;
  const Vec3 p[] = {{0, 0.45 * H, 0}, {0.34 * W, 0.45 * H, 0}, {-0.5 * W, 0.45 * H, 0.70 * L}, {0, 0.45 * H, L}, {0, H, 0.5 * L}}, n[] = {{0, 0, 1}, {0, 0, 1}, {1, 0, 0}, {0, 0, -1}, {0, -1, 0}};
  d.urto(p[l], n[l], 0.5 * s.massa.totale * v * v, v, 0);
  d.passo({}, PASSO);
  return d;
}
const Maglia& strada() { static const Maglia m = piazzale(); return m; }
constexpr double QUI = 30000;                      // a metà del piazzale
Veicolo lanciata(const Scheda& s, double kmh) {
  Veicolo v(s);
  v.posa({QUI, 0, 1000}, Quat{});
  for (int i = 0; i < 480; ++i) v.passo({0, 0, 0, true, 0}, strada());
  if (kmh > 0) v.lancia(kmh / 3.6);
  return v;
}
}  // namespace

TEST_CASE("ogni auto è fatta a modo suo: struttura, pannelli e componenti") {
  REQUIRE(garage().size() == 11);
  std::set<std::string> telai;
  for (const auto& s : garage()) {
    INFO(s.id);
    telai.insert(s.rob.telaio);
    int pannelli = 0, meccanica = 0;
    for (size_t i = 0; i < PEZZI; ++i) {
      const auto& p = s.rob.parti[i];
      if (!p.presente) continue;
      if (i < CARROZZERIA) { ++pannelli; CHECK(p.mm > 0); }
      else {
        ++meccanica;
        CHECK(p.regge > 0); CHECK(p.strappo > 5);
        for (const auto& d : p.dove) { CHECK(std::fabs(d.x) <= s.dim.larghezza / 2); CHECK(d.y > 0); CHECK(d.y < s.dim.altezza); CHECK(d.z > 0); CHECK(d.z < s.dim.lunghezza); }      // sta dentro l'auto
      }
    }
    CHECK(pannelli >= 13); CHECK(meccanica >= 26);
    CHECK(s.rob.cabina[0] < s.rob.cabina[1]); CHECK(s.rob.cabina[1] < s.rob.cabina[2]); CHECK(s.rob.cabina[2] <= s.rob.cabina[3]);
  }
  CHECK(telai.size() == 11);
  // lo stesso muro non fa mai gli stessi danni a due auto
  for (size_t a = 0; a < garage().size(); ++a)
    for (size_t b = a + 1; b < garage().size(); ++b) {
      INFO(garage()[a].id << " e " << garage()[b].id);
      double d = 0;
      for (const Lato l : {davanti, fianco, dietro}) { const Danni x = schianto(garage()[a], l, 40), y = schianto(garage()[b], l, 40); for (size_t i = 0; i < PEZZI; ++i) d += std::fabs(x.salute(static_cast<Pezzo>(i)) - y.salute(static_cast<Pezzo>(i))); }
      CHECK(d > 0.3);
    }
}

TEST_CASE("più forte si picchia più si rompe, e un tocco non lascia nulla nella meccanica") {
  for (const auto& s : garage())
    for (const Lato l : {davanti, angolo, fianco, dietro, sopra}) {
      INFO(s.id << " lato " << static_cast<int>(l));
      double c = 1.01, m = 1.01;
      for (const double kmh : {3.0, 8.0, 15.0, 25.0, 40.0, 60.0}) {
        const Danni d = schianto(s, l, kmh);
        CHECK(d.carrozzeria() <= c + 1e-9); CHECK(d.meccanica() <= m + 1e-9);
        c = d.carrozzeria(); m = d.meccanica();
        if (kmh < 5) { CHECK(m == 1); CHECK(c > 0.97); CHECK(d.fatale() == nullptr); }
      }
      CHECK(c < 0.91);
      if (l != sopra) CHECK(m < 1);
    }
}

TEST_CASE("conta dove stanno i pezzi: ogni auto ha il suo punto debole") {
  const auto s = [](const char* id, Lato l, double kmh, Pezzo p) { return schianto(di(id), l, kmh).salute(p); };
  CHECK(s("LANC", davanti, 35, Pezzo::raffreddamento) < 0.3);            // radiatore dietro la griglia
  CHECK(s("COUN", davanti, 35, Pezzo::raffreddamento) == 1);             // i suoi stanno dietro i finestrini
  CHECK(s("COUN", fianco, 40, Pezzo::raffreddamento) < 0.8);
  CHECK(s("LANC", fianco, 40, Pezzo::raffreddamento) == 1);
  CHECK(s("PC04", dietro, 48, Pezzo::motore) < 0.6);                     // motore a sbalzo
  CHECK(s("PC04", davanti, 48, Pezzo::motore) == 1);
  CHECK(s("AUDI", davanti, 48, Pezzo::motore) < 0.6);
  CHECK(s("AUDI", dietro, 48, Pezzo::motore) == 1);
  CHECK(s("FGTO", dietro, 40, Pezzo::scarico) < 0.5);
  // l'acciaio si piega e resta lì, la vetroresina si rompe e se ne va
  CHECK(schianto(di("LANC"), fianco, 50).staccato(Pezzo::porta_s) == false);
  CHECK(schianto(di("VETT"), davanti, 50).staccato(Pezzo::cofano));
  // fra due auto cede di più la più tenera
  CHECK(Danni(di("LM02")).rigidezza({0, 0.6, 0}, {0, 0, 1}) > 1.8 * Danni(di("COUN")).rigidezza({0, 0.5, 0}, {0, 0, 1}));
}

TEST_CASE("un'auto intatta corre identica al bit con i danni accesi e spenti" VUOLE_IL_1990) {
  const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, "DEFAULT"));
  const Percorso via = Percorso::traccia(p);
  Regole senza;
  senza.severita = Severita::spenti;
  Gara a(p, via, di("LM02")), b(p, via, di("LM02"), senza);
  Pilota pa(via, di("LM02")), pb(via, di("LM02"));
  int uguali = 0;                                    // la LM002 perché è alta: le altre, a 130 all'ora, graffiano il fondo già sulla prima rampa
  while (a.auto_.danni.intatta() && a.fase != Fase::arrivo && uguali < 480 * 90) { a.passo(pa.guida(a.auto_, a.indice)); b.passo(pb.guida(b.auto_, b.indice)); ++uguali; if (a.auto_.danni.intatta() && a.impronta() != b.impronta()) break; }
  CHECK(uguali > 480 * 25);
  if (a.auto_.danni.intatta()) CHECK(a.impronta() == b.impronta());
}

TEST_CASE("ogni guasto si sente nella guida") {
  const Scheda& s = di("ANSX");
  const auto corri = [&](Veicolo v, const Comandi& c, double secondi) { for (int i = 0; i < secondi * 480; ++i) v.passo(c, strada()); return v; };
  const auto rotta = [&](double kmh, Pezzo p, double h) { Veicolo v = lanciata(s, kmh); v.danni.rompi(p, h); return v; };
  const Comandi avanti{1, 0, 0, false, 0}, frena{0, 1, 0, false, 0}, niente{};
  const Veicolo sana = corri(lanciata(s, 90), avanti, 4);
  CHECK(corri(rotta(90, Pezzo::motore, 0.4), avanti, 4).kmh() < sana.kmh() - 8);
  CHECK(corri(rotta(90, Pezzo::trasmissione, 0), avanti, 4).kmh() < 92);                       // il motore gira a vuoto
  CHECK(corri(rotta(90, Pezzo::gomma_as, 0), niente, 3).pos.x < QUI - 0.3);                         // la gomma a terra tira dalla sua parte
  CHECK(corri(rotta(90, Pezzo::gomma_ad, 0), niente, 3).pos.x > QUI + 0.3);
  CHECK(std::fabs(corri(lanciata(s, 90), niente, 3).pos.x - QUI) < 0.05);
  const auto spazio = [&](Veicolo v) { const double z = v.pos.z; for (int i = 0; i < 480 * 12 && v.velocita() > 0.5; ++i) v.passo(frena, strada()); return v.pos.z - z; };
  Veicolo senza_freni = lanciata(s, 90);
  senza_freni.danni.rompi(Pezzo::freno_as, 0.1); senza_freni.danni.rompi(Pezzo::freno_ad, 0.1);
  CHECK(spazio(senza_freni) > spazio(lanciata(s, 90)) * 1.25);
  Veicolo cambio = rotta(40, Pezzo::cambio, 0.5);                                               // la terza non entra più
  bool terza = false;
  for (int i = 0; i < 480 * 14; ++i) { cambio.passo(avanti, strada()); terza = terza || cambio.marcia == 3; }
  CHECK(!terza); CHECK(cambio.marcia >= 4);
}

TEST_CASE("chi perde acqua, olio o benzina prima o poi si ferma") {
  const Scheda& s = di("LANC");
  Uso u;
  u.potenza = 0.6 * s.potenza_massima(); u.giri = 0.8 * s.mot.limitatore; u.gas = 1; u.velocita = 40;
  const auto dura = [&](Danni d, double limite) { double t = 0; while (t < limite && !d.fatale()) { d.passo(u, PASSO); t += PASSO; } return t; };
  Danni sana(s);
  for (int i = 0; i < 480 * 240; ++i) sana.passo(u, PASSO);
  CHECK(sana.acqua() < 104); CHECK(sana.salute(Pezzo::motore) == 1);                           // quattro minuti a manetta: niente
  Danni acqua(s); acqua.rompi(Pezzo::raffreddamento, 0);
  const double ta = dura(acqua, 900);
  CHECK(ta > 20); CHECK(ta < 400);
  Danni olio(s); olio.rompi(Pezzo::lubrificazione, 0);
  CHECK(dura(olio, 900) < 300);
  Danni benzina(s); benzina.rompi(Pezzo::serbatoio, 0.1);
  Danni b = benzina;
  CHECK(dura(b, 900) < 300);
}

TEST_CASE("l'officina rimette in moto la meccanica, ma la carrozzeria resta com'è") {
  Danni nuova(di("ANSX"));
  CHECK(nuova.ripara() == 0);
  for (const auto& s : garage()) {
    INFO(s.id);
    Danni d = schianto(s, angolo, 45);
    d.rompi(Pezzo::motore, 0); d.rompi(Pezzo::gomma_pd, 0); d.rompi(Pezzo::sterzo, 0);
    CHECK(d.fatale() != nullptr);
    const Danni prima = d;
    const double t = d.ripara();
    CHECK(t > 0.5); CHECK(t <= 8);
    CHECK(d.fatale() == nullptr); CHECK(d.salute(Pezzo::motore) >= 0.8); CHECK(d.pressione(3) == 1); CHECK(d.effetti().coppia > 0.8);
    for (const Pezzo p : {Pezzo::muso, Pezzo::cofano, Pezzo::porta_d, Pezzo::tetto}) CHECK(d.salute(p) == prima.salute(p));
    CHECK(d.schiaccia(Zona::ant_d) == prima.schiaccia(Zona::ant_d));
  }
}

TEST_CASE("in gara: il motore rotto ferma la corsa, la rimessa la fa ripartire e si paga" VUOLE_IL_1990) {
  const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, "DEFAULT"));
  const Percorso via = Percorso::traccia(p);
  Gara g(p, via, di("VETT"));
  Pilota pil(via, di("VETT"));
  for (int i = 0; i < 480 * 8; ++i) g.passo(pil.guida(g.auto_, g.indice));
  REQUIRE(g.fase == Fase::corsa);
  g.auto_.danni.rompi(Pezzo::motore, 0);
  g.passo({});
  CHECK(g.fase == Fase::incidente); CHECK(g.causa == "motore rotto");
  const double prima = g.tempo;
  g.rimetti();
  CHECK(g.fase == Fase::corsa); CHECK(g.riparazione > 1); CHECK(g.tempo == doctest::Approx(prima + 5 + g.riparazione));
  g.ricomincia();
  CHECK(g.auto_.danni.intatta()); CHECK(g.auto_.danni.salute(Pezzo::motore) == 1); CHECK(g.officina == 0);
}

TEST_CASE("i quattro livelli: spenti, solo a vista, ridotti, reali") {
  const Scheda& s = di("AUDI");
  CHECK(schianto(s, davanti, 45, Severita::spenti).intatta());
  const Danni vista = schianto(s, davanti, 45, Severita::vista), ridotti = schianto(s, davanti, 45, Severita::ridotti), reali = schianto(s, davanti, 45);
  CHECK(vista.carrozzeria() < 0.95); CHECK(vista.meccanica() == 1); CHECK(vista.effetti().coppia == 1); CHECK(vista.effetti().cx == 1);
  CHECK(ridotti.meccanica() < 1); CHECK(ridotti.meccanica() > reali.meccanica());
}

TEST_CASE("due auto che si toccano si ammaccano tutte e due, e la stessa gara dà gli stessi danni") {
  const auto gara = [] {
    Veicolo a(di("LM02")), b(di("COUN"));
    a.posa({QUI, 0, 1000}, Quat{}); b.posa({QUI, 0, 1005}, Quat{});
    const Vec3 n{0, 0, -1};
    a.colpisci({0, 0, 2.3}, n * 6000, 9000, 0); b.colpisci({0, 0, -2.0}, n * -6000, 21000, 0);
    for (int i = 0; i < 480; ++i) { a.passo({}, strada()); b.passo({}, strada()); }
    Impronta h; a.impronta(h); b.impronta(h);
    return std::tuple{h.valore(), a.danni.carrozzeria(), b.danni.carrozzeria(), a.danni.schiaccia(Zona::ant_c), b.danni.schiaccia(Zona::post_c)};
  };
  const auto [h, a, b, ca, cb] = gara();
  CHECK(a < 1); CHECK(b < 1); CHECK(cb > ca);
  CHECK(std::get<0>(gara()) == h);
}

TEST_CASE("la carrozzeria disegnata si piega dove è stata colpita, e ciò che si stacca diventa un oggetto") {
  for (const auto& s : garage()) {
    INFO(s.id);
    grafica::Carrozzeria c(s, std::string(STUNTS_DATI) + "/forme/" + s.id + ".txt", {}, true);
    std::vector<grafica::Istanza> prima, dopo;
    c.ferma({}, Quat{}, prima);
    Danni d(s);
    CHECK(!c.ammacca(d));                          // intatta: non si tocca niente
    d = schianto(s, davanti, 6);
    c.ammacca(d);
    d.urto({0, 0.45 * s.dim.altezza, 0}, {0, 0, 1}, 0.5 * s.massa.totale * 180, 13, 3000);
    d.passo({}, PASSO);
    CHECK(c.ammacca(d)); CHECK(!c.ammacca(d));
    c.ferma({}, Quat{}, dopo, 0, false, true);
    REQUIRE(dopo[0].m != prima[0].m);
    // a metà auto il muso disegnato rientra quanto dice la fisica; gli angoli, più lontani dal colpo, restano più avanti
    const auto muso = [](const grafica::Modello& m, float da, float a) { float z = -9; for (const auto& t : m.t) if (t.foglio < 4) for (const auto i : {t.a, t.b, t.c}) if (std::fabs(m.v[i].x) >= da && std::fabs(m.v[i].x) <= a) z = std::max(z, m.v[i].z); return z; };
    const double dentro = muso(*prima[0].m, 0, 0.12f) - muso(*dopo[0].m, 0, 0.12f), angoli = muso(*prima[0].m, 0.6f, 0.9f) - muso(*dopo[0].m, 0.6f, 0.9f), dice = d.schiaccia(Zona::ant_c);
    INFO("disegno " << dentro << " angoli " << angoli << " fisica " << dice << " angoli " << d.schiaccia(Zona::ant_s));
    CHECK(dentro > 0.6 * dice); CHECK(dentro < 1.5 * dice + 0.12); CHECK(dice > 0.15);
    CHECK(angoli < dentro);
    bool buoni = true;
    for (const auto& v : dopo[0].m->v) buoni = buoni && std::isfinite(v.x + v.y + v.z + v.nx + v.ny + v.nz) && std::fabs(v.x) < 1.6 && std::fabs(v.z) < 3.4 && v.y > -0.4 && v.y < 2.4;
    CHECK(buoni);
    if (d.staccato(Pezzo::muso)) CHECK(!c.volati().empty());
  }
}

TEST_CASE("i guasti si sentono: un'auto sana suona come prima, una rotta no") {
  const Scheda& s = di("COUN");
  Veicolo v = lanciata(s, 80);
  for (int i = 0; i < 480; ++i) v.passo({0.7, 0, 0, false, 0}, strada());
  const Suoni sana = Suoni::da(v, false);
  CHECK(sana.perde_colpi + sana.scarico_aperto + sana.batte + sana.vapore + sana.floscia + sana.schianto + sana.vetro == 0);
  v.danni.rompi(Pezzo::motore, 0.3); v.danni.rompi(Pezzo::scarico, 0); v.danni.rompi(Pezzo::raffreddamento, 0.3); v.danni.rompi(Pezzo::gomma_ps, 0); v.danni.rompi(Pezzo::lunotto, 0);
  const Suoni guasta = Suoni::da(v, false);
  CHECK(guasta.perde_colpi > 0.3); CHECK(guasta.scarico_aperto > 0.9); CHECK(guasta.batte > 0.2); CHECK(guasta.vapore > 0.3); CHECK(guasta.floscia > 0.9); CHECK(guasta.vetro == 1);
  Sintesi a(s), b(s);
  std::vector<float> x(48000), y(48000);
  a.riempi(x.data(), 48000, sana); b.riempi(y.data(), 48000, guasta);
  double diverso = 0, massimo = 0;
  for (size_t i = 0; i < x.size(); ++i) { diverso += std::fabs(x[i] - y[i]); massimo = std::max({massimo, std::fabs(static_cast<double>(y[i]))}); REQUIRE(std::isfinite(y[i])); }
  CHECK(diverso / 48000 > 0.02); CHECK(massimo <= 0.81);
}

TEST_CASE("il perché di un incidente si legge: ogni causa ha tutte le sue lettere nel carattere dei titoli") {
  const auto titolo = grafica::Carattere::carica(std::string(STUNTS_DATI) + "/caratteri/stampino24.fnt");
  const auto disegno = [&](const std::string& q) { grafica::Tela t; titolo.disegna(t, 10, 10, q, 15); std::vector<std::uint8_t> v; for (int y = 0; y < 50; ++y) for (int x = 0; x < 60; ++x) v.push_back(t.riga(y)[x]); return v; };
  const auto ignoto = disegno("?");
  for (const char* causa : {"urto violento", "auto capovolta", "finita in acqua", "scorciatoia", "incidente", "motore rotto", "senza benzina", "impianto elettrico fuori uso", "cambio rotto", "semiasse spezzato", "sterzo rotto", "sospensione spezzata"})
    for (const char* c = causa; *c; ++c) if (*c != ' ') { INFO(causa << ": " << *c); CHECK(disegno(std::string(1, *c)) != ignoto); }
}

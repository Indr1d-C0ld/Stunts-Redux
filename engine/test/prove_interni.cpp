// Gli abitacoli: undici posti di guida diversi, spie vere, viste di lato, e i file scritti male che dicono dove
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

#include "doctest.h"
#include "grafica/abitacolo.hpp"
#include "grafica/corredo.hpp"

using namespace nucleo;
using namespace grafica;
namespace fs = std::filesystem;

namespace {
const std::string DATI = STUNTS_DATI;
const char* const AUTO[] = {"COUN", "PC04", "ANSX", "FGTO", "VETT", "AUDI", "LANC", "LM02", "JAGU", "P962", "PMIN"};
const Caratteri& lettere() { static const Caratteri c = Caratteri::carica(Strati{DATI}); return c; }
Scheda scheda(const std::string& id) { return leggi_scheda(DATI + "/auto/" + id + ".toml"); }
std::string testo(const std::string& f) { std::ifstream i(f, std::ios::binary); std::ostringstream o; o << i.rdbuf(); return o.str(); }
Letture normali() { Letture l; l.giri = 4000; l.kmh = 120; l.acqua = 86; l.olio_t = 94; l.olio_p = 4; l.benzina = 0.7; l.marcia = l.marcia_prima = 3; return l; }
int diversi(const Tela& a, const Tela& b, int y0 = 0, int y1 = ALTO) { int n = 0; for (int y = y0; y < y1; ++y) for (int x = 0; x < LARGO; ++x) n += a.leggi(x, y) != b.leggi(x, y); return n; }
}  // namespace

TEST_CASE("interni: undici plance tutte diverse, e la strada si vede bene da ognuna") {
  std::map<std::string, Tela> viste;
  for (const std::string id : AUTO) {
    CAPTURE(id);
    const std::string f = testo(DATI + "/cruscotti/" + id + ".txt");
    CHECK(f.find("\ninterno ") != std::string::npos); CHECK(f.find("\nspia ") != std::string::npos); CHECK(f.find("\nmozzo ") != std::string::npos);
    const Abitacolo a(scheda(id), DATI + "/cruscotti/" + id + ".txt", lettere());
    CHECK(a.bordo() >= 340); CHECK(a.bordo() <= 390);
    int libera = 0; for (int y = 60; y < 340; ++y) for (int x = 0; x < LARGO; ++x) libera += a.maschera()[y * LARGO + x] == 0;
    CHECK(libera > 280 * LARGO * 60 / 100);
    int davanti = 0; for (int y = 60; y < 340; ++y) for (int x = 300; x < 660; ++x) davanti += a.maschera()[y * LARGO + x] != 0;
    CHECK(davanti == 0);                           // niente fra chi guida e la strada
    Tela t; t.pulisci(tinta(CIELO, 8)); a.disegna(t, normali()); viste.emplace(id, t);
  }
  for (auto i = viste.begin(); i != viste.end(); ++i) for (auto j = std::next(i); j != viste.end(); ++j) { CAPTURE(i->first); CAPTURE(j->first); CHECK(diversi(i->second, j->second, 400) > 140 * LARGO / 3); }
}

TEST_CASE("interni: le curve ammorbidiscono gli angoli senza uscire dalla forma") {
  const Plancia::Punti q = {{100, 100}, {300, 100}, {300, 300}, {100, 300}};
  CHECK(Plancia::curva(q, 0, true) == q);
  double prima = 1e9;
  for (const double k : {0.2, 0.6, 1.0}) {
    const auto r = Plancia::curva(q, k, true);
    double area = 0; for (size_t i = 0; i < r.size(); ++i) { const auto &a = r[i], &b = r[(i + 1) % r.size()]; area += (a.first * b.second - b.first * a.second) / 2; CHECK(a.first >= 100); CHECK(a.first <= 300); CHECK(a.second >= 100); CHECK(a.second <= 300); }
    CHECK(area < prima); CHECK(area > 200 * 200 * 0.8); prima = area;
  }
  const auto l = Plancia::curva({{0, 0}, {50, 50}, {100, 0}}, 1, false); CHECK(l.front() == std::pair{0.0, 0.0}); CHECK(l.back() == std::pair{100.0, 0.0});      // una linea aperta parte e arriva dov'era
  CHECK(Plancia::curva({{-30, -30}, {990, -30}, {990, 600}, {-30, 600}}, 1, true).size() == 4);      // fuori quadro niente da smussare
  // le avvolgenti più morbide delle squadrate
  const auto morbido = [](const char* id) { return Abitacolo(scheda(id), DATI + "/cruscotti/" + id + ".txt", lettere()).fianco().morbido; };
  for (const char* a : {"ANSX", "VETT", "PC04"}) for (const char* b : {"COUN", "AUDI", "LANC", "LM02"}) CHECK(morbido(a) > morbido(b) + 0.3);
}

TEST_CASE("interni: i colori scelti nella personalizzazione arrivano a plancia, portiere e sedili") {
  for (const std::string id : AUTO) {
    CAPTURE(id);
    const std::string f = DATI + "/cruscotti/" + id + ".txt";
    const auto con = [&](const char* w) { return Abitacolo(vestita(scheda(id), veste_da_parole(w)), f, lettere()); };
    const Fianco serie = con("").fianco(), sedili = con("sedili=rosso").fianco(), dentro = con("interno=bianco").fianco();
    CHECK(sedili.inserto == colore_fisso("rosso")->tono.rampa); CHECK(sedili.materia == serie.materia);
    CHECK(dentro.materia == colore_fisso("bianco")->tono.rampa); CHECK(dentro.inserto == serie.inserto);
  }
}

TEST_CASE("interni: le spie si accendono quando serve, l'orologio segna l'ora") {
  const auto cambia = [](const char* id, auto q) {
    const Abitacolo a(scheda(id), DATI + "/cruscotti/" + id + ".txt", lettere());
    Tela x, y; Letture l = normali(); a.disegna(x, l); q(l); a.disegna(y, l); return diversi(x, y);
  };
  CHECK(cambia("PC04", [](Letture&) {}) == 0);
  // ogni spia di ogni auto: si accende, e a volante dritto le mani non la coprono
  const std::map<std::string, void (*)(Letture&)> quando = {
    {"olio", [](Letture& l) { l.olio_p = 0.2; }}, {"acqua", [](Letture& l) { l.acqua = 125; }}, {"batteria", [](Letture& l) { l.volt = 11; }}, {"freno", [](Letture& l) { l.freno_mano = true; }}, {"abs", [](Letture& l) { l.abs = true; }},
    {"slitta", [](Letture& l) { l.slitta = true; }}, {"riserva", [](Letture& l) { l.benzina = 0.05; }}, {"turbo", [](Letture& l) { l.turbo = 0.6; }}, {"cambiata", [](Letture& l) { l.giri = 1e5; }}, {"fari", nullptr}};
  for (const std::string id : AUTO) {
    const Abitacolo a(scheda(id), DATI + "/cruscotti/" + id + ".txt", lettere());
    std::istringstream righe(testo(DATI + "/cruscotti/" + id + ".txt")); int quante = 0;
    for (std::string r; std::getline(righe, r);) {
      if (r.rfind("spia ", 0) != 0) continue;
      std::istringstream i(r); std::string w, che; int x, y; i >> w >> che >> x >> y; ++quante;
      CAPTURE(id); CAPTURE(che); REQUIRE(quando.count(che));
      Tela spenta, accesa; Letture l = normali(); l.turbo = 0; a.disegna(spenta, l); if (quando.at(che)) quando.at(che)(l); a.disegna(accesa, l, quando.at(che) ? 1.0f : 0.5f);
      int n = 0; for (int yy = y - 2; yy <= y + 2; ++yy) for (int xx = x - 4; xx <= x + 4; ++xx) n += spenta.leggi(xx, yy) != accesa.leggi(xx, yy);
      CHECK(n >= 38);
    }
    CHECK(quante >= 2);
  }
  CHECK(cambia("COUN", [](Letture& l) { l.ora = 21.5; }) > 10);
  CHECK(cambia("LM02", [](Letture& l) { l.ora = 21.5; }) > 10);
}

TEST_CASE("interni: letture assurde e testa girata da ogni parte non rompono niente") {
  Tela t;
  for (const std::string id : AUTO) {
    CAPTURE(id);
    const Scheda s = scheda(id); const Abitacolo a(s, DATI + "/cruscotti/" + id + ".txt", lettere());
    for (const double k : {-1e6, 0.0, 1e6}) { Letture l; l.giri = l.kmh = l.turbo = l.acqua = l.olio_t = l.olio_p = l.benzina = l.volt = l.testa = l.ora = k; l.volante = k / 1e5; l.marcia = 99; a.disegna(t, l, k < 0 ? 0.0f : 1.0f); }
    Tela sin, des;
    a.fianco().disegna(sin, {-0.36, 1.1, 0}, -1.3); a.fianco().disegna(des, {-0.36, 1.1, 0}, 1.3);
    CHECK(diversi(sin, des) > 50000);
    for (double g = -3.1; g < 3.1; g += 0.31) a.fianco().disegna(t, {-0.36, 1.1, 0}, g);
  }
}

TEST_CASE("interni: chi scrive male un cruscotto sa quale riga e perché") {
  const fs::path f = fs::temp_directory_path() / ("interni_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".txt");
  const std::string buono = testo(DATI + "/cruscotti/COUN.txt");
  const Scheda s = scheda("COUN");
  const auto prova = [&](const std::string& riga) { { std::ofstream o(f); o << "# prima riga\n" << riga << "\n" << buono; } try { const Abitacolo a(s, f.string(), lettere()); } catch (const std::exception& e) { return std::string(e.what()); } return std::string(); };
  CHECK(prova("vite 10 10").empty());
  for (const char* r : {"solido marmo GRIGIO 4 4 0 0 400 100 400 100 500", "solido pelle GRIGIO 99 4 0 0 400 100 400 100 500", "solido pelle VIOLA 4 4 0 0 400 100 400 100 500", "spia marziani 100 100 ROSSO", "clima vapore 10 400",
                        "autoradio giradischi 10 400", "interno pelle pelle marmo GRIGIO 3 LEGNO 9 quadri", "interno pelle pelle pelle GRIGIO 3 LEGNO 9 divano", "interno pelle", "portiera finestra", "strumenti quadrati", "curve 3", "curve tante", "cambio volante GRIGIO 3", "comandoignoto 1"}) {
    CAPTURE(r); const std::string e = prova(r); CAPTURE(e); CHECK(e.find("2") != std::string::npos); CHECK(e.size() > 8);
  }
  fs::remove(f);
}

TEST_CASE("interni: quanto costa disegnarli" * doctest::may_fail()) {
  Tela t; double peggio = 0, lati = 0;
  for (const std::string id : AUTO) {
    const Abitacolo a(scheda(id), DATI + "/cruscotti/" + id + ".txt", lettere()); Letture l = normali();
    a.fianco().disegna(t, {-0.36, 1.1, 0}, 1.3);
    auto o = std::chrono::steady_clock::now(); for (int i = 0; i < 20; ++i) { l.volante = i * 0.02; a.disegna(t, l); } peggio = std::max(peggio, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - o).count() / 20);
    o = std::chrono::steady_clock::now(); for (int i = 0; i < 20; ++i) a.fianco().disegna(t, {-0.36, 1.1, 0}, 1.1 + i * 0.02); lati = std::max(lati, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - o).count() / 20);
  }
  MESSAGE("la plancia più cara " << peggio << " ms, la vista di lato più cara " << lati << " ms");
  CHECK(peggio < 25); CHECK(lati < 25);
}

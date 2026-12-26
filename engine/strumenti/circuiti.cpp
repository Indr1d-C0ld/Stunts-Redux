// Il costruttore delle piste corte della scuola: data/scuola/piste. Serve solo a rifarle.
//   circuiti CARTELLA
// Ogni circuito è un anello percorso in senso orario: il lato a ovest va verso nord e ha il traguardo in basso, poi la figura da imparare.
// Qui si dice che cosa c'è su ogni lato, cella per cella; gli angoli e l'arredo vengono da soli.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "nucleo/bozza.hpp"
#include "nucleo/percorso.hpp"

using namespace nucleo;

namespace {
struct Pezzo { int lato, dove, mattone; };         // lato: 0 ovest, 1 nord, 2 est, 3 sud; dove: celle dall'angolo da cui ci si entra; mattone: nel catalogo del cantiere
struct Circuito { const char *nome, *titolo; int scenario, w, h, fondo; bool larghe; std::vector<Pezzo> pezzi; std::vector<Cella> giro; unsigned seme; double alberi; int paraboliche = 0; };
enum { SLALOM = 2, CHICANE_D = 11, CHICANE_S = 12, RAMPA = 13, CHIOCCIOLA_D = 21, GIRO = 23, VITE = 24, IMBOCCO = 25, TUBO = 26, OSTRUITO = 27, GALLERIA = 28 };
constexpr int GIU = 100;                           // la stessa cosa vista dall'altra parte: una rampa che scende, un imbocco da cui si esce

const std::vector<Circuito>& circuiti() {
  static const std::vector<Circuito> C = {
      {"OVALE", "L'ovale", 4, 6, 12, 0, true, {}, {}, 11, 0.5},
      {"RETTIFILO", "Il rettifilo", 3, 5, 24, 0, true, {}, {}, 12, 0.6},
      {"ANGOLI", "Gli angoli", 3, 0, 0, 0, false, {}, {{10, 8}, {10, 15}, {13, 15}, {13, 12}, {16, 12}, {16, 15}, {19, 15}, {19, 8}, {15, 8}, {15, 10}, {13, 10}, {13, 8}, {10, 8}}, 13, 0.7},
      {"BIRILLI", "I birilli", 4, 5, 15, 0, true, {{0, 4, SLALOM}, {0, 6, SLALOM}, {0, 8, SLALOM}, {0, 10, SLALOM}, {2, 4, SLALOM}, {2, 7, SLALOM}, {2, 10, SLALOM}}, {}, 14, 0.5},
      {"TRAMPOLINO", "Il trampolino", 0, 5, 14, 0, true, {{0, 6, RAMPA}, {0, 7, -1}, {0, 8, RAMPA + GIU}}, {}, 15, 0.4},
      {"DUE_SALTI", "Due salti", 0, 5, 19, 0, true, {{0, 5, RAMPA}, {0, 6, -1}, {0, 7, RAMPA + GIU}, {0, 11, RAMPA}, {0, 12, -1}, {0, 13, RAMPA + GIU}}, {}, 16, 0.4},
      {"VOLO_LUNGO", "Il volo lungo", 0, 5, 22, 0, true, {{0, 12, RAMPA}, {0, 13, -1}, {0, 14, -1}, {0, 15, RAMPA + GIU}}, {}, 17, 0.4},
      {"ANELLO", "L'anello", 4, 5, 15, 0, true, {{0, 8, GIRO}}, {}, 18, 0.5},
      {"VITE", "La vite", 1, 5, 17, 0, true, {{0, 9, VITE}}, {}, 19, 0.6},
      {"TUBO", "Il tubo", 0, 5, 16, 0, true, {{0, 5, IMBOCCO}, {0, 6, TUBO}, {0, 7, OSTRUITO}, {0, 8, TUBO}, {0, 9, OSTRUITO}, {0, 10, TUBO}, {0, 11, IMBOCCO + GIU}}, {}, 20, 0.4},
      {"CATINO", "Il catino", 3, 9, 14, 0, true, {}, {}, 21, 0.6, 4},
      {"PIAZZALE", "Il piazzale", 1, 5, 9, 0, true, {}, {}, 22, 0.6},
      {"STERRATO", "Lo sterrato", 4, 0, 0, 1, true, {}, {{8, 8}, {8, 17}, {13, 17}, {13, 13}, {18, 13}, {18, 8}, {8, 8}}, 23, 0.6},
      {"LAGO_GELATO", "Il lago gelato", 2, 0, 0, 2, true, {}, {{8, 8}, {8, 17}, {13, 17}, {13, 13}, {18, 13}, {18, 8}, {8, 8}}, 24, 0.6},
      {"PASSEGGIATA", "La passeggiata", 1, 0, 0, 0, true, {}, {{8, 7}, {8, 19}, {14, 19}, {14, 14}, {19, 14}, {19, 7}, {8, 7}}, 25, 0.7},
      {"ESAME", "L'esame", 4, 7, 27, 0, true, {{0, 6, RAMPA}, {0, 7, -1}, {0, 8, RAMPA + GIU}, {0, 16, GIRO}, {2, 9, VITE}, {2, 14, SLALOM}, {2, 16, SLALOM}, {2, 18, SLALOM}}, {}, 26, 0.5},
  };
  return C;
}
}  // namespace

int main(int n, char** a) try {
  if (n < 2) { std::puts("circuiti CARTELLA"); return 2; }
  std::filesystem::create_directories(a[1]);
  Ritaglio parabolica;
  { std::ifstream i(std::string(STUNTS_DATI) + "/stampi/07_parabolica.txt"); std::ostringstream o; o << i.rdbuf(); if (!Ritaglio::leggi(o.str(), parabolica)) throw std::runtime_error("manca lo stampo della parabolica"); }
  int guasti = 0;
  for (const auto& c : circuiti()) {
    Bozza b;
    b.scenario = c.scenario;
    const int x0 = (LATO - c.w) / 2, z0 = (LATO - c.h) / 2, x1 = x0 + c.w - 1, z1 = z0 + c.h - 1;
    const std::vector<Cella> capi = c.giro.empty() ? std::vector<Cella>{{x0, z0}, {x0, z1}, {x1, z1}, {x1, z0}, {x0, z0}} : c.giro;
    std::vector<Cella> via{capi.front()};
    for (size_t i = 1; i < capi.size(); ++i) while (!(via.back() == capi[i])) { Cella q = via.back(); q.x += (capi[i].x > q.x) - (capi[i].x < q.x); q.z += (capi[i].z > q.z) - (capi[i].z < q.z); via.push_back(q); }
    std::string perche;
    int male = b.strada(via, c.fondo, c.larghe);
    const Cella via_ = {capi[0].x, capi[0].z + (c.paraboliche ? 5 : c.larghe ? 2 : 1)};
    male += !b.posa(Posa{1, 0, c.fondo}.codice(), via_.x, via_.z, &perche);
    for (int k = 0; k < c.paraboliche; ++k) { male += b.incolla(parabolica, k == 0 || k == 3 ? x0 : x1 - 3, k == 0 || k == 1 ? z1 - 3 : z0); parabolica.gira(); }
    for (const auto& p : c.pezzi) {
      const int x = p.lato == 0 ? x0 : p.lato == 2 ? x1 : p.lato == 1 ? x0 + p.dove : x1 - p.dove, z = p.lato == 0 ? z0 + p.dove : p.lato == 2 ? z1 - p.dove : p.lato == 1 ? z1 : z0;
      if (p.mattone < 0) { b.togli(x, z); continue; }
      const bool giu = p.mattone >= GIU;
      if (!b.posa(Posa{p.mattone % GIU, (p.lato + (giu ? 2 : 0)) & 3, 0}.codice(), x, z, &perche)) { ++male; std::printf("  %s: %d,%d: %s\n", c.nome, x, z, perche.c_str()); }
    }
    b.arreda(c.seme, c.alberi);
    b.titolo = c.titolo; b.autore = "Stunts Redux";
    for (const auto& g : b.guai()) { std::printf("  %s: %d,%d grado %d: %s\n", c.nome, g.dove.x, g.dove.z, g.grado, g.testo.c_str()); male += g.grado > 1; }
    const auto d = b.trk();
    const Percorso v = Percorso::traccia(Pista::costruisci(d, c.nome));
    { std::ofstream f(std::string(a[1]) + "/" + c.nome + ".TRK", std::ios::binary); f.write(reinterpret_cast<const char*>(d.data()), static_cast<std::streamsize>(d.size())); }
    { std::ofstream f(std::string(a[1]) + "/" + c.nome + ".txt", std::ios::binary); f << b.scheda(); }
    std::printf("%-12s %s %.0f m, salti %zu, guai %d %s\n", c.nome, v.chiuso ? "chiusa" : "APERTA", v.lunghezza, v.salti.size(), male, v.difetto.c_str());
    guasti += male || !v.chiuso;
  }
  return guasti ? 1 : 0;
} catch (const std::exception& e) { std::fprintf(stderr, "circuiti: %s\n", e.what()); return 1; }

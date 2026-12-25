// Il costruttore delle piste del gioco: data/piste. Serve solo a rifarle.
//   piste CARTELLA [CHIAVE]
// Per ogni scheda qui sotto prova molti semi: parte dal generatore del cantiere, innesta gli stampi sui rettilinei, arreda, e tiene la
// pista che somiglia di più a ciò che la scheda chiede e che le undici auto finiscono con tutti e sei gli avversari senza farsi rimettere in strada.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "nucleo/bozza.hpp"
#include "nucleo/campionato.hpp"
#include "nucleo/percorso.hpp"
#include "nucleo/strati.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
enum Cosa { SALTI, GIRI, VITI, TUBI, GALLERIE, SLALOM, PARABOLICHE, STRETTE, CHIOCCIOLE, VIADOTTI, TERRA, GHIACCIO, CURVE_ALTE, QUANTE };
constexpr double LIBERO = -1;
struct Voglia { double km_da, km_a; std::map<int, double> cose; };             // quante di ognuna; ciò che non è scritto dovrebbe mancare, o quasi
struct Scheda_ { const char *chiave, *titolo, *note; int scenario; Ricetta r; std::vector<const char*> stampi; int innesti; Voglia v; double alberi; };

const std::vector<Scheda_>& schede() {
  static const std::vector<Scheda_> S = {
      {"PRIMO_GIRO", "Primo giro", "Curve larghe e rettilinei: per conoscere l'auto prima di chiederle qualcosa.", 4, {1, 0, 0, 1, 0}, {}, 0, {1.6, 3.2, {}}, 0.5},
      {"LUNGOMARE", "Lungomare", "Palme, un ponte e un salto che perdona.", 1, {1, 1, 1, 2, 0}, {"03_ponte"}, 2, {3.0, 5.5, {{SALTI, 1}, {VIADOTTI, 3}, {GALLERIE, LIBERO}}}, 0.6},
      {"CENTRO_STORICO", "Centro storico", "Curve strette, gallerie e slalom fra i palazzi. Qui i cavalli servono a poco.", 3, {1, 1, 1, 0, 0}, {"12_gallerie", "10_slalom"}, 3, {3.0, 6.0, {{GALLERIE, 5}, {SLALOM, 3}, {STRETTE, 8}, {SALTI, LIBERO}}}, 0.8},
      {"STRADA_BIANCA", "Strada bianca", "Terra battuta fra i campi: si guida di gas, e la coda va dove vuole lei.", 4, {1, 1, 0, 2, 2}, {}, 0, {3.0, 6.0, {{TERRA, 24}, {GHIACCIO, 0}}}, 0.6},
      {"CANYON", "Il canyon", "Quattro salti fra le rocce rosse, e ognuno chiede una velocità diversa.", 0, {1, 1, 1, 2, 0}, {"01_salto", "02_doppio_salto"}, 2, {3.5, 6.5, {{SALTI, 4}, {VIADOTTI, LIBERO}}}, 0.4},
      {"PASSO_DEL_LUPO", "Passo del Lupo", "Abeti ai lati e ghiaccio sotto le ruote. Frenare prima non è un consiglio, è l'unico modo.", 2, {1, 1, 0, 2, 2}, {}, 0, {3.0, 6.0, {{GHIACCIO, 10}, {TERRA, LIBERO}}}, 0.7},
      {"TRE_CORONE", "Tre corone", "Tre giri della morte. Il primo spaventa, il terzo stanca.", 4, {1, 1, 2, 1, 0}, {"04_giro_della_morte"}, 3, {3.5, 7.0, {{GIRI, 3}, {SALTI, LIBERO}}}, 0.5},
      {"CAVATAPPI", "Cavatappi", "Due avvitamenti e una chiocciola: per un momento il cielo sta sotto.", 1, {1, 1, 1, 2, 0}, {"05_avvitamento", "11_chiocciola"}, 3, {3.5, 7.0, {{VITI, 2}, {CHIOCCIOLE, 1}, {SALTI, LIBERO}, {VIADOTTI, LIBERO}}}, 0.5},
      {"ACQUEDOTTO", "L'acquedotto", "Tubi in fila; in qualcuno c'è un blocco, e si passa sulla parete.", 0, {1, 1, 1, 1, 0}, {"06_tubo"}, 3, {3.5, 7.0, {{TUBI, 9}, {SALTI, LIBERO}}}, 0.4},
      {"ANELLO_VELOCE", "Anello veloce", "Paraboliche e rettilinei lunghi: qui si scopre dove finisce il contagiri.", 3, {1, 1, 1, 0, 0}, {}, 0, {4.0, 8.0, {{PARABOLICHE, 4}, {SALTI, LIBERO}, {GALLERIE, LIBERO}, {SLALOM, 0}}}, 0.7},
      {"PONTI_DI_NEVE", "Ponti di neve", "Viadotti sopra le valli, chiocciole per salirci. Guardare giù non aiuta.", 2, {1, 1, 1, 2, 0}, {"03_ponte", "11_chiocciola"}, 4, {3.5, 7.0, {{VIADOTTI, 7}, {CHIOCCIOLE, 2}, {SALTI, LIBERO}}}, 0.7},
      {"LUNA_PARK", "Luna park", "Un po' di tutto, una cosa dietro l'altra, prima di avere il tempo di pensarci.", 1, {1, 1, 3, 1, 0}, {"04_giro_della_morte", "05_avvitamento", "06_tubo", "02_doppio_salto"}, 4, {4.5, 8.0, {{SALTI, 3}, {GIRI, 1}, {VITI, 1}, {TUBI, 4}, {GALLERIE, LIBERO}, {VIADOTTI, LIBERO}, {SLALOM, LIBERO}}}, 0.5},
      {"GRAN_CORNICHE", "Gran Corniche", "Lunga e varia: gallerie, viadotti e due salti fra i palazzi. Una gara vera.", 3, {1, 2, 1, 1, 0}, {"03_ponte", "12_gallerie"}, 3, {7.0, 13.0, {{SALTI, 2}, {GALLERIE, 5}, {VIADOTTI, 5}, {PARABOLICHE, 3}, {SLALOM, LIBERO}}}, 0.6},
      {"PISTA_DEI_CARRI", "Pista dei carri", "Terra, sabbia e dossi, lontano da tutto. La strada più lunga per tornare a casa.", 0, {1, 2, 2, 2, 2}, {"01_salto"}, 2, {7.0, 13.0, {{TERRA, 25}, {SALTI, 3}, {TUBI, LIBERO}, {GIRI, LIBERO}, {VIADOTTI, LIBERO}, {GALLERIE, LIBERO}}}, 0.4},
      {"CRESTA_BIANCA", "Cresta bianca", "Quasi otto chilometri d'alta montagna: quattro salti, un giro della morte e poche occasioni per tirare il fiato.", 2, {1, 2, 2, 2, 1}, {"02_doppio_salto", "11_chiocciola"}, 3, {7.0, 13.0, {{GHIACCIO, LIBERO}, {TERRA, LIBERO}, {SALTI, 4}, {CHIOCCIOLE, 1}, {GIRI, 1}, {TUBI, LIBERO}, {VIADOTTI, LIBERO}, {GALLERIE, LIBERO}}}, 0.7},
      {"GRAN_TEATRO", "Gran teatro", "Tutte le acrobazie che sappiamo costruire, in una pista sola. Applausi a chi arriva.", 4, {1, 2, 3, 2, 0}, {"04_giro_della_morte", "05_avvitamento", "06_tubo", "02_doppio_salto", "11_chiocciola"}, 6, {7.5, 14.0, {{SALTI, 5}, {GIRI, 3}, {VITI, 2}, {TUBI, 6}, {CHIOCCIOLE, 1}, {PARABOLICHE, 3}, {GALLERIE, LIBERO}, {VIADOTTI, LIBERO}, {SLALOM, LIBERO}}}, 0.5},
  };
  return S;
}

// i salti si contano sul percorso, il resto pezzo per pezzo
std::array<double, QUANTE> conta(const Bozza& b, const Percorso& v) {
  std::array<double, QUANTE> n{};
  n[SALTI] = static_cast<double>(v.salti.size());
  for (const auto c : b.celle) {
    const Posa p = posa_di(c);
    if (p.mattone < 0) continue;
    if (p.mattone <= 6 && p.fondo == 1) ++n[TERRA];
    if (p.mattone <= 6 && p.fondo == 2) ++n[GHIACCIO];
    switch (p.mattone) {
      case 2: ++n[SLALOM]; break;
      case 5: ++n[STRETTE]; break;
      case 7: ++n[PARABOLICHE]; break;
      case 16: case 17: case 18: case 19: ++n[VIADOTTI]; break;
      case 20: ++n[CURVE_ALTE]; break;
      case 21: case 22: ++n[CHIOCCIOLE]; break;
      case 23: ++n[GIRI]; break;
      case 24: ++n[VITI]; break;
      case 26: case 27: ++n[TUBI]; break;
      case 28: ++n[GALLERIE]; break;
      default: break;
    }
  }
  return n;
}
double lontana(const Scheda_& s, const std::array<double, QUANTE>& n, double km) {      // 0: proprio quello che si voleva
  double d = km < s.v.km_da ? (s.v.km_da - km) * 3 : km > s.v.km_a ? (km - s.v.km_a) * 3 : 0;
  for (int i = 0; i < QUANTE; ++i) {
    const auto q = s.v.cose.find(i);
    if (i == STRETTE && q == s.v.cose.end()) continue;
    if (q == s.v.cose.end()) { if (i == PARABOLICHE) continue; d += n[static_cast<size_t>(i)] * 0.5; continue; }
    if (q->second == LIBERO) continue;
    const double m = n[static_cast<size_t>(i)] - q->second, molto = std::max(1.0, q->second);
    d += m < 0 ? -m / molto * 4 : m / molto * 0.8;
  }
  return d;
}

// uno stampo sopra un rettilineo d'asfalto abbastanza lungo: i pezzi vanno da sud a nord, poi si gira tutto
bool innesta(Bozza& b, Ritaglio r, unsigned& dado) {
  const auto n = [&](unsigned m) { dado = dado * 1664525u + 1013904223u; return static_cast<int>((dado >> 12) % m); };
  if (n(2)) r.specchia();
  for (int g = n(4); g > 0; --g) r.gira();
  std::vector<Cella> posti;
  const bool largo = std::min(r.w, r.h) > 1;       // chiocciole e parenti sporgono di lato: quelle celle devono essere vuote
  for (int z = 0; z + r.h <= LATO; ++z) for (int x = 0; x + r.w <= LATO; ++x) {
    int dritte = 0; bool va = true;
    for (int j = 0; j < r.h && va; ++j) for (int i = 0; i < r.w && va; ++i) {
      const auto c = b.cella(x + i, z + j);
      if (b.terreno(x + i, z + j)) va = false;
      else if (c == (r.h > r.w ? 4 : 5)) ++dritte;
      else if (c || !largo) va = false;
    }
    if (va && dritte == std::max(r.w, r.h)) posti.push_back({x, z});
  }
  if (posti.empty()) return false;
  const Cella q = posti[static_cast<size_t>(n(static_cast<unsigned>(posti.size())))];
  b.segna();
  if (b.incolla(r, q.x, q.z) || !b.guai().empty()) { b.annulla(); return false; }
  return true;
}

struct Candidata { Bozza b; double d = 1e9; unsigned seme = 0; };
template <class F> void in_parallelo(size_t n, F f) {
  std::atomic<size_t> k{0};
  std::vector<std::thread> t;
  for (unsigned i = 0; i < std::clamp(std::thread::hardware_concurrency(), 1u, 10u); ++i) t.emplace_back([&] { for (size_t q; (q = k++) < n;) f(q); });
  for (auto& q : t) q.join();
}
}  // namespace

int main(int n, char** a) try {
  if (n < 2) { std::puts("piste CARTELLA [CHIAVE]"); return 2; }
  const Strati dati{std::string(STUNTS_DATI)};
  const auto garage = leggi_garage(dati);
  const auto sei = leggi_piloti(dati);
  std::map<std::string, Ritaglio> stampi;
  for (const auto& f : fs::directory_iterator(std::string(STUNTS_DATI) + "/stampi")) {
    std::ifstream i(f.path(), std::ios::binary); std::ostringstream o; o << i.rdbuf();
    Ritaglio r; if (Ritaglio::leggi(o.str(), r)) stampi[f.path().stem().string()] = r;
  }
  fs::create_directories(a[1]);
  for (size_t quale = 0; quale < schede().size(); ++quale) {
    const Scheda_& s = schede()[quale];
    if (n > 2 && std::string(a[2]) != s.chiave) continue;
    std::vector<Candidata> tutte;
    std::mutex m;
    in_parallelo(2500, [&](size_t k) {
      Ricetta r = s.r; r.seme = static_cast<unsigned>(quale * 100003 + k + 1);
      Candidata c; c.seme = r.seme;
      if (!c.b.genera(r)) return;
      c.b.scenario = s.scenario;
      unsigned dado = r.seme * 2654435761u;
      for (int g = 0, fatti = 0; g < s.innesti * 5 && fatti < s.innesti; ++g) fatti += innesta(c.b, stampi.at(s.stampi[static_cast<size_t>(g) % s.stampi.size()]), dado);
      const Pista p = Pista::costruisci(c.b.trk(), s.chiave);
      const Percorso v = Percorso::traccia(p);
      if (!v.chiuso || !v.difetto.empty()) return;
      c.d = lontana(s, conta(c.b, v), v.lunghezza / 1000);
      const std::lock_guard l(m); tutte.push_back(std::move(c));
    });
    std::sort(tutte.begin(), tutte.end(), [](const Candidata& x, const Candidata& y) { return x.d != y.d ? x.d < y.d : x.seme < y.seme; });
    bool fatta = false;
    Candidata meno; int meno_guai = 1 << 20;
    for (size_t k = 0; k < std::min<size_t>(tutte.size(), 30) && !fatta; ++k) {
      Candidata& c = tutte[k];
      c.b.arreda(c.seme, s.alberi);
      const Pista p = Pista::costruisci(c.b.trk(), s.chiave);
      const Percorso v = Percorso::traccia(p);
      std::vector<Solitaria> e(garage.size() * sei.size());
      std::atomic<int> guai{0};
      in_parallelo(e.size(), [&](size_t i) { if (guai > std::min(meno_guai, 12)) { guai += 5; return; } e[i] = corre(p, v, garage[i / sei.size()], sei[i % sei.size()], 1, {}); guai += e[i].arrivata ? e[i].rimesse : 20; });
      if (guai < meno_guai) { meno = c; meno_guai = guai; }
      fatta = guai == 0;
      std::fflush(stdout);
    }
    if (meno_guai >= 1 << 20) { std::printf("%-16s NIENTE\n", s.chiave); continue; }
    Bozza& b = meno.b;
    b.titolo = s.titolo; b.autore = "Stunts Redux"; b.note = s.note;
    const Percorso v = Percorso::traccia(Pista::costruisci(b.trk(), s.chiave));
    const auto q = conta(b, v);
    const auto d = b.trk();
    { std::ofstream f(std::string(a[1]) + "/" + s.chiave + ".TRK", std::ios::binary); f.write(reinterpret_cast<const char*>(d.data()), static_cast<std::streamsize>(d.size())); }
    { std::ofstream f(std::string(a[1]) + "/" + s.chiave + ".txt", std::ios::binary); f << b.scheda(); }
    std::printf("%-16s seme %-8u lontana %.2f rimesse %-3d km %.1f | salti %.0f giri %.0f viti %.0f tubi %.0f gallerie %.0f slalom %.0f parab %.0f strette %.0f chiocc %.0f viad %.0f terra %.0f ghiaccio %.0f\n", s.chiave, meno.seme, meno.d, meno_guai, v.lunghezza / 1000, q[0], q[1], q[2], q[3], q[4], q[5], q[6], q[7], q[8], q[9], q[10], q[11]);
    std::fflush(stdout);
  }
  return 0;
} catch (const std::exception& e) { std::fprintf(stderr, "piste: %s\n", e.what()); return 1; }

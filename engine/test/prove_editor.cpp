#include <doctest.h>

#include "originali.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <set>

#include "nucleo/bozza.hpp"
#include "nucleo/percorso.hpp"

using namespace nucleo;

namespace {
std::vector<std::uint8_t> byte_di(const std::string& f) { std::ifstream i(f, std::ios::binary); return {std::istreambuf_iterator<char>(i), {}}; }
struct Punto { double x, y, z, vx, vz; };
std::vector<Punto> capi(std::uint8_t c) { std::vector<Punto> v; const int f = Pista::ingombro(c); const double ox = (f & 2 ? 1 : 0.5) * CELLA, oz = (f & 1 ? 0 : 0.5) * CELLA; for (const auto& b : bocche(c, 0)) v.push_back({b.p.x - ox, b.p.y, b.p.z - oz, b.v.x, b.v.z}); return v; }
bool stessi(const std::vector<Punto>& a, const std::vector<Punto>& b) {
  if (a.size() != b.size()) return false;
  return std::all_of(a.begin(), a.end(), [&](const Punto& p) { return std::any_of(b.begin(), b.end(), [&](const Punto& q) { return std::fabs(p.x - q.x) + std::fabs(p.y - q.y) + std::fabs(p.z - q.z) < 0.5 && std::fabs(p.vx - q.vx) + std::fabs(p.vz - q.vz) < 0.1; }); });
}
std::vector<Cella> rettangolo(int x0, int z0, int x1, int z1) {
  std::vector<Cella> v;
  for (int z = z0; z < z1; ++z) v.push_back({x0, z});
  for (int x = x0; x < x1; ++x) v.push_back({x, z1});
  for (int z = z1; z > z0; --z) v.push_back({x1, z});
  for (int x = x1; x > x0; --x) v.push_back({x, z0});
  v.push_back({x0, z0});
  return v;
}
Percorso percorso(const Bozza& b) { const Pista p = Pista::costruisci(b.trk(), "PROVA"); return Percorso::traccia(p); }
}  // namespace

TEST_CASE("editor: il catalogo conosce ogni pezzo una volta sola, lo gira e lo specchia come fa la geometria") {
  std::set<int> visti;
  for (const auto& m : mattoni()) for (const auto& f : m.codici) { std::set<int> qui; for (const auto c : f) if (c) qui.insert(c); for (const int c : qui) CHECK_MESSAGE(visti.insert(c).second, m.nome << " " << c); }
  for (const auto& f : Pista::elenco(STUNTS_PISTE)) for (const auto c : Bozza::da_trk(byte_di(f)).celle) if (c && c < 0xFD) CHECK_MESSAGE(visti.count(c), f << " usa " << static_cast<int>(c));
  for (const int c0 : visti) {
    const auto c = static_cast<std::uint8_t>(c0);
    const auto& nome_ = mattoni()[static_cast<size_t>(posa_di(c).mattone)].nome;
    CHECK(posa_di(c).codice() == c);
    CHECK(girato(girato(c, 1), 3) == c); CHECK(specchiato(specchiato(c)) == c);
    auto g = capi(c), s = capi(c);
    for (auto& p : g) p = {p.z, p.y, -p.x, p.vz, -p.vx};
    for (auto& p : s) p = {-p.x, p.y, p.z, -p.vx, p.vz};
    CHECK_MESSAGE(stessi(g, capi(girato(c, 1))), nome_ << " girato, " << std::hex << c0);
    CHECK_MESSAGE(stessi(s, capi(specchiato(c))), nome_ << " specchiato, " << std::hex << c0);
  }
}

TEST_CASE("editor: le piste originali si aprono e si salvano byte per byte, anche passando per il codice da condividere") {
  for (const auto& f : Pista::elenco(STUNTS_PISTE)) {
    const auto d = byte_di(f);
    Bozza b = Bozza::da_trk(d), c;
    CHECK_MESSAGE(b.trk() == d, f);
    b.titolo = "Più in là, perché no"; b.autore = "Prova";
    const std::string k = b.codice();
    CHECK_MESSAGE(k.size() < 1500, f << " " << k.size());
    std::string a_capo;                            // come lo spezzerebbe un messaggio
    for (size_t i = 0; i < k.size(); i += 70) a_capo += k.substr(i, 70) + "\n";
    REQUIRE_MESSAGE(Bozza::da_codice("guarda che pista: \n" + a_capo + "\nciao!", c), f);
    CHECK(c.trk() == d); CHECK(c.titolo == b.titolo); CHECK(c.firma() == b.firma());
    std::string rotto = k; rotto[k.size() / 2] = rotto[k.size() / 2] == 'A' ? 'B' : 'A';
    CHECK_FALSE(Bozza::da_codice(rotto, c));
    int gravi = 0; for (const auto& g : b.guai()) gravi += g.grado == 2;
    CHECK_MESSAGE(gravi == 0, f);
  }
  Bozza b, c;
  CHECK_FALSE(Bozza::da_codice("STUNTS1.", c)); CHECK_FALSE(Bozza::da_codice("", c)); CHECK_FALSE(Bozza::da_codice("STUNTS1.AAAA", c));
  b.titolo = "Titolo"; b.autore = "Io"; b.note = "prima\nseconda"; b.tempo_autore = 61.5; b.auto_autore = "COUN";
  c.leggi_scheda(b.scheda());
  CHECK(c.titolo == "Titolo"); CHECK(c.note == b.note); CHECK(c.tempo_autore == doctest::Approx(61.5)); CHECK(c.auto_autore == "COUN");
}

TEST_CASE("editor: la penna traccia una strada che si percorre") {
  for (const bool larghe : {false, true}) for (int fondo = 0; fondo < 3; ++fondo) {
    Bozza b;
    b.segna();
    CHECK(b.strada(rettangolo(4, 5, 14, 12), fondo, larghe) == 0);
    CHECK(b.quanti(0x04, 0x21) == (larghe ? 34 - 12 + 4 : 34));
    std::string perche;
    CHECK(b.posa(0x01, 4, 8, &perche));
    CHECK(b.guai().empty());
    const Percorso p = percorso(b);
    CHECK_MESSAGE(p.chiuso, p.difetto);
    CHECK(b.annulla()); CHECK(b.quanti(1, 255) == 0); CHECK(b.ripeti()); CHECK(b.quanti(1, 255) > 20);
  }
  Bozza b;                                         // un otto: dove si taglia nasce un incrocio
  std::vector<Cella> v = rettangolo(3, 3, 9, 9);
  v.pop_back();
  CHECK(b.strada({{3, 3}, {4, 3}, {5, 3}, {6, 3}, {7, 3}, {8, 3}, {8, 4}, {8, 5}, {8, 6}, {8, 7}, {8, 8}, {8, 9}, {7, 9}, {6, 9}, {5, 9}, {5, 8}, {5, 7}, {5, 6}, {5, 5}, {5, 4}}, 0, false) == 0);
  Bozza w;                                         // sull'acqua si passa con un ponte
  for (int z = 0; z < 6; ++z) w.acqua(10, 4 + z, 1, true);
  CHECK(w.terreno(10, 6) == 1);
  CHECK(w.strada(rettangolo(5, 5, 15, 12), 0, true) == 0);
  CHECK(w.posa(0x01, 5, 8)); CHECK(w.cella(10, 5) == 0x23);
  CHECK(w.guai().empty()); CHECK(percorso(w).chiuso);
}

TEST_CASE("editor: un incrocio fatto con la penna si percorre dritto") {
  Bozza b;
  CHECK(b.strada({{10, 4}, {10, 5}, {10, 6}, {10, 7}, {10, 8}, {10, 9}, {10, 10}, {10, 11}, {11, 11}, {12, 11}, {13, 11}, {14, 11}, {14, 10}, {14, 9}, {14, 8}, {13, 8}, {12, 8}, {11, 8}, {10, 8}, {9, 8}, {8, 8}, {7, 8}, {6, 8}, {6, 7}, {6, 6}, {6, 5}, {6, 4}, {6, 3}, {7, 3}, {8, 3}, {9, 3}, {10, 3}, {10, 4}}, 0, true) == 0);
  CHECK(b.cella(10, 8) == 0x4A);
  CHECK(b.posa(0x01, 10, 6)); CHECK(b.guai().empty());
  const Percorso p = percorso(b);
  CHECK_MESSAGE(p.chiuso, p.difetto); CHECK(p.lunghezza > 1500);
}

TEST_CASE("editor: colline e laghi combaciano sempre coi vicini, e tolgono solo i pezzi che non reggono più") {
  std::uint32_t s = 7;
  const auto r = [&](int k) { s = s * 1664525u + 1013904223u; return static_cast<int>((s >> 16) % static_cast<unsigned>(k)); };
  Bozza b;
  static constexpr int A[19] = {0, 0, 0, 0, 0, 0, 15, 12, 9, 3, 6, 8, 1, 2, 4, 13, 11, 7, 14};
  for (int i = 0; i < 400; ++i) {
    const int x = r(30), z = r(30), g = 1 + r(3);
    if (const int cosa = r(5); cosa < 2) b.colle(x, z, g, true); else if (cosa == 2) b.colle(x, z, g, false); else if (cosa == 3) b.acqua(x, z, g, true); else b.spiana(x, z, g);
    bool bene = true;
    for (int j = 0; j < LATO && bene; ++j) for (int k = 0; k < LATO; ++k) {
      const int m = A[b.terreno(k, j)];
      if (k + 1 < LATO) { const int e = A[b.terreno(k + 1, j)]; bene &= ((m >> 1) & 1) == (e & 1) && ((m >> 2) & 1) == ((e >> 3) & 1); }
      if (j + 1 < LATO) { const int n = A[b.terreno(k, j + 1)]; bene &= ((m >> 3) & 1) == (n & 1) && ((m >> 2) & 1) == ((n >> 1) & 1); }
    }
    REQUIRE_MESSAGE(bene, "dopo " << i << " pennellate");
  }
  Bozza c;
  c.strada(rettangolo(4, 4, 20, 10), 0, false);
  CHECK(c.colle(25, 25, 3, true) == 0);
  CHECK(c.quanti(1, 0x21) == 44);
  CHECK(c.colle(12, 4, 1, true) == 0);             // sotto la strada, presa dritta: sale e riscende
  CHECK(c.colle(16, 5, 1, true) == 3);             // accanto: pendio di traverso e due spigoli, e lì non regge
  std::string perche;
  Bozza d; d.colle(10, 10, 3, true);
  CHECK(d.terreno(10, 10) == 6); CHECK(d.terreno(10, 8) == 7);
  CHECK(d.puo(0x04, 10, 8)); CHECK_FALSE(d.puo(0x05, 10, 8, &perche)); CHECK(!perche.empty());
  CHECK_FALSE(d.puo(0x0A, 28, 0)); CHECK_FALSE(d.puo(0x0A, 29, 5));
  d.acqua(3, 3, 1, true); CHECK(d.puo(0xAB, 3, 3)); CHECK(d.puo(0x22, 3, 3)); CHECK_FALSE(d.puo(0x04, 3, 3));
}

TEST_CASE("editor: ritagli girati, specchiati, scritti e riletti" VUOLE_IL_1990) {
  for (const auto& f : Pista::elenco(STUNTS_PISTE)) {
    const Bozza b = Bozza::da_trk(byte_di(f));
    Ritaglio r = b.copia(0, 0, LATO - 1, LATO - 1, true);
    const std::string prima = r.testo();
    for (int i = 0; i < 4; ++i) r.gira();
    CHECK(r.testo() == prima);
    r.specchia(); r.specchia();
    CHECK(r.testo() == prima);
    Ritaglio q;
    REQUIRE(Ritaglio::leggi(prima, q)); CHECK(q.testo() == prima);
  }
  // una pista girata di un quarto resta la stessa pista
  Bozza b = Bozza::da_trk(byte_di(Pista::trova(STUNTS_PISTE, "DEFAULT")));
  const double lungo = percorso(b).lunghezza;
  Ritaglio r = b.copia(0, 0, 29, 29, true);
  r.gira();
  Bozza g; CHECK(g.incolla(r, 0, 0) == 0);
  const Percorso p = percorso(g);
  CHECK_MESSAGE(p.chiuso, p.difetto); CHECK(p.lunghezza == doctest::Approx(lungo).epsilon(0.01));
  r.specchia(); Bozza h; CHECK(h.incolla(r, 0, 0) == 0); CHECK(percorso(h).chiuso);
  Ritaglio cattivo;
  CHECK_FALSE(Ritaglio::leggi("misure 2 2\npezzo 0a 0 0\n", cattivo)); CHECK_FALSE(Ritaglio::leggi("misure 99 2\npezzo 04 0 0\n", cattivo)); CHECK_FALSE(Ritaglio::leggi("", cattivo));
}

TEST_CASE("editor: la pista a caso è sempre chiusa e senza strappi") {
  int fatte = 0, corte = 0;
  for (unsigned s = 1; s <= 24; ++s) {
    Bozza b;
    b.scenario = static_cast<int>(s % 5);
    const Ricetta r{s, static_cast<int>(s % 3), static_cast<int>(s % 4), static_cast<int>(s / 2 % 3), static_cast<int>(s / 3 % 3)};
    REQUIRE_MESSAGE(b.genera(r), "seme " << s);
    CHECK(b.guai().empty());
    b.arreda(s, 0.6); CHECK(b.guai().empty());
    const Percorso p = percorso(b);
    CHECK_MESSAGE(p.chiuso, "seme " << s << ": " << p.difetto);
    ++fatte; corte += p.lunghezza < 1000;
    Bozza uguale; uguale.scenario = b.scenario; REQUIRE(uguale.genera(r)); uguale.arreda(s, 0.6); CHECK(uguale.firma() == b.firma());
  }
  CHECK(fatte == 24); CHECK(corte <= 4);
}

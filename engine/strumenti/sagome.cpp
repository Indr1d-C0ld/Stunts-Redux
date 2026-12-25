// Le miniature delle auto per le icone: il modello vero, fotografato grande su due sfondi uguali, ritagliato e ridotto.
//   sagome CARTELLA [ID[,ID...]]     scrive <ID>_lato.bmp, <ID>_muso.bmp e <ID>_coda.bmp, a 256 colori; il primo è trasparente
// Si usano solo le nove rampe uguali in ogni scenario, così un'icona sta bene dappertutto.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "grafica/carrozzeria.hpp"
#include "grafica/scena.hpp"
#include "grafica/tavolozza.hpp"
#include "nucleo/percorso.hpp"
#include "nucleo/scheda.hpp"

using namespace grafica;
using namespace nucleo;

namespace {
void scrivi_bmp(const std::string& file, int w, int h, const std::vector<std::uint8_t>& p, const std::array<std::uint32_t, 256>& rgb) {
  const int riga = (w + 3) / 4 * 4;
  std::string s = "BM";
  const auto u32 = [&](std::uint32_t v) { for (int i = 0; i < 4; ++i) s += static_cast<char>(v >> (8 * i) & 255); };
  const auto u16 = [&](unsigned v) { s += static_cast<char>(v & 255); s += static_cast<char>(v >> 8 & 255); };
  u32(static_cast<std::uint32_t>(54 + 1024 + riga * h)); u32(0); u32(54 + 1024);
  u32(40); u32(static_cast<std::uint32_t>(w)); u32(static_cast<std::uint32_t>(h)); u16(1); u16(8); u32(0); u32(static_cast<std::uint32_t>(riga * h)); u32(2835); u32(2835); u32(256); u32(0);
  for (const auto c : rgb) u32(c);
  for (int y = h - 1; y >= 0; --y) { for (int x = 0; x < w; ++x) s += static_cast<char>(p[static_cast<size_t>(y * w + x)]); s.append(static_cast<size_t>(riga - w), '\0'); }
  std::ofstream(file, std::ios::binary).write(s.data(), static_cast<std::streamsize>(s.size()));
}
struct C { double r = 0, g = 0, b = 0; };
std::uint8_t vicino(const Tavolozza& t, C c) {
  std::uint8_t k = 1; double meglio = 1e18;
  for (const Rampa r : {GRIGIO, ROSSO, ARANCIO, BLU, VERDE, LEGNO, CEMENTO, VETRO, ROSA}) for (int l = 0; l < 16; ++l) {
    const auto i = tinta(r, l);
    if (i == 0) continue;
    const double R = t.rgb[i] >> 16 & 255, G = t.rgb[i] >> 8 & 255, B = t.rgb[i] & 255, m = (R + c.r) / 2;
    const double d = (2 + m / 256) * (R - c.r) * (R - c.r) + 4 * (G - c.g) * (G - c.g) + (2 + (255 - m) / 256) * (B - c.b) * (B - c.b);
    if (d < meglio) { meglio = d; k = i; }
  }
  return k;
}
}  // namespace

int main(int argc, char** argv) try {
  if (argc < 2) { std::printf("sagome CARTELLA [ID[,ID...]]\n"); return 1; }
  const std::string dove = argv[1], quali = argc > 2 ? argv[2] : "";
  const Strati dati(STUNTS_DATI);
  const Pista pista = Pista::costruisci(std::vector<std::uint8_t>(1802, 0), "vetrina");
  const Percorso via;
  for (const auto& s : leggi_garage(dati)) {
    if (!quali.empty() && quali.find(s.id) == std::string::npos) continue;
    const Tavolozza tav = Tavolozza::crea(0, s.colore);
    Scena scena(pista, via, tav);
    scena.vetri_pieni();
    const Carrozzeria a(s, dati.file("forme/" + s.corpo + ".txt"), Livrea{}, false, Corredo::di(dati, s.corpo));
    const Vec3 posto{LATO * CELLA / 2, 0, LATO * CELLA / 2};
    struct Vista_ { const char* nome; double giro, alto, sterzo; int largo; };
    for (const Vista_& v : {Vista_{"lato", -PI / 2, 0.75, 0.0, 88}, {"muso", -PI / 2 + 0.95, 1.9, 0.30, 80}, {"coda", -PI / 2 - 0.95, 1.9, 0.0, 80}}) {
      std::vector<Istanza> is;
      a.ferma(posto, Quat{}, is, v.sterzo);
      Camera c;
      const double d = 17;
      c.campo = s.dim.lunghezza * 1.25 / d * 180 / PI * 0.86;
      c.pos = posto + Vec3{std::sin(v.giro) * d, v.alto, std::cos(v.giro) * d};
      c.q = Quat::guarda(posto + Vec3{0, 0.55, 0} - c.pos, {0, 1, 0});
      auto vuota = std::make_unique<Tela>(), piena = std::make_unique<Tela>();
      scena.disegna(*vuota, c, 0, {}, {});
      scena.disegna(*piena, c, 0, is, {});
      int x0 = LARGO, y0 = ALTO, x1 = -1, y1 = -1;
      std::vector<std::uint8_t> su(static_cast<size_t>(LARGO) * ALTO, 0);
      for (int y = 0; y < ALTO; ++y) for (int x = 0; x < LARGO; ++x) if (vuota->leggi(x, y) != piena->leggi(x, y)) { su[static_cast<size_t>(y * LARGO + x)] = 1; x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
      if (x1 < 0) continue;
      // per caso un pixel dell'auto può avere lo stesso colore dello sfondo: i buchi piccoli si chiudono
      for (int g = 0; g < 2; ++g) { auto q = su; for (int y = 1; y + 1 < ALTO; ++y) for (int x = 1; x + 1 < LARGO; ++x) { const auto i = static_cast<size_t>(y * LARGO + x); if (!su[i] && su[i - 1] + su[i + 1] + su[i - LARGO] + su[i + LARGO] >= 3) q[i] = 1; } su = q; }
      const double k = static_cast<double>(x1 - x0 + 1) / v.largo;
      const int w = v.largo, h = static_cast<int>(std::ceil((y1 - y0 + 1) / k));
      std::vector<std::uint8_t> p(static_cast<size_t>(w * h), 0);
      for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) {
        C m; double pieni = 0, tutti = 0;
        for (int y = static_cast<int>(y0 + j * k); y < static_cast<int>(y0 + (j + 1) * k); ++y) for (int x = static_cast<int>(x0 + i * k); x < static_cast<int>(x0 + (i + 1) * k); ++x) {
          ++tutti;
          if (y >= ALTO || x >= LARGO || !su[static_cast<size_t>(y * LARGO + x)]) continue;
          const auto q = tav.rgb[piena->leggi(x, y)];
          m.r += q >> 16 & 255; m.g += q >> 8 & 255; m.b += q & 255; ++pieni;
        }
        if (pieni < tutti * 0.5 || pieni <= 0) continue;
        // riducendo si perde contrasto: se ne rimette un po'
        const auto vivo = [&](double x) { return std::clamp((x / pieni - 118) * 1.18 + 124, 0.0, 255.0); };
        p[static_cast<size_t>(j * w + i)] = vicino(tav, {vivo(m.r), vivo(m.g), vivo(m.b)});
      }
      auto rgb = tav.rgb;
      scrivi_bmp(dove + "/" + s.id + "_" + v.nome + ".bmp", w, h, p, rgb);
      std::printf("%s_%s %dx%d\n", s.id.c_str(), v.nome, w, h);
    }
  }
  return 0;
} catch (const std::exception& e) { std::fprintf(stderr, "errore: %s\n", e.what()); return 1; }

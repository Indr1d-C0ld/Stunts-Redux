#pragma once
// La tela: 960 x 540 pixel, un byte per pixel, indice nella tavolozza. Tutto il gioco si disegna qui.
#include <cstdint>
#include <utility>
#include <vector>

namespace grafica {

inline constexpr int LARGO = 960, ALTO = 540;

// matrice di Bayer 8x8, valori 0..63
inline constexpr std::uint8_t BAYER[64] = {0, 32, 8, 40, 2, 34, 10, 42, 48, 16, 56, 24, 50, 18, 58, 26, 12, 44, 4, 36, 14, 46, 6, 38, 60, 28, 52, 20, 62, 30, 54, 22,
                                           3, 35, 11, 43, 1, 33, 9, 41, 51, 19, 59, 27, 49, 17, 57, 25, 15, 47, 7, 39, 13, 45, 5, 37, 63, 31, 55, 23, 61, 29, 53, 21};
inline float retino(int x, int y) { return (static_cast<float>(BAYER[((y & 7) << 3) | (x & 7)]) + 0.5f) / 64.0f; }   // 0..1

class Tela {
 public:
  Tela() : p_(static_cast<size_t>(LARGO) * ALTO, 0) {}
  std::uint8_t* riga(int y) { return p_.data() + static_cast<size_t>(y) * LARGO; }
  const std::uint8_t* riga(int y) const { return p_.data() + static_cast<size_t>(y) * LARGO; }
  std::uint8_t* dati() { return p_.data(); }
  const std::uint8_t* dati() const { return p_.data(); }
  void pixel(int x, int y, std::uint8_t c) { if (x >= 0 && y >= 0 && x < LARGO && y < ALTO) riga(y)[x] = c; }
  std::uint8_t leggi(int x, int y) const { return x >= 0 && y >= 0 && x < LARGO && y < ALTO ? riga(y)[x] : std::uint8_t{0}; }
  void pulisci(std::uint8_t c);
  void rettangolo(int x, int y, int w, int h, std::uint8_t c);
  void cornice(int x, int y, int w, int h, std::uint8_t c);
  void linea(double x0, double y0, double x1, double y1, std::uint8_t c, int spessore = 1);
  void disco(double cx, double cy, double r, std::uint8_t c);
  void anello(double cx, double cy, double r0, double r1, std::uint8_t c, double da = 0, double a = 6.2832);   // angoli orari da nord
  void poligono(const std::vector<std::pair<double, double>>& p, std::uint8_t c);
  // sfumatura retinata fra due livelli della stessa rampa (prima cifra: rampa * 16)
  void sfuma(int x, int y, int w, int h, std::uint8_t rampa, double l0, double l1, bool verticale = true);
  void mezzatinta(int x, int y, int w, int h, std::uint8_t c);          // un pixel sì e uno no: velo scuro
 private:
  std::vector<std::uint8_t> p_;
};

// livello di rampa retinato: la retinatura copre poco più di mezzo gradino, così restano campiture pulite
inline std::uint8_t tono(std::uint8_t rampa, float livello, int x, int y) {
  const float l = livello + 0.5f + (retino(x, y) - 0.5f) * 0.72f;
  const int i = l < 0 ? 0 : l > 15 ? 15 : static_cast<int>(l);
  return static_cast<std::uint8_t>(rampa * 16 + i);
}

}  // namespace grafica

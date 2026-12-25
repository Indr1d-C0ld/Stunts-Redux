#pragma once
// Dove si posa la tela nella finestra, e come se ne ritoccano i colori. Solo conti, senza SDL: si prova da solo.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

#include "grafica/tela.hpp"

struct Quadro {
  enum Modo { proporzione, stirata, intera };      // riempie tenendo il 16:9; riempie tutto; solo multipli interi
  enum Punti { puliti, netti, morbidi };
  float x = 0, y = 0, sx = 1, sy = 1;              // l'angolo in alto a sinistra, e quanto è grande un pixel della tela
  static Quadro disponi(int w, int h, int modo) {
    using grafica::ALTO; using grafica::LARGO;
    Quadro q;
    q.sx = static_cast<float>(std::max(1, w)) / LARGO; q.sy = static_cast<float>(std::max(1, h)) / ALTO;
    if (modo != stirata) q.sx = q.sy = std::min(q.sx, q.sy);
    if (modo == intera && q.sx >= 1) q.sx = q.sy = std::floor(q.sx);
    q.x = (static_cast<float>(w) - LARGO * q.sx) / 2; q.y = (static_cast<float>(h) - ALTO * q.sy) / 2;
    return q;
  }
  void su_tela(float fx, float fy, int& a, int& b) const { a = static_cast<int>(std::floor((fx - x) / sx)); b = static_cast<int>(std::floor((fy - y) / sy)); }
};

struct Ritocco {                                   // 1 dappertutto: i colori come sono
  double luce = 1, contrasto = 1, saturazione = 1, gamma = 1;
  int occhi = 0;                                   // 1 protanopia, 2 deuteranopia, 3 tritanopia: ciò che si confonde si sposta dove si distingue
  bool niente() const { return luce == 1 && contrasto == 1 && saturazione == 1 && gamma == 1 && !occhi; }
  std::uint32_t di(std::uint32_t c) const {
    if (niente()) return c & 0xffffffu;
    std::array<double, 3> v{static_cast<double>(c >> 16 & 255) / 255, static_cast<double>(c >> 8 & 255) / 255, static_cast<double>(c & 255) / 255};
    if (occhi >= 1 && occhi <= 3) {                // come vedrebbe quell'occhio (matrici di Viénot e Brettel, semplificate); la differenza va sugli altri canali
      static constexpr double M[3][9] = {{0.567, 0.433, 0, 0.558, 0.442, 0, 0, 0.242, 0.758}, {0.625, 0.375, 0, 0.7, 0.3, 0, 0, 0.3, 0.7}, {0.95, 0.05, 0, 0, 0.433, 0.567, 0, 0.475, 0.525}};
      const double* m = M[occhi - 1];
      const double r = v[0] - (m[0] * v[0] + m[1] * v[1] + m[2] * v[2]), g = v[1] - (m[3] * v[0] + m[4] * v[1] + m[5] * v[2]), b = v[2] - (m[6] * v[0] + m[7] * v[1] + m[8] * v[2]);
      if (occhi < 3) { v[1] += 0.7 * r + g; v[2] += 0.7 * r + b; } else { v[0] += r + 0.7 * b; v[1] += g + 0.7 * b; }
    }
    const double grigio = 0.299 * v[0] + 0.587 * v[1] + 0.114 * v[2];
    std::uint32_t o = 0;
    for (double x : v) {
      x = grigio + (x - grigio) * saturazione;
      x = (x - 0.5) * contrasto + 0.5;
      x = std::pow(std::clamp(x * luce, 0.0, 1.0), 1 / std::max(0.1, gamma));
      o = o << 8 | static_cast<std::uint32_t>(std::lround(x * 255));
    }
    return o;
  }
};

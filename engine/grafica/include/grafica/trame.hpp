#pragma once
// Trame procedurali con mipmap: ogni texel è una rampa e un livello di luce (in sedicesimi). Più le figurine di alberi, cespugli e pietre.
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

#include "grafica/tavolozza.hpp"
#include "nucleo/maglia.hpp"

namespace grafica {

struct Trama {
  int bit = 0;                                     // lato = 1 << bit
  float densita = 16;                              // texel per metro
  std::vector<std::vector<std::uint16_t>> mip;     // rampa << 8 | livello * 16
  std::uint16_t leggi(float u, float v, float impronta) const {      // impronta: metri coperti da un pixel
    const float f = impronta * densita * 1.35f;
    int l = 0;
    if (f > 1) { std::uint32_t i; std::memcpy(&i, &f, 4); l = static_cast<int>(i >> 23) - 127; if (l > bit) l = bit; }
    const int lato = (1 << bit) >> l, m = lato - 1;
    const float k = densita / static_cast<float>(1 << l);
    const float fu = u * k, fv = v * k;
    const int x = static_cast<int>(fu) - (fu < 0), y = static_cast<int>(fv) - (fv < 0);
    return mip[static_cast<size_t>(l)][static_cast<size_t>((y & m) * lato + (x & m))];
  }
};

struct Figurina {
  int w = 0, h = 0;
  std::vector<std::vector<std::uint8_t>> mip;      // indice di tavolozza, 0 = trasparente
  std::uint8_t leggi(float s, float t, float impronta) const {       // s, t in 0..1 (t = 0 in alto); impronta: texel per pixel
    size_t l = 0;
    while (impronta > 1.4f && l + 1 < mip.size()) { impronta *= 0.5f; ++l; }
    const int ww = w >> l, hh = h >> l;
    const int x = static_cast<int>(s * static_cast<float>(ww)), y = static_cast<int>(t * static_cast<float>(hh));
    if (x < 0 || y < 0 || x >= ww || y >= hh) return 0;
    return mip[l][static_cast<size_t>(y * ww + x)];
  }
};

enum class Fig : std::uint8_t { albero, palma, cactus, cespuglio, sasso, paletto, freccia_sx, freccia_dx, conteggio };
inline constexpr int VARIANTI = 4;

struct Trame {
  std::array<Trama, static_cast<size_t>(nucleo::Mat::conteggio)> mat;
  Trama onde;
  std::array<std::array<Figurina, VARIANTI>, static_cast<size_t>(Fig::conteggio)> fig;
  static Trame crea(int scenario);
  const Trama& di(nucleo::Mat m) const { return mat[static_cast<size_t>(m)]; }
};

// rumore a valori, ripetuto ogni `periodo` celle; 0..1
float rumore(float x, float y, int periodo, std::uint32_t seme);
float frattale(float x, float y, int periodo, std::uint32_t seme, int ottave);
float a_caso(int x, int y, std::uint32_t seme);    // 0..1, un valore per cella

}  // namespace grafica

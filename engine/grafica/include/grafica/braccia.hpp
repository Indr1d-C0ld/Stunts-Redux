#pragma once
// Le braccia di chi guida: un piccolo modello in tre dimensioni (ossa, dita che avvolgono la corona, polso, manica) reso a pixel.
// Ogni pezzo è un fuso con due raggi; dove i pezzi della mano si toccano si fondono, dove due dita si affiancano resta la piega.
// Misure in centimetri, convertite con `scala` pixel per centimetro; z cresce verso chi guida.
#include <cstdint>
#include <vector>

#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"

namespace grafica {

struct Abito {                                     // com'è vestito chi guida questa macchina
  bool corsa = false;                              // tuta e guanti ignifughi; altrimenti guanti di pelle traforati e giacca
  Rampa guanto = GRIGIO, dettaglio = ROSSO, manica = BLU, fascia = CEMENTO;
  double chiaro_guanto = 5, chiaro_dettaglio = 8, chiaro_manica = 6, chiaro_fascia = 12;
};

struct Presa {                                     // dove stanno le mani in questo quadro
  double cx = 480, cy = 612, r = 216, corona = 15;             // il volante, in pixel
  double angolo = 0;                               // rad
  double leva_x = 0, leva_y = 0;                   // il pomo
  double alla_leva = 0;                            // 0 la destra è sul volante, 1 è sul pomo
  double scossa_x = 0, scossa_y = 0;               // pixel: le mani sentono la strada e i colpi
};

class Braccia {
 public:
  static constexpr double scala = 10.6;            // pixel per centimetro all'altezza del volante
  Braccia();
  // profondità di ciò che è già disegnato e può coprire le dita (corona, razze, pomo), in centimetri verso chi guida
  void sgombra();
  void dietro(int x, int y, float z) { fondo_[static_cast<size_t>(y) * LARGO + static_cast<size_t>(x)] = z; }
  void disegna(Tela& t, const Presa& p, const Abito& a, const std::uint8_t* plancia);

 private:
  struct Punto { float z, nx, ny, nz, s; std::uint8_t parte, fuso; };       // ciò che si vede in un pixel: profondità, normale, posto lungo il pezzo
  std::vector<float> fondo_;
  std::vector<Punto> g_;
};

}  // namespace grafica

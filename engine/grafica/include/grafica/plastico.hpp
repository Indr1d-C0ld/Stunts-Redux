#pragma once
// Il plastico: la pista vista dal tavolo di chi la costruisce. La pianta dall'alto con le ombre, le icone dei pezzi e il modellino
// che gira nascono dalla stessa maglia su cui si corre: quello che si vede qui è quello che si guida.
#include <cstdint>
#include <map>
#include <tuple>
#include <vector>

#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "grafica/trame.hpp"
#include "nucleo/bozza.hpp"
#include "nucleo/pista.hpp"

namespace grafica {

struct Lastrina {                                  // un'immagine con colore, quota e luce per pixel
  int w = 0, h = 0;
  std::vector<std::uint16_t> c;                    // rampa << 8 | livello * 16; 0xffff trasparente
  std::vector<float> q, l;                         // m verso chi guarda; luce 0..1
  void misura(int ww, int hh);
};
struct Sguardo { nucleo::Vec3 d, a, v; double k = 1, cx = 0, cy = 0; static Sguardo di(double giro, double alto, double k); };      // assonometria: destra, alto, verso l'occhio

class Plastico {
 public:
  explicit Plastico(int scenario);
  const Tavolozza& tavolozza() const { return tav_; }
  struct Finestra { int x, y, w, h, px, sx, sz; };              // riquadro sulla tela, pixel per cella (8, 16, 32, 64), scorrimento in pixel dall'angolo sud-ovest
  void pianta(Tela& t, const nucleo::Bozza& b, const Finestra& f, bool griglia);
  void fantasma(Tela& t, std::uint8_t codice, int terreno, double base, const Finestra& f, int x, int z, bool buono);   // il pezzo che si sta per posare
  void icona(Tela& t, std::uint8_t codice, int x, int y, int w, int h);                                               // tre quarti, su una zolla
  void mini(Tela& t, const nucleo::Ritaglio& r, int x, int y, int w, int h);                                          // un ritaglio in piccolo, centrato nel riquadro
  void girevole(Tela& t, std::uint8_t codice, int x, int y, int w, int h, double giro, double alto);
  void modellino(Tela& t, const nucleo::Pista& p, unsigned quale, int x, int y, int w, int h, double giro, double alto, double zoom, const nucleo::Vec3& centro);
  static nucleo::Vec3 punto_a_terra(int x, int y, int w, int h, double giro, double alto, double zoom, const nucleo::Vec3& centro);   // dal pixel del riquadro al suolo

 private:
  void stendi(const nucleo::Maglia& m, const Sguardo& s, Lastrina& o, int da, int a, const std::vector<nucleo::Vec3>& v) const;
  void piante(const nucleo::Pista& p, const Sguardo& s, Lastrina& o) const;
  Lastrina dipingi(const nucleo::Pista& p, const Sguardo& s, int w, int h) const;           // al doppio, poi ridotta
  const Lastrina& timbro(std::uint8_t codice, int terreno, int px);
  struct Zolla { std::vector<float> h, l; std::vector<std::uint8_t> acqua; };
  const Zolla& zolla(int terreno, int px);
  Lastrina quadro(std::uint8_t codice, int w, int h, double giro, double alto) const;
  void posa(Tela& t, const Lastrina& o, int x, int y) const;
  Tavolozza tav_;
  Trame trame_;
  std::map<std::tuple<int, int, int>, Lastrina> timbri_;
  std::map<std::pair<int, int>, Zolla> zolle_;
  std::map<std::tuple<int, int, int>, Lastrina> icone_;
  // la pianta già composta: si rifà solo se cambia qualcosa
  std::vector<std::uint8_t> fatta_;
  std::vector<float> macchie_;
  std::uint32_t firma_ = 0; int fw_ = 0, fh_ = 0, fpx_ = 0, fsx_ = 0, fsz_ = 0; bool fg_ = false;
  // quote viste dall'alto, per le ombre del modellino
  static constexpr int PX = 16, LQ = PX * nucleo::LATO;
  std::vector<float> quote_;
  unsigned quale_ = 0;
};

}  // namespace grafica

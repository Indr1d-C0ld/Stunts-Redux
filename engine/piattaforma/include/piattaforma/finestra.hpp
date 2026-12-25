#pragma once
// La finestra SDL3: mostra la tela 960x540 a multipli interi, oppure riempie lo schermo con bordi morbidi solo fra pixel.
#include <cstdint>
#include <string>
#include <vector>

#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"

struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;

class Finestra {
 public:
  explicit Finestra(const std::string& titolo);    // std::runtime_error se SDL non parte
  ~Finestra();
  Finestra(const Finestra&) = delete;
  Finestra& operator=(const Finestra&) = delete;
  void presenta(const grafica::Tela& t, const grafica::Tavolozza& p, double luce = 1);     // luce 0..1 per le dissolvenze
  void schermo_intero(bool si);
  bool intero() const { return intero_; }
  void cambia_nitidezza() { nitida_ = !nitida_; }
  SDL_Window* sdl() const { return finestra_; }
  void su_tela(float fx, float fy, int& x, int& y) const;       // dal punto della finestra al pixel della tela; fuori da essa può uscire dai bordi

 private:
  SDL_Window* finestra_ = nullptr;
  SDL_Renderer* disegno_ = nullptr;
  SDL_Texture *trama_ = nullptr, *doppia_ = nullptr;
  bool nitida_ = true, intero_ = false;
  float x0_ = 0, y0_ = 0, scala_ = 1;               // dove sta la tela, in pixel dello schermo
  std::vector<std::uint32_t> argb_;
};

void salva_bmp(const std::string& file, const grafica::Tela& t, const grafica::Tavolozza& p);

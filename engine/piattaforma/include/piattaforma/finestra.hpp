#pragma once
// La finestra SDL3: porta la tela 960x540 a riempire la finestra o lo schermo, nel modo che chi gioca ha scelto.
#include <cstdint>
#include <string>
#include <vector>

#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "piattaforma/quadro.hpp"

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
  void uscita_da_intero() { intero_ = false; }      // l'ha deciso il gestore delle finestre
  void fotografa(const std::string& file) { foto_ = file; }      // il prossimo quadro, com'è nella finestra: per le prove
  void mostra();                                   // nasce nascosta: compare già della misura giusta
  struct Scelte { int modo = Quadro::proporzione, punti = Quadro::puliti, righe = 0, monitor = 0, misura = 0; bool intero = false, vsync = true; Ritocco colori; bool operator==(const Scelte&) const; };
  void scegli(const Scelte& s);                    // cambia solo ciò che è diverso da prima
  static std::vector<std::string> monitor();       // i nomi degli schermi collegati
  SDL_Window* sdl() const { return finestra_; }
  void su_tela(float fx, float fy, int& x, int& y) const;       // dal punto della finestra al pixel della tela; fuori da essa può uscire dai bordi

 private:
  SDL_Window* finestra_ = nullptr;
  SDL_Renderer* disegno_ = nullptr;
  SDL_Texture *trama_ = nullptr, *doppia_ = nullptr;
  bool intero_ = false;
  Scelte s_;
  std::string foto_;
  Quadro q_;                                       // dove sta la tela, in pixel dello schermo
  void misura();
  std::vector<std::uint32_t> argb_;
};

bool salva_bmp(const std::string& file, const grafica::Tela& t, const grafica::Tavolozza& p);      // falso se non riesce

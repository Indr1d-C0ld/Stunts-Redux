#pragma once
// I gamepad veri, attraverso SDL: collegati e staccati a gioco aperto, più d'uno insieme, vibrazione, luce e batteria.
#include <memory>
#include <vector>

#include "comandi.hpp"

struct SDL_Gamepad;
struct SDL_Joystick;
union SDL_Event;

class Pad {
 public:
  explicit Pad(comandi::Banco& b);
  ~Pad();
  Pad(const Pad&) = delete;
  Pad& operator=(const Pad&) = delete;
  bool evento(const SDL_Event& e);                 // vero se si è staccato il gamepad in uso
  void leggi();                                    // stato del gamepad attivo; attivo è l'ultimo che si muove
  void trema(const comandi::Vibrazione& v, double dt);
  void contagiri(double giri, double limite, bool acceso);      // la luce del pad: verde, gialla, rossa
  static int finto(const char* nome, unsigned fornitore, unsigned prodotto);      // un gamepad simulato, per le prove; -1 se SDL non può
  static void finto_muovi(int quale, const std::string& comando);                // "sud", "-sud", "lx+=0.8"

 private:
  struct Uno { std::uint32_t id; SDL_Gamepad* g; SDL_Joystick* j; };
  void apri(std::uint32_t id);
  void chiudi(size_t i);
  void consegna();                                 // le mappe insegnate dalla schermata
  comandi::StatoPad stato(const Uno& u) const;
  comandi::Banco& b_;
  std::vector<Uno> v_;
  comandi::Vibrazione ultima_;
  double da_ = 0, batteria_ = 0;
  int colore_ = -1;
};

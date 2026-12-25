#pragma once
// L'uscita audio SDL3: un flusso stereo, la propria auto al centro e l'altra dalla sua parte, riempito dalla sintesi in un thread di SDL.
#include <memory>
#include <mutex>

#include "piattaforma/sintesi.hpp"

struct SDL_AudioStream;

class Suono {
 public:
  Suono();                                         // senza scheda audio il gioco va avanti muto
  ~Suono();
  Suono(const Suono&) = delete;
  Suono& operator=(const Suono&) = delete;
  void motore(const nucleo::Scheda& s, const nucleo::Scheda* altra = nullptr);      // prepara la sintesi per queste auto
  void aggiorna(const Suoni& s, const Altrui& altra = {});
  void zitto();                                    // ferma la sintesi (menu, pausa)
  void suona(std::vector<float> s);                // una volta sola, sopra tutto il resto: si sente anche nei menu
  void muto(bool m) { muto_ = m; }
  bool muto() const { return muto_; }
  struct Volumi { float generale = 1, rivale = 1, squilli = 1; bool stereo = true; Misto misto; };
  void volumi(const Volumi& v);
  bool attivo() const { return flusso_ != nullptr; }

 private:
  static void riempi(void* io, SDL_AudioStream* f, int serve, int totale);
  SDL_AudioStream* flusso_ = nullptr;
  std::mutex m_;
  std::unique_ptr<Sintesi> sintesi_, seconda_;
  Suoni stato_;
  Altrui altra_;
  Volumi v_;
  std::vector<float> una_;
  size_t una_da_ = 0;
  bool suona_ = false, muto_ = false;
  float volume_ = 0, sinistra_ = 0, destra_ = 0;
};

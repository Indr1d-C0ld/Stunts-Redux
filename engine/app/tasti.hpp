#pragma once
// Ciò che arriva al gioco in un quadro: comandi di guida, un colpo per i menu, e per chi costruisce anche mouse, tastiera e tasti del pad.
#include <array>
#include <functional>
#include <string>
#include <vector>

#include "comandi.hpp"
#include "nucleo/veicolo.hpp"

struct Puntatore {
  int x = -1, y = -1, dx = 0, dy = 0, rotella = 0;          // pixel della tela
  bool mosso = false, premuto = false, tenuto = false, lasciato = false, destro = false, destro_tenuto = false, medio_tenuto = false;
};

struct Tasti {                                     // i comandi di un quadro
  nucleo::Comandi guida;
  bool su = false, giu = false, sinistra = false, destra = false, conferma = false, indietro = false;      // menu, un colpo
  int vista = -1;                                  // 0..4: vista diretta; 9: la successiva
  bool rimetti = false, pausa = false, informazioni = false, note = false, specchio = false, danni = false;
  bool cambio_auto = false, abs = false, trazione = false, sterzo = false;     // aiuti, a interruttore
  bool rivedi = false, fantasma = false; int ritmo = 0;      // ritmo: -1 rallenta il gioco, 1 lo accelera
  bool mappati = false;                            // i tasti di qui sopra li ha già tradotti la tastiera di chi gioca; altrimenti valgono T e F
  double sguardo = 0;                              // rad, positivo a destra; PI: dietro
  std::vector<std::string> battuti;                // nomi di SDL: "A", "F1", "Delete", "PageUp"
  std::string testo;                               // ciò che si sta scrivendo
  bool maiusc = false, ctrl = false;
  std::array<bool, comandi::FONTI> pad{};          // tasti del gamepad premuti adesso
  Puntatore mouse;
  std::vector<std::string> file;                   // trascinati sulla finestra o scelti dal sistema
  bool battuto(const char* n) const { for (const auto& b : battuti) if (b == n) return true; return false; }
  bool colpo(comandi::Fonte f) const { return pad[static_cast<size_t>(f)]; }
};

struct Servizi {                                   // ciò che solo il sistema può fare; vuoti nelle prove
  std::function<void(const std::string&)> copia, apri_cartella;
  std::function<std::string()> incolla;
  std::function<void()> scegli_file, scegli_mod;   // il risultato torna in Tasti::file
  std::function<std::vector<std::string>()> schermi;         // i monitor collegati
  std::function<std::string(const std::string&)> nome_tasto;      // come c'è scritto sul tasto che SDL chiama così
  std::function<void(bool)> scrittura;             // apre e chiude la tastiera del sistema
  std::function<void(const std::string&, double)> conta;      // per il registro: "foto", 1; con quanto a 0 si segna una volta sola. La mette il gioco
  void segna(const std::string& che, double quanto = 1) const { if (conta) conta(che, quanto); }
};

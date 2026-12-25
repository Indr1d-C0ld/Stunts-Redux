#pragma once
// Rivedere una corsa: la striscia del tempo coi segnalibri, la velocità, le telecamere, e da qualunque istante si può riprendere a guidare.
// Lavora sulla stessa gara che si stava correndo: aprirla e chiuderla non costa niente, e uscendo si ritrova il presente.
#include <functional>
#include <string>
#include <vector>

#include "comandi.hpp"
#include "grafica/caratteri.hpp"
#include "grafica/regia.hpp"
#include "grafica/scritte.hpp"
#include "nucleo/nastro.hpp"
#include "tasti.hpp"

class SchermoReplay {
 public:
  enum class Esito : std::uint8_t { resta, esci, riprendi };
  struct Che {
    std::string titolo;                            // "DEFAULT, Countach"
    std::string nota;                              // da dire appena si apre
    std::uint32_t da = 0;                          // passo da cui si comincia
    bool si_riprende = true;                       // da qui si può tornare a guidare
    std::function<std::string()> salva;            // la tiene fra le proprie e dice com'è andata; vuota se non si può
  };
  SchermoReplay(nucleo::Ripresa& r, grafica::Regia& regia, nucleo::Campo campo, const grafica::Caratteri& f, comandi::Banco& banco, grafica::Vista vista, Che che);
  Esito passo(const Tasti& t, double dt);
  void disegna(grafica::Tela& t, const grafica::Scritte& sc);
  void chiudi();                                   // rimette tutto com'era
  void vai(std::uint32_t passo);
  void salta_a(int verso);                         // al segnalibro dopo, o a quello prima
  bool ferma() const { return ferma_; }
  double velocita() const;
  bool suona() const { return !ferma_ && spinta_ == 0 && velocita() >= 0.5 && velocita() <= 2; }
  double urto() const { return urto_; }
  bool cambiata() { const bool c = cambiata_; cambiata_ = false; return c; }      // si guarda un'altra auto
  int striscia() const { return striscia_; }

 private:
  void cambia_vista(int quale);                    // -1: la successiva
  void segui(bool lui);
  void di(const std::string& s, double t = 2.2) { avviso_ = s; avviso_t_ = t; }
  void profilo();                                  // la velocità lungo tutta la corsa, colonna per colonna
  std::string detto(const nucleo::Fatto& f) const;
  std::string nome_vista() const;
  int colonna(double passo) const;

  nucleo::Ripresa& r_;
  grafica::Regia& regia_;
  nucleo::Campo campo_;
  const grafica::Caratteri& f_;
  comandi::Banco& banco_;
  Che che_;
  int marcia_ = 3;                                 // quale velocità
  bool ferma_ = false, trascina_ = false, cambiata_ = false;
  int striscia_ = 0;                               // 0 tutto, 1 solo gli strumenti, 2 niente
  double resto_ = 0, spinta_ = 0, scorre_ = 0, tempo_ = 0, avviso_t_ = 0, sicuro_t_ = 0, urto_ = 0, moto_ = 0;
  std::string avviso_, salvata_;
  std::vector<float> velocita_, quota_;
  float massima_ = 1;
  int sopra_ = -1;                                 // colonna sotto il mouse
};

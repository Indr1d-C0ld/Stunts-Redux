#pragma once
// La schermata dei comandi: profilo, tasti, levette e pedali, vibrazione. Funziona col gamepad stesso o con la tastiera.
#include <string>

#include "comandi.hpp"
#include "grafica/abitacolo.hpp"
#include "grafica/tela.hpp"
#include "tasti.hpp"

class SchermoComandi {
 public:
  SchermoComandi(comandi::Banco& b, const grafica::Caratteri& f);
  bool passo(const Tasti& t, double dt);           // falso: si esce
  void disegna(grafica::Tela& t) const;
  size_t profilo() const { return p_; }
  int pagina() const { return pagina_; }

 private:
  comandi::Profilo& p() { return b_.libreria.di(p_); }
  const comandi::Profilo& p() const { return b_.libreria.profili()[p_]; }
  int righe() const;
  void cambia(int verso);                          // sinistra e destra sulla riga scelta
  void esegui();                                   // conferma sulla riga scelta
  void salva();
  void scegli(size_t i);
  comandi::Banco& b_;
  const grafica::Caratteri& f_;
  size_t p_ = 0;
  int pagina_ = 0, riga_ = 0, colonna_ = 0;
  bool sporco_ = false;
  double tempo_ = 0, avviso_t_ = 0;
  std::string avviso_;
  bool ascolta_ = false, libero_ = false;          // aspetta il comando da assegnare; prima vuole le mani ferme
  double ascolto_t_ = 0;
  int taratura_ = 0;                               // 1: fermo, 2: a fondo corsa
  double taratura_t_ = 0;
  comandi::Misura misura_;
  bool lezione_ = false;
  comandi::Lezione corso_;
  comandi::Lettore lettore_;
};

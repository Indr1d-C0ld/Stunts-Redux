#pragma once
// L'abitacolo: montanti, plancia, strumenti con le loro scale vere, leva del cambio e volante. Un file per auto in data/cruscotti.
#include <cstdint>
#include <string>
#include <vector>

#include "grafica/braccia.hpp"
#include "grafica/caratteri.hpp"
#include "grafica/fianco.hpp"
#include "grafica/plancia.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "nucleo/scheda.hpp"
#include "nucleo/veicolo.hpp"

namespace grafica {

struct Caratteri {                                 // i quattro corpi usati nel gioco
  Carattere piccolo, medio, grande, titolo, cifre;
  static constexpr const char* FILE[5] = {"gost_b7.fnt", "gost_b10.fnt", "gost_a14.fnt", "stampino24.fnt", "fosforo_5x7.fnt"};
  static Caratteri carica(const std::string& cartella);
  static Caratteri carica(const nucleo::Strati& dati);
};

struct Letture {                                   // ciò che gli strumenti mostrano; temperature e pressioni hanno la loro inerzia
  double giri = 0, kmh = 0, turbo = 0, acqua = 70, olio_t = 60, olio_p = 0, benzina = 0.8, volt = 13.6, testa = 90, gas = 0;
  int marcia = 0, marce = 5;
  double volante = 0;                              // rad
  bool abs = false, slitta = false, freno_mano = false;
  int marcia_prima = 0;                            // per la leva: da dove viene, a che punto è l'innesto (0..1), quanto la mano è sul pomo
  double innesto = 1, mano = 0, scossa_x = 0, scossa_y = 0;
  bool acceso = true;                              // il quadro
  double ora = 12;                                 // per gli orologi di bordo
  double motore = 0;                               // rad del motore sui supporti: la leva del cambio si muove con lui
  void aggiorna(const nucleo::Veicolo& v, double dt);
};

class Abitacolo {
 public:
  Abitacolo(const nucleo::Scheda& s, const std::string& file, const Caratteri& c);
  void disegna(Tela& t, const Letture& l, float luce = 1) const;        // luce: quanta ne entra; sotto 1 si accendono gli strumenti
  int tergicristalli() const { return tergi_; }        // quante spazzole ha; 0 se è aperta
  int bordo() const { return bordo_; }
  static void oscura(Tela& t, const std::vector<std::uint8_t>& prima, float luce);      // abbassa ciò che è cambiato rispetto a prima
  bool specchio(int& x, int& y, int& w, int& h) const { x = sp_[0]; y = sp_[1]; w = sp_[2]; h = sp_[3]; return sp_[2] > 0; }
  const Fianco& fianco() const { return fianco_; }
  const std::uint8_t* maschera() const { return maschera_.data(); }     // diverso da zero dove plancia e montanti coprono la strada; 2 le scritte che di notte si accendono

 private:
  struct Quadrante { double x, y, r; std::string tipo; double massimo, passo, rosso, da, a; std::uint8_t lancetta; double minimo; };
  struct Digitale { int x, y; std::string tipo; std::uint8_t colore; };
  struct Spia { std::string che; int x, y; Rampa r; };
  struct Orologio { double x, y, r; bool cifre; };
  struct Barra { int x, y, n; std::string tipo; };
  const Caratteri* c_;
  Tela fisso_;
  std::vector<std::uint8_t> maschera_;
  std::vector<Quadrante> quadranti_;
  std::vector<Digitale> digitali_;
  std::vector<Barra> barre_;
  std::vector<Spia> spie_;
  std::vector<Orologio> orologi_;
  int tergi_ = 2;
  Rampa accesi_ = VERDE; double accesi_l_ = 10;     // di che colore si illuminano gli strumenti
  int sp_[4]{}, bordo_ = 380;          // riga più alta della plancia
  struct { double x = 480, y = 572, r = 168, sp = 15; int razze = 3; std::uint8_t rampa = 0; double livello = 3; std::string tipo; std::uint8_t mozzo = 0; } vol_;
  struct { std::string tipo, razza; double raggio = 0, tono = 3, larga = 17; Rampa r = GRIGIO; std::vector<double> gradi; } mozzo_;      // vuoto: il volante di una volta
  struct { bool cuffia = false; Rampa r = GRIGIO; double tono = 3; } cambio_;
  struct { int x = 0, y = 0, tipo = 0; std::uint8_t pomo = 0; } leva_;
  double limitatore_;
  bool accesa(const std::string& che, const Letture& l) const;
  double valore(const std::string& tipo, const Letture& l) const;
  Abito abito_;
  Fianco fianco_;
  mutable Braccia braccia_;
  void volante(Tela& t, double angolo) const;
  std::pair<double, double> pomo(const Letture& l) const;
};

}  // namespace grafica

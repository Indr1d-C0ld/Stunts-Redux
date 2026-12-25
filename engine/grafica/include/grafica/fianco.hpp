#pragma once
// Ciò che si vede girando la testa: portiera, montanti, padiglione, retrovisore, sedile accanto. Geometria vera attorno all'occhio, misure e materiali in data/cruscotti.
#include <string>

#include "grafica/plancia.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "nucleo/mate.hpp"

namespace grafica {

struct Fianco {
  enum class Tipo { stradale, corsa, aperto } tipo = Tipo::stradale;
  Rampa materia = GRIGIO, inserto = GRIGIO;
  double chiaro = 3, chiaro_inserto = 5;
  double soglia = -0.27, tetto = 0.17, avanti = 0.8, dietro = -0.28;     // m dall'occhio: davanzale, padiglione, montante anteriore e posteriore
  bool posteriore = false;                         // c'è un secondo finestrino
  double larghezza = 1.8;
  // di che cosa è fatto: portiera, inserto, cielo del tetto e montanti
  Materia pelle = Materia::plastica, pelle_inserto = Materia::pelle, panno = Materia::tessuto;
  Rampa cielo = GRIGIO;
  double chiaro_cielo = -1;                        // sotto zero: come la portiera
  enum class Sedile : std::uint8_t { costine, quadri, liscio, corsa } sedile = Sedile::costine;
  Rampa filo = GRIGIO;                             // le cuciture
  double chiaro_filo = 9;
  double morbido = 0;                              // 0 spigoli vivi, 1 tutto raccordato
  bool radica = false, manovella = false, alzavetri = false, altoparlante = false, tasca = false, cinghia = false, maniglione = false;      // che cosa c'è sulla portiera
  void disegna(Tela& t, const nucleo::Vec3& occhio, double sguardo) const;
  static double angolo(double sguardo);            // di lato si gira almeno quanto basta a lasciare fuori la plancia
  static double china(double sguardo) { return sguardo < 0 && sguardo > -2.4 ? 0.17 : 0.05; }      // la portiera di chi guida è vicina: ci si affaccia
};

}  // namespace grafica

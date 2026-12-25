#pragma once
// Dai tasti, che sono tutto o niente, a volante e pedali che si muovono come li muoverebbe una persona.
// Aiuta il comando, non la fisica: non sa nulla dell'auto né della strada, e una mano svelta può fare lo stesso.
#include <algorithm>

struct Dita {
  double sterzo = 0, gas = 0, freno = 0;
  double prontezza = 1, ritorno = 1, pedali = 1;   // da impostare: 1 è la mano di sempre
  static double verso(double v, double meta, double passo) { return v < meta ? std::min(meta, v + passo) : std::max(meta, v - passo); }
  void premi(bool sinistra, bool destra, bool su, bool giu, double dt) {
    const double meta = (destra ? 1.0 : 0.0) - (sinistra ? 1.0 : 0.0);
    sterzo = verso(sterzo, meta, dt * (meta == 0 || meta * sterzo < 0 ? 8.0 * ritorno : 4.0 * prontezza));      // si riallinea più in fretta di quanto giri
    gas = verso(gas, su ? 1 : 0, dt * (su ? 4.0 * pedali : 9.0));
    freno = verso(freno, giu ? 1 : 0, dt * (giu ? 3.6 * pedali : 9.0));
  }
};

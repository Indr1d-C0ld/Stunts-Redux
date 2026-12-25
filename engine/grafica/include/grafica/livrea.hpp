#pragma once
// I disegni che si adattano a ogni auto, e le lettere a tratti dei numeri e delle scritte. Tutto si calcola punto per punto sulla pelle.
#include <string>

namespace grafica {

struct PuntoPelle {
  enum Dove : unsigned char { lato, sopra, muso, coda } dove = lato;
  double s = 0, x = 0, y = 0;                      // m: dal muso, dalla mezzeria (positivo a destra), da terra
  double giro = 0;                                 // m sulla pelle, dalla cintura: positivo verso il tetto, negativo verso terra
  double L = 4, W = 1.8, H = 1.2, cintura = 0.7;   // lunghezza, larghezza e altezza dell'auto; la cintura in questo punto
};
int quale_livrea(const std::string& id);           // -1 se non è fra quelle comuni
bool livrea_storta(int quale);                     // destra e sinistra sono diverse
int strato(int quale, const PuntoPelle& p);        // 0 la carrozzeria, 1 il secondo colore, 2 il terzo

// Una scritta alta 1: u da 0 a larga(), v da 0 a 1. Torna la distanza dal tratto più vicino: chi la disegna decide quanto è grosso.
double larga(const std::string& testo);
double dal_tratto(const std::string& testo, double u, double v);

}  // namespace grafica

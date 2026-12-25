#pragma once
// Come si chiamano i comandi nelle righe d'aiuto: cambiano fra la tastiera e ogni gamepad.
#include <string>

namespace grafica {

struct Scritte {
  bool pad = false;
  std::string conferma = "INVIO", indietro = "ESC", rimetti = "R", danni = "G", pausa = "P", vista = "C", note = "N", specchio = "B", dati = "H", frecce = "frecce", dietro = "V", rivedi = "T";
};

}  // namespace grafica

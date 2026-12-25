#pragma once
// Le parole del gioco si possono cambiare: una mod porta testi/*.txt con righe "originale = traduzione".
// La sostituzione avviene quando una scritta viene disegnata o misurata, quindi vale ovunque: menu, strumenti, schede, battute.
//   Garage e piste = Garage and tracks
//   contro {1} su {2} = against {1} in {2}        le parti variabili; anche quelle si traducono, se sono nell'elenco
#include <string>
#include <utility>
#include <vector>

#include "nucleo/strati.hpp"

namespace grafica {

class Testi {
 public:
  static std::vector<std::pair<std::string, std::string>> leggi(const std::string& file);      // std::runtime_error con file, riga e motivo
  static void carica(const nucleo::Strati& dati);            // legge testi/*.txt di ogni strato; senza, il gioco parla italiano
  static size_t quanti();
  static const std::string& di(const std::string& s);        // la traduzione, o la frase stessa
  struct Fatto { Fatto(); ~Fatto(); Fatto(const Fatto&) = delete; Fatto& operator=(const Fatto&) = delete; };      // finché esiste, di() non traduce: ciò che si disegna è già tradotto e spezzato in righe
  static void raccogli(const std::string& file);             // da qui in poi annota le frasi disegnate e non tradotte; vuoto: smette e le scrive
};

}  // namespace grafica

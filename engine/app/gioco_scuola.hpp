#pragma once
// Il quaderno di chi gioca: la medaglia e la misura migliore di ogni lezione. Un file aperto, una riga per lezione:
//   <casa>/scuola.txt    CHIAVE medaglia misura volte quando
// Una lezione che una mod cambia (la lezione, la sua auto, la sua pista) ha un voto suo: la chiave porta in fondo l'impronta.
#include <map>
#include <string>
#include <vector>

#include "nucleo/scuola.hpp"

class Quaderno {
 public:
  struct Voto { int medaglia = -1; double misura = 0; int volte = 0; std::string quando; };      // volte: quante la si è superata
  explicit Quaderno(std::string file);             // vuoto: non si salva niente
  Voto di(const std::string& chiave) const { const auto i = v_.find(chiave); return i == v_.end() ? Voto{} : i->second; }
  bool segna(const std::string& chiave, const nucleo::Lezione& l, int medaglia, double misura, const std::string& quando);      // vero se è meglio di prima
  const std::map<std::string, Voto>& tutti() const { return v_; }
 private:
  std::string file_;
  std::map<std::string, Voto> v_;
  std::vector<std::string> altre_;                 // righe che non si capiscono: si riscrivono com'erano
};

// Il grado di chi impara: viene dalle medaglie prese nelle lezioni del gioco, una stella per il bronzo e quattro per il platino.
struct Patente { const char* nome; double quota; };          // quota: di tutte le stelle
const std::vector<Patente>& patenti();
size_t patente(int stelle, int tutte);

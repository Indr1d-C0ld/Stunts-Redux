#pragma once
// I pezzi di cui è fatta una plancia: volumi con smusso, ombra e materiale, cuciture, tubi, bocchette, comandi. Li usa Abitacolo, uno per riga di data/cruscotti.
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "grafica/caratteri.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"

namespace grafica {

enum class Materia : std::uint8_t { plastica, pelle, camoscio, crespo, radica, carbonio, alluminio, vernice, tessuto, conteggio };
int materia_di(const std::string& nome);          // -1 se non c'è

class Plancia {
 public:
  using Punti = std::vector<std::pair<double, double>>;
  Plancia(Tela& t, std::uint8_t vuoto) : t_(t), vuoto_(vuoto) {}
  // un volume: rampa e tono, larghezza dello smusso, raggio degli angoli. incavo: rientra invece di sporgere
  void solido(Materia m, Rampa r, double tono, double smusso, double tondo, const Punti& p, bool incavo = false);
  void cucitura(Rampa r, double tono, const Punti& p);
  void filo(Rampa r, double tono, double spessore, const Punti& p);          // un profilo lucido
  void tubo(Materia m, Rampa r, double tono, double raggio, const Punti& p);
  void bocchetta(Rampa r, double tono, int x, int y, int w, int h, int ante);      // ante: in quante parti è divisa
  void bocca(Rampa r, double tono, double x, double y, double raggio);       // bocchetta tonda
  void ghiera(const std::string& tipo, double x, double y, double raggio);   // la cornice di uno strumento
  void manopola(Rampa r, double tono, double x, double y, double raggio, double gradi);
  void levetta(int x, int y, bool su);
  void interruttore(int x, int y, int quale);      // salvamotore da corsa: un bottone tondo con l'anello
  void vite(double x, double y);
  void nastro(Rampa r, double tono, int x, int y, const std::string& testo, const Carattere& c);
  void targhetta(Rampa r, double tono, int x, int y, int w, int h, const std::string& testo, const Carattere& c);
  void autoradio(const std::string& tipo, int x, int y, const Carattere& c); // cassetta, frontalino
  void clima(const std::string& tipo, int x, int y, const Carattere& c);     // cursori, cifre, manopole
  void serratura(int x, int y);                    // la chiave nel quadro, col suo mazzo
  static Punti curva(const Punti& p, double quanto, bool chiuso);      // smussa ogni angolo con un arco largo quanto i lati permettono; fuori quadro resta com'è
  static float grana(Materia m, int x, int y);     // quanto il materiale schiarisce o scurisce il tono in quel punto
  static constexpr int LATO = 512;
  static const std::vector<float>& trama(Materia m);     // la stessa grana in un foglio di LATO x LATO, calcolata una volta sola
  static float letta(Materia m, int x, int y) { return trama(m)[static_cast<std::size_t>((y & (LATO - 1)) * LATO + (x & (LATO - 1)))]; }

  double dolce = 0;                                // 0..1: quanto sono tondi i pezzi già pronti, dalla bocchetta all'autoradio

 private:
  void ombra(const std::vector<std::uint8_t>& dentro, int x0, int y0, int w, int h);
  void scala(double x, double y, double raggio, Rampa r, double tono);       // un disco bombato
  Tela& t_;
  std::uint8_t vuoto_;
};

}  // namespace grafica

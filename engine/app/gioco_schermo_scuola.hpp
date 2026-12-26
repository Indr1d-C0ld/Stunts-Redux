#pragma once
// La schermata della scuola: i capitoli, le lezioni, e di quella scelta che cosa insegna, dove, con che auto e che cosa serve per la medaglia.
#include <functional>
#include <string>
#include <vector>

#include "gioco_anteprima.hpp"
#include "gioco_scuola.hpp"
#include "grafica/abitacolo.hpp"
#include "grafica/scritte.hpp"
#include "grafica/tela.hpp"
#include "tasti.hpp"

class SchermoScuola {
 public:
  enum class Esito { resta, esci, corri, guarda };
  struct Mondo {
    const nucleo::Scuola* scuola;
    const std::vector<nucleo::Scheda>* garage;
    const std::vector<nucleo::Stile>* piloti;
    std::function<const Anteprima&(const std::string&)> pianta;                // della pista di una lezione, dal nome
    std::function<Quaderno::Voto(const nucleo::Lezione&)> voto;
    std::function<std::string(const nucleo::Lezione&)> difetto;                // perché non si può fare: manca la pista, o l'auto
    std::function<void(grafica::Tela&, size_t, int, int, int, int)> mostra;    // l'auto che gira, in un riquadro
  };
  SchermoScuola(const grafica::Caratteri& f, Mondo m) : f_(f), m_(std::move(m)) {}
  void apri(const std::string& chiave = "");       // sulla lezione detta, o dov'era rimasta
  Esito passo(const Tasti& t, double dt);
  void disegna(grafica::Tela& t, const grafica::Scritte& sc);
  const nucleo::Lezione* lezione() const { return scelta_ < m_.scuola->lezioni().size() ? &m_.scuola->lezioni()[scelta_] : nullptr; }
  void di(const std::string& s, double quanto = 4) { detto_ = s; detto_t_ = quanto; }

 private:
  size_t primo(const std::string& capitolo) const;
  void stelle(int& prese, int& tutte, const std::string& capitolo = "") const;      // solo del gioco, se il capitolo non è detto
  const grafica::Caratteri& f_;
  Mondo m_;
  size_t scelta_ = 0;
  double tempo_ = 0, detto_t_ = 0;
  std::string detto_;
};

#pragma once
// La notizia di un obiettivo raggiunto: scivola dentro, resta il tempo di leggerla e se ne va. Non ferma mai niente.
#include <deque>
#include <string>

#include "gioco_registro.hpp"
#include "grafica/regia.hpp"
#include "grafica/icone.hpp"

grafica::Medaglia medaglia_di(const nucleo::Obiettivi& ob, const nucleo::Obiettivo& o, size_t grado);
std::uint8_t tinta_metallo(int grado);             // con che colore si scrive il nome
const char* nome_metallo(int grado);

class Annunci {
 public:
  void metti(const std::string& id) { coda_.push_back(id); }
  void passo(double dt);
  bool vuoti() const { return coda_.empty(); }
  size_t quanti() const { return coda_.size(); }
  const std::string& primo() const { static const std::string VUOTO; return coda_.empty() ? VUOTO : coda_.front(); }
  int squillo(const nucleo::Obiettivi& ob);        // il grado di quello appena comparso, una volta sola; -1 se non c'è niente da suonare
  void disegna(grafica::Tela& t, const nucleo::Obiettivi& ob, grafica::Icone& ic, const grafica::Caratteri& f, bool in_gara) const;

 private:
  double dura() const { return coda_.size() > 4 ? 2.0 : coda_.size() > 1 ? 3.2 : 5.0; }      // se sono tanti si fa più in fretta
  std::deque<std::string> coda_;
  double da_ = 0;
  bool suonato_ = false;
};

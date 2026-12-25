#pragma once
// L'elenco dei replay: le corse tenute e i primati registrati. Si guardano, si corre contro, si danno agli altri.
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "comandi.hpp"
#include "gioco_nastri.hpp"
#include "grafica/regia.hpp"
#include "grafica/scritte.hpp"
#include "tasti.hpp"

class SchermoElenco {
 public:
  enum class Esito : std::uint8_t { resta, esci, guarda, sfida };
  enum class Foglio : std::uint8_t { lista, scrivi, domanda };
  SchermoElenco(Nastri& n, const grafica::Caratteri& f, comandi::Banco& b, const Servizi& s);
  Esito passo(const Tasti& t, double dt);
  void disegna(grafica::Tela& t, const grafica::Scritte& sc);
  void rileggi(const std::string& file = "");      // e mette il cursore su quel file
  const std::string& file() const { return scelto_; }          // quello da guardare o da sfidare
  bool scrive() const { return foglio_ == Foglio::scrivi; }
  Foglio foglio() const { return foglio_; }
  size_t quanti() const { return righe_.size(); }
  const std::string& avviso() const { return avviso_; }
  void di(const std::string& s, double t = 5) { avviso_ = s; avviso_t_ = t; }
  void ricevi(const std::string& file);            // un file portato da fuori: si controlla e si tiene

 private:
  struct Zona { int x, y, w, h, id; std::string testo; bool spenta; };
  struct Punto { float x, z, v; };                 // la corsa vista dall'alto
  std::vector<Zona> bottoni(const grafica::Scritte& sc) const;
  Esito fai(int id);
  void filtra();
  const Nastri::Voce* voce() const { return i_ < righe_.size() ? &n_.voci()[righe_[i_]] : nullptr; }
  static std::string titolo(const Nastri::Voce& v);
  void traccia();                                  // legge la strada fatta, quando il cursore si è fermato
  Nastri& n_;
  const grafica::Caratteri& f_;
  comandi::Banco& banco_;
  const Servizi& s_;
  Foglio foglio_ = Foglio::lista;
  int quali_ = 0;                                  // 0 tutti, 1 tenuti, 2 primati
  std::vector<size_t> righe_;
  size_t i_ = 0;
  int risposta_ = 1;
  std::string scelto_, avviso_, testo_, tracciato_;
  std::vector<Punto> via_;
  float massima_ = 1, x0_ = 0, z0_ = 0, lato_ = 1;
  bool intatto_ = false;
  double tempo_ = 0, avviso_t_ = 0, fermo_ = 0;
};

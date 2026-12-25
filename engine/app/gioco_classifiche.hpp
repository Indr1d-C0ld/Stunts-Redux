#pragma once
// Le classifiche: i tempi di chi gioca in mezzo a quelli dei sei avversari, corsi davvero col banco e conservati in data/tempi/rivali.txt.
// Per pista, per auto, e una generale a punti. Solo strada asciutta; i tempi con un assetto o con una mod si vedono, ma fuori classifica.
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "gioco_anteprima.hpp"
#include "gioco_archivio.hpp"
#include "grafica/icone.hpp"
#include "grafica/abitacolo.hpp"
#include "grafica/ritratto.hpp"
#include "grafica/scritte.hpp"
#include "nucleo/campionato.hpp"
#include "nucleo/scheda.hpp"
#include "tasti.hpp"

// I conti, senza grafica. pilota vuoto: chi gioca
struct Classifiche {
  struct Riga { std::string pilota, auto_; double tempo = 0; int rimesse = 0, posto = 0; };
  struct Totale { std::string pilota; int punti = 0, prime = 0, podi = 0, piste = 0, posto = 0; };
  nucleo::TempiRivali rivali;
  std::map<std::string, double> miei;              // "PISTA AUTO", come nei primati: qui servono solo quelli di serie sull'asciutto
  std::vector<Riga> di(const std::string& pista, const std::string& auto_ = "") const;      // dal più veloce, uno per pilota; auto_ vuota: ognuno con la sua migliore
  std::vector<Totale> generale(const std::vector<std::string>& piste, const std::string& auto_ = "") const;
};

class SchermoClassifiche {
 public:
  enum class Esito { resta, esci, corri };
  struct Mondo {
    const std::vector<nucleo::Scheda>* garage;
    const std::vector<nucleo::Stile>* piloti;
    const std::vector<Archivio::Voce>* piste;
    const grafica::Album* album;
    grafica::Icone* icone;
    std::function<const Anteprima&(size_t)> anteprima;
  };
  SchermoClassifiche(const grafica::Caratteri& f, Mondo m) : f_(f), m_(std::move(m)) {}
  void apri(Classifiche c, size_t pista, const std::string& auto_);
  Esito passo(const Tasti& t, double dt);
  void disegna(grafica::Tela& t, const grafica::Scritte& sc);
  size_t pista() const { return scelta_ < quali_.size() ? quali_[scelta_] : 0; }
  int auto_() const { return filtro_; }            // -1: tutte
  int pagina() const { return pagina_; }

 private:
  void rifai();
  std::string sigla() const { return filtro_ < 0 ? "" : (*m_.garage)[static_cast<size_t>(filtro_)].id; }
  std::string breve(const std::string& id) const;
  std::string nome(const std::string& p) const;
  void disegna_pista(grafica::Tela& t);
  void disegna_auto(grafica::Tela& t);
  void disegna_generale(grafica::Tela& t);
  const grafica::Caratteri& f_;
  Mondo m_;
  Classifiche c_;
  std::vector<size_t> quali_;                      // le piste del gioco
  std::vector<std::vector<Classifiche::Riga>> righe_;      // una classifica per pista, col filtro di adesso
  std::vector<Classifiche::Totale> tot_;
  size_t scelta_ = 0;
  int filtro_ = -1, pagina_ = 0;
  double tempo_ = 0;
};

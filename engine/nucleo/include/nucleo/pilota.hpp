#pragma once
// Il pilota automatico: guida con gli stessi comandi e la stessa fisica del giocatore. Con uno stile diventa uno dei sei avversari,
// con le sue velocità, i suoi errori e il suo modo di trattare chi gli sta accanto.
#include <memory>

#include "nucleo/percorso.hpp"
#include "nucleo/veicolo.hpp"

namespace nucleo {

struct Vicino {                    // l'altra auto, come la vede chi guida
  bool presente = false;
  double avanti = 0;               // m lungo il percorso, da centro a centro; positivo se sta davanti
  double lato = 0;                 // m dal centro della strada
  double velocita = 0;             // m/s lungo la strada
  double lunghezza = 4.3, larghezza = 1.8;
};

class Pilota {
 public:
  Pilota(const Percorso& p, const Scheda& s, double margine = 0.82, const Meteo& m = {});
  Pilota(const Percorso& p, const Scheda& s, const Stile& stile, unsigned seme, const Meteo& m = {});
  Comandi guida(const Veicolo& v, size_t indice, const Vicino& altro = {});     // indice: punto del percorso dove si trova l'auto
  bool si_arrende() const { return perso_ > 4.0; }    // fuori strada o fermo da troppo: conviene farsi rimettere in pista
  void ripresa() { perso_ = fermo_ = manovra_ = sterzo_ = scarto_ = 0; parte_ = 0; }
  const Andatura& andatura() const { return *a_; }
  bool stretta(size_t i) const { return i < zona_.size() && zona_[i] == 2; }      // qui si passa uno alla volta
  double scarto() const { return scarto_; }           // m di lato dalla sua linea

 private:
  double tattica(const Veicolo& v, size_t i, double vel, const Vicino& altro);      // aggiorna lo scarto; restituisce la velocità da non superare
  const Percorso* p_;
  double massima(size_t i) const { return asciutta_ ? mescola(asciutta_->massima[i], a_->massima[i], bagna_) : a_->massima[i]; }
  double minima(size_t i) const { return asciutta_ ? mescola(asciutta_->minima[i], a_->minima[i], bagna_) : a_->minima[i]; }
  void guarda_il_cielo(const Veicolo& v);
  std::shared_ptr<const Andatura> a_;                 // condivisa fra le copie: chi registra una gara ne fa molte
  std::shared_ptr<const Andatura> asciutta_;          // se la strada cambia durante la corsa: com'è senz'acqua. Fra le due si va secondo quanta ce n'è
  double film_ = 0, bagna_ = 1;                       // mm nel momento peggiore; 0 asciutto, 1 il peggio
  bool stile_ = false;
  double costanza_ = 1, corpo_ = 0, difesa_ = 0, piede_ = 1;
  unsigned seme_ = 0;
  std::vector<std::uint8_t> zona_;                    // 0 libera, 1 si va dritti (salti), 2 uno alla volta (acrobazie, sbarramenti)
  double sterzo_ = 0, fermo_ = 0, manovra_ = 0, perso_ = 0, scarto_ = 0, lato_visto_ = 0;
  int parte_ = 0;                                     // da che parte passa: -1 sinistra, +1 destra, 0 non sta passando
};

// L'aiuto dello sterzo per chi gioca: nell'avvitamento la strada ruota sotto le ruote più in fretta di quanto un tasto possa seguirla.
// Le mani tengono la strada da sole e il comando del giocatore sceglie solo di quanto stare a destra o a sinistra del centro.
// Tocca lo sterzo e basta: gas, freno e fisica restano quelli di sempre. Fuori dagli avvitamenti restituisce il comando com'è. Si spegne con lo sterzo assistito.
double accompagna(const Percorso& p, const Veicolo& v, size_t indice, double sterzo);

}  // namespace nucleo

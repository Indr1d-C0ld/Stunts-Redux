#pragma once
// La scuola di guida acrobatica: lezioni corte, lette da scuola/*.txt. Ognuna dà un'auto, una pista breve, che cosa serve per superarla e
// una misura con quattro medaglie. Si giudica dal referto, con le stesse condizioni degli obiettivi: la fisica non sa che è una lezione.
// Ogni lezione ha anche un maestro che la fa vedere: guida coi comandi di tutti, e se serve fa qualche gesto in più in punti precisi.
#include <array>
#include <memory>
#include <string>
#include <vector>

#include "nucleo/gara.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/obiettivi.hpp"
#include "nucleo/spettacolo.hpp"
#include "nucleo/strati.hpp"

namespace nucleo {

struct Capitolo { std::string chiave, titolo, motto, origine; };

struct Requisito { std::vector<Condizione> se; std::string testo; };

struct Gesto {                                     // del maestro: da `metri` in poi, per `secondi`, al posto di ciò che farebbe il pilota
  double metri = 0, secondi = 0;
  double gas = -1, freno = -1, sterzo = 9;         // fuori scala: ci pensa il pilota
  bool mano = false;
  // gesti che guardano l'auto e rispondono, come fa chi guida; gradi, positivi a destra
  double traverso = 0;                             // stacca la coda col freno a mano, e tiene quell'angolo col volante e col gas
  double bilico = 0;                               // la butta giù da un lato e la tiene su due ruote a quell'angolo
  int piroetta = 0;                                // un giro intero, a destra (1) o a sinistra (-1), e via
};

struct Lezione {
  std::string chiave, capitolo, titolo, origine;   // origine: la mod
  std::string pista, auto_, rivale, sua;           // rivale: la sigla dell'avversario; sua: la sua auto, vuota per la stessa
  Meteo meteo;
  bool senza_cambio = false, senza_abs = false, senza_trazione = false, senza_sterzo = false;      // gli aiuti che la lezione spegne
  std::string testo;                               // che cosa si impara
  std::vector<std::string> consigli;
  std::vector<Requisito> serve;                    // oltre ad arrivare al traguardo
  std::string misura, dice, unita;                 // il campo del referto; come si chiama
  int cifre = 0;
  bool sotto = false;                              // si vince scendendo: un tempo
  std::array<double, 4> gradi{};
  double margine = 0.82;                           // quanta aderenza usa il maestro
  std::vector<Gesto> gesti;

  Aiuti aiuti(Aiuti a) const;                      // quelli di chi gioca, meno quelli spenti
  bool passata(const Referto& r) const;            // arrivata, con tutto ciò che serve
  int medaglia(const Referto& r) const;            // -1 nessuna, 3 platino
  int grado(double v) const;                       // la medaglia che vale quella misura, senza guardare il resto
  bool meglio(double a, double b) const { return b <= 0 || (sotto ? a < b : a > b); }
  std::string numero(double v) const;              // "1:02,35", "38 m"
  std::string impronta() const;                    // cambia se cambia come si giudica; i testi non contano
};

class Scuola {
 public:
  Scuola() = default;
  explicit Scuola(const Strati& dati);             // std::runtime_error con file, riga e motivo
  static Scuola prova(const std::string& file, const std::string& origine = "");      // un file solo, per controllare quelli di una mod
  const std::vector<Capitolo>& capitoli() const { return c_; }
  const std::vector<Lezione>& lezioni() const { return l_; }                          // in ordine di capitolo
  int trova(const std::string& chiave) const;
  static std::string pista(const Strati& s, const std::string& nome);                 // scuola/piste/NOME.TRK, o una di piste/; vuota se non c'è

 private:
  void leggi(const std::string& file, const std::string& origine);
  std::vector<Capitolo> c_;
  std::vector<Lezione> l_;
};

class Maestro {
 public:
  Maestro(const Percorso& via, const Scheda& s, const Lezione& l);
  Comandi guida(const Gara& g, const Vicino& altro = {});
  void da_capo() { quale_ = 0; resta_ = 0; cambiato_ = 0; p_.ripresa(); }
  void ripresa() { resta_ = 0; p_.ripresa(); }
  bool si_arrende() const { return resta_ <= 0 && p_.si_arrende(); }

 private:
  Pilota p_;
  std::vector<Gesto> g_;
  bool reagisce(const Veicolo& a, const Gesto& q, Comandi& c);      // falso: il gesto è finito
  size_t quale_ = 0;
  double era_ = 0, girato_ = 0, fuori_ = 0;        // rad: l'angolo di prima, e quanto si è girato; s oltre la fine, per rimetterla dritta
  bool partita_ = false;
  double resta_ = 0, cambiato_ = 0;                // s: che mancano alla fine del gesto; dall'ultima cambiata
};

// Una lezione corsa dal maestro, dal verde al traguardo, e il suo referto: serve a sapere che ciò che si chiede si può fare. dati: per la pista e la giuria
struct Palco { Pista pista; Percorso via; Scheda auto_, sua; Stile rivale; bool in_due = false; };      // ciò che una lezione mette in pista
Palco allestisci(const Lezione& l, const Strati& dati);           // std::runtime_error se manca qualcosa
Referto esegue(const Lezione& l, const Palco& s, const Listino& li, unsigned seme = 1);

}  // namespace nucleo

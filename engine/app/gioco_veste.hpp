#pragma once
// La carrozzeria: dove si veste l'auto scelta. A sinistra l'auto vera, che cambia mentre si sceglie; a destra le voci, reparto per reparto;
// in basso i colori e i disegni fra cui scegliere. È solo ciò che si vede: fisica e primati non cambiano. Tastiera, mouse o solo gamepad.
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "comandi.hpp"
#include "gioco_vesti.hpp"
#include "grafica/corredo.hpp"
#include "grafica/scritte.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "tasti.hpp"

namespace grafica { struct Caratteri; }

struct Inquadra {                                  // da dove si guarda l'auto
  double giro = 0.75, alza = 1.5, lontano = 6.5;   // rad attorno all'auto, 0 davanti e in positivo dal lato destro; m
  double avanti = 0, quota = 0.5, lato = 0;        // che punto si guarda, dal centro dell'auto e da terra: m
  bool guidata = false, cruscotto = false, fari = false;      // con chi guida a bordo; dal posto di guida; a fari accesi
};

class SchermoVeste {
 public:
  enum class Foglio : std::uint8_t { voci, scelte, azioni, pronte, auto_, scrivi, domanda };
  using Mostra = std::function<bool(grafica::Tela&, const nucleo::Scheda&, const Inquadra&, int x, int y, int w, int h)>;      // disegna l'auto; falso se la sta ancora verniciando
  SchermoVeste(const grafica::Caratteri& f, Vesti& v, comandi::Banco& b, const Servizi& s);
  ~SchermoVeste();
  void apri(const std::vector<nucleo::Scheda>& garage, size_t quale, const nucleo::Scheda& regolata, const nucleo::Strati& dati);
  bool passo(const Tasti& t, double dt);           // falso: si esce
  void disegna(grafica::Tela& t, const grafica::Scritte& sc, const Mostra& mostra);
  grafica::Tavolozza colora(const grafica::Tavolozza& base) const;      // con i campioni di colore al loro posto
  bool scrive() const { return foglio_ == Foglio::scrivi; }
  Foglio foglio() const { return foglio_; }
  const nucleo::Veste& ora() const { return ora_; }
  nucleo::Scheda in_mostra() const;                // l'auto come si vede adesso: con ciò che si ha addosso, o con la veste che si sta guardando
  const grafica::VoceVeste* scelta() const;
  bool scegli(const std::string& voce);            // va su quella voce
  void metti(const std::string& voce, const std::string& valore);      // come se si scegliesse a mano
  const std::string& avviso() const { return avviso_; }
  void ricorda();                                  // salva quella indossata

 private:
  struct Zona { int x, y, w, h, id; std::string testo; bool spenta = false; };
  struct Campione { std::string nome, colore, finitura, riflesso; };
  struct Hsv { double h = 0, s = 0, v = 0; };
  std::vector<Zona> bottoni(const grafica::Scritte& sc) const;
  std::vector<std::pair<std::string, int>> azioni() const;
  std::vector<Campione> campioni() const;          // per la voce scelta
  void fai(int id);
  void di(const std::string& s, double t = 4) { avviso_ = s; avviso_t_ = t; }
  void prova(const std::function<void()>& che);
  void indossa(const nucleo::Veste& a, const std::string& da, const std::string& per = "");      // per: la voce che si sta girando, per annullarla in un colpo solo
  void aggiorna();                                 // le voci dipendono da ciò che si è scelto
  void gira(int verso);                            // il valore prima o dopo
  void metti_campione(size_t i);
  void metti_hsv();
  void apri_voce();                                // INVIO su una voce
  void chiedi(const std::string& domanda, const std::string& ora, size_t lettere, const std::string& ammesse, std::function<void(const std::string&)> poi);
  void inquadra(double dt, const Tasti& t);
  void registra() const;                           // che cosa si è provato, per il registro
  Zona casella(size_t i) const;                    // dove sta l'i-esima scelta, in basso; w 0 se non si vede
  size_t colonne() const;
  size_t quale_ora() const;                        // quale scelta è quella di adesso
  Zona cursore(int k) const;                       // le tre barre della tinta
  std::string nome_ora() const;
  std::string detto(const grafica::VoceVeste& v, const std::string& x) const;
  int cambiate(grafica::VoceVeste::Reparto r) const;
  void disegna_voci(grafica::Tela& t);
  void disegna_scelte(grafica::Tela& t);
  void disegna_pronte(grafica::Tela& t);
  void disegna_foglio(grafica::Tela& t, const grafica::Scritte& sc);

  const grafica::Caratteri& f_;
  Vesti& v_;
  comandi::Banco& banco_;
  const Servizi& s_;
  const std::vector<nucleo::Scheda>* garage_ = nullptr;
  nucleo::Strati dati_;
  nucleo::Scheda serie_, regolata_;
  std::shared_ptr<const grafica::Corredo> corredo_;
  std::vector<grafica::VoceVeste> voci_;
  std::vector<std::vector<size_t>> reparti_;       // quali voci stanno in ogni reparto
  size_t reparto_ = 0;
  std::vector<size_t> riga_;
  nucleo::Veste ora_, entrata_;                    // entrata: com'era all'apertura
  std::string da_;
  mutable std::string nome_;                       // vuoto: da ricalcolare
  std::vector<std::pair<nucleo::Veste, std::string>> storia_;
  std::string girando_;                            // la voce che si sta girando
  double fermo_ = 0;                               // s dall'ultimo cambiamento
  bool sporca_ = false, scritta_ = true, serie_in_vista_ = false;      // sporca: da mettere a registro uscendo; scritta: è già sul disco
  Foglio foglio_ = Foglio::voci;
  int voce_ = 0, barra_ = 0, tira_ = -1;           // barra: 0 i campioni, 1..3 tinta, vivacità e luce, 4 il codice; tira: quale tiene il mouse
  nucleo::Veste prima_;                            // per lasciar perdere
  Hsv hsv_;
  std::vector<Vesti::Fatta> elenco_;
  unsigned caso_ = 0;
  double tempo_ = 0, avviso_t_ = 0;
  std::string avviso_;
  bool verniciando_ = false;
  // la vista
  Inquadra vista_;
  double giro_mano_ = 0, zoom_ = 1, dal_tocco_ = 99;
  bool gira_mano_ = false;
  // scrivere
  std::string testo_, domanda_, ammesse_;
  size_t lettere_ = 24;
  bool intatto_ = false;
  std::function<void(const std::string&)> poi_;
  std::vector<std::pair<std::string, std::function<void()>>> risposte_;
};

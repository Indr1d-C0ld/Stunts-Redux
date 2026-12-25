#pragma once
// La schermata delle mod: quali ci sono, che cosa contengono, quali sono accese e in che ordine; installarne, farne di nuove, darle ad altri.
// Funziona con la tastiera, col mouse e col solo gamepad.
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "comandi.hpp"
#include "gioco_archivio.hpp"
#include "gioco_mod.hpp"
#include "grafica/abitacolo.hpp"
#include "grafica/ritratto.hpp"
#include "grafica/scritte.hpp"
#include "nucleo/stile.hpp"
#include "tasti.hpp"

class SchermoMod {
 public:
  enum class Foglio : std::uint8_t { lista, esame, crea, scrivi, domanda, elenco, studia };
  SchermoMod(Catalogo& c, const grafica::Caratteri& f, const std::vector<nucleo::Scheda>& garage, const std::vector<nucleo::Stile>& piloti, const Archivio& a, comandi::Banco& b, const Servizi& s);
  bool passo(const Tasti& t, double dt);           // falso: si esce
  void disegna(grafica::Tela& t, const grafica::Scritte& sc);
  void cornice(const grafica::Tavolozza& base);    // i colori di partenza: le caselle del mondo le usa l'anteprima
  const grafica::Tavolozza& tavolozza() const { return tav_; }
  void ricevi(const std::string& file);            // un pacco o una cartella: si guarda dentro e si chiede
  bool scrive() const { return foglio_ == Foglio::scrivi; }
  Foglio foglio() const { return foglio_; }
  size_t scelta() const { return i_; }
  void scegli(const std::string& id) { if (const int i = c_.trova(id); i >= 0) i_ = static_cast<size_t>(i); }
  const std::string& avviso() const { return avviso_; }
  std::vector<size_t> visibili() const;            // quelle che il filtro e la ricerca lasciano vedere
  const std::vector<std::string>& pagina() const { return pagina_; }      // le righe del file o della guida che si sta leggendo
  void studia(int genere = 0);                     // sfoglia i file del gioco, con la loro guida
  const Catalogo::Esame* esame() const { return esame_ ? &*esame_ : nullptr; }

 private:
  struct Zona { int x, y, w, h, id; std::string testo; bool spenta = false; };
  std::vector<Zona> bottoni(const grafica::Scritte& sc) const;
  void fai(int id);
  void di(const std::string& s, double t = 4) { avviso_ = s; avviso_t_ = t; }
  void prova(const std::function<void()>& che);    // se qualcosa va storto lo dice, e basta
  void guarda();                                   // carica l'anteprima della mod scelta
  void apri_crea();
  void chiudi_esame(bool installa, bool accesa);
  void scrivi(const std::string& domanda, const std::string& ora, size_t massimo, std::function<void(const std::string&)> poi, Foglio torna);
  std::vector<std::pair<std::string, std::string>> fonti() const;      // di che cosa si può fare la copia, per il tipo scelto: sigla e nome
  std::vector<std::string> dove() const;           // "" e poi le mod proprie
  void disegna_lista(grafica::Tela& t, const grafica::Scritte& sc);
  void disegna_carta(grafica::Tela& t, const Mod& m, int x, int y, int w, int h, bool figura);
  void disegna_foglio(grafica::Tela& t, const grafica::Scritte& sc);

  // un elenco di voci con la spiegazione sotto: il menu Altro, le opzioni, i gruppi, il cestino. Si aprono uno dentro l'altro.
  struct Voce { std::string testo, valore, spiega; std::function<void()> fai; std::function<void(int)> gira; };
  struct Elenco { std::string titolo; std::function<std::vector<Voce>()> voci; int dov_era = 0; };
  void apri(const std::string& titolo, std::function<std::vector<Voce>()> voci);
  void altro();
  void opzioni();
  void gruppi();
  void cestino();
  void cerca();
  void copia(const std::string& file);             // un file del gioco dentro una mod: nuova o propria
  void riparti(const std::string& id);             // dopo che l'ordine o il numero delle mod è cambiato
  void leggi_pagina();
  void mostra_figura(const std::string& bmp);
  void passo_studia(const Tasti& t);
  void disegna_studia(grafica::Tela& t, const grafica::Scritte& sc);
  void disegna_figura(grafica::Tela& t, int x, int y) const;
  struct Aperto { std::string nome, file, percorso, di; };      // percorso vuoto: lo scrive il gioco (gli scenari di serie)

  Catalogo& c_;
  const grafica::Caratteri& f_;
  const std::vector<nucleo::Scheda>& garage_;
  const std::vector<nucleo::Stile>& piloti_;
  const Archivio& a_;
  comandi::Banco& banco_;
  const Servizi& s_;
  Foglio foglio_ = Foglio::lista;
  size_t i_ = 0;
  int voce_ = 0, scorri_ = 0;
  double tempo_ = 0, avviso_t_ = 0, controllo_ = 0;
  std::string avviso_;
  std::optional<Catalogo::Esame> esame_;
  // la figura della mod scelta, 320x180, coi suoi 96 colori
  std::string figura_di_;
  std::vector<std::uint8_t> figura_;
  grafica::Tavolozza base_, tav_;
  // creare
  int tipo_ = 0, da_ = 0, dove_ = 0;
  std::string nome_, autore_;
  // scrivere
  std::string testo_, domanda_;
  size_t massimo_ = 40;
  bool intatto_ = false;
  std::function<void(const std::string&)> poi_;
  Foglio torna_ = Foglio::lista;
  std::vector<std::pair<std::string, std::function<void()>>> risposte_;
  std::vector<Elenco> pila_;
  int filtro_ = 0;                                 // tutte, in uso, spente, da sistemare, mie
  std::string cerca_;
  bool studio_torna_ = false;                      // uscendo dall'elenco si torna a studiare
  // studiare
  int genere_ = 0, aperto_ = -1, riga_ = 0;        // aperto_ sotto zero: si sta scegliendo il genere
  std::vector<Aperto> file_;
  std::string pagina_di_;
  std::vector<std::string> pagina_;
};

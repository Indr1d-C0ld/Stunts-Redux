#pragma once
// Il registro in gioco. Quattro pagine: gli obiettivi, le corse con la loro telemetria, le statistiche di una carriera, il taccuino degli avvistamenti.
#include <map>
#include <string>
#include <vector>

#include "gioco_annunci.hpp"
#include "gioco_archivio.hpp"
#include "gioco_registro.hpp"
#include "grafica/scritte.hpp"
#include "nucleo/scheda.hpp"
#include "nucleo/stile.hpp"
#include "nucleo/strati.hpp"
#include "tasti.hpp"

class SchermoRegistro {
 public:
  enum Pagina { obiettivi, corse, statistiche, taccuino, PAGINE };
  SchermoRegistro(Registro& r, grafica::Icone& ic, const grafica::Caratteri& f, comandi::Banco& b, const Servizi& s) : r_(r), ic_(ic), f_(f), banco_(b), s_(s) {}
  void nomi(const std::vector<nucleo::Scheda>& a, const std::vector<nucleo::Stile>& p, const std::vector<Archivio::Voce>& piste);
  void terre(const nucleo::Strati& dati);          // chi vive in quale scenario, per il taccuino
  void apri();                                     // rilegge tutto
  bool passo(const Tasti& t, double dt);           // falso: si torna al titolo
  void disegna(grafica::Tela& t, const grafica::Scritte& sc);
  void pagina(int p);
  int pagina() const { return pagina_; }
  std::string scelto() const;                      // l'obiettivo sotto il cursore
  size_t quante_corse() const { return righe_.size(); }
  int statistica() const { return stat_; }

 private:
  struct Casella { const nucleo::Obiettivo* o; size_t i; };
  struct Gruppo { std::string titolo, chiave; std::vector<Casella> c; size_t presi = 0; };
  struct Tabella { std::vector<std::string> testa; std::vector<int> x; std::vector<std::vector<std::string>> righe; };
  void raduna();
  void filtra();
  void scegli_corsa();
  double quanto(const nucleo::Obiettivo& o, size_t i) const;      // 0..1
  void passo_obiettivi(const Tasti& t);
  void passo_corse(const Tasti& t, double dt);
  void passo_statistiche(const Tasti& t);
  void disegna_obiettivi(grafica::Tela& t);
  void disegna_corse(grafica::Tela& t, const grafica::Scritte& sc);
  void disegna_telemetria(grafica::Tela& t, int x, int y, int w, int h);
  void passo_taccuino(const Tasti& t);             // gioco_taccuino.cpp
  void disegna_taccuino(grafica::Tela& t);
  void disegna_statistiche(grafica::Tela& t);
  void tabella(grafica::Tela& t, const Tabella& q, int x, int y, int righe);
  std::string tasto(comandi::Fonte pad, const char* k, const grafica::Scritte& sc) const;
  const nucleo::Referto* corsa() const { return i_ < righe_.size() ? &r_.corse()[righe_[i_]] : nullptr; }
  double c(const std::string& k) const { return nucleo::valore(r_.contatori(), k); }

  Registro& r_;
  grafica::Icone& ic_;
  const grafica::Caratteri& f_;
  comandi::Banco& banco_;
  const Servizi& s_;
  int pagina_ = obiettivi;
  double tempo_ = 0, fermo_ = 0;
  // obiettivi
  std::vector<Gruppo> g_;
  size_t gruppo_ = 0, casella_ = 0;
  bool nella_griglia_ = false;
  // corse
  int quali_ = 0, canale_ = 0;
  std::vector<size_t> righe_;                      // dalla più recente
  size_t i_ = 0;
  std::string letta_;
  nucleo::Telemetria mia_, sua_;
  double cursore_ = 0;                             // m
  // statistiche
  int stat_ = 0, scorre_ = 0;
  int bestia_ = 0;
  std::vector<unsigned> dove_vive_;                // un bit per scenario
  std::vector<std::pair<std::string, double>> salti_, giorni_;      // il salto più lontano di ogni auto; i chilometri degli ultimi giorni in pista
  std::vector<std::pair<std::string, std::string>> auto_, piloti_, piste_;      // chiave e nome
};

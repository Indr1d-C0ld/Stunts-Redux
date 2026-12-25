#pragma once
// La schermata dell'assetto: le voci dell'auto scelta, un disegno tecnico che cambia con loro, e che cosa ne viene fuori. I numeri non sono
// stimati: a ogni cambiamento l'auto si prova davvero sul piazzale, in sottofondo. Tastiera, mouse o solo gamepad.
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <vector>

#include "comandi.hpp"
#include "gioco_assetti.hpp"
#include "grafica/carrozzeria.hpp"
#include "grafica/abitacolo.hpp"
#include "grafica/scritte.hpp"
#include "tasti.hpp"

namespace nucleo { struct ProvaAssetto; }

class SchermoAssetto {
 public:
  enum class Foglio : std::uint8_t { voci, azioni, pronti, consigli, scrivi, domanda };
  using Mostra = std::function<void(grafica::Tela&, const nucleo::Scheda&, int x, int y, int w, int h)>;      // disegna l'auto in un riquadro
  SchermoAssetto(const grafica::Caratteri& f, Assetti& a, comandi::Banco& b, const Servizi& s);
  ~SchermoAssetto();
  void apri(const nucleo::Scheda& serie, std::vector<grafica::Carrozzeria::Fianco> fianco, const std::string& mod = "");
  bool passo(const Tasti& t, double dt);           // falso: si esce
  void disegna(grafica::Tela& t, const grafica::Scritte& sc, const Mostra& mostra);
  bool scrive() const { return foglio_ == Foglio::scrivi; }
  Foglio foglio() const { return foglio_; }
  const nucleo::Assetto& ora() const { return ora_; }
  const nucleo::Scheda& regolata() const { return regolata_; }
  const nucleo::Voce* scelta() const;
  bool scegli(const std::string& voce);            // va su quella voce
  const nucleo::ProvaAssetto* misura(bool serie) const;       // nullptr finché non è pronta
  const std::string& avviso() const { return avviso_; }
  void ricorda();                                  // salva quello montato

 private:
  struct Zona { int x, y, w, h, id; std::string testo; bool spenta = false; };
  std::vector<Zona> bottoni(const grafica::Scritte& sc) const;
  std::vector<std::pair<std::string, int>> azioni() const;
  void fai(int id);
  void di(const std::string& s, double t = 4) { avviso_ = s; avviso_t_ = t; }
  void prova(const std::function<void()>& che);
  void monta(const nucleo::Assetto& a, const std::string& da, bool annullabile = true);
  void sposta(int scatti);
  void scrivi(const std::string& domanda, const std::string& ora, std::function<void(const std::string&)> poi);
  void misura_se_serve(double dt);
  std::string nome_ora() const;
  int cambiate(nucleo::Reparto r) const;
  int alto_riga() const { return 25; }
  void disegna_voci(grafica::Tela& t);
  void disegna_tavola(grafica::Tela& t, int x, int y, int w, int h);
  void tavola_gomme(grafica::Tela& t, int x, int y);
  void tavola_molle(grafica::Tela& t, int x, int y);
  void tavola_ammortizzatori(grafica::Tela& t, int x, int y);
  void tavola_cambio(grafica::Tela& t, int x, int y);
  void tavola_aria(grafica::Tela& t, int x, int y);
  void tavola_sua(grafica::Tela& t, int x, int y, int w);
  void disegna_misure(grafica::Tela& t, int x, int y, int w, int h, const nucleo::Scheda& s, const std::string& chiave, const nucleo::ProvaAssetto* intanto);
  void guarda();                                   // il foglio aperto propone un assetto: si prova anche quello
  void disegna_foglio(grafica::Tela& t, const grafica::Scritte& sc);

  const grafica::Caratteri& f_;
  Assetti& a_;
  comandi::Banco& banco_;
  const Servizi& s_;
  nucleo::Scheda serie_, regolata_;
  std::vector<grafica::Carrozzeria::Fianco> fianco_;
  std::string mod_;
  std::vector<nucleo::Voce> voci_;
  std::vector<std::vector<size_t>> reparti_;       // quali voci stanno in ogni reparto
  size_t reparto_ = 0;
  std::vector<size_t> riga_;                       // la voce scelta, reparto per reparto
  nucleo::Assetto ora_;
  std::string da_;
  mutable std::string nome_;                       // vuoto: da ricalcolare
  std::vector<std::pair<nucleo::Assetto, std::string>> storia_;
  bool sporco_ = false, tira_ = false;             // da salvare; il mouse tiene un cursore
  Foglio foglio_ = Foglio::voci;
  int voce_ = 0;
  std::vector<Assetti::Fatto> elenco_;
  double tempo_ = 0, avviso_t_ = 0, attesa_ = 0;
  std::string avviso_;
  // le prove sul piazzale
  using Prova = std::shared_ptr<nucleo::ProvaAssetto>;
  std::future<Prova> in_prova_;
  std::string chiave_prova_, chiave_serie_, chiave_ora_, chiave_mira_;
  nucleo::Scheda mira_;                            // l'auto come sarebbe con ciò che il foglio propone
  nucleo::Assetto mira_di_;
  bool mira_c_e_ = false;
  std::map<std::string, Prova> prove_;
  Prova ultima_;                                   // l'ultima fatta: resta a schermo, spenta, finché non arriva la nuova
  // scrivere
  std::string testo_, domanda_;
  bool intatto_ = false;
  std::function<void(const std::string&)> poi_;
  std::vector<std::pair<std::string, std::function<void()>>> risposte_;
};

#pragma once
// Le schermate del campionato: l'elenco, l'iscrizione, la stagione, l'arrivo di una tappa col giornale, la premiazione, l'albo d'oro,
// e il tavolo dove se ne costruisce uno proprio.
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "gioco_anteprima.hpp"
#include "gioco_archivio.hpp"
#include "gioco_campionato.hpp"
#include "grafica/icone.hpp"
#include "grafica/ritratto.hpp"
#include "grafica/abitacolo.hpp"
#include "grafica/scritte.hpp"
#include "nucleo/scheda.hpp"
#include "tasti.hpp"

grafica::Medaglia trofeo_di(int posto);            // la cornice di un trofeo: platino non si usa, dal quarto in giù è bronzo spento
void disegna_volto(grafica::Tela& t, const grafica::Album& album, grafica::Icone& ic, const std::string& pilota, int x, int y, int alta, const char* aria = "neutro");      // chi gioca è un casco
void disegna_pianta(grafica::Tela& t, const Anteprima& a, int x, int y, int lato, double tempo);

class SchermoCampionato {
 public:
  enum class Esito { resta, esci, corri, prova, assetto, ritiro };
  enum class Foglio { elenco, iscrizione, stagione, arrivo, finale, albo, tavolo };
  struct Mondo {                                   // ciò che vede del gioco; i puntatori restano buoni finché non si rileggono i dati
    const std::vector<nucleo::Scheda>* garage;
    const std::vector<nucleo::Stile>* piloti;
    const std::vector<Archivio::Voce>* piste;
    const grafica::Album* album;
    grafica::Icone* icone;
    std::function<const Anteprima&(size_t)> anteprima;
    std::function<bool(size_t)> pronta;            // l'anteprima è già fatta: se ne prepara una per quadro
    std::function<void(grafica::Tela&, size_t, int, int, int, int)> mostra;      // l'auto che gira, in un riquadro
    std::function<nucleo::Stagione(const nucleo::Campionato&, const std::string&)> iscrivi;
    std::function<void(const std::string&, double)> conta;
    std::function<bool(size_t)> regolata;          // quell'auto ha un assetto suo
  };
  SchermoCampionato(Campionati& c, const grafica::Caratteri& f, Servizi& s, Mondo m) : c_(c), f_(f), s_(s), m_(std::move(m)) {}
  void apri();                                     // l'elenco
  void apri_stagione(const std::string& chiave, bool arrivata = false);      // arrivata: si mostra l'ultima tappa corsa
  void attesa(const std::string& chiave);          // la tappa è finita ma gli altri stanno ancora correndo
  Esito passo(const Tasti& t, double dt);
  void disegna(grafica::Tela& t, const grafica::Scritte& sc);
  Foglio foglio() const { return foglio_; }
  const std::string& chiave() const { return chiave_; }                      // della stagione aperta
  std::string accanto() const;                     // l'avversario che si avrà vicino nella prossima tappa; vuoto: nessuno
  bool scrive() const { return scrive_; }
  void di(const std::string& s, double quanto = 4) { detto_ = s; detto_t_ = quanto; }

 private:
  void vai(Foglio f) { foglio_ = f; da_ = 0; sicuro_ = 0; }
  int pista(const std::string& nome) const;
  int auto_(const std::string& id) const;
  std::string nome_pilota(const std::string& id) const;
  std::string breve(const std::string& id) const;
  std::vector<std::string> piloti_iscritti() const;
  std::string difetto(const nucleo::Campionato& c) const;      // perché non si può correre: una pista o un'auto che manca
  Esito passo_tavolo(const Tasti& t);
  void nuova_tappa(size_t dove);
  void disegna_elenco(grafica::Tela& t, const grafica::Scritte& sc);
  void disegna_iscrizione(grafica::Tela& t, const grafica::Scritte& sc);
  void disegna_stagione(grafica::Tela& t, const grafica::Scritte& sc);
  void disegna_arrivo(grafica::Tela& t, const grafica::Scritte& sc);
  void disegna_finale(grafica::Tela& t, const grafica::Scritte& sc);
  void disegna_albo(grafica::Tela& t, const grafica::Scritte& sc);
  void disegna_tavolo(grafica::Tela& t, const grafica::Scritte& sc);
  void calendario(grafica::Tela& t, const nucleo::Campionato& c, const nucleo::Stagione* s, int x, int y, int w, int righe, int da, int scelta = -1);
  void piede(grafica::Tela& t, const std::string& s);
  std::string detto_auto(const nucleo::Campionato& c) const;

  Campionati& c_;
  const grafica::Caratteri& f_;
  Servizi& s_;
  Mondo m_;
  Foglio foglio_ = Foglio::elenco;
  size_t scelto_ = 0;                              // nell'elenco; l'ultimo è "nuovo"
  std::string chiave_;
  size_t quale_auto_ = 0;                          // fra le ammesse
  int accanto_ = -1;                               // -1: il più vicino in classifica; 0: nessuno; poi i piloti
  bool aspetta_ = false;
  nucleo::Stagione ultima_;                        // per la premiazione, quando è già nell'albo
  bool premia_ = false;
  double tempo_ = 0, da_ = 0, detto_t_ = 0;
  int sicuro_ = 0;                                 // un gesto che non si disfa va ripetuto: 1 ritiro dalla tappa, 2 abbandono, 3 cestino
  std::string detto_;
  size_t albo_ = 0;
  // il tavolo
  nucleo::Campionato b_;
  size_t riga_ = 0;
  bool scrive_ = false, intatto_ = false;
};

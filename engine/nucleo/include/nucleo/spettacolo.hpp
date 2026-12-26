#pragma once
// Lo spettacolo: una giuria che guarda la corsa, riconosce le acrobazie e dà punti. Come il cronista legge soltanto: la fisica non sa che c'è.
//   Le figure riuscite una dopo l'altra fanno una serie; ogni figura diversa alza il moltiplicatore. Un momento di calma e la serie si incassa;
//   un incidente la perde, una botta le toglie il moltiplicatore. Lo stesso pezzo di strada non paga due volte la stessa figura.
// Quanto vale ogni cosa sta in data/spettacolo/listino.txt: è un dato, e una mod può cambiarlo (con primati a parte).
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "nucleo/cronista.hpp"

namespace nucleo {

enum class Figura : std::uint8_t { salto, capriola, giro, vite, parete, slalom, deriva, piroetta, due_ruote, sorpasso, quante };
inline constexpr size_t FIGURE = static_cast<size_t>(Figura::quante);
const char* chiave(Figura f);

struct Listino {
  struct Voce { std::string nome, unita; double base = 0, per = 0, tetto = 0; };      // punti = base + per * misura, fino al tetto
  struct Firma { Figura f = Figura::salto; double volte = 1; std::string nome; };      // ciò che un'auto sa fare come nessun'altra: vale di più, e ha un nome suo
  std::array<Voce, FIGURE> voci;
  std::map<std::string, Firma> firme;              // per sigla dell'auto
  double respiro = 5, scatto = 0.5, massimo = 5;   // s fra una figura e l'altra; quanto sale il moltiplicatore, e fin dove
  static Listino leggi(const std::string& file);   // std::runtime_error con file, riga e motivo
  double punti(Figura f, double misura) const;
  std::string impronta() const;                    // cambia se cambia quanto vale qualcosa; i nomi non contano
};

// I punti per bronzo, argento, oro e platino su un percorso: vengono da ciò che la pista offre, quindi valgono anche per quelle costruite da chi gioca.
std::array<double, 4> soglie_spettacolo(const Percorso& p, const Listino& l);
int medaglia(const std::array<double, 4>& soglie, double punti);      // -1 se nessuna, 3 platino

class Giuria {
 public:
  explicit Giuria(Listino l = {}) : l_(std::move(l)) {}
  void da_capo() { *this = Giuria(std::move(l_)); }
  void passo(const Campo& c);                      // dopo ogni passo di gara
  void rimessa();                                  // subito dopo una rimessa in pista: la serie aperta è persa
  void referto(Referto& r) const;                  // aggiunge ciò che ha visto

  struct Colpo { Figura f = Figura::salto; double misura = 0, punti = 0, quando = -99; bool firma = false, pulito = false; };
  enum class Fine : std::uint8_t { niente, incassata, botta, persa };
  const Listino& listino() const { return l_; }
  std::string nome(const Colpo& c) const;          // con il nome proprio dell'auto, se è la sua figura
  double totale() const { return totale_; }        // incassati
  double aperta() const { return serie_; }         // punti della serie, senza moltiplicatore
  double volte() const { return volte_; }
  double resta() const { return respiro_ / l_.respiro; }      // 0..1 prima che la serie si incassi
  int figure() const { return figure_; }
  double migliore() const { return migliore_; }    // la serie più ricca
  const Colpo& ultimo() const { return ultimo_; }
  double ora() const { return ora_; }              // s da quando si guarda
  Fine come() const { return come_; }              // com'è finita l'ultima serie, quando, e quanto valeva
  double finita() const { return finita_; }
  double valeva() const { return valeva_; }

 private:
  bool paga(const Gara& g, Figura f, double misura, double stile = 1, bool pulito = false);
  void chiudi(Fine come);
  void zitta();                                    // ciò che era a metà non conta più
  Listino l_;
  std::string auto_;
  double ora_ = 0, totale_ = 0, serie_ = 0, volte_ = 1, respiro_ = 0, migliore_ = 0, finita_ = -99, valeva_ = 0;
  Fine come_ = Fine::niente;
  Colpo ultimo_;
  int figure_ = 0, perse_ = 0, puliti_ = 0, firme_ = 0;
  std::array<int, FIGURE> quante_{};
  std::array<bool, FIGURE> in_serie_{};
  int diverse_max_ = 0;
  std::array<double, FIGURE> pagato_ = [] { std::array<double, FIGURE> a{}; a.fill(-1e9); return a; }();      // m di percorso fin dove quella figura è già stata pagata
  Fase fase_ = Fase::semaforo;
  double botta_ = 0;
  bool in_botta_ = false;
  // a metà
  bool in_aria_ = false;
  double volo_ = 0, gira_[2]{}, posa_ = -1, struscia_ = 0, volo_m_ = 0, capriola_ = 0;      // posa: s dal tocco, in attesa di vedere se l'auto resta in piedi
  Vec3 stacco_;
  Tipo dentro_ = Tipo::rettilineo;
  bool intero_ = false, rovescia_ = false;
  double kmh_ = 0, dentro_s_ = 0, dentro_m_ = 0;
  double parete_ = 0, due_ = 0, deriva_s_ = 0, deriva_m_ = 0, deriva_a_ = 0, deriva_da_ = 0, dritta_ = 0;
  double giro_ = 0, angolo_ = 0;                   // rad: l'angolo di deriva srotolato, per i testacoda completi
  int sorpassi_ = 0;
};

}  // namespace nucleo

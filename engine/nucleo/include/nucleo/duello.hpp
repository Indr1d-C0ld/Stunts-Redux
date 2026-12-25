#pragma once
// Il duello: due gare complete sulla stessa strada, una per il giocatore e una per l'avversario, con gli urti fra le due auto,
// la scia e il distacco. L'avversario ha la stessa fisica, le stesse regole e le stesse penalità: nessun elastico, nessun aiuto.
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "nucleo/gara.hpp"
#include "nucleo/stile.hpp"

namespace nucleo {

struct Urto {                      // l'ultimo contatto fra le due auto
  Vec3 punto;
  double forza = 0;                // m/s tolti alla più leggera
  double quando = -1e9;            // s di orologio
};

// i momenti in cui l'avversario ha qualcosa da dire
enum class Momento : std::uint8_t { via, sorpassa, superato, contatto, incidente, vince, perde };
const char* nome(Momento m);       // la chiave delle battute in data/piloti

enum class Esito : std::uint8_t { in_corso, vinta, persa, pari };

class Duello {
 public:
  // il seme cambia gli errori di stima dell'avversario da una gara all'altra; a parità di seme la gara è identica
  Duello(const Pista& p, const Percorso& via, const Scheda& mia, const Scheda& sua, const Stile& stile, unsigned seme, Regole r = {});

  Gara io, lui;
  void passo(const Comandi& miei);
  void rimetti() { io.rimetti(&lui.auto_.pos); }
  void ricomincia(unsigned seme);

  const Stile& stile() const { return *stile_; }
  double distacco() const { return distacco_; }          // s, penalità comprese; positivo se il giocatore è avanti
  bool distacco_noto() const { return noto_; }
  Esito esito() const;                                   // vince il tempo, penalità comprese
  int contatti = 0;
  int sorpassi_miei = 0, sorpassi_suoi = 0;              // sul terreno, senza contare chi è uscito di strada
  Urto urto;
  double ora = 0;                                        // s dall'accensione del semaforo, non si ferma mai
  int detti = 0;                                         // quante battute finora; l'ultima è questa
  Momento detto = Momento::via;
  double detto_a = -1e9;                                 // valore di ora
  const std::string& battuta() const { return stile_->battuta(nome(detto), seme_ + static_cast<unsigned>(detti)); }
  const Comandi& comandi_suoi() const { return suoi_c_; }
  double scia_mia() const { return scia_mia_; }          // 0..1: quanta aria toglie chi sta davanti
  Vicino visto_da(const Gara& chi, const Gara& altro) const;
  unsigned long long impronta() const;

 private:
  void contatto();
  void sosta(const Gara& g, const Gara& altra, double& da, bool& tappo) const;
  bool non_conta(const Gara& g) const;                   // un ostacolo che non si può evitare: né urti né guida
  void dice(Momento m, double pausa);
  double scia(const Veicolo& davanti, Veicolo& dietro) const;
  void segna(const Gara& g, std::vector<double>& t) const;
  const Percorso* via_;
  std::shared_ptr<const Stile> stile_;
  Comandi suoi_c_;
  unsigned seme_ = 0;
  bool chiuso_ = false, partito_ = false;
  Fase prima_ = Fase::semaforo;
  std::optional<Pilota> pilota_;                         // un valore, come tutto il resto: un duello si può copiare com'è e riprendere da lì
  std::vector<double> miei_, suoi_;                      // orologio al primo passaggio, ogni 10 m
  double distacco_ = 0, scia_mia_ = 0, fermo_ = 0, meglio_ = 0, bloccato_ = 0, dal_contatto_ = 9, gia_avanti_ = 0;
  bool noto_ = false;
  double sosta_mia_ = 0, sosta_sua_ = 0;                 // s da fermi in una strettoia
  bool tappo_io_ = false, tappo_lui_ = false;
};

// Sovrapposizione fra due scocche: normale da b verso a, profondità e punto. Falso se non si toccano.
struct Incrocio { Vec3 normale, punto; double fondo = 0; };
bool incrocio(const Veicolo& a, const Veicolo& b, Incrocio& esito);

}  // namespace nucleo

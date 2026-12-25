#pragma once
// La registrazione di una gara. Il nastro conserva i comandi passo per passo e ciò che si è toccato strada facendo: con la stessa auto, la
// stessa pista e lo stesso seme la corsa torna identica, bit per bit, danni compresi. Accanto c'è la traccia: dov'era l'auto, venti volte al
// secondo. Serve al fantasma, che non si scontra con nessuno, e a rivedere una corsa vecchia se intanto la fisica è cambiata.
// Per tornare indietro si riparte da una copia della gara, presa ogni pochi secondi, e si rifanno i passi che mancano.
#include <array>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "nucleo/duello.hpp"
#include "nucleo/gara.hpp"

namespace nucleo {

struct Campo {                                     // chi corre: da solo o in due. Per chi registra è la stessa cosa
  Gara* sola = nullptr;
  Duello* due = nullptr;
  Gara& io() const { return due ? due->io : *sola; }
  Gara* lui() const { return due ? &due->lui : nullptr; }
  void passo(const Comandi& c) const { if (due) due->passo(c); else sola->passo(c); }
  void rimetti() const { if (due) due->rimetti(); else sola->rimetti(); }
  unsigned long long impronta() const { return due ? due->impronta() : sola->impronta(); }
};

struct Nastro {
  enum class Che : std::uint8_t { aiuti, severita, rimessa };
  struct Tratto { std::uint32_t da = 0; std::int16_t gas = 0, freno = 0, sterzo = 0; std::int8_t cambio = 0; bool mano = false; };      // da quel passo, finché non ne comincia un altro
  struct Evento { std::uint32_t passo = 0; Che che = Che::aiuti; std::uint8_t valore = 0; };                                              // succede prima di quel passo
  std::vector<Tratto> tratti;
  std::vector<Evento> eventi;
  std::uint32_t passi = 0;

  // i comandi come il nastro sa conservarli: gradini di un trentaduemillesimo. Si guida già con questi, così ciò che si rivede è ciò che è successo
  static Comandi arrotonda(const Comandi& c);
  static Comandi comandi(const Tratto& t);
  void aggiungi(const Comandi& c);
  void evento(Che che, std::uint8_t valore = 0) { eventi.push_back({passi, che, valore}); }
  size_t tratto(std::uint32_t passo) const;        // quale vale in quel passo
  void taglia(std::uint32_t a);                    // tiene i passi prima di `a`
  std::string byte() const;
  static Nastro leggi(const std::string& byte);    // std::runtime_error se è rovinato
  static std::uint8_t in_byte(const Aiuti& a) { return static_cast<std::uint8_t>((a.cambio_automatico ? 1 : 0) | (a.antibloccaggio ? 2 : 0) | (a.antislittamento ? 4 : 0) | (a.sterzo_assistito ? 8 : 0)); }
  static Aiuti da_byte(std::uint8_t b) { return {(b & 1) != 0, (b & 2) != 0, (b & 4) != 0, (b & 8) != 0}; }
};

struct Attimo {                                    // com'era l'auto in un istante, fra un fotogramma e l'altro
  Vec3 pos, vel;
  Quat q;
  std::array<double, 4> angolo{}, corsa{}, punta{};
  double giri = 0, velocita = 0, gas = 0, freno = 0, sterzo = 0, orologio = 0, penalita = 0, metri = 0;
  int marcia = 1;
  std::uint8_t appoggi = 0;                        // bit i: la ruota i tocca terra
  Fase fase = Fase::semaforo;
  void su(Veicolo& v) const;                       // mette l'auto così: per disegnarla, non per farla correre
};

class Traccia {
 public:
  static constexpr std::uint32_t OGNI = 24;        // passi fra due fotogrammi: un ventesimo di secondo
  void aggiungi(const Gara& g, const Comandi& c);
  bool vuota() const { return f_.empty(); }
  size_t quanti() const { return f_.size(); }
  void taglia(size_t quanti_) { if (quanti_ < f_.size()) f_.resize(quanti_); }
  void svuota() { f_.clear(); }
  Attimo a_passo(double passo) const;              // passi dall'inizio della registrazione
  Attimo a_orologio(double s) const;               // s dal verde, senza penalità
  double fine() const;                             // l'ultimo valore dell'orologio
  std::vector<std::pair<double, double>> passaggi() const;      // m percorsi e tempo a cui ci si è arrivati la prima volta, penalità comprese; tutti e due crescono
  double scarto(size_t i, const Gara& g) const;    // m fra il fotogramma i e dove sta l'auto
  std::string byte() const;
  static Traccia leggi(const std::string& byte);

 private:
  struct Fotogramma {                              // interi: in memoria e su disco è la stessa cosa
    std::array<std::int32_t, 3> pos{};             // 1/4096 m
    std::array<std::int16_t, 4> q{}, angolo{}, corsa{}, punta{};
    std::int16_t giri = 0, velocita = 0, sterzo = 0;
    std::uint8_t gas = 0, freno = 0, segni = 0;
    std::int8_t marcia = 1;
    std::int32_t orologio = 0, penalita = 0, metri = 0;          // ms, ms, mm
  };
  template <class F> static void colonne(F&& f);
  Attimo fra(size_t i, double t) const;            // dal fotogramma i verso il successivo
  static bool stacco(const Fotogramma& a, const Fotogramma& b);  // in mezzo l'auto è stata rimessa in pista
  std::vector<Fotogramma> f_;
};

struct Fatto {                                     // ciò che è successo di notevole: i segnalibri di chi rivede
  enum class Che : std::uint8_t { via, salto, botta, guasto, incidente, rimessa, sorpasso, superato, contatto, arrivo, arrivo_suo };
  std::uint32_t passo = 0;
  Che che = Che::via;
  double valore = 0;                               // s in aria, m/s persi, s di penalità, tempo finale
  std::string testo;                               // il pezzo rotto, la causa
};
const char* nome(Fatto::Che c);

// Registra mentre si corre, poi riporta la gara dove si vuole. Lavora sempre sulla stessa gara: chi la disegna non si accorge di nulla.
class Ripresa {
 public:
  explicit Ripresa(Campo c);                       // la gara è appena stata schierata
  void da_capo();                                  // è ricominciata: il nastro riparte da zero

  // registrare
  Comandi passo(const Comandi& c);                 // un passo di gara; restituisce i comandi com'è stato dato di usarli
  void rimetti();
  bool gira() const { return !fermo_ && !rivede_; }      // sta registrando: dopo l'arrivo, quando non succede più niente, si ferma

  // rivedere
  void apri();                                     // si guarda: il presente si mette da parte
  void chiudi();                                   // e si torna al presente
  bool aperta() const { return rivede_; }
  bool avanza(std::uint32_t quanti);               // passi del nastro; falso se è finito
  void vai(std::uint32_t passo);
  bool continua();                                 // da qui si torna a guidare: ciò che veniva dopo si butta. Falso se non si può
  std::uint32_t ora() const { return ora_; }
  std::uint32_t passi() const { return nastro_.passi; }
  const Comandi& comandi() const { return c_ora_; }
  bool staccato() { const bool s = stacco_; stacco_ = false; return s; }      // dall'ultima volta l'auto è saltata altrove: la telecamera la raggiunge di colpo

  // leggere un file: si rifà tutta la corsa. Vero se è tornata identica; altrimenti si rivede la traccia, senza danni
  // avanti riceve quanto è fatto, da 0 a 1; se risponde falso si lascia perdere
  bool ripercorri(Nastro n, Traccia mia, Traccia sua, unsigned long long impronta, double tempo_finale, const std::function<bool(double)>& avanti = {});
  bool esatta() const { return esatta_; }
  double scarto() const { return scarto_; }        // m: il più grande fra la corsa rifatta e quella registrata

  const Nastro& nastro() const { return nastro_; }
  const Traccia& mia() const { return mia_; }
  const Traccia& sua() const { return sua_; }
  const std::vector<Fatto>& fatti() const { return fatti_; }
  unsigned long long impronta() const { return fermo_ || rivede_ ? impronta_ : campo_.impronta(); }      // alla fine del nastro

 private:
  struct Istante { std::uint32_t passo = 0; std::shared_ptr<const Gara> sola; std::shared_ptr<const Duello> due; };
  Istante copia(std::uint32_t passo) const;
  void rimetti_com_era(const Istante& i);
  void un_passo();                                 // quello registrato che viene adesso
  void fotografa();
  void dopo();                                     // traccia e fatti, a passo fatto
  void annota(Fatto::Che c, double valore = 0, const std::string& testo = "", std::uint32_t indietro = 0);
  void mostra();                                   // senza rifare la corsa: l'auto dov'era
  struct Visti { Fase io = Fase::semaforo, lui = Fase::semaforo; int salti = 0, miei = 0, suoi = 0, contatti = 0; size_t dette = 0; double volo = 0, botta = 0; std::uint32_t botta_a = 0; size_t quale = 0; };

  Campo campo_;
  Nastro nastro_;
  Traccia mia_, sua_;
  std::vector<Fatto> fatti_;
  std::deque<Istante> istanti_;
  std::uint32_t ogni_ = 1200, ora_ = 0, da_fermo_ = 0;
  size_t tratto_ = 0, evento_ = 0;
  Istante presente_;
  Comandi c_ora_;
  Visti v_;
  unsigned long long impronta_ = 0;
  double finale_ = 0, scarto_ = 0;
  bool rivede_ = false, fermo_ = false, esatta_ = true, stacco_ = false;
};

// Il proprio giro migliore, che corre accanto: si vede e basta.
class Fantasma {
 public:
  explicit Fantasma(Traccia t, double finale = 0) : t_(std::move(t)), p_(t_.passaggi()), finale_(finale) {}
  Attimo dove(double orologio) const { return t_.a_orologio(orologio); }
  bool arrivato(double orologio) const { return orologio >= t_.fine(); }
  double tempo_a(double metri) const;              // s, penalità comprese; -1 se lì non c'è mai arrivato
  const Traccia& traccia() const { return t_; }
  double finale() const { return finale_; }        // s, il tempo della sua corsa; 0 se non è arrivato in fondo

 private:
  Traccia t_;
  std::vector<std::pair<double, double>> p_;
  double finale_ = 0;
};

}  // namespace nucleo

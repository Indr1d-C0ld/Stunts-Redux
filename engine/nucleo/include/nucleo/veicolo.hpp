#pragma once
// Il veicolo: un corpo a sei gradi di libertà che si torce, quattro ruote con una massa loro fra la molla della sospensione e
// quella della gomma, geometria dei bracci, scatola dello sterzo, motore, frizione, cambio, differenziali, freni e aerodinamica.
// Passo fisso, nessun numero casuale: stessi comandi, stessa corsa. Il progetto è in docs/ricerca/05_telaio_e_sospensioni.md.
#include <array>
#include <vector>

#include "nucleo/danni.hpp"
#include "nucleo/maglia.hpp"
#include "nucleo/mate.hpp"
#include "nucleo/meteo.hpp"
#include "nucleo/scheda.hpp"
#include "nucleo/sportelli.hpp"

namespace nucleo {

inline constexpr double PASSO = 1.0 / 480;   // s

struct Comandi {
  double gas = 0, freno = 0, sterzo = 0;     // 0..1, 0..1, -1 sinistra .. +1 destra
  bool freno_mano = false;
  int cambio = 0;                            // +1 o -1 per un solo passo
};

// Gli aiuti toccano comandi e centraline, mai le leggi della fisica.
struct Aiuti {
  bool cambio_automatico = true;
  bool antibloccaggio = true;                // anche alle auto che non l'avevano
  bool antislittamento = true;
  bool sterzo_assistito = true;              // non oltre l'angolo di deriva utile, controsterzo compreso
};

struct Ruota {
  double omega = 0;            // rad/s
  double angolo = 0;           // rad, per il disegno
  double sterzata = 0;         // rad
  double corsa = 0;            // m di compressione dalla massima estensione
  double carico = 0;           // N
  double ux = 0, uy = 0;       // m, deformazione della carcassa: è lo stato della gomma
  double rho = 0;              // scorrimento combinato: 1 al picco di aderenza
  double temperatura_freno = 40;
  double salita = 0;           // m/s del mozzo lungo l'alto dell'auto, nel mondo: la ruota ha una vita sua
  double molla = 0;            // N che la sospensione dà alla scocca
  double inclina = 0;          // rad, la cima della ruota verso destra rispetto alla scocca
  double punta = 0;            // rad, dove guarda davvero: sterzata, convergenza, corsa e boccole
  double schiaccia = 0;        // m di gomma schiacciata
  double rilievo = 0, ampiezza = 0;                  // m: quanto sporge il fondo lì sotto, e quanto è ruvido
  double laterale = 0, tiro = 0;                     // N della gomma lungo la destra e l'avanti dell'auto
  double gomma = 65;           // °C del battistrada
  double acqua = 0, galleggia = 0;                   // mm d'acqua lì sotto; 0..1 quanto la gomma ci naviga sopra
  bool contatto = false;
  Fondo fondo = Fondo::asfalto;
  Vec3 punto, normale;
};

class Veicolo {
 public:
  explicit Veicolo(const Scheda& s);

  void posa(const Vec3& suolo, const Quat& assetto);    // ferma, sulle ruote, col punto a terra sotto il baricentro
  void nuova();                                         // com'è uscita dalla fabbrica: freddi i freni, chiusi gli sportelli. Gli aiuti restano quelli scelti
  void lancia(double v);                                // già in moto a v m/s, nella marcia giusta
  void passo(const Comandi& c, const Maglia& mondo, double dt = PASSO);
  // N·s nel mondo, applicati a braccio m dal baricentro; `energia` J finiti in lamiera di quest'auto, `striscio` J di strofinio
  void colpisci(const Vec3& braccio, const Vec3& impulso, double energia = 0, double striscio = 0);
  double cedevolezza(const Vec3& braccio, const Vec3& n) const;       // 1/massa efficace di quel punto lungo n
  Vec3 velocita_di(const Vec3& braccio) const { return vel + cross(q.ruota(rot), braccio); }

  const Scheda& scheda() const { return s_; }
  Aiuti aiuti;
  Danni danni;                 // che cosa si è rotto, e che cosa cambia
  Sportelli sportelli;         // cofani e portiere rimasti senza serratura
  Vec3 aria;                   // m/s, velocità dell'aria dove passa l'auto: ferma, oppure trascinata da chi sta davanti

  Clima clima;                 // il tempo che fa in questo momento: lo dice la gara

  // stato
  Vec3 pos, vel;               // baricentro
  Quat q;
  Vec3 rot;                    // velocità angolare in assi auto
  std::array<Ruota, 4> ruote;  // 0 ant sx, 1 ant dx, 2 post sx, 3 post dx
  double giri_rad = 0;         // rad/s del motore
  double pressione = 0;        // 0..1 della sovralimentazione
  int marcia = 1;              // -1 retro, 0 folle
  double cambiata = 0;         // s che mancano
  bool entra(int g) const { return g <= 0 || !(danni.effetti().marce_rotte >> g & 1u); }      // la marcia g c'è ancora
  Vec3 dal_muso(const Vec3& braccio) const;             // un punto nel riferimento dei danni: x destra, y da terra, z distanza dal muso
  double gas_effettivo = 0;    // dopo gli aiuti
  double cremagliera = 0;      // rad alle ruote: dove sta la scatola dello sterzo, che insegue le mani
  double torsione = 0;         // rad fra avantreno e retrotreno
  double motore_piega = 0;     // rad del motore sui supporti

  // letture
  double giri() const { return giri_rad * 30 / PI; }
  double velocita() const { return dot(vel, avanti()); }
  double kmh() const { return velocita() * 3.6; }
  Vec3 avanti() const { return q.ruota({0, 0, 1}); }
  Vec3 alto() const { return q.ruota({0, 1, 0}); }
  Vec3 destra() const { return q.ruota({1, 0, 0}); }
  int appoggi() const { int n = 0; for (const auto& r : ruote) n += r.contatto; return n; }
  Vec3 g_auto() const { return acc_ / GRAVITA; }        // accelerazione propria in assi auto, in g (ferma: y = 1)
  double urto() const { return urto_; }                 // m/s tolti dall'ultimo passo di contatto della scocca
  double massa() const { return m_; }
  double picco_giri_su(int marcia_) const { return su_[static_cast<size_t>(marcia_ - 1)]; }
  double fatica() const { return fatica_; }              // Nm alle mani: ciò che le gomme rimandano nel volante
  double riposo(int i) const { return riposo_[static_cast<size_t>(i)]; }      // corsa da ferma, m
  double corsa_piena(int i) const { return fine_[static_cast<size_t>(i)]; }   // corsa a cui lavora il tampone, m
  double carico_fermo(int i) const { return carico0_[static_cast<size_t>(i)]; }
  double altezza_baricentro() const { return s_.massa.baricentro; }      // nel riferimento della scocca: quanto il baricentro sta sopra il fondo del disegno
  double sale(int i) const { return ruote[static_cast<size_t>(i)].corsa - riposo_[static_cast<size_t>(i)] - s_.reg.alza[i / 2]; }      // m di cui la ruota è salita nella scocca, rispetto a dov'è disegnata
  double bar(int i) const;                              // pressione della gomma adesso, calda com'è
  double rapporto(int marcia_) const;                   // totale motore-ruota, con segno
  Vec3 mozzo(int i) const;                              // centro ruota nel mondo
  Vec3 mozzo_auto(int i) const;                         // centro ruota in assi auto
  void impronta(Impronta& h) const;

 private:
  void trasmissione(const Comandi& c, double gas, double dt);
  void automatico(const Comandi& c, double dt);
  void scocca(const Maglia& mondo, double dt);
  void spingi(const Vec3& braccio, const Vec3& impulso);
  void sospensioni(const Maglia& mondo, double dt);
  double intemperie(const Ruota& r, size_t i, double v, double* galleggia = nullptr) const;

  Scheda s_;
  double m_, sospesa_ = 0, arretra_ = 0;                // kg; kg senza le ruote; m di cui il loro baricentro sta davanti a quello di tutto
  Vec3 inerzia_, inerzia_sospesa_;
  std::array<Vec3, 4> attacco_;                         // centro ruota tutto esteso, assi auto
  std::array<double, 4> k_{}, c_{}, base_{}, fine_{}, carico0_{}, raggio_{}, jr_{}, quota_{}, riposo_{}, mr_{}, kg_{}, cg_{}, libero_{}, svolta_{}, spinta_{}, carica_{}, tesa_{};
  double barra_[2]{}, anti_frena_[2]{}, anti_tira_[2]{};
  struct Gonfia { double x = 1, picco = 1, duro = 1, molle = 1, morde = 1; } gonfia_[2];      // che cosa cambia con la pressione: deriva di picco, rotolamento sul duro e sul molle, presa sul molle
  std::vector<Vec3> punti_, sani_;                      // gli spigoli della scocca, come sono ora e com'erano
  unsigned ammaccata_ = 0;                              // versione dei danni a cui corrispondono
  double potenza_ = 0, disco_ = 0;                      // W: ciò che il motore dà e ciò che la frizione brucia
  std::vector<double> su_;                              // giri/min di cambiata a pieno gas, per marcia
  double coppia_max_ = 0;
  double attesa_ = 0, retro_ = 0, taglio_ = 0, suolo_[2]{1, 1}, piede_ = 0, sterza_ = 0, fatica_ = 0, motore_va_ = 0, coppia_motore_ = 0;
  Vec3 acc_{0, GRAVITA, 0};
  std::array<bool, 4> battuta_{};                       // sotto c'è neve, ma sulla strada: poca e battuta
  double urto_ = 0, da_fuori_ = 0;                      // da_fuori: colpi di un'altra auto, contati al passo dopo
};

// Curva di aderenza normalizzata: 0 a zero, 1 al picco (rho = 1), circa 0,8 in pieno slittamento.
double curva_gomma(double rho);

}  // namespace nucleo

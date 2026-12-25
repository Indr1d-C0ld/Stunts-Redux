#pragma once
// I comandi del gamepad: azioni, tasti fisici, profili e loro libreria. Qui non c'è SDL: si prova senza un gamepad in mano.
// Un profilo è un file di testo (data/gamepad, oppure la cartella gamepad accanto ai primati): chiunque può scriverne uno.
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "grafica/scritte.hpp"
#include "piattaforma/sintesi.hpp"

namespace comandi {

enum class Azione : std::uint8_t {
  sterza_sx, sterza_dx, gas, freno, freno_mano, marcia_su, marcia_giu, guarda_sx, guarda_dx, guarda_dietro,
  rimetti, vista, pausa, danni, note, dati, specchio, cambio_auto, abs, trazione, sterzo_aiuto, fotografia, quante
};
inline constexpr size_t AZIONI = static_cast<size_t>(Azione::quante);
const char* nome(Azione a);                        // per lo schermo
const char* sigla(Azione a);                       // per i file

// i tasti si chiamano per posizione: sud è la A dell'Xbox, la croce della PlayStation, la B di Nintendo
enum class Fonte : std::uint8_t {
  nessuna, sud, est, ovest, nord, lb, rb, ls, rs, back, start, home, su, giu, sinistra, destra, extra, p1, p2, p3, p4, touch,
  lx_meno, lx_piu, ly_meno, ly_piu, rx_meno, rx_piu, ry_meno, ry_piu, lt, rt, quante
};
inline constexpr size_t FONTI = static_cast<size_t>(Fonte::quante);
const char* sigla(Fonte f);
constexpr bool analogica(Fonte f) { return f >= Fonte::lx_meno && f < Fonte::quante; }
constexpr bool levetta(Fonte f) { return f >= Fonte::lx_meno && f <= Fonte::ry_piu; }

enum class Famiglia : std::uint8_t { xbox, playstation, nintendo, muta, logitech, quante };      // disegno e lettere dei tasti
std::string scritta(Fonte f, Famiglia k);          // come si chiama quel tasto su quel gamepad

struct StatoPad {
  std::array<float, FONTI> v{};                    // 0..1, grezzo
  float di(Fonte f) const { return v[static_cast<size_t>(f)]; }
  float& di(Fonte f) { return v[static_cast<size_t>(f)]; }
};

struct Risposta {                                  // dalla corsa del comando alla sua forza
  double morta = 0.08, piena = 1.0, curva = 0.55;  // sotto `morta` niente, oltre `piena` tutto; curva 0: lineare, 0,9: dolcissima al centro
  double di(double x) const;
};

struct Profilo {
  std::string id, nome;
  Famiglia famiglia = Famiglia::xbox;
  std::string note;                                // due righe di avvertenze, mostrate nella schermata
  std::vector<std::string> riconosce;              // "2563:0526", oppure un pezzo del nome
  std::vector<std::string> mappe;                  // mappe di SDL per i gamepad che non conosce
  std::array<std::array<Fonte, 2>, AZIONI> legami{};
  Risposta sterzo, gas{0.04, 0.97, 0.0}, freno{0.04, 0.97, 0.25};
  double prontezza = 9;                            // corse complete al secondo dello sterzo; 0: immediato
  double vibra = 0.8, vibra_motore = 0.5, vibra_fondo = 0.8, vibra_gomme = 0.7, vibra_urti = 1.0;
  bool grilletti_a_scatto = false;                 // Switch: tutto o niente, quindi i pedali si muovono a tempo come con la tastiera
  bool conferma_a_est = false;                     // Nintendo: A sta a destra
  bool spia_giri = true;                           // luce del gamepad, dove c'è
  bool mio = false;                                // sta nella cartella di chi gioca
  std::string file;

  void schema(int quale);                          // classico, arcade, levette, mancino
  const std::array<Fonte, 2>& di(Azione a) const { return legami[static_cast<size_t>(a)]; }
  void lega(Azione a, int posto, Fonte f);         // toglie quel tasto a chi lo aveva
  std::vector<Azione> scoperte() const;            // azioni indispensabili rimaste senza tasto
  std::string testo() const;
};
inline constexpr int SCHEMI = 4;
const char* nome_schema(int s);
Profilo leggi_profilo(const std::string& testo, const std::string& id);         // le righe sbagliate si saltano

class Libreria {
 public:
  Libreria(const std::string& cartella, std::string mia);      // mia vuota: niente si salva
  const std::vector<Profilo>& profili() const { return p_; }
  Profilo& di(size_t i) { return p_[i]; }
  size_t trova(const std::string& id) const;                   // quello generico se non c'è
  // vince chi è stato scelto a mano; poi i codici, poi il nome, poi il tipo che SDL ha riconosciuto (la sigla di un profilo)
  size_t per(const std::string& chiave, unsigned fornitore, unsigned prodotto, const std::string& nome, const std::string& tipo) const;
  void ricorda(const std::string& chiave, const std::string& id);
  bool salva(Profilo& p);                          // nella cartella di chi gioca; quello di libreria resta com'era
  size_t copia(size_t i);                          // un profilo nuovo a partire da questo
  size_t ripristina(size_t i);                     // toglie la versione personale
  void mappa(const std::string& m);                // una mappa SDL fatta a mano: si ricorda
  const std::vector<std::string>& mappe() const { return mappe_; }
  void mod(std::vector<std::string> cartelle) { if (cartelle != mod_) { mod_ = std::move(cartelle); rileggi(); } }      // profili portati dalle mod: sopra quelli di libreria, sotto quelli di chi gioca

 private:
  void rileggi();
  void scrivi() const;
  std::string cartella_, mia_;
  std::vector<std::string> mod_;
  std::vector<Profilo> p_;
  std::map<std::string, std::string> scelti_;
  std::vector<std::string> mappe_;
};

struct Colpi {                                     // le azioni premute in questo quadro
  std::array<bool, AZIONI> v{};
  bool di(Azione a) const { return v[static_cast<size_t>(a)]; }
};

class Lettore {                                    // dal gamepad alla guida
 public:
  double sterzo = 0, gas = 0, freno = 0, mano = 0, sguardo = 0;          // sguardo: radianti, positivo a destra
  bool toccato = false;                            // qualcosa si è mosso davvero
  Colpi aggiorna(const StatoPad& s, const Profilo& p, double dt);
  void azzera() { *this = {}; }
  static double forza(const StatoPad& s, const Profilo& p, Azione a);    // 0..1, grezza

 private:
  std::array<bool, AZIONI> giu_{};
  double ds_ = 0, dg_ = 0, df_ = 0;                // la parte che viene da tasti tutto o niente
};

struct Vibrazione { float grave = 0, acuta = 0, grilletto_sx = 0, grilletto_dx = 0; };
class Tremito {                                    // da ciò che fa l'auto a ciò che sentono le mani
 public:
  Vibrazione di(const Suoni& s, const Profilo& p, double freno, double gas, double limitatore, double dt);
 private:
  double colpo_ = 0, tempo_ = 0, tira_ = 0, scatto_ = 0;
};

struct Misura {                                    // la taratura guidata: prima a riposo, poi a fondo corsa
  float riposo = 0, fondo_sx = 0, fondo_dx = 0, fondo_su = 0, fondo_giu = 0, lt = 0, rt = 0, lt_riposo = 0, rt_riposo = 0;
  void fermo(const StatoPad& s);
  void muovi(const StatoPad& s);
  bool completa() const;
  void applica(Profilo& p) const;
};

// Un gamepad che SDL non conosce: si leggono tasti e assi grezzi, e si insegna al gioco dov'è ogni cosa. Ne esce una mappa di SDL.
struct Grezzo { std::vector<bool> tasti; std::vector<float> assi; std::vector<std::uint8_t> cappelli; };
class Lezione {
 public:
  static int quanti();
  int passo() const { return passo_; }
  bool finita() const { return passo_ >= quanti(); }
  const char* domanda() const;                     // che cosa premere adesso
  void ascolta(const Grezzo& g);                   // la prima volta impara le posizioni di riposo
  void salta() { if (!finita()) { ++passo_; attende_ = true; } }
  std::string mappa(const std::string& guid, const std::string& nome) const;
  bool basta() const;                              // almeno A, B e la leva di sterzo

 private:
  int passo_ = 0;
  bool attende_ = false;                           // prima si lascia tutto, poi si passa al comando seguente
  Grezzo riposo_;
  std::vector<std::string> voci_;
};

struct Dispositivo {
  std::string chiave, nome, tipo;                  // chiave: il codice SDL del gamepad; tipo: sigla del profilo di famiglia
  unsigned fornitore = 0, prodotto = 0;
  bool conosciuto = true, senza_fili = false, vibra = false, luce = false;
  int batteria = -1;                               // per cento; -1 non si sa
  size_t profilo = 0;
};

struct Banco {                                     // ciò che il gioco e la finestra si dicono sui gamepad
  Banco(const std::string& cartella, std::string mia) : libreria(cartella, std::move(mia)) {}
  Libreria libreria;
  std::vector<Dispositivo> pad;
  int attivo = -1;                                 // l'ultimo toccato
  bool in_uso = false;                             // si sta guidando col gamepad e non con la tastiera
  StatoPad stato;
  Grezzo grezzo;
  Vibrazione prova;                                // la schermata dei comandi fa tremare il pad
  double prova_t = 0;
  std::vector<std::string> nuove_mappe;            // da consegnare a SDL
  bool riassegna = false;                          // i profili sono cambiati: ogni pad cerchi di nuovo il suo
  Profilo* profilo() { return attivo >= 0 && static_cast<size_t>(attivo) < pad.size() ? &libreria.di(pad[static_cast<size_t>(attivo)].profilo) : nullptr; }
};

grafica::Scritte scritte(const Profilo* p);        // come si chiamano i comandi nelle righe d'aiuto; senza profilo, la tastiera

}  // namespace comandi

#pragma once
// La bozza: una pista che si sta costruendo. Catalogo dei pezzi, regole di posa, penna che traccia la strada, terreno, ritagli,
// annulla e ripeti, controllo immediato, pista a caso, file e codice da condividere. Il formato resta il TRK di Stunts: 1802 byte.
#include <array>
#include <cstdint>
#include <deque>
#include <string>
#include <utility>
#include <vector>

#include "nucleo/pista.hpp"

namespace nucleo {

enum class Gruppo : std::uint8_t { strada, curve, quota, acrobazie, bivi, paesaggio, quanti };
const char* nome(Gruppo g);

struct Mattone {                                   // una famiglia di pezzi: gli stessi codici in quattro direzioni e fino a tre fondi
  const char *nome, *nota;
  Gruppo gruppo;
  std::array<std::array<std::uint8_t, 4>, 3> codici;           // [asfalto, terra, ghiaccio][quarti di giro in senso orario]; 0 se manca
  std::uint8_t dove;                               // bit: 1 in piano o sul colle, 2 sul pendio in asse, 4 sull'acqua
  int specchio;                                    // la famiglia vista allo specchio (se stessa se è simmetrica)
  int regola;                                      // come cambia il verso allo specchio: 0: -q, 1: 3-q, 2: 2-q
};
const std::vector<Mattone>& mattoni();
struct Posa { int mattone = -1, quarti = 0, fondo = 0; std::uint8_t codice() const; };
Posa posa_di(std::uint8_t codice);                 // mattone -1 se il codice non è un pezzo
std::uint8_t girato(std::uint8_t codice, int quarti);
std::uint8_t specchiato(std::uint8_t codice);      // destra e sinistra scambiate
int terreno_girato(int t, int quarti);
int terreno_specchiato(int t);

struct Bocca { Vec3 p, v; bool alto = false; double piega = 0; };         // un capo di strada: dove, verso dove esce, se può saltare, quanto pende a destra di chi esce
const std::vector<Bocca>& bocche(std::uint8_t codice, int terreno);       // coordinate dall'angolo sud-ovest della cella principale

struct Cella { int x = 0, z = 0; bool operator==(const Cella&) const = default; };
struct Guaio { Cella dove; int grado; std::string testo; };               // grado 1: attenzione; 2: così non si corre

struct Ritaglio {                                  // un pezzo di pista da copiare, girare, conservare come stampo
  struct Voce { std::uint8_t codice; int x, z; };
  int w = 0, h = 0;
  std::string nome;
  std::vector<Voce> pezzi;
  std::vector<std::uint8_t> terreno;               // w*h, vuoto se non lo porta con sé
  void gira();                                     // un quarto in senso orario
  void specchia();
  std::string testo() const;
  static bool leggi(const std::string& testo, Ritaglio& r);
};

struct Ricetta { unsigned seme = 1; int lunghezza = 1, acrobazie = 1, rilievi = 1, fondi = 0; };      // 0..2 (lunghezza), 0..3, 0..2, 0..2

class Bozza {
 public:
  std::array<std::uint8_t, LATO * LATO> celle{}, terreni{};
  int scenario = 0;
  std::string titolo, autore, note;
  double tempo_autore = 0;
  std::string auto_autore;

  static Bozza da_trk(const std::vector<std::uint8_t>& d);               // std::runtime_error se non va
  std::vector<std::uint8_t> trk() const;
  std::uint32_t firma() const;                     // cambia se cambia la strada o il terreno, non i testi
  std::string codice() const;                      // una riga da incollare in un messaggio
  std::string scheda() const;                      // titolo, autore, note, tempo: il file di testo accanto al TRK
  void leggi_scheda(const std::string& testo);     // se contiene il codice, legge anche la pista
  static bool da_codice(const std::string& testo, Bozza& b);             // cerca il codice in mezzo al testo

  std::uint8_t cella(int x, int z) const { return Pista::dentro(x, z) ? celle[n_di(x, z)] : std::uint8_t{0}; }
  int terreno(int x, int z) const { return Pista::dentro(x, z) ? terreni[n_di(x, z)] : 0; }
  bool testa(int x, int z, Cella& t) const;        // la cella principale del pezzo che copre questa
  static std::vector<Cella> impronta(std::uint8_t codice, int x, int z);
  bool puo(std::uint8_t codice, int x, int z, std::string* perche = nullptr) const;
  bool ci_sta(std::uint8_t codice, int x, int z) const;                   // soltanto il terreno, per il controllo
  int quanti(std::uint8_t da, std::uint8_t a) const;

  // ogni operazione comincia con segna(): è il punto a cui torna annulla
  void segna();
  bool annulla();
  bool ripeti();
  bool modificata() const { return modificata_; }
  void salvata() { modificata_ = false; }
  size_t passi() const { return prima_.size(); }

  bool posa(std::uint8_t codice, int x, int z, std::string* perche = nullptr);      // toglie ciò che copre
  bool togli(int x, int z);
  int strada(const std::vector<Cella>& giro, int fondo, bool larghe);     // la penna: celle una accanto all'altra; ritorna quante non si sono potute fare
  int colle(int x, int z, int raggio, bool su);    // ritorna quanti pezzi sono stati tolti perché non ci stavano più
  int acqua(int x, int z, int raggio, bool su);
  int spiana(int x, int z, int raggio);
  int tessera(int x, int z, int tipo);             // una cella di terreno com'è, senza sistemare i vicini
  int arreda(unsigned seme, double densita);       // alberi e case vicino alla strada, secondo lo scenario
  int spoglia();                                   // via tutto il paesaggio
  void svuota(bool anche_terreno);
  Ritaglio copia(int x0, int z0, int x1, int z1, bool con_terreno) const;
  int incolla(const Ritaglio& r, int x, int z);    // x, z: angolo sud-ovest; ritorna quanti pezzi non ci stavano
  void cancella(int x0, int z0, int x1, int z1);
  bool sposta(int dx, int dz);                     // tutta la pista; falso se uscirebbe
  bool genera(const Ricetta& r);                   // pista a caso, sempre chiusa

  std::vector<Guaio> guai() const;                 // controllo immediato, senza costruire la pista

 private:
  struct Stato { std::array<std::uint8_t, LATO * LATO> c, t; int s; };
  static size_t n_di(int x, int z) { return static_cast<size_t>(z * LATO + x); }
  Stato stato() const { return {celle, terreni, scenario}; }
  void torna(const Stato& s) { celle = s.c; terreni = s.t; scenario = s.s; modificata_ = true; }
  void metti(std::uint8_t codice, int x, int z);   // senza controlli
  int sgombera();                                  // toglie i pezzi che il terreno non regge più
  std::deque<Stato> prima_, dopo_;
  bool modificata_ = false;
};

}  // namespace nucleo

#pragma once
// Le figure di chi vive attorno alla pista: persone, animali, oggetti, cose che volano. Nessuna immagine: ognuna è uno scheletro di ossa,
// palle e scatole modellato nello spazio, poi ritratto da otto lati e ripassato con un contorno, come i fondali dipinti di una volta.
// In assi figura: x destra, y alto, z davanti a sé. Le misure sono in metri.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "grafica/tavolozza.hpp"
#include "grafica/trame.hpp"

namespace grafica {

struct Pt { float x = 0, y = 0, z = 0; };
inline Pt operator+(Pt a, Pt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Pt operator-(Pt a, Pt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Pt operator*(Pt a, float k) { return {a.x * k, a.y * k, a.z * k}; }

enum class Motivo : std::uint8_t { tinta, righe, bande, scacchi, fiori, fasce, macchie, spicchi, lana, stelle };
struct Colore {                                    // un colore, e magari un disegno di un secondo colore
  Rampa r = GRIGIO; float l = 8;
  Motivo m = Motivo::tinta;
  Rampa r2 = GRIGIO; float l2 = 12;
  bool acceso = false;                             // una luce: non prende ombra
};

class Scultore {
 public:
  Scultore(float largo, float alto, float densita, float giro, float china = 0.06f, float sotto = 0.04f);      // m, m, pixel per metro, rad da cui si guarda, rad dall'alto, m sotto i piedi
  void osso(Pt a, Pt b, float ra, float rb, const Colore& c);
  void palla(Pt c, Pt r, const Colore& t, float giro = 0, float china = 0);      // un ellissoide; giro attorno all'alto, china in avanti
  void scatola(Pt c, Pt mezzi, const Colore& t, float giro = 0);
  void telo(Pt a, Pt b, Pt c, Pt d, const Colore& t);                           // un quadrilatero sottile, visto da tutte e due le parti
  Figurina finisci(bool contorno = true) const;

 private:
  struct Punto { float d; Rampa r; float l; bool acceso; };
  void metti(int x, int y, float d, float nx, float ny, float nz, const Colore& c, Pt dove);
  Pt vista(Pt p) const { const float s = -p.x * cg_ + p.z * sg_, v = p.x * sg_ + p.z * cg_; return {s, p.y * cc_ - v * sc_, v * cc_ + p.y * sc_}; }      // destra, alto, verso chi guarda
  int w_, h_;
  float k_, cg_, sg_, cc_, sc_, piede_;
  std::vector<Punto> p_;
};

// ---- le persone ----------------------------------------------------------------------------------------------------
enum class Cappello : std::uint8_t { niente, berretto, paglia, cowboy, lana, coppola, tirolese, elmetto, fascia, foulard };
enum class Sopra : std::uint8_t { canotta, maglietta, camicia, giacca, cappotto, poncho, gilet };
enum class Sotto : std::uint8_t { pantaloni, corti, gonna };
enum class Porta : std::uint8_t { niente, binocolo, macchina, bandiera, cartello, ombrello, tromba, palloncino, bibita };
struct Vestito {                                   // com'è vestito un tipo di persona
  std::string nome;
  float peso = 1, alto = 1.74f;                    // quanto è comune; m
  Cappello cappello = Cappello::niente; Colore testa{GRIGIO, 8};
  Sopra sopra = Sopra::maglietta; Colore busto{BLU, 8};
  Sotto sotto = Sotto::pantaloni; Colore gambe{BLU, 5};
  Colore scarpe{GRIGIO, 4};
  Porta porta = Porta::niente;
  bool fischia = false;                            // un commissario, o chi per lui
};
enum class Atto : std::uint8_t { fermo, guarda, applaude, esulta, saluta, indica, spavento, corre, mostra, siede, siede_esulta, ombrello, riparo, bandiera, spegne, conteggio };
inline constexpr std::array<int, static_cast<size_t>(Atto::conteggio)> FOTOGRAMMI = {2, 1, 2, 2, 2, 1, 1, 4, 2, 1, 2, 1, 1, 4, 2};
enum class Drappo : std::uint8_t { giallo, verde, blu, scacchi, scivoloso, rosso, conteggio };      // le bandiere dei commissari

struct Ritaglio2 { Figurina f; float largo = 1, alto = 1, sotto = 0; };      // una figurina con le sue misure: m
using Giro = std::array<Ritaglio2, 8>;                                      // gli otto lati, da davanti girando verso la sua destra
struct Persona { std::array<std::vector<Giro>, static_cast<size_t>(Atto::conteggio)> atti; };

Persona vesti(const Vestito& v, std::uint32_t seme);                         // carnagione, capelli e corporatura vengono dal seme
Persona commissario(const Vestito& v, std::uint32_t seme, std::array<std::vector<Giro>, static_cast<size_t>(Drappo::conteggio)>& bandiere);

// ---- gli animali ---------------------------------------------------------------------------------------------------
enum class Specie : std::uint8_t {
  cavallo, bufalo, coyote, lepre, corridore, avvoltoio,                      // deserto
  fenicottero, gabbiano, ara, tartaruga, iguana, delfino,                    // tropicale
  stambecco, mucca, marmotta, cervo, volpe, sanbernardo, aquila,             // alpino
  piccione, cane, gatto, corvo,                                              // città
  pecora, maiale, gallina, oca, cicogna, rondine,                            // campagna
  conteggio
};
inline constexpr size_t SPECIE = static_cast<size_t>(Specie::conteggio);
enum class Fare : std::uint8_t { fermo, bruca, cammina, corre, riposa, vola, plana, conteggio };
inline constexpr std::array<int, static_cast<size_t>(Fare::conteggio)> PASSI_FARE = {1, 2, 4, 4, 1, 4, 1};
struct Razza {                                     // le abitudini di una specie
  const char* chiave;                              // nei file
  const char* nome;                                // da mostrare
  float alto;                                      // m, per capire da quanto lontano si vede
  float passo, corsa;                              // m/s
  float timido;                                    // m: quanto vicino lascia venire un'auto
  bool vola, in_acqua, notturno;
};
const Razza& razza(Specie s);
int specie(const std::string& chiave);             // -1 se non c'è
struct Animale { std::array<std::vector<Giro>, static_cast<size_t>(Fare::conteggio)> atti; };
Animale alleva(Specie s, std::uint32_t seme);      // il seme cambia il manto

// ---- le cose -------------------------------------------------------------------------------------------------------
enum class Cosa : std::uint8_t { balla, cono, transenna, gomme, ombrellone, sdraio, tenda, falo, faro, striscione, cassette, bidone, conteggio };
inline constexpr size_t COSE = static_cast<size_t>(Cosa::conteggio);
struct Arnese { const char* chiave; const char* nome; float raggio; bool leggero; };      // leggero: un'auto lo butta all'aria senza accorgersene
const Arnese& arnese(Cosa c);
int cosa(const std::string& chiave);
std::vector<Giro> foggia(Cosa c, int scenario, std::uint32_t seme);          // [0] in piedi, [1] rovesciata (solo se leggera); il falò ha quattro fiamme

enum class Volo : std::uint8_t { mongolfiera, dirigibile, aereo, elicottero, parapendio, aquilone, conteggio };
inline constexpr size_t VOLI = static_cast<size_t>(Volo::conteggio);
struct Velivolo { const char* chiave; const char* nome; float alto; float veloce; bool vento, notte; };      // vento: con il brutto tempo resta a terra
const Velivolo& velivolo(Volo v);
int volo(const std::string& chiave);
std::vector<Giro> velo(Volo v, std::uint32_t seme);                          // visti da sotto; l'elicottero ha due fotogrammi d'elica

// da stringa di dati
int rampa_di(const std::string& nome);             // "rosso"; "tifo" è il colore dell'auto; -1 se non c'è
int cappello_di(const std::string& n);
int sopra_di(const std::string& n);
int sotto_di(const std::string& n);
int porta_di(const std::string& n);
int motivo_di(const std::string& n);

}  // namespace grafica

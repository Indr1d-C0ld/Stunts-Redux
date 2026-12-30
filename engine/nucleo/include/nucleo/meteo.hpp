#pragma once
// Il tempo che fa e l'ora. Il tempo è una funzione del cronometro e l'acqua sulla strada una funzione del posto: niente caso, niente stato
// da ricordare. Così una corsa si rifà identica, la pozza che si vede è quella che si sente sotto le ruote, e chi gareggia contro la vede anche lui.
// L'ora cambia la luce e basta: i primati di notte sono gli stessi del giorno. Il tempo cambia la strada, e ha primati suoi.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/maglia.hpp"
#include "nucleo/mate.hpp"
#include "nucleo/scheda.hpp"

namespace nucleo {

struct Clima {                     // com'è in un certo istante
  bool attivo = false;             // falso: la giornata di sempre, e la fisica non se ne occupa
  double pioggia = 0;              // mm all'ora
  double film = 0;                 // mm d'acqua sull'asfalto piano, pozze escluse
  double neve = 0, sabbia = 0;     // 0..1
  double aria = 25;                // °C
  double densita = 1;              // dell'aria, rispetto ai 25 °C
  Vec3 vento;                      // m/s
};

struct Meteo {
  enum class Che : std::uint8_t { sereno, nuvoloso, nebbia, pioviggine, pioggia, temporale, asciuga, scroscio, neve, sabbia };
  enum class Ora : std::uint8_t { solita, alba, giorno, tramonto, notte };
  static constexpr int QUANTI = 10, ORE = 5;
  Che che = Che::sereno;
  Ora ora = Ora::solita;

  bool operator==(const Meteo&) const = default;
  bool asciutto() const { return che == Che::sereno || che == Che::nuvoloso || che == Che::nebbia; }      // la strada è quella di sempre
  bool solito() const { return *this == Meteo{}; }
  bool bagna() const { return che >= Che::pioviggine && che <= Che::scroscio; }
  bool cambia() const { return che == Che::asciuga || che == Che::scroscio; }                              // la strada non resta com'è alla partenza
  Clima clima(double s) const;     // s dall'accensione del semaforo
  Clima peggio() const;            // il momento peggiore: quello su cui si fa i conti chi non rischia
  std::string chiave() const;      // "pioggia": per i file e per i primati; vuota se la strada è asciutta
  bool possibile(int scenario) const;      // la neve ai tropici no
};
std::string chiave_pista(std::string nome);                         // il nome del file senza spazi: nei file dei tempi una chiave è una parola sola
std::string con_meteo(const std::string& pista, const Meteo& m);      // "DEFAULT%pioggia": con che nome si conservano i primati di quella strada in quelle condizioni
const char* chiave(Meteo::Che c);  // "sereno", "pioggia"...
const char* chiave(Meteo::Ora o);
const char* nome(Meteo::Che c);    // da mostrare
const char* nome(Meteo::Ora o);
bool leggi(const std::string& k, Meteo::Che& c);
bool leggi(const std::string& k, Meteo::Ora& o);

// mm d'acqua in quel punto della strada: il velo, più ciò che si raccoglie dove il fondo è basso. Sul ripido scorre via, nei tubi non piove
double acqua_in(const Vec3& p, double su, Mat m, const Clima& c);
// Lo stesso conto, già fatto per chi disegna: 512 x 512 celle da 20 cm, mm in più che le pozze aggiungono al velo quando il fondo è zuppo.
// Si legge in ((x + 0,37 y) / 0,2, (z + 0,61 y) / 0,2), che si ripete.
const std::vector<float>& conche();
// che fondo c'è davvero sotto le ruote: la neve copre ciò che sta all'aperto e non è ripido
Fondo fondo_in(Mat m, double su, const Clima& c);
// quanta aderenza resta, da 0 a 1, con quei mm d'acqua a v m/s; bar: la pressione della gomma. In `galleggia` quanto la ruota sta navigando
double presa_bagnata(Fondo f, const Scheda& s, double mm, double v, double bar, double* galleggia = nullptr);
inline constexpr double SPAZZATA = 1.22;      // la neve sulla strada è poca, battuta e col sale: tiene più di quella dei campi
inline constexpr double SABBIA_PRESA = 0.90;  // un velo di sabbia sull'asfalto

// I fulmini del temporale: sempre gli stessi agli stessi secondi. `lontano` in metri: il tuono arriva dopo.
struct Fulmine { double quando, lontano; };
Fulmine fulmine(int quale);                    // da zero in su, uno ogni nove secondi o giù di lì
double lampo(const Meteo& m, double t);        // 0..1: quanto è acceso il cielo

// Le gomme per quel tempo. Chi corre con le slick, se piove, trova montate quelle da pioggia; chi ne ha da neve, se nevica, quelle.
// Se chi gioca ha scelto lui le gomme nell'assetto non si tocca niente.
Scheda monta(const Scheda& s, const Meteo& m);

}  // namespace nucleo

#pragma once
// Il percorso: collega i tratti dal traguardo al traguardo, calcola la linea ideale e, per una data auto,
// le velocità che la fisica consente. Da qui nascono il cronometro, il pilota automatico e le note del navigatore.
#include <string>
#include <utility>
#include <vector>

#include "nucleo/meteo.hpp"
#include "nucleo/pista.hpp"
#include "nucleo/scheda.hpp"
#include "nucleo/stile.hpp"

namespace nucleo {

inline constexpr double PASSO_VIA = 2.0;   // m fra due punti del percorso

struct PuntoVia {
  Vec3 c, d, a, v;           // centro della strada, destra, alto, avanti
  double m = 0;              // mezza larghezza utile
  Tipo tipo = Tipo::rettilineo;
  Mat fondo = Mat::asfalto;
  bool volo = false;
  double n = 0;              // scarto della linea ideale dal centro
  double sx = 0, dx = 0;     // fin dove si può spostare chi sorpassa: scarto minimo e massimo dal centro
  Vec3 linea;                // punto della linea ideale
  double kl = 0, kn = 0;     // curvatura della linea ideale: di lato (positiva a destra) e verso l'alto della strada
};

struct Salto { size_t stacco, arrivo; double vuoto; double pend_stacco, pend_arrivo; double dislivello = 0; };

struct Nota {                // una nota del navigatore
  size_t indice;             // punto del percorso a cui si riferisce
  std::string testo;
  double minima = 0, massima = 0;   // km/h; 0 se non c'è limite
};

struct Percorso {
  std::vector<PuntoVia> via;        // giro chiuso
  std::vector<Salto> salti;
  double lunghezza = 0;
  bool chiuso = false;
  std::string difetto;              // perché non si chiude
  Vec3 fermo;                       // e dove: l'ultimo punto raggiunto
  static Percorso traccia(const Pista& p);
  size_t vicino(const Vec3& pos, size_t intorno, size_t finestra) const;   // punto più vicino cercando attorno a un indice
  size_t vicino(const Vec3& pos) const;
};

struct Andatura {                   // velocità in m/s punto per punto
  std::vector<std::pair<double, double>> finestre;   // m/s, per ogni salto: da quando si arriva di là a quando si atterra oltre la rampa
  std::vector<double> massima, minima;
  double spinta = 0;                // m/s2, quanto il motore spinge davvero in salita: serve ai consigli del navigatore
  double giro_stimato = 0;          // s, a velocità massima ovunque: limite inferiore
};
// margine 1 = tutta l'aderenza; un pilota prudente usa 0,8. Con uno stile il margine cambia da elemento a elemento, e il seme decide gli errori di stima.
Andatura calcola_andatura(const Percorso& p, const Scheda& s, double margine, const Stile* stile = nullptr, unsigned seme = 0, const Meteo& meteo = {});
std::vector<Nota> note_navigatore(const Percorso& p, const Andatura& a);

}  // namespace nucleo

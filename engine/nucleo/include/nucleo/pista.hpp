#pragma once
// La pista: legge un TRK di Stunts (1802 byte) e costruisce il mondo in metri.
// Dal gioco del 1990 vengono la griglia, i codici e le misure in pianta; superfici, raccordi e profili sono nuovi.
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/maglia.hpp"

namespace nucleo {

// Scala misurata sulla dimostrazione DOS: 7,33 unità al secondo per ogni mph, cioè un quinto di piede per unità.
inline constexpr int LATO = 30;
inline constexpr double CELLA = 62.45;                 // m, lato di una cella (1024 unità)
inline constexpr double UNITA = CELLA / 1024;          // m
inline constexpr double MEZZA_STRADA = 120 * UNITA;    // m, metà carreggiata: 7,32
inline constexpr double SCALA_RILIEVI = 0.5;           // le quote originali darebbero rampe medie al 44%
inline constexpr double PIANO = 450 * UNITA * SCALA_RILIEVI;   // m, quota di colline e viadotti: 13,72
inline constexpr double RAGGIO_TUBO = 117.5 * UNITA;   // m
inline constexpr double RACCORDO = 22.0;               // m, raccordo verticale ai piedi e in cima alle rampe

enum class Tipo : std::uint8_t {
  rettilineo, curva_stretta, curva_larga, chicane, incrocio, bivio, traguardo, rampa, viadotto, curva_viadotto,
  raccordo_sopraelevato, sopraelevata, curva_sopraelevata, giro_della_morte, galleria, imbocco_tubo, tubo, tubo_ostruito,
  avvitamento, chiocciola, autostrada, slalom, volo
};
const char* nome(Tipo t);

struct Sezione {                 // un taglio trasversale della strada
  Vec3 c, d, a;                  // centro, destra, alto (unitari)
  double m = MEZZA_STRADA;       // mezza larghezza utile
  double conca = 1;              // 0..1: quanto della gronda e delle sponde c'è in questo taglio
};

struct Tratto {                  // un modo di attraversare un elemento
  std::vector<Sezione> sez;
  Tipo tipo = Tipo::rettilineo;
  Mat fondo = Mat::asfalto;
  int elemento = -1;
  bool alto = false;             // il capo può finire nel vuoto
};

enum class Arredo : std::uint8_t { palma, cactus, albero, cartello_sx, cartello_dx };
struct Sagoma { Vec3 base; double largo, alto; Arredo cosa; std::uint32_t seme; };

struct Ostacolo { Vec3 centro; double mezza; };          // uno sbarramento di traverso sulla strada

struct Elemento { std::uint8_t codice; int colonna, riga; double base; };

struct Traguardo { Vec3 centro, avanti, destra; double mezza = MEZZA_STRADA; bool valido = false; };

class Pista {
 public:
  static Pista leggi(const std::string& file);                                  // std::runtime_error se il file non va
  static std::vector<std::string> elenco(const std::string& cartella);           // i file TRK, in ordine di nome
  static std::string trova(const std::string& cartella, const std::string& nome);   // senza badare alle maiuscole
  static Pista pezzo(std::uint8_t codice, int terreno = 0);       // un solo elemento, senza suolo, col centro nell'origine: per i cataloghi e l'editor
  static int ingombro(std::uint8_t codice);                       // bit 1: due colonne verso est; bit 0: due righe verso sud
  static Pista costruisci(const std::vector<std::uint8_t>& trk, const std::string& nome);

  std::string nome;
  int scenario = 0;              // 0 deserto, 1 tropicale, 2 alpino, 3 città, 4 campagna
  std::array<std::uint8_t, LATO * LATO> celle{}, terreni{};     // indice z*30 + x, z verso nord
  Maglia maglia;
  std::vector<Elemento> elementi;
  std::vector<Tratto> tratti;
  std::vector<Sagoma> sagome;
  std::vector<Vec3> mulini;      // mozzi delle pale, da animare
  std::vector<Ostacolo> ostacoli;
  Traguardo traguardo;

  std::uint8_t cella(int x, int z) const { return dentro(x, z) ? celle[static_cast<size_t>(z * LATO + x)] : std::uint8_t{0}; }
  std::uint8_t terreno(int x, int z) const { return dentro(x, z) ? terreni[static_cast<size_t>(z * LATO + x)] : std::uint8_t{0}; }
  static bool dentro(int x, int z) { return x >= 0 && z >= 0 && x < LATO && z < LATO; }
};

double quota_terreno(int tipo, double x, double z, Vec3* n = nullptr);      // m, con x e z in 0..1 dentro la cella

// Profilo di una salita alta `alto` e lunga una cella, con raccordi parabolici (cima = 0 se finisce nel vuoto).
double profilo(double t, double alto, double piede = RACCORDO, double cima = RACCORDO);
double pendenza(double t, double alto, double piede = RACCORDO, double cima = RACCORDO);

}  // namespace nucleo

#pragma once
// La tavolozza: 16 rampe da 16 toni, dal buio alla luce, con la tinta che gira (ombre fredde, luci calde).
// Ogni scenario ha le sue; la rampa VERNICE è il colore dell'auto. Le tabelle di foschia portano ogni colore verso l'orizzonte.
#include <array>
#include <cstdint>
#include <string>

#include "nucleo/mate.hpp"
#include "nucleo/meteo.hpp"
#include "nucleo/strati.hpp"

namespace grafica {

enum Rampa : std::uint8_t { GRIGIO, CIELO, PRATO, SUOLO, CHIOMA, ROCCIA, ACQUA, ROSSO, ARANCIO, BLU, VERDE, LEGNO, CEMENTO, VETRO, ROSA, VERNICE };
constexpr std::uint8_t tinta(Rampa r, int l) { return static_cast<std::uint8_t>(r * 16 + (l < 0 ? 0 : l > 15 ? 15 : l)); }

struct Tavolozza {
  std::array<std::uint32_t, 256> rgb{};                        // 0xRRGGBB
  std::array<std::array<std::uint8_t, 256>, 17> foschia{};     // livello 0..16
  nucleo::Vec3 sole;                                           // verso il sole
  float ambiente = 0.42f, diretta = 0.62f;                     // luce del cielo e del sole
  float visibilita = 1500;                                     // m a cui la foschia copre due terzi
  int scenario = 0;
  float nubi = 1, stelle = 0;                                  // 1 e 0 sono quelle di sempre: le cambiano le mod
  bool luna = false;
  float buio = 0;                                              // 0 giorno pieno, 1 notte: da un quinto in su si accendono i fari
  float coperto = 0;                                           // 1: il sole e le stelle non si vedono
  bool arcobaleno = false;
  nucleo::Meteo meteo;
  static Tavolozza crea(int scenario, const std::string& colore_auto, const nucleo::Meteo& meteo = {}, bool in_mostra = false);      // in_mostra: la foschia non porta mai alle rampe dei campioni, e foschia[0] dice con che cosa sostituirle
};
// Due colori mescolati e riportati al più vicino della tavolozza: [0] un quarto del secondo, [1] metà. Indice: primo * 256 + secondo.
using Miscele = std::array<std::vector<std::uint8_t>, 2>;
Miscele miscele(const Tavolozza& t);
std::vector<std::uint8_t> miscele_vetro(const Tavolozza& t);      // la stessa cosa per i soli sedici toni del vetro, a un quarto, metà e tre quarti
inline constexpr std::array<Rampa, 3> CAMPIONI = {CHIOMA, ACQUA, CEMENTO};      // nella carrozzeria si liberano: ci vanno i colori fra cui scegliere
bool e_tinta(const std::string& c);                              // #rrggbb
std::uint32_t rgb_auto(const std::string& colore);               // il tono pieno di un colore di carrozzeria, con la sua finitura
void rampa_auto(Tavolozza& t, const std::string& colore);       // rifà la sola rampa VERNICE: per vedere subito una tinta che si sta scegliendo
std::string nome_vicino(const std::string& colore);              // a quale dei nove colori col nome somiglia di più
const char* nome_scenario(int s);

// Gli scenari delle mod: scenari/deserto.txt, tropicale, alpino, citta, campagna. Cambiano i colori, la luce e il cielo; le forme restano.
void carica_scenari(const nucleo::Strati& dati);               // std::runtime_error con file, riga e motivo; vale per le tavolozze create da qui in poi
void prova_scenario(const std::string& file);                  // lo legge senza usarlo
int numero_scenario(const std::string& chiave);                // -1 se non è uno dei cinque
std::string testo_scenario(int quale);                         // quello del gioco, pronto da modificare

}  // namespace grafica

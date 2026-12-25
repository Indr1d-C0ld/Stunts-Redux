#pragma once
// I mezzi fermi attorno alla pista: soccorsi, televisione, venditori, contadini. Ognuno è un modellino di cartone: poche forme, e sopra le
// quattro viste dipinte a trentadue pixel per metro. Stanno lontani dalla strada e non sono solidi: la pista resta quella del 1990.
#include <memory>
#include <string>

#include "grafica/scena.hpp"

namespace grafica {

enum class Mezzo : std::uint8_t { ambulanza, autopompa, attrezzi, tv, gelati, pickup, corriera, taxi, trattore, roulotte, conteggio };
inline constexpr size_t MEZZI = static_cast<size_t>(Mezzo::conteggio);
const char* chiave(Mezzo m);
const char* nome(Mezzo m);
int mezzo(const std::string& chiave);              // -1 se non c'è
struct Modellino { Modello m; double lungo, largo, alto; nucleo::Vec3 lampeggia; };      // m; lampeggia: dove sta la luce blu, y = 0 se non ce l'ha
std::shared_ptr<const Modellino> modellino(Mezzo m, std::uint32_t seme);

}  // namespace grafica

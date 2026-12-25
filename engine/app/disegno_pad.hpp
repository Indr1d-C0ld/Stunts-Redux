#pragma once
// Il gamepad in pixel art, visto dall'alto: ogni famiglia ha la sua scocca, i tasti si muovono con quelli veri.
#include "comandi.hpp"
#include "grafica/abitacolo.hpp"
#include "grafica/tela.hpp"

// cx, cy: centro della scocca; il disegno occupa circa 400 x 270 pixel. `scelta` lampeggia.
void disegna_pad(grafica::Tela& t, const grafica::Caratteri& f, int cx, int cy, comandi::Famiglia k, const comandi::StatoPad& s, comandi::Fonte scelta, comandi::Fonte altra, double tempo);

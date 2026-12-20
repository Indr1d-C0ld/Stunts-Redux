// Simula il ciclo libretro su una mappa separata, verificando il ripristino.
#include "ponte.cpp"
#include <cassert>
constexpr unsigned segmento = 0x10000;
unsigned atteso;
extern "C" void retro_run() { assert(dos[segmento + 0x95e0] == atteso); }
int main() {
  std::vector<uint8_t> memoria(640 * 1024);
  dos = memoria.data();
  dos_size = memoria.size();
  uint8_t tab[] = {120, 75, 50,  40, 30, 20, 60, 40,
                   20,  90, 115, 20, 30, 70, 80, 50};
  auto p = dos + segmento;
  memcpy(p + 0x95e0, tab, 16);
  p[0x923a] = 1;
  auto iniziale = memoria;
  atteso = 88;
  duello(segmento, 1, 88);
  passo(0, 0, 0, 0);
  assert(memoria == iniziale);
  atteso = 120;
  passo(0, 0, 0, 0);
  for (unsigned off :
       {0xa642, 0x926a, 0x923a, 0x95e2, 0x8e76 + 201, 0x8f46 + 201}) {
    p[off] ^= 2;
    duello(segmento, 1, 88);
    passo(0, 0, 0, 0);
    p[off] ^= 2;
  }
  assert(memoria == iniziale);
}

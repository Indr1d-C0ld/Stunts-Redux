#pragma once
// Una pista vista dall'alto, per i menu: terreno, celle, percorso e che cosa ci si trova.
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

struct Anteprima {
  bool pronta = false;
  std::string difetto;
  int scenario = 0;
  double lunghezza = 0;
  int salti = 0, giri = 0, viti = 0, tubi = 0, curve = 0;
  std::vector<std::pair<float, float>> via;        // 0..1 nella griglia
  std::vector<std::uint8_t> celle, terreni;
};
Anteprima fai_anteprima(const std::string& file, const std::string& titolo);      // la costruisce: qualche decimo di secondo

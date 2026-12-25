#pragma once
// I ritratti dei sei avversari: BMP a 256 colori in data/piloti/ritratti, fatti dal nostro scultore (strumenti/volti.cpp).
//   <ID>_grande.bmp              usa le 96 caselle dei colori del mondo: si mostra solo nella schermata di scelta, che non disegna strade
//   <ID>_neutro, _lieto, _cupo   piccoli, solo con le rampe uguali in ogni scenario: vanno bene anche in gara
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "nucleo/strati.hpp"

namespace grafica {

struct Immagine {
  int w = 0, h = 0;
  std::vector<std::uint8_t> p;
  std::array<std::uint32_t, 256> rgb{};
  static Immagine bmp(const std::string& file);      // std::runtime_error se non è un BMP a 8 bit senza compressione
  void disegna(Tela& t, int x, int y, int da_y = 0, int righe = -1) const;
};

struct Album {                                       // tutti i ritratti di una cartella; chi manca non si disegna
  explicit Album(const std::string& cartella, const std::vector<std::string>& sigle);
  Album(const nucleo::Strati& dati, const std::vector<std::string>& sigle);      // cerca in piloti/ritratti/
  const Immagine* grande(const std::string& id) const { return cerca(id + "_grande"); }
  const Immagine* piccolo(const std::string& id, const char* aria = "neutro") const { return cerca(id + "_" + aria); }
 private:
  const Immagine* cerca(const std::string& k) const { const auto i = foto_.find(k); return i == foto_.end() ? nullptr : &i->second; }
  std::map<std::string, Immagine> foto_;
};

inline constexpr int PRIMO_COLORE = 16, COLORI_RITRATTO = 96;       // le caselle da CIELO ad ACQUA

struct Livrea { Rampa rampa = VERNICE; float chiaro = 8.4f; };       // un colore di carrozzeria su una rampa fissa
Livrea livrea_di(const std::vector<std::string>& colori, const std::string& gia_preso);

}  // namespace grafica

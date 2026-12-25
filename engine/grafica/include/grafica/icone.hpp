#pragma once
// Le icone degli obiettivi. Non sono immagini: ognuna è una riga di testo che dice quali oggetti si vedono e dove, e il gioco la disegna
// quando serve, a 48 o a 96 pixel. Gli oggetti stanno in data/icone/*.txt, fatti di forme semplici: una mod può aggiungerne e comporre le sue.
// Una luce sola, da in alto a sinistra; il volume viene dalla distanza dal bordo; un contorno scuro per oggetto.
// Si usano soltanto le nove rampe uguali in ogni scenario: un'icona si può mostrare anche in gara.
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "nucleo/strati.hpp"

namespace grafica {

struct Medaglia {                                  // come si presenta: la forma della cornice e lo smalto dicono la categoria, il metallo il grado
  std::string forma = "tondo", trama = "raggi";    // tondo, ottagono, scudo, esagono, quadrato, dentato, cartello, targa, coccarda; raggi, griglia, righe, rombi, diagonali, maglie, punti, onde, stelle
  Rampa smalto = BLU;
  int grado = 0;                                   // 0 bronzo, 1 argento, 2 oro, 3 platino
  static bool forma_nota(const std::string& s);
  static bool trama_nota(const std::string& s);
  static int rampa(const std::string& nome);       // una delle nove, o -1
};

class Icone {
 public:
  static constexpr std::uint8_t VUOTO = 255;       // il pixel che non c'è: nessuna icona usa l'ultimo tono della vernice
  struct Disegno { int lato = 0; std::vector<std::uint8_t> p; };

  explicit Icone(const nucleo::Strati& dati);      // std::runtime_error con file, riga e motivo
  ~Icone();
  Icone(Icone&&) noexcept;
  Icone& operator=(Icone&&) noexcept;
  static void prova(const std::string& file);      // legge un file di oggetti senza usarlo: per controllare una mod

  // scena: "volante; saetta 8 -8 *0.5 @20 ~" — oggetti dal fondo al primo piano: posto, grandezza, gradi, specchiato. lato: 48 o 96
  const Disegno& icona(const std::string& scena, const Medaglia& m, int lato = 48);
  bool pronta(const std::string& scena, const Medaglia& m, int lato = 48) const;      // già disegnata: chi ne mostra tante ne prepara poche per quadro
  std::string difetto(const std::string& scena) const;         // che cosa non va in una scena; vuoto se è buona
  std::vector<std::string> oggetti() const;        // i nomi che si possono usare
  static void disegna(Tela& t, int x, int y, const Disegno& d, double quanto = 1);      // quanto: la parte già colorata, dal basso; il resto è grigio

 private:
  struct Dati;
  std::unique_ptr<Dati> d_;
};

}  // namespace grafica

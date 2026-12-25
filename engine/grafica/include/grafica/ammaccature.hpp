#pragma once
// La carrozzeria dopo gli urti. Dal modello sano e dai danni del nucleo nasce il modello ammaccato: la lamiera rientra dove è stata colpita, i compositi si
// crepano, la vernice salta, i vetri esplodono, e ciò che si stacca lascia il vano scoperto e diventa un oggetto che vola via.
#include <vector>

#include "grafica/scena.hpp"
#include "nucleo/danni.hpp"
#include "nucleo/scheda.hpp"
#include "nucleo/sportelli.hpp"

namespace grafica {

struct Mappa {                                     // dove sta sull'auto ogni punto dei fogli delle fiancate
  int w = 0, h = 0;
  std::vector<float> s, x, y;                      // m dal muso, dalla mezzeria (sempre positiva), da terra
  std::vector<std::uint8_t> sopra;                 // 0 sotto, 1 fianco, 2 sopra
};

class Ammaccature {
 public:
  Ammaccature(const Modello& sana, const Mappa& m, double z0, const nucleo::Scheda& s);
  bool aggiorna(const nucleo::Danni& d);           // vero se il modello è cambiato
  void scorda(const nucleo::Danni& d);             // l'auto è stata portata in un altro momento: al prossimo aggiorna() si rifà, e ciò che manca già non vola via adesso
  const Modello& modello() const { return guasta_; }
  struct Volato { nucleo::Pezzo che; Modello m; nucleo::Vec3 centro; };       // centro nel riferimento del modello
  std::vector<Volato> prendi_volati() { return std::move(volati_); }
  struct Sciolto { nucleo::Pezzo che; Modello m; nucleo::Vec3 cerniera; };    // un pannello che si apre da solo; il modello è attorno alla cerniera
  const std::vector<Sciolto>& sciolti() const { return sciolti_; }

 private:
  static constexpr std::uint8_t NESSUNO = 255;
  nucleo::Vec3 sposta(const nucleo::Vec3& p, std::uint8_t id) const;         // p: x, y da terra, s dal muso
  void piega();
  void dipingi();
  std::uint16_t colora(std::uint16_t c, std::uint8_t id, bool sopra, double x, double y, double s, const std::vector<const nucleo::Segno*>& vicini) const;
  std::uint16_t vano(std::uint8_t id, double x, double y, double s) const;
  Modello stacca(std::uint8_t id, nucleo::Vec3& centro) const;
  Sciolto sgancia(std::uint8_t id) const;
  Modello guasta_;
  std::vector<std::vector<std::uint16_t>> base_;                             // i fogli dipinti da sani
  std::vector<std::vector<std::uint8_t>> id_;                                // di chi è ogni punto dei primi quattro fogli
  Mappa mappa_;
  std::vector<nucleo::Vec3> sani_, normali_, media_;                         // vertici, normali morbide e normali delle facce, da sani
  std::vector<std::uint8_t> di_;                                             // pezzo di ogni vertice
  std::vector<std::uint8_t> faccia_;                                         // e di ogni triangolo
  std::vector<TriangoloM> tutti_;
  std::vector<std::uint32_t> inizio_, attorno_;                              // le facce che si saldano a ogni vertice
  std::vector<Volato> volati_;
  std::vector<Sciolto> sciolti_;
  double z0_;
  const nucleo::Scheda s_;
  const nucleo::Danni* d_ = nullptr;
  std::array<bool, nucleo::PEZZI> via_{};
  // com'erano le cose all'ultima pittura: si ridipinge solo dove è cambiato qualcosa
  std::vector<std::vector<double>> colpi_;                                   // i colpi che toccano ogni striscia dei fogli
  std::array<std::array<double, 3>, nucleo::PEZZI> stato_{};
  bool dipinta_ = false;
  unsigned vista_ = 0;
  bool mai_ = true;
};

}  // namespace grafica

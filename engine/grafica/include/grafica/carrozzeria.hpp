#pragma once
// Le carrozzerie: ogni auto è una serie di sezioni lungo l'asse, con i vetri, le luci e le prese d'aria dipinti sopra.
// Le forme stanno in data/forme/<CODICE>.txt, le misure in data/auto/<CODICE>.toml.
#include <memory>
#include <string>

#include "grafica/ammaccature.hpp"
#include "grafica/corredo.hpp"
#include "grafica/ritratto.hpp"
#include "grafica/scena.hpp"
#include "nucleo/scheda.hpp"
#include "nucleo/veicolo.hpp"

namespace grafica {

class Carrozzeria {
 public:
  Carrozzeria(const nucleo::Scheda& s, const std::string& file, Livrea vernice = {}, bool si_rompe = false, std::shared_ptr<const Corredo> corredo = nullptr);     // std::runtime_error se il file non va
  bool ammacca(const nucleo::Danni& d) { return ammaccature_ && !d.intatta() && ammaccature_->aggiorna(d); }      // dopo un urto; vero se è cambiata
  void rifai(const nucleo::Danni& d) { if (ammaccature_) { ammaccature_->scorda(d); if (!d.intatta()) ammaccature_->aggiorna(d); } }      // dopo un salto nel tempo
  std::vector<Ammaccature::Volato> volati() { return ammaccature_ ? ammaccature_->prendi_volati() : std::vector<Ammaccature::Volato>{}; }
  // aggiunge scocca e ruote pronte da disegnare
  void istanze(const nucleo::Veicolo& v, std::vector<Istanza>& dove, bool freni, bool fari, bool da_dentro = false) const;
  void ferma(const nucleo::Vec3& suolo, const nucleo::Quat& q, std::vector<Istanza>& dove, double sterzo = 0, bool fari = false, bool guasta = false, bool guidata = false) const;    // in mostra; guidata: con qualcuno al volante
  Ombra ombra(const nucleo::Veicolo& v) const;
  Ombra ombra_ferma(const nucleo::Vec3& suolo, const nucleo::Quat& q) const;
  const std::vector<std::pair<double, double>>& contorno() const { return contorno_; }        // dall'alto: m dal muso, mezza larghezza
  struct Fianco { double s, alto, fondo; };
  const std::vector<Fianco>& fianco() const { return fianco_; }                               // di lato: m dal muso, e le quote da terra di tetto e fondo
  void regola(const nucleo::Scheda& s) { for (int a = 0; a < 2; ++a) { alza_[a] = s.reg.alza[a]; pende_[a] = s.geo.campanatura[a]; chiude_[a] = s.geo.convergenza[a]; } }      // come sta in mostra
  const nucleo::Vec3& occhi() const { return occhi_; }                                        // dal suolo, a metà del passo

 private:
  Modello scocca_, ruota_[2][2];                   // [ant/post][nitida/mossa]
  struct Braccio { int asse; nucleo::Vec3 perno; double lungo; Modello m[2]; };      // auto a ruote scoperte: gira sul telaio e porta la ruota
  std::vector<Braccio> bracci_;
  Modello pilota_;                                 // chi guida, visto da fuori attraverso i vetri; in mostra l'auto è vuota
  Modello vetro_;                                  // da dentro: ciò che sta fra il cofano e la plancia, alla base del parabrezza
  nucleo::Vec3 occhi_{0, 0.95, 0};
  double alza_[2]{}, pende_[2]{}, chiude_[2]{};     // com'è regolata: altezza in più, campanatura e convergenza, davanti e dietro
  double passo_, larga_[2], raggio_[2], carreggiata_[2], altezza_bar_, z_bar_;
  Ombra ombra_{};
  bool scoperte_ = false;
  std::vector<std::pair<double, double>> contorno_;
  std::vector<Fianco> fianco_;
  std::shared_ptr<Ammaccature> ammaccature_;       // solo per le auto in gara
};

}  // namespace grafica

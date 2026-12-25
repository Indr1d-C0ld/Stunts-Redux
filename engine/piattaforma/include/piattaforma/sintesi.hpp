#pragma once
// Il suono, calcolato campione per campione: scoppi nell'ordine d'accensione, risonanze di scarico e aspirazione, turbina,
// gomme, fondo, vento e urti. Nessun file audio. Non dipende da SDL: si può scrivere in un WAV per ascoltarlo o misurarlo.
#include <array>
#include <cstdint>
#include <vector>

#include "nucleo/veicolo.hpp"

struct Suoni {                                     // ciò che serve a un istante; la fisica lo scrive, il suono lo insegue
  float giri = 0, gas = 0, turbo = 0, stridio = 0, rotolio = 0, sterrato = 0, vento = 0, urto = 0, scalata = 0;
  // i guasti: zero su un'auto sana
  float perde_colpi = 0, scarico_aperto = 0, batte = 0, vapore = 0, floscia = 0, giro_ruota = 0, sfrega = 0, schianto = 0, vetro = 0;
  float fatica = 0, sobbalzo = 0;                  // per le mani, non per le orecchie: Nm che tornano nel volante, e m/s delle ruote sulle loro molle
  // il tempo: pioggia che batte sull'auto, acqua sollevata dalle ruote, spazzole in moto, e un tuono che comincia adesso (0..1)
  float pioggia = 0, schizzi = 0, tergi = 0, tuono = 0;
  // la vita attorno alla pista, da zero a uno: gente, campanacci, eliche, e il posto in cui si corre
  float folla = 0, applauso = 0, spavento = 0, trombe = 0, campane = 0, elica = 0, uccelli = 0, cicale = 0, grilli = 0, mare = 0, citta = 0, aria = 0;
  bool acceso = true, dentro = true;
  static Suoni da(const nucleo::Veicolo& v, bool dentro);
};

struct Misto {                                     // quanto forte ogni famiglia di suoni; 1: com'è nata
  float motore = 1, gomme = 1, vento = 1, urti = 1, pioggia = 1, folla = 1;
};

struct Altrui {                                    // l'altra auto, come arriva alle orecchie di chi guida
  Suoni s;
  float volume = 0, lato = 0;                      // lato: -1 tutta a sinistra, 1 tutta a destra
  static Altrui da(const nucleo::Veicolo& io, const nucleo::Veicolo& lei, bool dentro);
};

class Sintesi {
 public:
  static constexpr int FREQUENZA = 48000;
  explicit Sintesi(const nucleo::Scheda& s);
  void riempi(float* out, int campioni, const Suoni& meta);      // mono, -1..1
  Misto misto;

 private:
  struct Risuona { float a1 = 0, a2 = 0, g = 0, y1 = 0, y2 = 0; void accorda(float hz, float q, float forza); float passo(float x) { const float y = g * x - a1 * y1 - a2 * y2; y2 = y1; y1 = y; return y; } };
  float caso() { seme_ = seme_ * 1664525u + 1013904223u; return static_cast<float>(static_cast<std::int32_t>(seme_)) * (1.0f / 2147483648.0f); }
  Suoni s_;
  std::vector<float> accensioni_, forza_;          // angolo (0..1 di due giri) e forza di ogni cilindro
  size_t prossimo_ = 0;
  double fase_ = 0;
  float scoppio_ = 0, coda_ = 0, calo_ = 0.99f, basso_ = 0, basso2_ = 0, limitatore_, sottofondo_ = 0, vento_ = 0, vento2_ = 0, terra_ = 0, colpo_ = 0, colpo_lp_ = 0, sfiato_ = 0, sfiato_lp_ = 0, dc_ = 0, dcx_ = 0;
  double fase_turbo_ = 0, fase_gomma_ = 0, fase_ingr_ = 0;
  std::array<Risuona, 4> scarico_;
  Risuona gomma_, gomma2_, biella_, lama_, lama2_;
  std::array<Risuona, 3> lamiera_, schegge_;
  float schianto_ = 0, grana_ = 0, vetro_ = 0, tonfo_ = 0, soffio_ = 0, batti_ = 0;
  double fase_floscia_ = 0;
  int prossima_grana_ = 0;
  std::array<Risuona, 3> tetto_;                   // la lamiera sotto le gocce, e il tuono in fondo
  Risuona gommino_;
  float brusio_ = 0, goccia_ = 0, scroscio_ = 0, scroscio2_ = 0, tuono_ = 0, rombo_ = 0, rombo2_ = 0, onda_ = 0, meta_onda_ = 0, schiocco_ = 0;
  int prossima_onda_ = 0;
  float cielo(const Suoni& meta);                  // la pioggia, l'acqua, i tuoni: con la strada asciutta non si passa di qui
  float attorno(const Suoni& meta);                // pubblico e natura: dove non c'è nessuno non si passa di qui
  struct Verso { double fase = 0; float eta = 1, dura = 1, da = 0, a = 0, forza = 0; };      // un cinguettio: un fischio che scivola da una nota all'altra
  std::array<Verso, 3> versi_;
  std::array<Risuona, 3> voci_, oh_, battimani_;
  std::array<Risuona, 2> campana_;
  Risuona cicala_, folata_;
  std::array<float, 3> sale_{}, meta_sale_{};
  float mani_ = 0, colpetto_ = 0, onda_mare_ = 0, onda_mare2_ = 0, strada_ = 0, strada2_ = 0, ventata_ = 0.4f, elica_lp_ = 0;
  double tempo_vita_ = 0, tromba_ = 0, tromba2_ = 0, fase_elica_ = 0, fase_grillo_ = 0;
  int conta_vita_ = 0;
  float guasti(const Suoni& meta);                 // tutto ciò che un'auto sana non fa
  bool sovra_, corsa_, misura_ = false;
  double misurato_ = 0;
  int misurati_ = 0;
  float livello_ = 0;
  float ultimo_gas_ = 0, guadagno_ = 1;            // guadagno: porta tutti i motori alla stessa forza d'ascolto
  std::uint32_t seme_ = 22222;
};

// Le quattro fanfare degli obiettivi, dal bronzo al platino: campanelle sintetizzate, più lunghe e più ricche man mano che il metallo vale.
std::vector<float> squillo(int metallo);           // mono, -1..1, alla frequenza della sintesi

#pragma once
// Il cronista: guarda una corsa passo per passo, senza toccarla, e ne scrive il referto. Tutto ciò che il registro, le statistiche e gli
// obiettivi sanno di una gara passa da qui. Conta e misura: non decide niente, e la fisica non sa che c'è.
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "nucleo/nastro.hpp"

namespace nucleo {

// Una corsa, quando è finita. I numeri hanno un nome, così una mod può metterci sopra una condizione senza che il gioco lo sappia prima.
struct Referto {
  std::map<std::string, std::string> t;            // quando, pista, titolo, auto, nome, assetto, pilota, rivale, auto_sua, causa
  std::map<std::string, double> n;                 // tempo, rimesse, volo, km... l'elenco è in docs/ricerca/08_registro_e_obiettivi.md
  double num(const std::string& k) const { const auto i = n.find(k); return i == n.end() ? 0 : i->second; }
  const std::string& testo(const std::string& k) const { static const std::string VUOTO; const auto i = t.find(k); return i == t.end() ? VUOTO : i->second; }
  bool arrivata() const { return num("arrivo") > 0; }
  std::string riga() const;                        // una riga di testo: nome=valore, separati da tabulazioni; i testi fra virgolette
  static Referto leggi(const std::string& riga);   // std::runtime_error se non si capisce
};

// La telemetria: un campione ogni dieci metri di pista. Si confrontano due corse a parità di luogo, non di tempo.
struct Telemetria {
  static constexpr double OGNI = 10;               // m
  struct Punto { float metri, tempo, kmh, giri, gas, freno, sterzo, g_lato, g_lungo, quota; std::int8_t marcia, appoggi; };
  std::vector<Punto> p;
  double tempo_a(double metri) const;              // s; -1 dove non ci è passata
  std::string csv() const;                         // punti e virgola, decimali con la virgola: si apre con un foglio di calcolo
  static Telemetria leggi(const std::string& csv);
};

std::string sigla(Pezzo p);                        // "sospensione ant. sinistra" -> "sospensione_ant_sinistra"

class Cronista {
 public:
  void da_capo() { *this = Cronista{}; }
  void passo(const Campo& c, const Comandi& u);    // dopo ogni passo di gara
  void rimessa();                                  // subito dopo una rimessa in pista
  Referto referto(const Campo& c) const;           // com'è adesso, anche a corsa in corso
  const Telemetria& telemetria() const { return tel_; }
  double guidati() const { return metri_; }        // m

 private:
  void acrobazie(const Gara& g, double v, double ds);
  void guasti(const Gara& g);
  struct Filtro { double x = 0; void passo(double q) { x += (q - x) * (PASSO / 0.12); } };

  double metri_ = 0, secondi_ = 0;
  double bagnato_ = 0, nuota_ = 0, nuota_max_ = 0, nuota_tot_ = 0, da_pozza_ = 9;      // m sull'acqua; s di acquaplaning
  int pozze_ = 0;
  std::array<double, 7> fondo_{};                  // m, per Fondo
  double volo_ = 0, volo_max_ = 0, volo_tot_ = 0, volo_m_ = 0, volo_m_tot_ = 0, atterra_ = 0, capriola_ = 0, gira_[2]{};
  Vec3 stacco_;
  int salti_ = 0;
  bool in_aria_ = false;
  std::array<int, 32> passati_{};                  // elementi attraversati, per Tipo
  Tipo dentro_ = Tipo::rettilineo;
  bool intero_ = false, sotto_sopra_ = false;
  int giri_ = 0, viti_ = 0;
  double testa_ = 0, testa_kmh_ = 0, due_ = 0, due_max_ = 0, due_tot_ = 0, deriva_ = 0, deriva_max_ = 0, deriva_tot_ = 0, angolo_ = 0;
  double avanti_da_ = 9;
  bool girata_ = false;
  int testacoda_ = 0;
  double retro_ = 0, gas_ = 0, freno_ = 0, mano_ = 0, limita_ = 0, giri_max_ = 0;
  int marcia_ = 1, marcia_max_ = 1, cambi_ = 0;
  double cento_ = 0, duecento_ = 0, quattrocento_ = 0;
  Filtro lato_, lungo_;
  double g_curva_ = 0, g_frenata_ = 0, g_spinta_ = 0, dal_colpo_ = 9;
  double freni_ = 0, gomme_ = 0, acqua_ = 0, olio_ = 0, benzina_ = -1, litri_ = 0;
  std::array<bool, PEZZI> rotto_{}, via_{}, mai_rotto_{};
  int rotti_ = 0, staccati_ = 0, forate_ = 0, vetri_ = 0, botte_ = 0;
  double botta_ = 0;
  bool in_botta_ = false;
  int incidenti_ = 0, capovolte_ = 0, ammollo_ = 0;
  double scia_ = 0, davanti_ = 0, svantaggio_ = 0, vantaggio_ = 0;
  std::uint8_t aiuti_ = 0;
  int severita_ = 3;
  std::uint32_t passi_ = 0;
  Fase fase_ = Fase::semaforo;
  Telemetria tel_;
};

// Dai referti ai contatori di una carriera. "km", "arrivi/pista:DEFAULT", "max/volo", "min/cento": somme, massimi e minimi, col nome che lo dice.
using Contatori = std::map<std::string, double>;
Contatori contatori(const Referto& r);             // il contributo di una corsa sola
void somma(Contatori& a, const Contatori& b);      // le somme si sommano; di max/ e min/ si tiene il migliore
double valore(const Contatori& c, const std::string& chiave);      // "arrivi/pista:*" conta quante ce ne sono, sopra lo zero

}  // namespace nucleo

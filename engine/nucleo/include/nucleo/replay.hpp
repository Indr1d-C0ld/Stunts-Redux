#pragma once
// Una gara registrata, in un file solo: NOME.replay. È un normale archivio ZIP con dentro
//   gara.txt        chi, dove, con che auto, in quanto tempo: testo, una voce per riga
//   assetto.txt     com'era regolata l'auto, se non era di serie
//   comandi.bin     il nastro; traccia.bin e avversario.bin: dov'erano le auto
//   pista.trk       la pista, soltanto se non è una di quelle del gioco del 1990: quelle il file non le contiene mai
// Si può dare a chi si vuole. Chi lo riceve rivede la corsa sul suo computer, o la usa come fantasma.
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/meteo.hpp"
#include "nucleo/nastro.hpp"

namespace nucleo {

struct CartaReplay {
  static constexpr int FORMATO = 2;             // 2 soltanto se il tempo cambia la strada: gli altri restano leggibili anche dai giochi di prima
  std::string pista, titolo;                       // la chiave dei primati e il nome da mostrare
  std::uint32_t firma = 0;                         // della strada: con lo stesso nome potrebbe essere un'altra
  std::string auto_, nome_auto, chiave_auto, impronta_auto;      // sigla, nome, chiave dei primati, impronta della scheda di serie
  std::string assetto;                             // il nome dell'assetto; vuoto di serie
  std::string pilota, nome_pilota, sua, nome_sua, impronta_sua;  // l'avversario e la sua auto; vuoti da soli
  unsigned seme = 0;
  double tempo = 0, penalita = 0;                  // s; tempo 0 se non è arrivata in fondo
  double massima = 0;                              // km/h
  int rimesse = 0;
  bool vinta = false, persa = false, ripresa = false, dimostrazione = false;      // ripresa: si è tornati indietro con il replay e si è guidato da lì
  std::string data, versione;                      // 2026-12-24 16:40; del gioco
  std::string nome;                                // come l'ha chiamata chi l'ha tenuta
  double durata = 0;                               // s di registrazione
  unsigned long long impronta = 0;
  Meteo meteo;                                     // che tempo faceva, e a che ora
  std::string chiave_primato() const { return con_meteo(pista, meteo); }      // sul bagnato e sulla neve i primati sono altri
  bool originale() const { return !con_pista; }
  bool con_pista = false;
  std::string testo() const;
  static CartaReplay leggi(const std::string& testo);      // std::runtime_error se manca ciò che serve
};

struct Replay {
  CartaReplay carta;
  std::string assetto;                             // il testo di assetto.txt
  std::string veste;                               // e di veste.txt: com'era vestita l'auto. Solo per chi guarda: se manca o non va, l'auto è di serie
  std::vector<std::uint8_t> trk;
  Nastro nastro;
  Traccia mia, sua;
  std::string file() const;                        // i byte del file
  static Replay leggi(const std::string& byte);    // std::runtime_error col motivo
  static CartaReplay solo_carta(const std::string& byte);
};

}  // namespace nucleo

#pragma once
// Il carattere di un avversario, letto da data/piloti/<ID>.toml. Decide come usa i comandi: l'auto e la fisica sono quelle di tutti.
// Le velocità sono la tabella "sped" del gioco del 1990: sedici valori in miglia orarie, uno per tipo di elemento e di fondo.
// L'abbinamento fra valori ed elementi viene dalla tabella dei pezzi dell'eseguibile (docs/ricerca/02_sei_piloti.md).
#include <array>
#include <map>
#include <string>
#include <vector>

#include "nucleo/pista.hpp"
#include "nucleo/strati.hpp"
#include "nucleo/veste.hpp"

namespace nucleo {

struct Stile {
  std::string id, nome, soprannome, esperienza, forte, debole;
  int numero = 0, eta = 0;
  std::vector<std::string> profilo, colori;
  std::array<double, 16> mph{};                    // rettilineo x3, stretta x3, larga x3, parabolica, rampa, slalom, chiocciola, chicane, giro della morte, tubo
  double margine = 0.82;                           // quota di aderenza che chiede alle gomme
  double costanza = 1;                             // 1 = nessun errore di stima
  double reazione = 0.2;                           // s dal verde al gas
  double corpo_a_corpo = 0, difesa = 0;            // 0..1
  std::map<std::string, std::vector<std::string>> voci;
  Veste veste;                                     // la sua livrea, su qualunque auto corra; la tinta resta quella dei suoi colori
  std::string origine;                             // la mod da cui viene; vuota per i sei del gioco
  std::string impronta() const;                    // otto cifre: uguali se e solo se guida allo stesso modo

  static size_t voce(Tipo t, Mat fondo);           // quale dei sedici valori vale qui
  // Quanta della propria aderenza usa in questo punto: il rapporto fra la sua velocità e la migliore dei sei nell'originale.
  double impegno(Tipo t, Mat fondo) const;
  double tetto(Mat fondo, double massima_auto) const;      // m/s che non supera sul dritto; massima_auto in km/h
  double piede() const { return 1 - (200 - mph[0]) / 400; }        // quota di gas sul veloce: è la formula dell'originale
  const std::string& battuta(const std::string& quando, unsigned quale) const;
};

Stile leggi_stile(const std::string& percorso);                  // lancia std::runtime_error con un messaggio chiaro
std::vector<Stile> leggi_piloti(const std::string& cartella);    // in ordine di numero
std::vector<Stile> leggi_piloti(const Strati& dati);

double sorte(unsigned seme, unsigned a, unsigned b);             // -1..1, sempre uguale a parità di argomenti

}  // namespace nucleo

#pragma once
// Di che cosa si può vestire un'auto. Le voci uguali per tutte (finiture, livree, numeri, cerchi, vetri...) stanno qui; ciò che è di una
// sola auto (le tinte di fabbrica, i suoi cerchi, le sue livree, gli accessori, le vesti pronte) sta in data/vesti/<CODICE>.txt,
// scritto con le stesse parole delle forme. Nucleo/veste.hpp tiene soltanto le scelte fatte.
#include <memory>
#include <string>
#include <vector>

#include "grafica/tavolozza.hpp"
#include "nucleo/scheda.hpp"
#include "nucleo/strati.hpp"
#include "nucleo/veste.hpp"

namespace grafica {

struct Tono { Rampa rampa; float chiaro; };
struct Scelta { std::string id, nome; };                       // id vuoto: di serie
struct ColoreFisso { const char *id, *nome; Tono tono; };
const std::vector<ColoreFisso>& colori_fissi();                // le tinte che non cambiano mai con lo scenario: livree, cerchi, interni
const ColoreFisso* colore_fisso(const std::string& id);        // nullptr se non c'è

const std::vector<Scelta>& finiture();
const std::vector<Scelta>& livree();                           // quelle che vanno bene per ogni auto
const std::vector<Scelta>& cerchi_comuni();
const std::vector<Scelta>& vetri_possibili();
const std::vector<Scelta>& targhe_possibili();

struct Corredo {
  struct TintaSua { std::string nome, colore, finitura, riflesso; };
  struct Cerchio { std::string id, nome, dice; };              // dice: come nella forma, "stella 5 12.2"
  struct Pezzo { std::string id, nome; std::vector<std::string> righe; int da = 0; };      // righe di disegno, e da che riga del file cominciano
  struct Accessorio { std::string id, nome; std::vector<Pezzo> posizioni; };               // la posizione 0 è sempre "senza"
  struct Pronta { std::string id, nome, nota; nucleo::Veste veste; };
  std::string file;
  std::vector<TintaSua> tinte;
  std::vector<Cerchio> cerchi;
  std::vector<Pezzo> livree;
  std::vector<Accessorio> accessori;
  std::vector<Pronta> pronte;
  std::string seconda = "bianco", terza = "nero", casco = "bianco", fascia, tuta;
  struct Posto { double s = 0, a = 0, r = 0; } numero_lato, numero_sopra, scritta_lato, scritta_coda;    // dove va il numero: dal muso, e da terra o di lato; r: raggio. r 0: decide il disegno
  bool targa = true;                                           // falso: è un'auto da corsa e non ne ha
  static Corredo leggi(const std::string& file);               // std::runtime_error con file, riga e motivo
  static std::shared_ptr<const Corredo> di(const nucleo::Strati& dati, const std::string& corpo);      // vuoto se il file non c'è
};

// Una voce della schermata: che cosa cambia e fra che cosa si sceglie
struct VoceVeste {
  enum class Che : std::uint8_t { scelta, colore, tinta, testo, cifre };                   // colore: fra quelli fissi; tinta: qualunque, con i campioni di fabbrica
  enum class Reparto : std::uint8_t { vernice, livrea, numero, ruote, vetri, dentro, sua };
  std::string id, nome, piu;
  Reparto reparto;
  Che che;
  std::vector<Scelta> fra;                                     // la prima è "di serie", con id vuoto
  int lettere = 0;                                             // per testo e cifre
  std::string guarda;                                          // che cosa inquadrare: muso, coda, lato, ruota, dentro, sopra
};
std::vector<VoceVeste> voci_veste(const nucleo::Scheda& s, const Corredo& c, const nucleo::Veste& ora);      // solo quelle che adesso hanno senso
nucleo::Veste veste_a_caso(const nucleo::Scheda& s, const Corredo& c, unsigned seme);      // a sorpresa, ma con gusto
nucleo::Veste ripulita(const nucleo::Scheda& s, const Corredo& c, const nucleo::Veste& v);      // via i valori che quest'auto non conosce
std::string detto_valore(const VoceVeste& v, const std::string& valore);                   // come si legge

}  // namespace grafica

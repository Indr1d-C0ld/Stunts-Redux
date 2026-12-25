#pragma once
// L'assetto: ciò che chi gioca regola nel garage. Ogni auto ha le sue voci, coi suoi campi, scritti in [assetto] nella sua scheda.
// Regolare non aggiunge regole alla fisica: cambia i numeri dell'auto, e il resto viene da sé. Con tutto di serie la scheda resta
// identica, bit per bit. Metodo e fonti in docs/ricerca/06_assetto.md.
#include <map>
#include <string>
#include <vector>

#include "nucleo/scheda.hpp"

namespace nucleo {

enum class Reparto : std::uint8_t { gomme, molle, ammortizzatori, trasmissione, aria, sua };      // sua: ciò che ha solo quest'auto
inline constexpr size_t REPARTI = 6;
const char* nome(Reparto g);

struct Assetto {
  std::map<std::string, int> v;                    // scatti dalla serie, voce per voce; ciò che manca è com'era
  int di(const std::string& id) const { const auto i = v.find(id); return i == v.end() ? 0 : i->second; }
  void metti(const std::string& id, int n) { if (n) v[id] = n; else v.erase(id); }
  bool di_serie() const { return v.empty(); }
  bool operator==(const Assetto&) const = default;
};

struct Voce {
  std::string id, nome;
  Reparto reparto = Reparto::gomme;
  double passo = 1;                                // quanto vale uno scatto, nell'unità della voce
  int da = 0, a = 0;                               // scatti dalla serie; zero ci sta sempre
  std::vector<std::string> posizioni;              // le scelte a posizioni: l'indice è lo scatto
  std::string piu, meno;                           // che cosa succede salendo e scendendo
};

std::vector<Voce> voci(const Scheda& s);           // ciò che su quest'auto si può regolare, in ordine
const Voce* trova(const std::vector<Voce>& v, const std::string& id);
bool voce_nota(const std::string& id);             // un nome che [assetto] può contenere
Assetto entro(const Scheda& s, const Assetto& a, std::vector<std::string>* avvisi = nullptr);      // toglie ciò che l'auto non ha e riporta il resto nei suoi campi
Scheda regola(const Scheda& s, const Assetto& a);  // la stessa auto, regolata

std::string valore(const Scheda& s, const Voce& v, int scatti);      // "2,30 bar", "-1,25°": come sta con quegli scatti
double misura_di(const Scheda& s, const Voce& v, int scatti);        // lo stesso, in numero
std::vector<std::string> effetti_di(const Scheda& s, const std::string& scelta, int posizione);      // "coppia +6%", "peso +16 kg": che cosa cambia una scelta
double forza_ammortizzatore(const Scheda& s, size_t asse, double v);      // N alla ruota; v in m/s, positiva quando la ruota sale
double autonomia(const Scheda& s);                 // km col gas a fondo, da quanta benzina c'è alla partenza

Assetto a_parole(const Scheda& s, const std::string& come);      // "Suzuka", uno di quelli pronti, oppure "barra_ant=20 finale=-4": per il banco e le fotografie

// un file di testo, da tenere e da dare ad altri
struct AssettoSalvato { std::string nome, auto_, nota; Assetto a; std::vector<std::string> avvisi; };
std::string scrivi_assetto(const Scheda& s, const AssettoSalvato& a);
AssettoSalvato leggi_assetto(const std::string& testo, const Scheda& s, const std::string& da = "assetto");      // std::runtime_error se non è un assetto, o se è di un'altra auto
Assetto da_misure(const Scheda& s, const std::map<std::string, double>& m, std::vector<std::string>* avvisi = nullptr);      // da valori rispetto alla serie, come li scrive una scheda

// il capomeccanico: gli si dice che cosa non va e lui tocca due o tre cose, di poco
struct Consiglio { const char* sintomo; const char* perche; std::vector<std::pair<std::string, double>> tocca; };     // valori nell'unità della voce
const std::vector<Consiglio>& consigli();
Assetto ascolta(const Scheda& s, const Assetto& a, const Consiglio& c, std::vector<std::string>* fatto = nullptr);      // fatto: le voci toccate davvero

}  // namespace nucleo

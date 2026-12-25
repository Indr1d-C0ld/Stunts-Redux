#pragma once
// Il campionato: un calendario di gare contro tutti gli avversari, i punti e la classifica. Qui ci sono le regole e i conti; niente grafica.
// Una tappa si corre accanto a un avversario solo, come nel gioco del 1990. Gli altri la corrono per conto loro, con la stessa fisica,
// la stessa strada e lo stesso tempo: i loro risultati sono gare vere, non numeri tirati a sorte.
#include <atomic>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "nucleo/gara.hpp"
#include "nucleo/stile.hpp"
#include "nucleo/strati.hpp"

namespace nucleo {

// Una gara corsa da un avversario da solo. `ogni`: il cronometro ogni 50 m, penalità comprese, per sapere a metà strada chi è avanti.
struct Solitaria {
  static constexpr double OGNI = 50;               // m
  bool arrivata = false;
  double tempo = 0, massima = 0;                   // s, km/h
  int rimesse = 0;
  std::vector<float> ogni;
  double a(double metri) const;                    // s; -1 se lì non è mai arrivata
};
Solitaria corre(const Pista& p, const Percorso& via, const Scheda& s, const Stile& stile, unsigned seme, const Regole& r, const std::atomic<bool>* basta = nullptr);

struct Tappa {
  std::string pista;                               // il nome del file, senza estensione
  Meteo meteo;
  bool sorpresa = false;                           // il tempo si scopre il giorno della gara
  std::string auto_;                               // se la tappa impone un'auto a tutti
  bool operator==(const Tappa&) const = default;
};

struct Campionato {
  static constexpr size_t MASSIMO = 60;            // tappe
  std::string chiave, titolo, motto, icona = "coppa", origine;       // chiave: il nome del file; origine: la mod
  bool mio = false;                                // fatto da chi gioca
  int livello = 1;                                 // da 1 a 6: quanto è duro
  std::vector<std::string> auto_;                  // quelle ammesse; vuoto: tutte
  bool uguali = true;                              // gli avversari hanno l'auto di chi gioca, di serie; altrimenti quella di `sue`
  std::map<std::string, std::string> sue;          // pilota -> auto
  bool assetto = true;                             // si può regolare la propria
  int ripartenze = 3;                              // quante volte in tutto si può ricominciare una gara; -1: quante si vuole
  std::vector<int> punti = {10, 7, 5, 4, 3, 2, 1};
  int pulita = 1;                                  // punti in più a chi arriva senza una rimessa
  std::vector<Tappa> tappe;
  bool ammessa(const std::string& id) const;
};
// "titolo Coppa delle Alpi", una voce per riga; la grammatica è in docs/MOD.md. std::runtime_error con file, riga e motivo
Campionato leggi_campionato(const std::string& testo, const std::string& chiave, const std::string& dove);
std::string scrivi_campionato(const Campionato& c);
std::vector<Campionato> leggi_campionati(const Strati& dati);        // campionati/*.txt di ogni strato, dal più facile

struct Risultato {
  std::string pilota, auto_;                       // pilota vuoto: chi gioca
  double tempo = 0;                                // s; 0: ritirato
  int rimesse = 0;
  int posto = 0, punti = 0;                        // li mette Stagione::chiudi
  bool pulita() const { return tempo > 0 && rimesse == 0; }
};

struct Posto {                                     // una riga della classifica
  std::string pilota;
  int punti = 0, vittorie = 0, podi = 0, gare = 0, rimesse = 0;
  double tempo = 0;                                // s, delle gare finite
  int posto = 0, prima = 0;                        // prima: dov'era una tappa fa; 0 se è la prima
};

struct Stagione {
  Campionato c;                                    // com'era all'iscrizione: se il file cambia, la stagione no
  std::string quando, auto_;                       // iscrizione; l'auto di chi gioca
  std::vector<std::string> piloti;                 // gli avversari iscritti
  unsigned seme = 0;
  int ripartenze = 0;                              // quante ne restano
  int partenze = 0;                                // quante volte si è già partiti in questa tappa
  bool di_mod = false;                             // con un'auto cambiata da una mod: non conta per gli obiettivi del gioco
  std::vector<std::vector<Risultato>> fatte;       // per tappa, in ordine d'arrivo

  size_t tappa() const { return fatte.size(); }    // la prossima
  bool finita() const { return fatte.size() >= c.tappe.size(); }
  const Tappa& prossima() const { return c.tappe.at(tappa()); }
  std::string mia_auto(size_t t) const { return c.tappe[t].auto_.empty() ? auto_ : c.tappe[t].auto_; }
  std::string sua_auto(size_t t, const std::string& pilota) const;
  unsigned seme_di(size_t t, const std::string& pilota) const;         // la stessa tappa dà sempre le stesse gare
  bool si_parte() const { return partenze == 0 || ripartenze != 0; }   // la prima volta è gratis
  void parte() { if (partenze++ > 0 && ripartenze > 0) --ripartenze; }
  void chiudi(std::vector<Risultato> r);           // ordine d'arrivo, punti, e si passa alla tappa dopo
  std::vector<Posto> classifica(size_t dopo) const;                    // dopo quante tappe
  std::vector<Posto> classifica() const { return classifica(fatte.size()); }
  Posto io() const;
  std::string diretto() const;                     // l'avversario più vicino in classifica: è quello che si ha accanto, se non si sceglie
  bool deciso() const;                             // il primo non lo raggiunge più nessuno
};
Stagione leggi_stagione(const std::string& testo, const std::string& dove);
std::string scrivi_stagione(const Stagione& s);

// I tempi dei sei avversari su ogni pista con ogni auto, corsi davvero col banco e conservati in tempi/rivali.txt. Servono alle classifiche.
struct TempiRivali {
  struct Tempo { std::string pilota, auto_; double tempo; int rimesse; };
  std::map<std::string, std::vector<Tempo>> per_pista;
  static TempiRivali leggi(const std::string& file);                   // vuoto se il file non c'è
};

}  // namespace nucleo

#pragma once
// I dati a strati: in fondo quelli del gioco, sopra le mod accese, una cartella ciascuna con la stessa disposizione di data/.
// Chi cerca un file trova quello dello strato più alto; un elenco li unisce tutti e per ogni nome tiene il più alto.
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace nucleo {

class Strati {
 public:
  struct Strato { std::string id, cartella; };               // id: la sigla della mod; vuota per il gioco
  struct File { std::string nome, percorso, di; };           // nome senza estensione; di: la mod da cui viene
  Strati() = default;
  explicit Strati(std::string base) { s_.push_back({"", std::move(base)}); }
  static Strati con_ambiente(std::string base);              // con sopra le cartelle di STUNTS_STRATI, separate da due punti: per provare una mod con banco e foto
  void sopra(std::string id, std::string cartella) { s_.push_back({std::move(id), std::move(cartella)}); }
  const std::vector<Strato>& tutti() const { return s_; }
  const std::string& base() const { return s_.front().cartella; }
  // "forme/COUN.txt": il percorso nello strato più alto che lo ha; se manca dappertutto, quello che avrebbe nel gioco
  std::string file(const std::string& relativo) const;
  std::string di(const std::string& relativo) const;         // la mod che lo fornisce; vuota: il gioco, o nessuno
  bool ha(const std::string& relativo) const;
  std::vector<File> elenco(const std::string& cartella, const std::string& estensione) const;      // in ordine di nome

 private:
  std::vector<Strato> s_;
};

// Una scelta che la mod lascia a chi gioca. Ogni voce può aggiungere sopra la mod una cartella di varianti/.
struct OpzioneMod { std::string chiave, nome, spiega; std::vector<std::string> scelte, cartelle; };

// La carta d'identità di una mod: il file mod.toml in cima alla sua cartella.
struct CartaMod {
  std::string id, nome, autore, versione, licenza, descrizione, gioco;      // gioco: la versione minima, vuota se non importa
  int formato = 1;
  std::map<std::string, std::string> richiede;               // altre mod, con la versione minima
  std::vector<std::string> esclude;
  std::vector<OpzioneMod> opzioni;                           // al massimo 12, in ordine di chiave
  std::vector<std::string> avvisi;                           // parole che non si conoscono
};
inline constexpr int FORMATO_MOD = 1;
CartaMod leggi_carta(const std::string& file);               // std::runtime_error con file, riga e motivo
std::string scrivi_carta(const CartaMod& c);
bool sigla_mod(const std::string& s);                        // minuscole, cifre e trattini, da 2 a 32
bool versione_valida(const std::string& v);                  // da uno a quattro numeri separati da punti
int confronta_versioni(const std::string& a, const std::string& b);      // -1, 0, 1

std::uint64_t impronta(const std::string& dati, std::uint64_t h = 1469598103934665603ull);      // FNV-1a
std::string impronta_breve(const std::string& dati);         // otto cifre esadecimali

}  // namespace nucleo

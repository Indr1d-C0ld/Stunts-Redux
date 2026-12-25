#pragma once
// I replay di chi gioca. Tutto in file aperti:
//   <casa>/replay/NOME.replay                  quelli tenuti: si possono dare a chi si vuole
//   <casa>/replay/primati/PISTA__AUTO.replay   la corsa più veloce, una per pista e per auto: si aggiorna da sola ed è il fantasma
//   <casa>/replay/cestino/                     ciò che si è tolto
#include <cstdint>
#include <future>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "nucleo/replay.hpp"

class Nastri {
 public:
  struct Voce { std::string file; nucleo::CartaReplay carta; bool primato = false; std::uintmax_t peso = 0; };
  explicit Nastri(std::string casa) : casa_(std::move(casa)) {}               // vuota: non si salva niente
  ~Nastri() { aspetta(); }
  bool scrivibile() const { return !casa_.empty(); }
  std::string cartella() const { return casa_.empty() ? "" : casa_ + "/replay"; }
  const std::vector<Voce>& voci() const { return voci_; }                     // prima i più recenti
  void rileggi();                                  // guarda la cartella: dei file che non sono cambiati non rilegge niente
  int trova(const std::string& file) const;

  std::string primato(const std::string& pista, const std::string& chiave_auto) const;      // il file, che ci sia o no
  std::string migliore(const std::string& pista);                       // il più veloce su questa pista, con qualunque auto; vuoto se non ce ne sono
  double tempo(const std::string& file);                                      // di un primato; 0 se non c'è
  const nucleo::CartaReplay* carta(const std::string& file);                  // nullptr se non c'è, o è rovinato
  // la tiene se è più veloce di quella che c'era. Scrive in sottofondo: la corsa non aspetta il disco
  bool conserva(std::shared_ptr<const nucleo::Replay> r);
  std::string salva(nucleo::Replay r, const std::string& nome);               // ritorna il file; std::runtime_error se non riesce
  std::string importa(const std::string& file);                               // lo controlla e lo copia fra i propri
  std::string rinomina(size_t i, const std::string& nome);
  bool cestina(size_t i);
  static nucleo::Replay leggi(const std::string& file);                       // std::runtime_error col motivo
  void aspetta() { for (auto& s : scrive_) if (s.valid()) s.wait(); scrive_.clear(); in_scrittura_.clear(); }

 private:
  struct Letto { std::uintmax_t peso = 0; std::int64_t quando = 0; bool bene = false; nucleo::CartaReplay carta; };
  const Letto& leggi_carta(const std::string& file);                          // solo se il file è cambiato dall'ultima volta
  std::string libero(const std::string& nome) const;                          // un file che non c'è ancora
  std::string casa_;
  std::vector<Voce> voci_;
  std::map<std::string, Letto> letti_;
  std::map<std::string, double> in_scrittura_;                                // i primati appena fatti: il file sta ancora arrivando
  std::vector<std::future<void>> scrive_;
};

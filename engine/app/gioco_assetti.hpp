#pragma once
// Gli assetti di chi gioca: quello montato su ogni auto, quelli messi da parte e quelli dei suoi primati. Tutto in file aperti:
//   <casa>/assetti/<AUTO>/in_uso.txt         quello con cui si corre adesso
//   <casa>/assetti/<AUTO>/NOME.txt           messi da parte: si possono dare a chi si vuole
//   <casa>/assetti/<AUTO>/primati/PISTA.txt  come era regolata l'auto quando ha fatto il suo tempo migliore
//   <casa>/assetti/cestino/                  ciò che si è tolto o sovrascritto
#include <map>
#include <string>
#include <vector>

#include "nucleo/assetto.hpp"

class Assetti {
 public:
  enum class Di : std::uint8_t { casa, mio, primato };        // scritto nella scheda dell'auto, messo da parte, di un primato
  struct Fatto { std::string nome, nota, file; nucleo::Assetto a; Di di = Di::mio; };
  struct Montato { nucleo::Assetto a; std::string da; };      // da: il nome di quello da cui si è partiti
  explicit Assetti(std::string casa) : casa_(std::move(casa)) {}      // vuota: non si salva niente
  bool scrivibile() const { return !casa_.empty(); }
  const Montato& su(const nucleo::Scheda& s);                 // quello montato: la prima volta lo rilegge dal disco
  void monta(const nucleo::Scheda& s, const nucleo::Assetto& a, const std::string& da = "");
  std::string nome(const nucleo::Scheda& s);                  // "di serie", "Suzuka", "Suzuka, ritoccato", "su misura"
  std::vector<Fatto> elenco(const nucleo::Scheda& s) const;
  std::string salva(const nucleo::Scheda& s, const std::string& nome, const nucleo::Assetto& a, const std::string& nota = "");      // ritorna il file; std::runtime_error se non riesce
  bool cestina(const Fatto& f) const;
  void primato(const nucleo::Scheda& s, const std::string& pista, const std::string& titolo, const nucleo::Assetto& a, const std::string& tempo) const;
  std::string cartella(const nucleo::Scheda& s) const { return casa_.empty() ? "" : casa_ + "/assetti/" + s.id; }
  void rileggi() { m_.clear(); }                              // le auto sono cambiate

 private:
  std::string casa_;
  std::map<std::string, Montato> m_;
};

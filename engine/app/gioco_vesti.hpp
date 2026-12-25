#pragma once
// Le vesti di chi gioca: quella indossata da ogni auto e quelle messe da parte. Tutto in file aperti, come gli assetti:
//   <casa>/vesti/<AUTO>/in_uso.txt      quella che si vede adesso
//   <casa>/vesti/<AUTO>/NOME.txt        messe da parte: si possono dare a chi si vuole
//   <casa>/vesti/cestino/               ciò che si è tolto o sovrascritto
#include <map>
#include <string>
#include <vector>

#include "grafica/corredo.hpp"
#include "nucleo/veste.hpp"

class Vesti {
 public:
  struct Fatta { std::string nome, nota, file; nucleo::Veste a; bool casa = false; };      // casa: scritta nel corredo dell'auto
  struct Addosso { nucleo::Veste a; std::string da; };        // da: il nome di quella da cui si è partiti
  explicit Vesti(std::string casa) : casa_(std::move(casa)) {}      // vuota: non si salva niente
  bool scrivibile() const { return !casa_.empty(); }
  const Addosso& su(const nucleo::Scheda& s);                 // la prima volta la rilegge dal disco
  void indossa(const nucleo::Scheda& s, const nucleo::Veste& a, const std::string& da = "");
  std::string nome(const nucleo::Scheda& s, const grafica::Corredo& c);      // "di serie", "Notte a Suzuka", "Notte a Suzuka, ritoccata", "su misura"
  std::string nome(const nucleo::Scheda& s, const grafica::Corredo& c, const nucleo::Veste& a, const std::string& da) const;
  std::vector<Fatta> elenco(const nucleo::Scheda& s, const grafica::Corredo& c) const;
  std::string salva(const nucleo::Scheda& s, const std::string& nome, const nucleo::Veste& a);      // ritorna il file; std::runtime_error se non riesce
  bool cestina(const Fatta& f) const;
  bool riponi(const nucleo::Scheda& s);                       // quella indossata va nel cestino: sta per arrivarne un'altra
  std::string cartella(const nucleo::Scheda& s) const { return casa_.empty() ? "" : casa_ + "/vesti/" + s.id; }
  void rileggi() { m_.clear(); }                              // le auto sono cambiate

 private:
  std::string casa_;
  std::map<std::string, Addosso> m_;
};

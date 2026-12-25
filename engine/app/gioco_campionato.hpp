#pragma once
// I campionati di chi gioca. Tutto in file aperti:
//   <casa>/campionati/miei/NOME.txt        quelli fatti da lui, con la stessa grammatica di data/campionati
//   <casa>/campionati/in_corso/CHIAVE.txt  le stagioni cominciate; se ne possono avere quante si vuole
//   <casa>/campionati/albo.txt             quelle finite, una riga ciascuna
// La griglia: gli avversari che non si hanno accanto corrono la stessa tappa in disparte, mentre si guida.
#include <atomic>
#include <future>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "nucleo/campionato.hpp"

class Campionati {
 public:
  struct Finito { std::string quando, chiave, titolo, auto_; int posto = 0, su = 0, punti = 0, vittorie = 0, tappe = 0, rimesse = 0; bool di_mod = false; };
  explicit Campionati(std::string casa) : casa_(std::move(casa)) {}
  void rileggi(const nucleo::Strati& s);           // quelli del gioco e delle mod, i propri, le stagioni e l'albo
  const std::vector<nucleo::Campionato>& tutti() const { return c_; }
  int trova(const std::string& chiave) const;
  nucleo::Stagione* stagione(const std::string& chiave) { const auto i = s_.find(chiave); return i == s_.end() ? nullptr : &i->second; }
  const std::map<std::string, nucleo::Stagione>& stagioni() const { return s_; }
  void iscrivi(nucleo::Stagione s);                // prende il posto di quella in corso, se c'è
  void salva(const std::string& chiave);
  void lascia(const std::string& chiave);          // la stagione non c'è più
  void archivia(const std::string& chiave);        // è finita: va nell'albo
  const std::vector<Finito>& albo() const { return albo_; }
  int migliore(const std::string& chiave) const;   // il miglior posto finale; 0 se non lo si è mai finito
  int vinti(const std::string& chiave) const;
  std::string salva_mio(nucleo::Campionato c);     // ritorna la chiave
  void togli_mio(const std::string& chiave);       // nel cestino
  bool scrivibile() const { return !casa_.empty(); }
  std::string cartella() const { return casa_.empty() ? "" : casa_ + "/campionati"; }
  const std::string& guaio() const { return guaio_; }

 private:
  std::string casa_, guaio_;
  std::vector<nucleo::Campionato> c_;
  std::map<std::string, nucleo::Stagione> s_;
  std::vector<Finito> albo_;
};

class Griglia {
 public:
  struct Chi { nucleo::Stile stile; nucleo::Scheda auto_; unsigned seme; };
  Griglia(const std::vector<std::uint8_t>& trk, std::vector<Chi> chi, const nucleo::Regole& r);
  ~Griglia();
  bool pronta() const { return fatti_ == chi_.size(); }
  void aspetta() { for (auto& f : lavori_) f.wait(); }
  const std::vector<Chi>& chi() const { return chi_; }
  const nucleo::Solitaria& esito(size_t i) const { return e_[i]; }      // solo se è pronta

 private:
  std::vector<Chi> chi_;
  std::vector<nucleo::Solitaria> e_;
  std::atomic<size_t> fatti_{0};
  std::atomic<bool> basta_{false};
  std::vector<std::future<void>> lavori_;
};

// Il giornale del giorno dopo: un titolo e qualche riga, ricavati dai risultati. nome: come si chiama un pilota
struct Giornale { std::string titolo; std::vector<std::string> righe; };
Giornale giornale(const nucleo::Stagione& s, const std::map<std::string, std::string>& nome, const std::string& pista);

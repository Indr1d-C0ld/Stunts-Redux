#pragma once
// Gli obiettivi, letti da obiettivi/*.txt: sono dati, e una mod può aggiungerne. Due specie.
//   serie     un contatore della carriera e quattro traguardi, dal bronzo al platino, ognuno col suo nome e la sua icona
//   impresa   una cosa sola da fare, di solito in una corsa: si riconosce da una o più condizioni sul referto
#include <array>
#include <functional>
#include <string>
#include <vector>

#include "nucleo/cronista.hpp"
#include "nucleo/strati.hpp"

namespace nucleo {

struct Categoria { std::string chiave, titolo, forma, trama, smalto, origine; };

struct Condizione {                                // "volo >= 3", "auto = COUN|FGTO", "@vinte/pilota:SV >= 1" (la @ guarda la carriera, non la corsa)
  std::string campo;
  bool carriera = false, scritta = false;
  std::string op;                                  // = != < > <= >=
  double n = 0;
  std::vector<std::string> testi;
  bool vale(const Referto* r, const Contatori& c) const;
};
std::vector<Condizione> leggi_condizioni(const std::string& testo);      // "arrivo = 1 e volo >= 3"; std::runtime_error se non si capisce

struct Obiettivo {
  std::string chiave, categoria, origine;          // chiave: unica; quelle di una mod cominciano con la sua sigla
  bool serie = true;
  std::string conta, dice, uno, unita;             // serie: il contatore; dice: "Percorri {n} km"; uno: come si dice quando il traguardo è 1
  bool sotto = false;                              // si vince scendendo: "da 0 a 100 in meno di"
  int cifre = 0;
  std::vector<double> gradi;                       // serie: quattro
  std::vector<std::string> nomi, icone;            // quattro, o uno
  std::vector<Condizione> se;                      // impresa
  int grado = 2;                                   // impresa: quanto è rara
  size_t quanti() const { return serie ? 4 : 1; }
  int metallo(size_t i) const { return serie ? static_cast<int>(i) : grado; }
  std::string id(size_t i) const { return serie ? chiave + "#" + std::to_string(i + 1) : chiave; }
  std::string numero(double v) const;              // come si scrive un valore di questa serie
  std::string descrizione(size_t i) const;
};

class Obiettivi {
 public:
  Obiettivi() = default;
  explicit Obiettivi(const Strati& dati);          // std::runtime_error con file, riga e motivo
  static void prova(const std::string& file, const std::string& origine = "");      // per controllare quelli di una mod
  const std::vector<Categoria>& categorie() const { return c_; }
  const std::vector<Obiettivo>& tutti() const { return o_; }
  size_t traguardi() const { size_t n = 0; for (const auto& o : o_) n += o.quanti(); return n; }
  int trova(const std::string& chiave) const;
  const Categoria* categoria(const std::string& chiave) const;
  // quelli raggiunti: chiama `preso` per ognuno. r: la corsa in corso o appena finita; nullptr se non c'entra una corsa
  void valuta(const Contatori& c, const Referto* r, const std::function<void(const Obiettivo&, size_t)>& preso) const;
  static bool raggiunto(const Obiettivo& o, size_t i, double v) { return o.sotto ? v > 0 && v <= o.gradi[i] : v >= o.gradi[i]; }

 private:
  void leggi(const std::string& file, const std::string& origine);
  std::vector<Categoria> c_;
  std::vector<Obiettivo> o_;
};

}  // namespace nucleo

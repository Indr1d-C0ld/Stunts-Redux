#pragma once
// Il registro di chi gioca: ogni corsa, i conti di una carriera, la telemetria e gli obiettivi raggiunti. Tutto in file aperti:
//   <casa>/registro/corse.txt              una riga per corsa, si aggiunge e basta
//   <casa>/registro/contatori.txt          le somme; se manca, o è vuoto o illeggibile, si rifà dalle corse
//   <casa>/registro/obiettivi.txt          quelli raggiunti: quando, dove, con che auto
//   <casa>/registro/telemetria/*.csv       le ultime corse, un campione ogni dieci metri; si aprono con un foglio di calcolo
//   <casa>/registro/telemetria/primati/    la più veloce per pista e per auto: è quella con cui ci si confronta
#include <future>
#include <map>
#include <string>
#include <vector>

#include "nucleo/obiettivi.hpp"
#include "nucleo/salva.hpp"

class Registro {
 public:
  static constexpr size_t TELEMETRIE = 300;        // quante corse tengono la telemetria
  struct Preso { std::string quando, pista, auto_; };
  explicit Registro(std::string casa);             // vuota: si conta lo stesso, ma non si salva niente
  ~Registro() { if (sporco_) scrivi_conti(); aspetta(); }
  void obiettivi(nucleo::Obiettivi o) { ob_ = std::move(o); }
  const nucleo::Obiettivi& obiettivi() const { return ob_; }
  const nucleo::Contatori& contatori() const { return c_; }
  const std::vector<nucleo::Referto>& corse();     // dalla più vecchia; si leggono la prima volta che servono
  const Preso* preso(const std::string& id) const { const auto i = presi_.find(id); return i == presi_.end() ? nullptr : &i->second; }
  size_t presi(bool solo_del_gioco = false) const;                            // fra quelli che ci sono adesso: una mod spenta porta via i suoi

  void chiudi(nucleo::Referto r, const nucleo::Telemetria& t);      // una corsa è finita, o si è lasciata
  void conta(const std::string& chiave, double quanto = 1);         // ciò che succede fuori dalle corse
  void respira(double dt);                         // ogni tanto scrive ciò che è cambiato
  void segna(const std::string& chiave);           // una volta sola: "costruite/pista:NOME"
  void controlla(const nucleo::Referto* in_corso = nullptr);        // con la corsa in corso, che nei conti non c'è ancora
  bool vuoto() const { return c_.empty(); }
  void eredita(const nucleo::Contatori& c);        // ciò che si era già fatto prima che il registro esistesse: gli obiettivi arrivano, ma senza squilli
  std::vector<std::string> nuovi();                // gli obiettivi raggiunti dall'ultima volta che si è chiesto

  nucleo::Telemetria telemetria(const nucleo::Referto& r);          // vuota se non c'è più
  static std::string strada(const nucleo::Referto& r);               // il nome dei primati di quella corsa: la pista, e il tempo se la bagna
  nucleo::Telemetria migliore(const std::string& pista, const std::string& auto_);
  std::string cartella() const { return casa_.empty() ? "" : casa_ + "/registro"; }
  const std::string& guaio() const { return guaio_; }               // che cosa non si è letto o scritto; vuoto se va tutto bene
  void aspetta() { for (auto& s : scrive_) if (s.valid()) s.wait(); scrive_.clear(); }
  static std::string adesso();                     // "2026-12-24 18:30:15"

 private:
  void scrivi_conti(nucleo::Disco d = nucleo::Disco::aspetta);
  void prendi(const nucleo::Obiettivo& o, size_t i, const nucleo::Referto* r);
  std::string casa_, guaio_;
  nucleo::Obiettivi ob_;
  nucleo::Contatori c_;
  std::vector<nucleo::Referto> corse_;
  bool lette_ = false, sporco_ = false;
  double da_ = 0;
  std::map<std::string, Preso> presi_;
  std::vector<std::string> nuovi_;
  std::map<std::string, nucleo::Telemetria> tel_;  // le ultime, in memoria: il file può essere ancora in scrittura
  std::vector<std::future<void>> scrive_;
};

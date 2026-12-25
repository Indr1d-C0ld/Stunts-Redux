#pragma once
// La vita attorno alla pista: pubblico, commissari, animali, mezzi, cielo abitato. Guarda la corsa e reagisce, ma non la tocca mai: nessuno
// di loro è solido, e nella fisica non c'è traccia che esistano. Dove stanno lo dicono la pista e un seme, quindi una pista ha sempre lo stesso
// pubblico; chi sono, scenario per scenario, sta in data/vita/*.txt.
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "grafica/figure.hpp"
#include "grafica/mezzi.hpp"
#include "grafica/scena.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/strati.hpp"

namespace grafica {

enum class Quando : std::uint8_t { sempre, giorno, notte };
enum class Natura : std::uint8_t { uccelli, cicale, grilli, mare, citta, vento, conteggio };

struct Abitanti {                                  // un file di data/vita
  double folla = 1;
  std::vector<Vestito> gente;
  Vestito commissario;
  std::vector<Cosa> barriere;
  std::vector<std::pair<Cosa, Quando>> roba;       // ciò che la gente si porta dietro
  struct Parcheggio { Mezzo m; int quanti; bool lavora; };
  std::vector<Parcheggio> mezzi;
  struct Branco { Specie s; int branchi, da, a; Quando quando; bool in_volo; };
  std::vector<Branco> animali;
  std::vector<std::pair<Volo, int>> cielo;
  std::array<float, static_cast<size_t>(Natura::conteggio)> suoni{};
  static Abitanti leggi(const std::string& file);  // std::runtime_error con file, riga e motivo
};
const char* file_vita(int scenario);               // "vita/deserto.txt"

struct Ascolto {                                   // ciò che arriva alle orecchie, 0..1
  float folla = 0, applauso = 0, spavento = 0, trombe = 0, campane = 0, elica = 0;
  std::array<float, static_cast<size_t>(Natura::conteggio)> natura{};
};

class Vita {
 public:
  Vita(const nucleo::Pista& p, const nucleo::Percorso& via, const Tavolozza& t, const nucleo::Strati& dati, double affluenza = 1);
  ~Vita();

  int quanto = 2;                                  // 0 nessuno, 1 la metà, 2 tutti
  // dopo ogni quadro: che cosa hanno fatto le auto. ora: s dall'accensione della gara, così rivedendola la gente fa le stesse cose
  void avanza(double dt, double ora, const nucleo::Gara& io, const nucleo::Gara* lui);
  void salta();                                    // l'auto è stata portata in un altro momento: tutti al loro posto
  // ciò che si vede da lì: le figure restano di Vita, i mezzi si aggiungono alle istanze
  void mostra(const Camera& c, const Scena& s, Atmosfera& a, std::vector<Istanza>& is, std::vector<Ombra>& om);
  Ascolto ascolta(const nucleo::Vec3& orecchio) const;

  // ciò che è successo da quando lo si è chiesto l'ultima volta: contatori per il registro, "applausi", "abbattuti/cosa:cono", "avvistati/specie:cervo"
  std::vector<std::pair<std::string, double>> novita() { return std::exchange(novita_, {}); }

  // per le prove e per il registro
  struct Conto { int persone = 0, commissari = 0, animali = 0, stormi = 0, mezzi = 0, cose = 0, velivoli = 0, gruppi = 0; };
  Conto conto() const;
  double piu_vicino(const nucleo::Gara& g) const;  // m fra l'auto e la persona o l'animale più vicini adesso
  double dalla_strada() const;                     // m: quanto dista dal bordo chi sta più vicino, a riposo
  std::vector<std::pair<std::string, nucleo::Vec3>> creature() const;                // animali, mezzi e velivoli, dove sono adesso
  std::vector<nucleo::Vec3> luoghi() const;        // il centro di ogni gruppo di pubblico

 private:
  struct Interno;
  std::unique_ptr<Interno> i_;
  std::vector<std::pair<std::string, double>> novita_;
};

// i nomi di tutto ciò che si può avvistare, per il taccuino: chiave ("cervo", "mongolfiera") e nome
struct Avvistabile { std::string chiave, nome; int specie = -1, volo = -1; };
const std::vector<Avvistabile>& avvistabili();
std::vector<bool> abitano(const nucleo::Strati& dati, int scenario);      // quali di loro vivono in quello scenario

}  // namespace grafica

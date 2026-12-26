#pragma once
// La regia: mette insieme mondo, auto, abitacolo e informazioni in un quadro. Legge la gara e non la modifica mai.
#include <array>
#include <deque>
#include <memory>
#include <string>
#include <vector>

#include "grafica/vita.hpp"
#include "grafica/abitacolo.hpp"
#include "grafica/carrozzeria.hpp"
#include "grafica/ritratto.hpp"
#include "grafica/scena.hpp"
#include "grafica/scritte.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/gara.hpp"
#include "nucleo/nastro.hpp"
#include "nucleo/spettacolo.hpp"

namespace grafica {

// le prime cinque si usano anche guidando; le altre quando si rivede: accanto a una ruota, attorno all'auto, e il regista che sceglie da sé
enum class Vista : std::uint8_t { abitacolo, inseguimento, cofano, tribuna, elicottero, ruota, orbita, regista, conteggio };
inline constexpr int VISTE_GARA = 5;
const char* nome(Vista v);

using Cartella = nucleo::Strati;                   // da dove si leggono forme e cruscotti: data/, con sopra le mod

class Regia {
 public:
  // con un duello si vede anche l'avversario; `album` serve per il suo volto nella radio e può mancare
  Regia(const nucleo::Pista& p, const nucleo::Percorso& via, const nucleo::Gara& g, const Cartella& c, const Caratteri& f, const nucleo::Duello* d = nullptr, const Album* album = nullptr);

  Vista vista = Vista::abitacolo;
  bool informazioni = true, note = true, specchietto = true;
  struct Mostra { bool cronometro = true, mappa = true, tachimetro = true, spinte = true, guasti = true, cielo = true, distacco = true, radio = true, frecce = true, spettacolo = true; } mostra;      // uno per uno, quando le informazioni sono accese
  struct Occhi { double campo = 0, testa = 1, distanza = 1, quota = 1; } occhi;      // gradi in più o in meno; quanto si muove la testa; la telecamera che insegue
  int nuvole = 1;                                  // fumo, polvere e spruzzi: 0 pochi, 1 come sempre, 2 tanti
  int ritmo = 100;                                 // velocità di gioco, per cento: se non è 100 si scrive accanto al tempo
  std::string avviso;                              // riga in basso: aiuti, cambio, pausa
  double migliore = 0;                             // s, 0 se non c'è
  bool dimostrazione = false;
  Scritte scritte;                                 // come si chiamano i comandi: tastiera o gamepad
  double sguardo = 0;                              // rad: dove guarda chi guida; 0 avanti, PI dietro
  int rapporto = 0;                                // 1 la scheda completa dei danni, 2 la telemetria del telaio: si guida con lei accesa
  std::string assetto;                             // il nome dell'assetto montato; vuoto se è di serie
  std::string bilancio;                            // "3 vinte, 1 persa": lo scrive il gioco nel pannello finale

  // lo spettacolo: chi giudica, e con che cosa si confronta. nullptr: nessuno guarda (nei replay, e dopo aver ripreso a guidare da uno)
  const nucleo::Giuria* giuria = nullptr;
  std::array<double, 4> soglie{};                  // bronzo, argento, oro, platino
  double spettacolo_migliore = 0;
  bool spettacolo_primato = false;

  // una lezione della scuola: i testi li prepara il gioco, che sa giudicare
  struct Lezione_ {
    bool attiva = false, maestro = false, ripresa = false;                        // ripresa: si è tornati indietro col replay, non si danno voti
    std::string titolo, dice, misura, migliore;
    std::array<std::string, 4> gradi;
    std::vector<std::pair<std::string, int>> serve;                              // 0 da fare, 1 fatto, 2 perso
    int medaglia = -1, prossima = -1, aveva = -1;
    bool finita = false, passata = false, primato = false, lenta = false, dopo = false;
  } lezione;

  // campionato: a che posto si è adesso, contando chi corre in disparte
  bool campionato = false, posto_bene = false;
  std::string posto, posto_da;                     // "3º su 7", "a 1,2 s da Skid Vicious"

  // rivedere
  bool rivedibile = false;                         // questa corsa si può rivedere: lo si dice all'arrivo
  bool replay = false;                             // niente note né pannelli d'arrivo
  bool segue_lui = false;                          // si inquadra l'avversario
  bool pulita = false;                             // solo la scena, senza strumenti: per guardare, o per una fotografia
  int basso = 0;                                   // pixel in fondo allo schermo occupati da altro
  int ruota = 0;                                   // 0 ant sx, 1 ant dx, 2 post sx, 3 post dx
  struct Orbita { double giro = 2.5, alza = 0.20, lontano = 6.4; } orbita;      // rad, rad, m
  void salta(bool tutto = true);                   // l'auto è stata portata in un altro momento; senza `tutto` la carrozzeria si rifà solo se è cambiata
  Vista inquadratura() const;                      // quella vera, anche quando sceglie il regista

  // il fantasma: la propria corsa migliore, che si vede e non si tocca
  bool mostra_fantasma = true;
  void metti_fantasma(std::shared_ptr<const nucleo::Fantasma> f, const nucleo::Scheda& s, const Cartella& c, const std::string& chi);      // nullptr: nessuno
  const nucleo::Fantasma* fantasma() const { return fant_.get(); }
  bool al_riparo() const;                          // sotto una galleria o un tetto: lì non piove
  double spazzola() const { return spazzola_; }    // a che punto è la spazzolata, 0..1 andata e ritorno
  bool distacco_noto() const { return fant_noto_; }
  double distacco() const { return fant_distacco_; }            // s, penalità comprese; positivo se si è avanti a lui

  void avanza(double dt, const nucleo::Comandi& c);             // fumo, strumenti, telecamere
  void disegna(Tela& t);
  void azzera();                                   // dopo una ripartenza o una rimessa: la telecamera salta al posto giusto
  const Tavolozza& tavolozza() const { return scena_->tavolozza(); }
  const Scena& scena() const { return *scena_; }
  Vita& vita() { return *vita_; }                  // chi sta attorno alla pista
  const Vita& vita() const { return *vita_; }
  nucleo::Vec3 orecchio() const { return camera().pos; }

 private:
  struct Particella { nucleo::Vec3 p, v; double eta, vita, r, denso; Rampa rampa; double livello; std::uint32_t seme; };
  struct Relitto { std::shared_ptr<Modello> m; nucleo::Vec3 p, v, giro; nucleo::Quat q; double spesso, eta; bool fermo; };      // un pezzo che si è staccato
  struct Occhio { unsigned vista = 0; size_t lette = 0; double dal_cambio = 1; };                                               // che cosa si è già mostrato dei danni di un'auto
  struct Tavola { double x0, y0, k; std::vector<std::pair<int, int>> punti; };
  Camera camera() const;
  bool lui_in_quadro() const { return segue_lui && duello_; }
  const nucleo::Gara& chi() const { return lui_in_quadro() ? duello_->lui : *gara_; }          // chi si sta guardando
  const Carrozzeria& la_sua() const { return lui_in_quadro() ? *altra_ : *carrozzeria_; }
  void dirige(double dt);                          // il regista
  void insegue_fantasma(double dt);
  void pannello_fantasma(Tela& t) const;
  bool postazione_buona(size_t i, double lontano) const;
  bool gira_la_testa() const { return std::fabs(sguardo) > 0.12; }
  void informa(Tela& t) const;
  void mappa(Tela& t, int x, int y, int lato) const;
  void nota(Tela& t) const;
  void centro(Tela& t) const;
  void segnali(Tela& t) const;                     // dimostrazione e avvisi
  void fuma(const nucleo::Veicolo& v);
  // il tempo che fa (regia_cielo.cpp)
  void atmosfera(const Camera& c);                 // fari, bagliori, lampi: ciò che la scena deve sapere di questo quadro
  void lampade(const nucleo::Veicolo& v, bool frena, bool davanti);
  struct Traccia { std::array<nucleo::Vec3, 4> da, lato; std::array<float, 4> forza{}; std::array<bool, 4> viva{}; };
  void striscia(const nucleo::Veicolo& v, Traccia& t);
  void goccia(double dt);
  void parabrezza(Tela& t) const;                  // gocce e spazzole
  void che_tempo_fa(Tela& t) const;
  std::vector<Strisciata> segni_;
  size_t segno_ = 0;                               // il prossimo da riscrivere
  float metri_ = 0;
  Traccia mie_, sue_;
  struct Goccia { float x, y, r; };
  std::vector<Goccia> gocce_;
  double spazzola_ = 0;                            // fase della spazzolata, 0..1 andata e ritorno
  bool fari() const { return scena_->tavolozza().buio > 0.2f; }
  void rompi(const nucleo::Veicolo& v, Carrozzeria& c, Occhio& o, double dt);      // ammaccature, detriti, schegge
  void perdite(const nucleo::Veicolo& v);          // vapore, fumo d'olio, scintille
  void detriti(double dt);
  void crepe(Tela& t) const;                       // il parabrezza visto da dentro
  void sagoma(Tela& t, int cx, int y, double scala, const nucleo::Danni& d) const;            // l'auto dall'alto, ogni pezzo col suo stato
  void stato_danni(Tela& t) const;
  void scheda_danni(Tela& t) const;
  void scheda_telaio(Tela& t) const;               // molle, ruote, telaio e sterzo, dal vivo
  void ricorda(double dt);                         // e la loro memoria, per i grafici
  void rivale(Tela& t) const;                      // distacco e radio
  void vicinanza(Tela& t) const;                   // frecce ai lati quando l'altro è accanto e non si vede
  int lezione_alta() const;                        // pixel del riquadro della lezione (regia_scuola.cpp)
  void in_lezione(Tela& t, int y) const;
  void voto(Tela& t) const;
  double dal_voto_ = 0;                            // s da quando c'è il voto
  void spettacolo(Tela& t) const;                  // la figura appena fatta, la serie aperta, i punti (regia_spettacolo.cpp)
  void giudizio(Tela& t) const;                    // e all'arrivo, quanto è piaciuta
  void verdetto(Tela& t) const;                    // pannello finale del duello

  const nucleo::Pista* pista_;
  const nucleo::Percorso* via_;
  const nucleo::Gara* gara_;
  const nucleo::Duello* duello_;
  const Album* album_;
  std::unique_ptr<Carrozzeria> altra_;
  Livrea livrea_;
  const Caratteri* f_;
  std::unique_ptr<Scena> scena_;
  std::unique_ptr<Vita> vita_;
  std::unique_ptr<Carrozzeria> carrozzeria_;
  std::unique_ptr<Abitacolo> abitacolo_;
  Letture letture_;
  std::deque<Particella> fumo_;
  std::vector<Relitto> relitti_;
  Occhio mio_, suo_;
  struct Annuncio { double quando; std::string testo; int grado; };
  std::vector<Annuncio> annunci_;                  // che cosa si è rotto, e quando
  std::vector<nucleo::Nota> note_;
  std::vector<nucleo::Vec3> postazioni_;           // telecamere a bordo pista
  size_t postazione_ = 0;
  double tempo_ = 0, freno_ = 0, dal_volo_ = 9, dal_guaio_ = 0;
  nucleo::Quat qcam_;
  nucleo::Vec3 testa_, pcam_;
  double tira_ = 0, balla_ = 0, lenta_ = 1;         // Nm medi alle mani; m di cui la testa sobbalza; g medi lungo l'alto
  struct Istante { std::array<float, 4> corsa, carico; float lato, lungo; };
  std::deque<Istante> memoria_;                    // gli ultimi secondi del telaio, sessanta al secondo
  double da_memoria_ = 0;
  bool pronta_ = false;
  std::uint32_t seme_ = 1;
  double emette_ = 0;
  mutable Tavola tavola_{};
  Vista scelta_ = Vista::inseguimento;             // del regista, e per quanto ancora
  double resta_ = 0;
  unsigned stacchi_ = 0;
  std::shared_ptr<const nucleo::Fantasma> fant_;
  std::unique_ptr<nucleo::Veicolo> fant_v_;
  std::unique_ptr<Carrozzeria> fant_c_;
  std::string fant_chi_, fant_forma_;
  double fant_distacco_ = 0, fant_mostra_ = 0, fant_da_ = 0;
  bool fant_noto_ = false, fant_freno_ = false;
};

std::string punti_testo(double p);                 // 12.340
std::uint8_t tinta_medaglia(int m);                 // 0 bronzo, 3 platino; -1 spenta
const char* nome_medaglia(int m);
std::string tempo_testo(double s);                 // 1:23.45
std::string distacco_testo(double s, int cifre);   // "+0,32 s", "−1,4 s"

}  // namespace grafica

#pragma once
// Il cantiere: si costruisce una pista sulla pianta, la si guarda come plastico, la si prova, la si salva e la si passa ad altri.
// Funziona con il mouse, con la sola tastiera o con il solo gamepad.
#include <array>
#include <functional>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "gioco_archivio.hpp"
#include "grafica/abitacolo.hpp"
#include "grafica/plastico.hpp"
#include "grafica/tela.hpp"
#include "nucleo/bozza.hpp"
#include "nucleo/gara.hpp"
#include "tasti.hpp"

class SchermoEditor {
 public:
  enum class Esito { resta, esci, prova };
  enum class Attrezzo : std::uint8_t { pezzo, penna, gomma, preleva, scelta, alza, scava, acqua, prosciuga, spiana, tessera };
  enum class Foglio : std::uint8_t { nessuno, menu, apri, scrivi, scheda, caso, collaudo, aiuto, domanda };

  SchermoEditor(Archivio& a, const grafica::Caratteri& f, const std::vector<nucleo::Scheda>& garage, comandi::Banco& b, const Servizi& s);
  ~SchermoEditor();
  Esito passo(const Tasti& t, double dt);
  void disegna(grafica::Tela& t);
  const grafica::Tavolozza& tavolozza() { return plastico().tavolozza(); }

  bool apri(const std::string& nome);              // una pista dell'archivio; le originali si aprono come copia
  void carica(const nucleo::Bozza& b, const std::string& nome);
  void ricevi(const std::vector<std::string>& file);           // trascinati sulla finestra
  const nucleo::Bozza& bozza() const { return b_; }
  nucleo::Bozza& bozza() { return b_; }
  const std::string& nome() const { return nome_; }
  // la prova chiesta con Esito::prova
  bool da_qui() const { return da_qui_; }
  nucleo::Vec3 partenza() const;
  void dalla_prova(const nucleo::Vec3& dove, double tempo, const std::string& auto_);       // tempo 0: non finita, o non partita dal via
  void mod_cambiate() { plastici_.clear(); esame_.reset(); prova_.reset(); }      // auto e colori sono altri: ciò che si era calcolato non vale più
  size_t quale_auto = 0;                           // con cui si prova: la sceglie il garage

  // per le prove
  Attrezzo attrezzo() const { return attrezzo_; }
  Foglio foglio() const { return foglio_; }
  bool esaminata() const { return esame_ && esame_->firma == b_.firma(); }
  bool chiusa() const { return esaminata() && esame_->via->chiuso; }
  bool collaudata() const;
  const std::string& avviso() const { return avviso_; }

 private:
  struct Esame {                                   // il giro completo: si rifà da solo, in un altro filo, appena si smette di toccare
    std::uint32_t firma = 0;
    unsigned numero = 0;
    std::shared_ptr<const nucleo::Pista> pista;
    std::shared_ptr<const nucleo::Percorso> via;
    int curve = 0, giri = 0, viti = 0, tubi = 0;
    double stima = 0, terra = 0;                   // s sul giro dell'auto scelta; quota di fondo sconnesso
    std::vector<nucleo::Cella> passa;
  };
  struct Prova {                                   // il collaudo: ogni auto fa un giro col pilota automatico
    struct Riga { std::string nome, id; bool finita = false, arrivata = false; double tempo = 0, massima = 0; int rimesse = 0; };
    std::vector<Riga> righe;
    std::vector<nucleo::Vec3> guai;
    std::uint32_t firma = 0;
    size_t prossima = 0;
    std::mutex m;
    std::vector<std::jthread> fili;
  };
  struct Zona { int x, y, w, h, id; std::string testo; bool acceso = false, spento = false; };

  grafica::Plastico& plastico();
  grafica::Plastico::Finestra finestra() const { return {MX, MY, ML, ML, px_, sx_, sz_}; }
  nucleo::Cella qui() const { return {static_cast<int>(cx_), static_cast<int>(cz_)}; }
  nucleo::Cella appoggio(std::uint8_t codice) const;           // dove finisce la cella principale di un pezzo centrato sul cursore
  std::uint8_t codice() const;
  std::vector<Zona> zone() const;
  std::vector<int> scaffale() const;               // mattoni della scheda aperta
  void fai(int id);
  void scegli(int scheda, int quale);
  void gira(int q);
  void specchia();
  void ingrandisci(int verso);
  void insegui();                                  // la mappa segue il cursore
  void comincia(bool tastiera);                    // si preme l'attrezzo
  void prosegui();                                 // il cursore è su un'altra cella
  void finisci();
  void posa_qui();
  void terreno_qui();
  void di(const std::string& s, double t = 3.5) { avviso_ = s; avviso_t_ = t; }
  void salva(bool altro_nome);
  void esporta();
  void incolla_codice();
  void importa_uno(const std::function<std::string()>& come);
  void scrivi(const std::string& domanda, const std::string& ora, size_t massimo, std::function<void(const std::string&)> poi);
  void chiedi(const std::string& domanda, std::vector<std::pair<std::string, std::function<void()>>> risposte);
  void lascia_e(const std::function<void()>& poi);             // se la bozza non è salvata, prima chiede
  void collauda();
  void prossimo_avviso();
  void mescola();
  void esamina();
  void passo_foglio(const Tasti& t, double dt, Esito& e);
  void voce_menu(int v, Esito& e);
  void disegna_mappa(grafica::Tela& t);
  void disegna_pannello(grafica::Tela& t);
  void disegna_foglio(grafica::Tela& t);
  std::string quota_testo(const nucleo::Cella& c) const;

  static constexpr int MX = 4, MY = 26, ML = 480, PX = 490, PW = 466;
  Archivio& a_;
  const grafica::Caratteri& f_;
  const std::vector<nucleo::Scheda>& garage_;
  comandi::Banco& banco_;
  const Servizi& s_;
  std::map<int, std::unique_ptr<grafica::Plastico>> plastici_;
  nucleo::Bozza b_;
  std::string nome_;
  double cx_ = 15.5, cz_ = 15.5;                   // cursore, in celle dall'angolo sud-ovest
  int px_ = 16, sx_ = 0, sz_ = 0;
  Attrezzo attrezzo_ = Attrezzo::pezzo;
  int scheda_ = 0, quarti_ = 0, fondo_ = 0, pennello_ = 1, tessera_ = 6;
  std::array<int, 8> scelto_{};
  bool larghe_ = true, griglia_ = true, mostra_via_ = true, scaffale_attivo_ = false;      // scaffale attivo: le frecce scelgono i pezzi
  bool viva_ = false, da_tastiera_ = false, tenuto_ = false;   // un gesto in corso
  std::vector<nucleo::Cella> via_, posati_;
  std::optional<std::array<int, 4>> sel_;
  std::optional<nucleo::Ritaglio> in_mano_, appunti_;
  bool plastico_ = false;
  double giro_ = 0.6, alto_ = 0.8, zoom_ = 1;
  nucleo::Vec3 centro_{nucleo::LATO * nucleo::CELLA / 2, 0, nucleo::LATO * nucleo::CELLA / 2};
  bool da_qui_ = false, chiede_prova_ = false, chiede_uscita_ = false;
  double tempo_ = 0, avviso_t_ = 0, quieto_ = 0, ricovero_ = 0;
  std::string avviso_;
  std::uint32_t firma_ = 0;
  std::vector<nucleo::Guaio> guai_;
  size_t guaio_ = 0;
  std::shared_ptr<const Esame> esame_;
  std::future<std::shared_ptr<const Esame>> arriva_;
  unsigned numero_ = 0;
  std::unique_ptr<Prova> prova_;
  // foglio aperto sopra il pannello
  Foglio foglio_ = Foglio::nessuno;
  int voce_ = 0;
  std::string domanda_, testo_;
  bool proposto_ = false;                          // il testo proposto è tutto selezionato: la prima lettera lo sostituisce
  size_t massimo_ = 40;
  std::function<void(const std::string&)> poi_;
  std::vector<std::pair<std::string, std::function<void()>>> risposte_;
  std::array<int, 6> ricetta_{1, 1, 1, 0, 2, 0};   // lunghezza, acrobazie, rilievi, fondi, paesaggio, scenario
  std::map<std::string, nucleo::Ritaglio> miniature_;
  std::array<nucleo::Ritaglio, 5> segni_;          // le figure degli attrezzi del terreno
};

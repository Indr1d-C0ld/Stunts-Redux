#pragma once
// La scheda tecnica di un'auto, letta da data/auto/<CODICE>.toml. Nessun valore è scritto nel codice.
#include <string>
#include <utility>
#include <vector>

#include "nucleo/danni.hpp"
#include "nucleo/strati.hpp"
#include "nucleo/veste.hpp"

namespace nucleo {

inline constexpr double GINOCCHIO = 0.25;      // m/s, da qui l'ammortizzatore si ammorbidisce

struct Scheda {
  std::string id, nome, breve, categoria, motore, descrizione;
  int anno = 0;
  struct { double zero_cento, velocita_massima, quattrocento, frenata_100, laterale; } attese{};
  struct { double totale, anteriore, baricentro; } massa{};
  struct { double lunghezza, larghezza, altezza, passo, carreggiata_ant, carreggiata_post, luce; } dim{};
  struct { double cx, area, cz_ant, cz_post; } aero{};
  // parte della deportanza che viene dal fondo: c'è solo con l'auto vicina a terra, in volo restano le ali
  double effetto_suolo() const { return categoria == "endurance" ? 0.65 : categoria == "monoposto" ? 0.55 : 0.0; }
  struct {
    double cilindrata, minimo, limitatore, inerzia;
    bool sovralimentato;
    std::vector<std::pair<double, double>> coppia;   // giri/min, Nm
    bool turbo;
    double soglia, piena, ritardo, base;
    double pressione;                                // bar della sovralimentazione di serie
  } mot{};
  struct {
    bool integrale;
    std::vector<double> marce;
    double retromarcia, finale, rendimento, cambiata, quota_ant, blocco_ant, blocco_centro, blocco_post;
  } tra{};
  struct {
    std::string ant, post;
    double raggio_ant, raggio_post, mu, sensibilita, deriva_picco, scorrimento_picco, sterrato, ghiaccio, erba;
    double deriva_picco_post;                        // il retrotreno ha gomme più larghe e più rigide: è ciò che dà il sottosterzo naturale
    double bar[2];                                   // pressione di fabbrica a freddo, davanti e dietro
    double bagnato = 0.75, drena = 2.5;              // quanta aderenza resta sull'asfalto lucido d'acqua; mm d'acqua che il battistrada manda via a 85 km/h
    bool dette = false;                              // le due qui sopra stanno scritte nella scheda; altrimenti si ricavano dal genere di auto
  } gom{};
  struct { double frequenza_ant, frequenza_post, smorzamento, corsa, antirollio, antirollio_ant, ritorno, digressivo; } sos{};      // ritorno: estensione rispetto alla compressione; digressivo: quanta parte dello smorzamento resta quando la botta è veloce
  struct Geometria {                                 // [0] davanti, [1] dietro
    std::string schema[2];
    double campanatura[2], recupero[2];              // rad, rad per metro di compressione: quanto la ruota si inclina verso l'interno salendo
    double convergenza[2], sterzo_corsa[2];          // rad per ruota e rad per metro: positivi se le punte si chiudono
    double centro_rollio[2], anti[2];                // m da terra; quota del trasferimento longitudinale che passa dai bracci
    double cedevolezza[2];                           // rad per N: davanti positiva dà sottosterzo, dietro positiva dà stabilità
    double non_sospesa[2], gomma[2];                 // kg per ruota; N/m, molla verticale della gomma
    double incidenza, torsione;                      // rad; Nm per rad fra avantreno e retrotreno
  } geo{};
  double rapporto_sterzo = 15;                       // giri di volante per giro di ruota
  double servo = 0;                                  // 0 si sente tutto nelle mani, 1 niente
  bool motore_trasverso = false;
  struct { double coppia_massima, ripartizione, capacita_termica; bool abs; double dischi; } fre{};      // dischi: quota della capacità termica davanti
  double angolo_sterzo = 0;   // radianti
  std::string colore, forma;
  Veste veste;                // come l'ha voluta chi gioca: solo per il disegno, vuota di serie
  std::string colore_serie;   // com'era prima di vestirla; vuoto se non è mai stata vestita
  std::string corpo, plancia; // di chi sono la carrozzeria (forme/) e il cruscotto (cruscotti/): di norma i propri
  struct { double portata = 46, apertura = 0.36, quota = 0.62; } luci;      // i fari: m a cui la luce si dimezza, tangente di mezzo fascio, m da terra
  std::string origine;        // la mod da cui viene; vuota per le auto del gioco
  struct { std::vector<double> accensioni; double basso = 0, squillo = 0, irregolare = -1; } suono;      // facoltativo: 0, 0 e -1 vogliono dire "decidi tu"
  Robustezza rob;             // di che cosa è fatta e quanto regge

  // Ciò che l'assetto ha cambiato e che non sta già nei numeri qui sopra. Così com'è vuol dire "di serie". [0] davanti, [1] dietro
  struct Regolata {
    double comprime[2]{1, 1}, estende[2]{1, 1};      // quante volte l'ammortizzatore frena, salendo e scendendo
    double alza[2]{0, 0};                            // m di altezza in più da terra
    double gonfia[2]{1, 1};                          // pressione delle gomme rispetto alla serie
    double campanatura[2]{0, 0};                     // rad in più di quella di serie
    double incrocio = 0;                             // quota di peso spostata sulla diagonale anteriore sinistra e posteriore destra
    double ala[2]{0, 0};                             // rad in più di incidenza delle ali: per il disegno
    std::vector<std::pair<std::string, int>> montate; // le scelte diverse dalla serie, come alettone 1: per il disegno
    double fino_a = 0, oltre[3]{0, 0, 0};            // m/s: sopra questa velocità i blocchi inseriti a mano si staccano e tornano questi (davanti, centro, dietro)
    bool operator==(const Regolata&) const = default;
  } reg;

  // Che cosa si può regolare, di quanto, e gli assetti già pronti: la sezione [assetto]
  struct Officina {
    struct Campo { std::string id; double da, a; };  // rispetto alla serie, nell'unità della voce; da = a = 0: qui non c'è
    struct Scelta { std::string id, nome, nota; std::vector<std::string> posizioni; std::vector<std::vector<std::pair<std::string, double>>> effetti; };
    struct Pronto { std::string nome, nota; std::vector<std::pair<std::string, double>> voci; };
    std::vector<Campo> campi;
    std::vector<Scelta> scelte;
    std::vector<Pronto> pronti;
    double ala_cz[2]{0, 0}, ala_cx[2]{0, 0};         // quanto vale un grado di ala
  } officina;

  double coppia_a(double giri) const;      // Nm a pieno gas e pressione piena
  double potenza_massima() const;          // W
  double giri_potenza() const;             // giri/min del massimo di potenza
  std::vector<double> giri_di_cambiata() const;      // a pieno gas, marcia per marcia: quando la marcia dopo spinge di più, o al limitatore
  double altezza_baricentro() const { return reg.alza[0] == 0 && reg.alza[1] == 0 ? massa.baricentro : massa.baricentro + reg.alza[0] * massa.anteriore + reg.alza[1] * (1 - massa.anteriore); }      // m da terra, com'è regolata
  std::string impronta() const;            // otto cifre: uguali se e solo se l'auto si guida e si rompe allo stesso modo
};

Scheda leggi_scheda(const std::string& percorso, std::vector<std::string>* avvisi = nullptr);      // std::runtime_error con file, riga e motivo; avvisi: le voci che non si conoscono
std::vector<Scheda> leggi_garage(const std::string& cartella);    // tutte le auto, in ordine di codice
std::vector<Scheda> leggi_garage(const Strati& dati);

}  // namespace nucleo

#pragma once
// Il gioco: titolo, garage, scelta della pista, gara. Non conosce SDL: riceve comandi già tradotti e riempie una tela.
#include <atomic>
#include <future>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "grafica/regia.hpp"
#include "piattaforma/sintesi.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/gara.hpp"
#include "nucleo/cronista.hpp"
#include "nucleo/spettacolo.hpp"
#include "gioco_annunci.hpp"
#include "gioco_anteprima.hpp"
#include "gioco_archivio.hpp"
#include "gioco_assetti.hpp"
#include "gioco_vesti.hpp"
#include "gioco_campionato.hpp"
#include "gioco_impostazioni.hpp"
#include "gioco_mod.hpp"
#include "gioco_nastri.hpp"
#include "gioco_registro.hpp"
#include "gioco_scuola.hpp"
#include "tasti.hpp"

class SchermoAssetto;
class SchermoVeste;
struct Inquadra;
class SchermoCampionato;
class SchermoClassifiche;
class SchermoComandi;
class SchermoEditor;
class SchermoElenco;
class SchermoMod;
class SchermoReplay;
class SchermoRegistro;
class SchermoScuola;

// Una riga per pista e auto. L'auto si scrive SIGLA se è quella del gioco, SIGLA~impronta se una mod la cambia; con un asterisco in fondo
// se chi gioca l'ha regolata. Le tre classi non si mescolano mai.
struct Primati {
  enum class Classe : std::uint8_t { serie, assetto, mod };
  explicit Primati(std::string file);
  double di(const std::string& pista, const std::string& auto_) const;         // 0 se non c'è
  std::pair<std::string, double> migliore(const std::string& pista, Classe c = Classe::serie) const;       // la sigla e il tempo
  bool segna(const std::string& pista, const std::string& auto_, double t);    // vero se è un primato
  const std::map<std::string, double>& tutti() const { return t_; }            // "PISTA AUTO"
 private:
  std::string file_;
  std::map<std::string, double> t_;
  std::vector<std::string> altre_;                 // righe del file che non si capiscono: si tengono e si riscrivono
};

struct Sfide {                                     // quante volte si è vinto e perso contro ciascuno
  struct Conto { int vinte = 0, perse = 0; };
  explicit Sfide(std::string file);
  Conto di(const std::string& pilota) const { const auto i = c_.find(pilota); return i == c_.end() ? Conto{} : i->second; }
  void segna(const std::string& pilota, bool vinta);
  const std::map<std::string, Conto>& tutte() const { return c_; }
 private:
  std::string file_;
  std::map<std::string, Conto> c_;
  std::vector<std::string> altre_;
};

// I primati di spettacolo: si vince salendo, e insieme ai punti resta la medaglia. Stesse chiavi dei tempi, e stesse classi separate.
struct Spettacoli {
  struct Voto { double punti = 0; int medaglia = -1; std::string auto_; };
  explicit Spettacoli(std::string file);
  Voto di(const std::string& pista, const std::string& auto_) const;
  Voto migliore(const std::string& pista) const;   // con qualunque auto, comunque regolata
  bool segna(const std::string& pista, const std::string& auto_, double punti, int medaglia);
 private:
  std::string file_;
  std::map<std::string, Voto> v_;                  // "PISTA AUTO"
  std::vector<std::string> altre_;
};

// Dove va una fotografia: foto_2026-12-30_18-05-09.bmp, e un numero in più se c'è già. Non se ne sovrascrive mai una. cartella: con la barra in fondo
std::string file_foto(const std::string& cartella, std::string quando);

class Gioco {
 public:
  enum class Dove { titolo, garage, assetto, veste, piste, avversario, cielo, carico, gara, pausa, comandi, cantiere, mod, elenco, replay, registro, campionato, classifiche, impostazioni, scuola, fine };
  enum class Contro : std::uint8_t { nessuno, mio, pista, scelto };             // il fantasma: la mia corsa migliore con quest'auto, la migliore qui con qualunque auto, un replay
  // banco: i gamepad; senza, il gioco usa un suo banco vuoto (prove e fotografie)
  // mod: le cartelle comprese col gioco, e se partire senza usarne nessuna
  struct ConMod { std::string comprese; bool senza = false; };
  Gioco(std::string dati, std::string piste, std::string primati, comandi::Banco* banco, Servizi servizi, const ConMod& mod);
  Gioco(std::string dati, std::string piste, std::string primati, comandi::Banco* banco = nullptr, Servizi servizi = {}) : Gioco(std::move(dati), std::move(piste), std::move(primati), banco, std::move(servizi), ConMod{}) {}
  ~Gioco();

  // salta i menu; pilota: la sigla dell'avversario, vuota per correre da soli; auto_sua: vuota per la stessa auto
  void parti(const std::string& pista, const std::string& auto_, bool demo, const std::string& pilota = "", const std::string& auto_sua = "");
  void cambia_vita(int verso);                     // quanta gente e quanti animali attorno alla pista: nessuno, pochi, tutti
  // le impostazioni (gioco_scelte.cpp): si leggono e si cambiano tutte di qui, da qualunque parte arrivi il comando
  const impostazioni::Valori& scelte() const { return scelte_; }
  int valore(impostazioni::V v) const;
  void imposta(impostazioni::V v, int n);
  int giro_scelte() const { return giro_scelte_; } // cresce a ogni cambiamento: finestra, suono e tastiera si aggiornano allora
  impostazioni::V appena_cambiata() const { return cambiata_v_; }
  void apri_impostazioni(int pagina = -1);
  SchermoImpostazioni* schermo_impostazioni() { return schermo_impostazioni_.get(); }
  double ritmo() const;                            // quanto corre il tempo adesso, 1 al naturale
  bool rallentata() const { return corsa_ && corsa_->ritmo < 100; }      // questa corsa è andata, almeno per un po', sotto il cento per cento
  void costruisci(const std::string& pista = "");  // apre l'editor, su una pista dell'archivio o dov'era rimasto
  SchermoEditor* editor() { return editor_.get(); }
  void apri_mod(const std::string& file = "");     // la schermata delle mod, magari per installarne una
  SchermoMod* schermo_mod() { return schermo_mod_.get(); }
  Catalogo& catalogo() { return *catalogo_; }
  void ricarica();                                 // le mod sono cambiate: auto, piloti, piste, gamepad, colori e parole si rileggono
  const std::vector<nucleo::Scheda>& garage() const { return garage_; }
  const std::vector<nucleo::Stile>& piloti() const { return piloti_; }
  const std::vector<Archivio::Voce>& piste() const { return piste_; }
  std::string chiave_auto(const nucleo::Scheda& s) const;       // con che nome si conservano i suoi primati: un'auto cambiata da una mod ha i propri
  // l'ora e il tempo della prossima corsa; a sorpresa: si tira a sorte alla partenza, fra quelli possibili lì
  void cielo(const nucleo::Meteo& m, bool a_sorpresa = false) { cielo_ = m; sorpresa_ = a_sorpresa; }
  const nucleo::Meteo& cielo() const { return cielo_; }
  void apri_cielo();
  bool cielo_pronto() const;                       // l'anteprima è quella delle scelte fatte
  std::string chiave_qui() const { return nucleo::con_meteo(piste_[pista_].chiave, sorpresa_ ? nucleo::Meteo{} : cielo_qui()); }      // dei primati, con la pista e il tempo scelti
  nucleo::Meteo cielo_qui() const;                 // quello scelto, se su questa pista può succedere; altrimenti sereno
  // replay
  void elenco(const std::string& file = "");       // apre l'elenco, magari su una corsa
  bool guarda(const std::string& file);            // rifà una corsa da un file e la mostra; falso se non si può, e l'elenco dice perché
  bool sfida(const std::string& file);             // sulla stessa pista, con la stessa auto, contro quel fantasma
  void rivedi(std::uint32_t passo);                // la corsa in corso, da quel passo
  Nastri& nastri() { return nastri_; }
  SchermoElenco* schermo_elenco() { return schermo_elenco_.get(); }
  SchermoReplay* schermo_replay() { return schermo_replay_.get(); }
  const nucleo::Ripresa* ripresa() const { return corsa_ ? corsa_->ripresa.get() : nullptr; }
  const grafica::Regia* regia() const { return corsa_ ? corsa_->regia.get() : nullptr; }
  // registro, statistiche e obiettivi
  Registro& registro() { return registro_; }
  const Annunci& annunci() const { return annunci_; }
  void apri_registro();
  SchermoRegistro* schermo_registro() { return schermo_registro_.get(); }
  int squillo() { return annunci_.squillo(registro_.obiettivi()); }      // il metallo da suonare adesso, o -1
  void fotografata(bool riuscita = true);          // se no, lo dice
  bool vale() const { return corsa_ && corsa_->vale && !demo_ && !prova_ && !corsa_->lezione; }      // per i primati e le sfide
  // campionati (gioco_tappe.cpp)
  Campionati& campionati() { return campionati_; }
  void apri_campionato(const std::string& chiave = "");         // l'elenco, o la stagione di quello
  SchermoCampionato* schermo_campionato() { return schermo_campionato_.get(); }
  void corri_tappa(bool prova);                    // la prossima della stagione aperta; prova: non conta, e si torna lì
  void ritirati();                                 // la tappa si chiude a zero punti
  const Griglia* griglia() const { return griglia_.get(); }
  void apri_classifiche();
  SchermoClassifiche* schermo_classifiche() { return schermo_classifiche_.get(); }
  // la scuola (gioco_lezioni.cpp)
  const nucleo::Scuola& scuola() const { return scuola_; }
  const Quaderno& quaderno() const { return quaderno_; }
  void apri_scuola(const std::string& chiave = "");             // magari su una lezione
  SchermoScuola* schermo_scuola() { return schermo_scuola_.get(); }
  void fai_lezione(const std::string& chiave, bool maestro = false);      // maestro: la guida lui
  std::string chiave_lezione(const nucleo::Lezione& l) const;
  void contro(Contro c) { contro_ = c; }
  Contro contro() const { return contro_; }
  // ciò che si sente e si guarda: di solito chi gioca, in un replay anche l'altro
  bool suona() const;
  const nucleo::Gara* seguita() const;
  const nucleo::Gara* altra() const;
  bool scrive() const;                             // si sta scrivendo un testo: le lettere non sono comandi
  void passo(const Tasti& t, double dt);
  void disegna(grafica::Tela& t);
  const grafica::Tavolozza& tavolozza() const;
  double luce() const { return luce_; }
  Dove dove() const { return dove_; }
  const nucleo::Gara* gara() const { return corsa_ ? corsa_->gara : nullptr; }
  const nucleo::Duello* duello() const { return corsa_ ? corsa_->duello.get() : nullptr; }
  void intorno(Suoni& s);                          // il tempo che fa, per le orecchie: ripari, spazzole, tuoni
  double urto() const { return urto_; }            // il più forte dell'ultimo quadro, per il suono
  bool dentro() const { return corsa_ && corsa_->regia->inquadratura() == grafica::Vista::abitacolo; }
  bool auto_cambiata() { const bool c = cambiata_; cambiata_ = false; return c; }
  const nucleo::Scheda& scheda() const { return corsa_ ? corsa_->gara->auto_.scheda() : mia_; }      // quella che si guida, regolata com'è
  void apri_assetto();                             // l'officina, sull'auto scelta
  SchermoAssetto* schermo_assetto() { return schermo_assetto_.get(); }
  Assetti& assetti() { return assetti_; }
  void apri_veste();                               // la carrozzeria, sull'auto scelta
  SchermoVeste* schermo_veste() { return schermo_veste_.get(); }
  Vesti& vesti() { return vesti_; }
  const Primati& primati() const { return primati_; }
  const Spettacoli& spettacoli() const { return spettacoli_; }
  const nucleo::Giuria* giuria() const { return corsa_ ? &corsa_->giuria : nullptr; }
  std::string chiave_mia() const { return chiave_auto(garage_[scelta_]) + (assetti_mia_.di_serie() ? "" : "*"); }      // con l'assetto che c'è adesso

 private:
  struct Corsa {
    nucleo::Pista pista;
    nucleo::Percorso via;
    std::unique_ptr<nucleo::Gara> sola;            // da soli
    std::unique_ptr<nucleo::Duello> duello;        // oppure in due
    nucleo::Gara* gara = nullptr;                  // quella di chi gioca, in ogni caso
    std::unique_ptr<nucleo::Pilota> pilota;
    std::unique_ptr<grafica::Regia> regia;
    std::string chiave;                            // con che nome si conservano i primati di questa pista
    std::string chiave_auto, nome_assetto;         // e quelli di quest'auto, regolata com'era alla partenza
    nucleo::Assetto assetto;
    std::unique_ptr<nucleo::Ripresa> ripresa;      // registra sempre: rivedere non si decide prima
    nucleo::CartaReplay carta;                     // ciò che si sa già alla partenza
    std::string assetto_testo, veste_testo;
    std::vector<std::uint8_t> trk;                 // vuota se la pista è una di quelle originali
    std::shared_ptr<const nucleo::Replay> intera;  // la corsa com'era quando si è aperto il replay
    bool vale = true, da_file = false, conservata = false, da_li = false, a_sorpresa = false;
    std::string nota;                              // da dire appena arriva
    nucleo::Contatori attorno;                     // applausi, avvistamenti, oggetti abbattuti in questa corsa
    nucleo::Cronista cronista;                     // guarda e conta, per il registro
    nucleo::Giuria giuria;                         // e questa dà i punti alle acrobazie
    bool scritta = false, primato = false, batte_fantasma = false;      // scritta: è già nel registro
    std::string camp, torna;                       // la chiave del campionato, se è una sua tappa; dove si torna, se è una prova libera
    std::shared_ptr<const nucleo::Lezione> lezione;      // se è una lezione della scuola
    std::unique_ptr<nucleo::Maestro> maestro;            // chi la fa vedere
    std::vector<int> sempre;                       // per ogni cosa che serve: era già vera alla partenza (1) o no (0)
    bool voto = false; double da_giudizio = 9;
    int segno = 0;                                 // fin dove si è guardato chi è avanti, in tratti da 50 m
    int ritmo = 100;                               // il più lento a cui si è guidato: sotto 100 i tempi vanno a parte
    double limatura = 0, col_pad = 0, in_corsa = 0;           // s: di quanto si è battuto il primato di prima; quanto si è guidato col gamepad
  };
  struct Avvio { std::vector<std::uint8_t> trk; std::string nome, chiave, auto_, pilota, sua; bool demo = false, prova = false, da_li = false; nucleo::Vec3 dove; bool originale = false; nucleo::Meteo meteo; bool sorpresa = false; std::string camp, torna; bool di_serie = false; std::shared_ptr<const nucleo::Lezione> lezione; };
  struct Finestra;                                 // l'anteprima del tempo (gioco_cielo.cpp)
  struct Vetrina;                                  // l'auto in mostra nel garage

  void vai(Dove d);
  void lancia(const Avvio& a);
  void rileggi_piste(bool archivio = true);        // l'archivio è cambiato
  void apri_comandi(Dove ritorno);
  const Anteprima& anteprima(size_t i);
  void disegna_titolo(grafica::Tela& t);
  void disegna_garage(grafica::Tela& t);
  void mostra(grafica::Tela& t, const nucleo::Scheda& s, int x, int y, int w, int h);      // l'auto che gira su sé stessa, in un riquadro
  nucleo::Scheda addosso(const nucleo::Scheda& s) { return nucleo::vestita(s, vesti_.su(s).a); }      // con la veste che chi gioca le ha dato
  bool mostra_veste(grafica::Tela& t, const nucleo::Scheda& s, const Inquadra& q, int x, int y, int w, int h);
  void rimonta();                                  // l'auto scelta, o il suo assetto, è cambiata
  std::vector<std::pair<std::string, int>> voci_pausa() const;
  void disegna_piste(grafica::Tela& t);
  void passo_cielo(const Tasti& t);
  void disegna_cielo(grafica::Tela& t);
  nucleo::Meteo sorteggia(int scenario) const;
  std::string detto_cielo() const;                 // "pioggia, di notte"
  void disegna_avversario(grafica::Tela& t);
  void incornicia();                               // la tavolozza col ritratto scelto
  void disegna_pausa(grafica::Tela& t);
  void disegna_guasto(grafica::Tela& t);
  bool accogli(const std::vector<std::string>& file);          // trascinati sulla finestra fuori dal cantiere: una mod, o una pista
  void sicuro() { if (protetta_) { catalogo_->scampato(); protetta_ = false; } }
  std::string chiave_pilota(const nucleo::Stile& s) const;
  void corri(const Tasti& t, double dt);
  void segna_sfida();                              // il duello è deciso: una volta sola
  nucleo::Stagione iscrizione(const nucleo::Campionato& c, const std::string& a);
  void prepara_griglia(const nucleo::Stagione& s);
  bool lui_finito() const;                         // l'avversario in pista è arrivato, o non arriverà più
  void chi_e_avanti();                             // il posto provvisorio, a ogni tratto di strada
  void finisci_tappa();                            // il gioco si chiude e chi gioca è già arrivato: il risultato non va perso
  bool chiudi_tappa();                             // falso se qualcuno sta ancora correndo
  void passo_campionato(const Tasti& t, double dt);
  void passo_scuola(const Tasti& t, double dt);
  void torna_titolo_scuola();
  void prepara_lezione();
  void giudica_lezione(double dt);                 // ciò che serve, la misura, e all'arrivo il voto
  void dopo_lezione();
  nucleo::Aiuti aiuti_ora() const;                 // quelli di chi gioca, meno quelli che la lezione spegne
  void daccapo();
  std::shared_ptr<const nucleo::Replay> componi() const;
  nucleo::Referto referto() const;                 // la corsa com'è adesso, con ciò che il cronista non può sapere
  bool va_scritta() const { return corsa_ && !corsa_->scritta && !demo_ && !prova_ && !corsa_->lezione && corsa_->vale && !corsa_->da_file && !corsa_->da_li; }
  void scrivi_corsa();                             // nel registro: finita, o lasciata
  void conserva();                                 // la corsa è finita: se è la più veloce si tiene
  std::string file_fantasma(const std::string& chiave);      // quale, su questa pista; vuoto se non c'è
  std::string detto_fantasma();              // per il menu
  void chiudi_replay(bool guida);                  // guida: si riprende da lì
  void scrivi_opzioni() const;
  void applica();                                  // le impostazioni a ciò che è già aperto
  std::string ferma(impostazioni::V v) const;      // perché adesso non si può cambiare
  std::vector<std::string> scelte_di(impostazioni::V v) const;
  std::string chiave_tempo() const { return corsa_->chiave + (corsa_->ritmo < 100 && !corsa_->chiave.empty() ? "%lento" : ""); }      // con che nome va il tempo di questa corsa
  std::string chiave_spettacolo() const { return corsa_->chiave_auto + (listino_mod_.empty() ? "" : "~" + listino_mod_); }      // con un altro listino i punti non si confrontano
  void conta_ritmo();                              // si guida a questa velocità: resta segnato
  void lascia();                                   // fuori dalla corsa, ai menu
  void cambia_danni(int verso);
  void avviso(const std::string& s) { avviso_ = s; avviso_t_ = 1.8; }

  void leggi_tutto(const nucleo::Strati& s);       // prima si legge, poi si scambia: se un file non va resta tutto com'era
  std::string nome_mod(const std::string& id) const { const int i = catalogo_->trova(id); return i < 0 ? id : catalogo_->mod()[static_cast<size_t>(i)].carta.nome; }

  std::string dati_, cartella_piste_, casa_;       // casa: la cartella di chi gioca; vuota se non si salva niente
  std::unique_ptr<Catalogo> catalogo_;
  nucleo::Strati strati_;                          // ciò che si sta usando adesso
  std::map<std::string, std::string> di_serie_;    // impronta delle auto e dei piloti del gioco, senza mod
  std::string in_uso_, guasto_;                    // di che mod sono i dati letti; che cosa non è andato, da dire sul titolo
  int giro_mod_ = -1;
  std::unique_ptr<SchermoMod> schermo_mod_;
  bool protetta_ = false;                          // protetta: si è segnato che si sta caricando qualcosa di una mod
  std::unique_ptr<comandi::Banco> banco_mio_;
  comandi::Banco* banco_;
  Servizi servizi_;
  std::unique_ptr<SchermoComandi> schermo_comandi_;
  grafica::Scritte sc_;
  grafica::Caratteri f_;
  std::vector<nucleo::Scheda> garage_;
  Assetti assetti_;
  nucleo::Scheda mia_;                             // l'auto scelta, regolata
  nucleo::Assetto assetti_mia_;
  std::string nome_assetto_ = "di serie";
  std::unique_ptr<SchermoAssetto> schermo_assetto_;
  Vesti vesti_;
  std::string nome_veste_ = "di serie";
  std::unique_ptr<SchermoVeste> schermo_veste_;
  nucleo::Meteo cielo_, cielo_era_;
  bool sorpresa_ = false, sorpresa_era_ = false;
  std::shared_ptr<Finestra> finestra_;             // quella che si vede
  std::future<std::shared_ptr<Finestra>> finestra_arriva_;
  const grafica::Tavolozza* tavolozza_cielo() const;
  bool demo_a_sorpresa_ = false;
  double tuono_da_ = 0;                            // fin dove si è già guardato se tuona
  Dove torna_cielo_ = Dove::piste;
  Avvio ultimo_;                                   // l'ultima corsa partita: serve se si cambia assetto in pausa
  std::vector<nucleo::Stile> piloti_;
  std::unique_ptr<grafica::Album> album_;
  grafica::Tavolozza cornice_;
  std::unique_ptr<Archivio> archivio_;
  std::unique_ptr<SchermoEditor> editor_;
  std::vector<Archivio::Voce> piste_;              // prima le proprie, poi le originali
  std::vector<Anteprima> anteprime_;
  Primati primati_;
  Sfide sfide_;
  Spettacoli spettacoli_;
  nucleo::Listino listino_;
  std::string listino_mod_;                        // impronta del listino, se una mod lo cambia
  Nastri nastri_;
  Registro registro_;
  Annunci annunci_;
  std::unique_ptr<grafica::Icone> icone_;
  std::unique_ptr<SchermoRegistro> schermo_registro_;
  double da_controllo_ = 0, visto_ = 0;            // s dall'ultima occhiata agli obiettivi; da quanto si guarda un replay
  std::unique_ptr<SchermoElenco> schermo_elenco_;
  std::unique_ptr<SchermoReplay> schermo_replay_;
  Campionati campionati_;
  std::unique_ptr<SchermoCampionato> schermo_campionato_;
  std::unique_ptr<SchermoClassifiche> schermo_classifiche_;
  std::unique_ptr<Griglia> griglia_;               // chi corre in disparte la tappa in corso
  std::string griglia_di_;                         // di che stagione e tappa è
  bool ritiro_ = false, sicuro_ritiro_ = false;
  nucleo::Scuola scuola_;
  Quaderno quaderno_;
  std::map<std::string, Anteprima> piante_scuola_;
  std::unique_ptr<SchermoScuola> schermo_scuola_;
  nucleo::TempiRivali rivali_;
  Contro contro_ = Contro::mio;
  std::string contro_file_;                        // il replay scelto come fantasma, e su che pista vale
  std::string contro_pista_;
  bool vedi_fantasma_ = true;
  grafica::Vista vista_replay_ = grafica::Vista::regista;
  Dove torna_replay_ = Dove::gara;
  struct Avanzamento { std::atomic<float> quanto{0}; std::atomic<bool> basta{false}; };
  std::shared_ptr<Avanzamento> avanzamento_;       // la corsa di un file che si sta rifacendo
  std::string in_arrivo_auto_, in_arrivo_contro_;
  double attesa_ = 0;                              // s prima di riprendere a guidare da un replay
  std::unique_ptr<Vetrina> vetrina_;
  std::unique_ptr<Corsa> corsa_;
  std::future<std::unique_ptr<Corsa>> arriva_;
  Dove dove_ = Dove::titolo, ritorno_ = Dove::titolo;
  size_t scelta_ = 2, pista_ = 0;
  int voce_ = 0;
  size_t rivale_ = 0;                              // 0: da soli
  int auto_sua_ = -1;                              // -1: la stessa di chi gioca
  bool prova_ = false;                             // si sta provando una pista dell'editor: niente primati, e poi si torna lì
  bool dal_via_ = false;
  bool demo_ = false, cambiata_ = true, registrato_ = false, segnata_ = false;
  double tempo_ = 0, luce_ = 0, accumulo_ = 0, urto_ = 0, avviso_t_ = 0, nota_t_ = 0, fermo_ = 0;
  std::string avviso_, nota_, in_arrivo_;
  nucleo::Aiuti aiuti_;
  nucleo::Severita severita_ = nucleo::Severita::reali;
  int vita_ = 2;                                   // pubblico e animali: 0 nessuno, 1 pochi, 2 tutti
  impostazioni::Valori scelte_;
  int giro_scelte_ = 1;
  impostazioni::V cambiata_v_ = impostazioni::V::quante;
  std::unique_ptr<SchermoImpostazioni> schermo_impostazioni_;
  Dove torna_scelte_ = Dove::titolo;
  double quadro_ms_ = 16;                          // media di quanto dura un quadro, per chi vuole vederlo
  std::string opzioni_;                            // file; vuoto se non si salva niente
  grafica::Vista vista_ = grafica::Vista::abitacolo;
};

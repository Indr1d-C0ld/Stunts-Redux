#pragma once
// Le mod: cartelle di soli dati che aggiungono o cambiano auto, forme, cruscotti, piloti, piste, stampi, gamepad, scenari, testi e caratteri.
//   <gioco>/mod/<sigla>/        quelle comprese col gioco, che si leggono soltanto
//   <casa>/mod/<sigla>/         quelle di chi gioca, installate o fatte da sé
//   <casa>/mod/ordine.txt       quali sono accese e in che ordine: la più in basso vince
//   <casa>/mod/cestino/         ciò che si è tolto o sostituito
//   <casa>/esportate/*.stuntsmod   da dare agli altri: è un normale ZIP
//   <casa>/mod/opzioni.txt      che cosa si è scelto nelle opzioni che le mod dichiarano
//   <casa>/mod/gruppi.txt       insiemi di mod col loro ordine, da accendere tutti in una volta
// Una mod non contiene mai codice, e una mod rovinata resta spenta dicendo in che file, a che riga e perché. Il gioco parte comunque.
#include <map>
#include <string>
#include <vector>

#include "nucleo/pacco.hpp"
#include "nucleo/scheda.hpp"
#include "nucleo/strati.hpp"

struct Mod {
  struct Cosa {
    std::string tipo, nome, titolo;                          // "auto", "ZANZ", "Melchior Zanzara 500"
    std::string coperta;                                     // chi, più in basso, ha preso il suo posto; vuoto: vale lei
    std::string copre;                                       // di chi prende il posto: "il gioco" o la sigla di un'altra mod; vuoto se è nuova
  };
  nucleo::CartaMod carta;
  std::string cartella;
  bool compresa = false, nuova = false;
  bool sospesa = false;                                      // il gioco si è interrotto mentre la controllava: non la si tocca finché chi gioca non la riaccende
  bool vista = false;                                        // controllata
  bool accesa = false;                                       // così la vuole chi gioca
  bool attiva = false;                                       // e così è: accesa, sana e con tutto ciò che le serve
  std::vector<std::string> errori, avvisi;                   // "auto/ZANZ.toml:34: [massa] totale = 3: deve stare fra 120 e 20000"
  std::string perche;                                        // accesa ma non attiva: il motivo
  std::vector<Cosa> cose;
  std::vector<int> scelte;                                   // una per ogni opzione della carta
  size_t file = 0, byte = 0;
  size_t quante(const std::string& tipo) const { size_t n = 0; for (const auto& c : cose) n += c.tipo == tipo; return n; }
  std::string riassunto() const;                             // "1 auto, 3 piste"
};

class Catalogo {
 public:
  // casa vuota: non si scrive niente e restano solo quelle comprese; spente: si ricorda tutto ma non se ne usa nessuna
  Catalogo(std::string base, std::string comprese, std::string casa, bool spente = false);
  void rileggi();                                            // cerca, controlla e mette in ordine
  const std::vector<Mod>& mod() const { return m_; }
  const nucleo::Strati& strati() const { return strati_; }   // il gioco con sopra le mod attive
  const std::string& base() const { return base_; }
  int trova(const std::string& id) const;
  size_t attive() const { size_t n = 0; for (const auto& m : m_) n += m.attiva; return n; }
  bool scrivibile() const { return !casa_.empty(); }
  std::string cartella() const { return casa_.empty() ? "" : casa_ + "/mod"; }
  bool cambiati_i_file();                                    // qualcuno ha modificato una mod attiva, o ne ha aggiunta una: conviene rileggere

  std::string accendi(size_t i, bool si);                    // con ciò che le serve; ritorna che cosa ha fatto, da mostrare
  void sposta(size_t i, int verso);
  bool cestina(size_t i);                                    // solo quelle di chi gioca
  std::string esporta(size_t i) const;                       // ritorna il file; std::runtime_error se non riesce

  void scegli_opzione(size_t i, size_t quale, int n);        // vale subito

  // I gruppi: quali mod, accese o spente, e in che ordine.
  struct Gruppo { std::string nome; std::vector<std::pair<std::string, bool>> mod; };
  const std::vector<Gruppo>& gruppi() const { return gruppi_; }
  bool salva_gruppo(const std::string& nome);                // com'è adesso; se il nome c'è già lo riscrive
  std::string usa_gruppo(size_t g);                          // chi non è nel gruppo si spegne; ritorna che cosa ha fatto
  void togli_gruppo(size_t g);

  // Il cestino
  struct Buttata { std::string cartella, id, nome, versione; long long quando = 0; };        // quando: secondi dal 1970
  std::vector<Buttata> cestino() const;                      // la più recente per prima
  std::string riprendi(const Buttata& b);                    // torna fra le mod, spenta; ritorna la sigla

  // Installare: prima si guarda dentro, poi si decide.
  struct Esame { Mod mod; std::string prima, attesa; std::vector<std::string> lasciati; };      // prima: la versione che c'è già; lasciati: file che non servono e non si copiano
  Esame esamina(const std::string& percorso);                // un pacco .stuntsmod o .zip, o una cartella
  std::string installa(const Esame& e, bool accesa);         // ritorna la sigla
  void annulla(const Esame& e) const;

  // Cominciare una mod, o aggiungere qualcosa a una propria.
  struct Ricetta { std::string dentro, nome, autore, tipo, da; };      // dentro: la sigla di una mod propria, o vuoto; tipo: auto, pilota, pista, scenario, vita, testi, niente, o "file" per rifare un file del gioco così com'è (da: "forme/COUN.txt"); da: di che cosa si fa la copia
  std::string crea(const Ricetta& r);                        // ritorna la sigla

  // Se il gioco si interrompe mentre carica una mod, la volta dopo parte senza.
  // Che cosa si sta facendo si scrive prima in <casa>/mod/in_carico.txt e si cancella dopo.
  void rischio(const std::string& che) const;
  void scampato() const;
  const std::string& prudenza() const { return prudenza_; }  // perché adesso sono tutte ferme; vuoto se è tutto normale
  void fidati() { prudenza_.clear(); }

  int giro() const { return giro_; }                         // cresce a ogni cambiamento
  std::string in_uso() const;                                // quali mod e quali file si stanno usando: se è uguale a prima non serve rileggere niente

  static void controlla(Mod& m, const nucleo::Strati& sotto);      // riempie cose, errori e avvisi

 private:
  void leggi_ordine();
  void scrivi_ordine() const;
  void risolvi();
  void scrivi_rischio(const std::string& s) const;
  std::string in_cestino(const std::string& cartella) const;
  std::string base_, comprese_, casa_, prudenza_;
  bool spente_;
  void leggi_scelte();
  void scrivi_gruppi() const;
  std::vector<Mod> m_;
  std::map<std::string, int> scelte_;                        // "notte cielo" -> 1
  std::vector<Gruppo> gruppi_;
  nucleo::Strati strati_;
  std::string firma_, colpevole_;
  int giro_ = 0;
  struct Esito { std::vector<Mod::Cosa> cose; std::vector<std::string> errori, avvisi; size_t file = 0, byte = 0; };
  std::map<std::string, Esito> memoria_;                     // un file che non è cambiato non si controlla due volte
};

#pragma once
// Le impostazioni: che cosa si può regolare, fra quali valori, e la schermata che lo fa. Ogni voce vale subito, si salva e si spiega.
//   <casa>/opzioni.txt     una riga per voce, "chiave valore"; per i tasti "tasto.gas", poi uno o due nomi di tasto, separati da tabulazioni
// Una voce nuova si aggiunge qui (V e RIGHE) e si usa dove serve: la schermata, il file e il ripristino la conoscono già.
#include <array>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "grafica/abitacolo.hpp"
#include "grafica/scritte.hpp"
#include "grafica/tela.hpp"
#include "tasti.hpp"

namespace impostazioni {

enum class V : std::uint8_t {
  intero, monitor, misura, quadro, punti, righe, vsync, limite, luce, contrasto, saturazione, gamma, occhi, fumo, contaquadri,
  generale, motore, gomme, vento, urti, pioggia, folla, rivale, squilli, stereo, sfondo,
  gamepad, prontezza, ritorno, pedali,
  strumenti, cronometro, mappa, note, tachimetro, spinte, guasti, cielo, distacco, radio, frecce, spettacolo, specchio, annunci,
  vista, campo, testa, distanza, quota,
  velocita, lingua, danni, vita, fantasma, cambio, abs, trazione, sterzo, rimetti, pausa, mod,
  quante
};
inline constexpr size_t QUANTE = static_cast<size_t>(V::quante);

struct Riga {
  V v;
  const char* chiave;                              // nel file
  int pagina;
  const char *nome, *spiega;
  int da, a, passo, serie;                         // serie: il valore di partenza
  const char* unita;                               // vuota se si sceglie fra parole
  std::vector<const char*> scelte;
  bool azione = false;                             // apre un'altra schermata
};
const std::vector<Riga>& righe();                  // in ordine di pagina
const Riga& riga(V v);
inline constexpr std::array<const char*, 6> PAGINE = {"VIDEO", "AUDIO", "COMANDI", "STRUMENTI", "VISTE", "GIOCO"};

// La tastiera. I nomi dei tasti sono quelli di SDL per posizione: "Up", "Left Shift", "F6".
enum class T : std::uint8_t {
  sinistra, destra, gas, freno, mano, marcia_su, marcia_giu, rimetti, vista, dietro, guarda_sx, guarda_dx, pausa, rivedi, danni, dati, note, specchio, fantasma,
  piano, svelto, cambio, abs, trazione, sterzo, muto, schermo, quadro, foto, quante
};
inline constexpr size_t TASTI = static_cast<size_t>(T::quante);
struct Azione { T t; const char *chiave, *nome, *spiega, *primo, *secondo; };
const std::array<Azione, TASTI>& azioni();
bool riservato(const std::string& tasto);          // quelli dei menu: Esc, Invio, e F1-F5 per le viste
std::string detto(const std::string& tasto);       // "Up" -> "Su": come si scrive nelle righe d'aiuto

struct Tastiera {
  std::array<std::array<std::string, 2>, TASTI> k;
  Tastiera() { serie(); }
  void serie();
  const std::array<std::string, 2>& di(T t) const { return k[static_cast<size_t>(t)]; }
  bool usa(T t, const std::string& tasto) const { return !tasto.empty() && (di(t)[0] == tasto || di(t)[1] == tasto); }
  // assegna; se il tasto era di un'altra azione glielo toglie, e ritorna quale (T::quante se di nessuna)
  T metti(T t, size_t colonna, const std::string& tasto);
  bool operator==(const Tastiera&) const = default;
};

struct Valori {
  std::array<int, QUANTE> v{};
  Tastiera tasti;
  Valori();
  int di(V x) const { return v[static_cast<size_t>(x)]; }
  bool si(V x) const { return di(x) != 0; }
  double cento(V x) const { return di(x) / 100.0; }
  float volume(V x) const { const auto q = static_cast<float>(cento(x)); return q * q; }      // l'orecchio va a rapporti, non a differenze
  void metti(V x, int n);                          // dentro i limiti
  bool leggi(const std::string& riga_del_file);    // falso se non è una riga sua
  std::string scrivi() const;
};

}  // namespace impostazioni

class SchermoImpostazioni {
 public:
  struct Mondo {                                   // chi conosce i valori veri: il gioco
    std::function<int(impostazioni::V)> leggi;
    std::function<void(impostazioni::V, int)> imposta;
    std::function<std::vector<std::string>(impostazioni::V)> scelte;      // quelle che si sanno solo adesso: schermi e lingue; vuoto per le altre
    std::function<std::string(impostazioni::V)> fermo;                    // perché ora non si può cambiare; vuoto se si può
    std::function<std::string(const std::string&)> nome_tasto;            // come c'è scritto sulla tastiera di chi gioca
    impostazioni::Tastiera* tasti = nullptr;
    std::function<void()> tasti_cambiati;
  };
  enum class Esito { resta, esci, gamepad, mod };
  SchermoImpostazioni(const grafica::Caratteri& f, comandi::Banco& b, Mondo m);
  Esito passo(const Tasti& t, double dt);
  void disegna(grafica::Tela& t, const grafica::Scritte& sc) const;
  void apri(int pagina = -1);
  int pagina() const { return pagina_; }
  int scelta() const { return voce_; }
  bool ascolta() const { return ascolta_; }
  bool scegli(impostazioni::V v);                  // mette il cursore su quella voce
  bool scegli(impostazioni::T t);
  const std::string& avviso() const { return avviso_; }

 private:
  enum class Che : std::uint8_t { voce, tasto, titolo, pagina_serie, tutto_serie };
  struct Linea { Che che; int indice = 0; std::string testo; };
  void componi();
  const Linea& qui() const { return linee_[static_cast<size_t>(voce_)]; }
  void sposta(int verso);
  void volta(int verso);
  void cambia(int verso);
  void metti(int valore);
  void riporta(const Linea& l);
  void conferma(Esito& e);
  void di(const std::string& s, double t = 4) { avviso_ = s; avviso_t_ = t; }
  int prima() const;                               // la prima riga che si vede
  std::string valore(const impostazioni::Riga& r, int v) const;
  int massimo(const impostazioni::Riga& r) const;
  std::string nome_di(const std::string& tasto) const;
  void figura(grafica::Tela& t, const impostazioni::Riga& r, int x, int y, int w) const;
  const grafica::Caratteri& f_;
  comandi::Banco& banco_;
  Mondo m_;
  std::vector<Linea> linee_;
  int pagina_ = 0, voce_ = 0;
  size_t colonna_ = 0;
  bool ascolta_ = false, sicuro_ = false, trascina_ = false;
  double avviso_t_ = 0, tempo_ = 0;
  std::string avviso_;
};

#pragma once
// Come si scrivono i file di chi gioca: tempi, piste, assetti, replay. In un posto solo, perché un errore qui costa ciò che non si può rifare.
#include <functional>
#include <string>
#include <vector>

namespace nucleo {

// aspetta: si torna quando i dati sono davvero sul disco, e resistono anche a un calo di corrente. lascia: li porta il sistema quando vuole,
// per ciò che si scrive mentre si guida o che si può rifare.
enum class Disco : bool { aspetta, lascia };

// Scrive accanto, controlla che sia andato tutto, e solo allora prende il posto del file di prima. Falso se non riesce: in quel caso il file di
// prima è intatto e non resta niente a metà. La cartella si crea da sola.
bool salva_file(const std::string& file, const std::string& dati, Disco d = Disco::aspetta);
void salva_o_lancia(const std::string& file, const std::string& dati, Disco d = Disco::aspetta);      // std::runtime_error col nome del file

// In coda a un file che cresce. Se non riesce il file torna com'era; se l'ultima riga era rimasta a metà, quella nuova non ci si attacca.
bool aggiungi_riga(const std::string& file, const std::string& riga);

// Legge un file riga per riga. Ritorna quelle che chi legge non ha capito: vanno riscritte in fondo, così un guasto non si allarga.
std::vector<std::string> leggi_righe(const std::string& file, const std::function<bool(const std::string&)>& capita);
std::string in_fondo(const std::vector<std::string>& righe);
std::string ultima_parola(std::string& riga);      // la toglie dalla riga e la ritorna; vuota se non ce ne sono più
bool numero_intero(const std::string& s, int& n);
bool numero_vero(const std::string& s, double& x);           // finito, e senza altro attaccato

// Una cartella di dati la usa un gioco alla volta: due aperti insieme si cancellerebbero i tempi a vicenda. Si libera da sola, anche se il gioco cade.
class Serratura {
 public:
  explicit Serratura(const std::string& cartella);
  ~Serratura();
  Serratura(const Serratura&) = delete;
  Serratura& operator=(const Serratura&) = delete;
  bool occupata() const { return occupata_; }      // la tiene un altro. Se il disco non sa chiudere a chiave, si va avanti come se fosse libera
 private:
  bool occupata_ = false;
#ifdef _WIN32
  void* h_ = nullptr;
#else
  int h_ = -1;
#endif
};

}  // namespace nucleo

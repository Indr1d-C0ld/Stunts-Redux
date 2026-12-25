#pragma once
// L'archivio delle piste: quelle originali, che si leggono soltanto, e quelle di chi gioca. Tutto in file aperti:
//   <casa>/piste/NOME.TRK      1802 byte, lo stesso formato di Stunts
//   <casa>/piste/NOME.txt      titolo, autore, note, tempo dell'autore
//   <casa>/piste/cestino/      ciò che si è cancellato o sovrascritto
//   <casa>/esportate/          NOME.TRK per il gioco del 1990 e NOME.pista, un testo che contiene tutto
//   <casa>/stampi/*.txt        pezzi di pista pronti da riusare, accanto a quelli di data/stampi
#include <optional>
#include <string>
#include <vector>

#include "nucleo/bozza.hpp"
#include "nucleo/strati.hpp"

class Archivio {
 public:
  struct Voce {
    std::string file, nome, titolo, autore, chiave;          // chiave: con che nome si conservano i primati
    bool mia = false;
    double tempo_autore = 0; std::string auto_autore;
    std::string mod;                                         // la mod da cui viene; vuota per le altre
    bool nostra = false;                                     // di quelle che vengono col gioco: data/piste
    std::string note;
  };
  struct Stampo { nucleo::Ritaglio r; std::string file; bool mio = false; };
  Archivio(std::string originali, std::string casa, std::string stampi, std::string nostre = "");      // casa vuota: non si salva niente; originali: i TRK del 1990, se chi gioca li ha
  void rileggi();
  void strati(const nucleo::Strati& s) { mod_.assign(s.tutti().begin() + 1, s.tutti().end()); rileggi(); }      // piste/ e stampi/ delle mod accese
  const std::vector<Voce>& voci() const { return voci_; }
  int trova(const std::string& nome) const;                                  // -1 se non c'è; senza badare alle maiuscole
  bool scrivibile() const { return !casa_.empty(); }
  std::string cartella() const { return casa_.empty() ? "" : casa_ + "/piste"; }
  std::string cartella_esportate() const { return casa_.empty() ? "" : casa_ + "/esportate"; }

  static nucleo::Bozza apri(const std::string& file);                        // TRK (con la sua scheda, se c'è) o .pista; std::runtime_error se non va
  static std::string nome_di_file(const std::string& titolo, size_t lungo = 24);                // lettere, cifre, - e _; al massimo 24
  std::string nome_libero(const std::string& nome) const;                    // aggiunge un numero se è già preso
  std::string salva(nucleo::Bozza& b, const std::string& nome);              // ritorna il file; std::runtime_error se non riesce
  bool cestina(const std::string& nome);                                     // solo le proprie: finisce nel cestino
  std::string esporta(const nucleo::Bozza& b, const std::string& nome);      // ritorna la cartella
  std::string importa_file(const std::string& file);                         // la copia fra le proprie e ne ritorna il nome
  std::string importa_testo(const std::string& testo);                       // un codice o un file .pista incollato
  static std::string documento(const nucleo::Bozza& b);                      // il testo di un file .pista

  void ricovera(const nucleo::Bozza& b, const std::string& nome);            // la bozza in corso, contro le interruzioni
  std::optional<std::pair<std::string, nucleo::Bozza>> ricoverata() const;
  void dimentica();

  const std::vector<Stampo>& stampi() const { return stampi_; }
  bool salva_stampo(nucleo::Ritaglio r, const std::string& nome);
  bool cestina_stampo(size_t i);

 private:
  void in_cestino(const std::string& file) const;
  std::string originali_, casa_, cartella_stampi_, nostre_;
  std::vector<nucleo::Strati::Strato> mod_;
  std::vector<Voce> voci_;
  std::vector<Stampo> stampi_;
};

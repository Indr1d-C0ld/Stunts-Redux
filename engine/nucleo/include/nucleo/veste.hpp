#pragma once
// La veste di un'auto: tinta, livrea, numero, cerchi, targa, vetri, interni, accessori. È solo ciò che si vede: la fisica, i danni e i primati
// non la leggono mai, e non entra nell'impronta della scheda. Qui è un elenco di voci e valori, scritti in chiaro; che cosa vogliono dire
// lo sa grafica/corredo.hpp.
#include <map>
#include <string>
#include <vector>

namespace nucleo {

struct Veste {
  std::map<std::string, std::string> v;            // solo ciò che è diverso da com'è uscita dalla fabbrica
  bool di_serie() const { return v.empty(); }
  const std::string& di(const std::string& voce) const;          // vuota: di serie
  int numero(const std::string& voce) const;       // 0 se non c'è o non è un numero
  void metti(const std::string& voce, const std::string& valore);      // vuoto: torna di serie
  bool operator==(const Veste& o) const { return v == o.v; }
  std::string chiave(bool con_tinta = true) const; // per capire se qualcosa è cambiato
};

struct VesteScritta { std::string nome, auto_, nota; Veste a; };
std::string scrivi_veste(const VesteScritta& v);   // una riga per voce: "livrea strisce"
VesteScritta leggi_veste(const std::string& testo, const std::string& dove);      // std::runtime_error col motivo; le voci che non conosce restano, e non fanno danni
Veste veste_da_parole(const std::string& s);       // "tinta=#102030 livrea=strisce scritta=IL_MIO_NOME": per i file di dati e la riga di comando; _ vale uno spazio

struct Scheda;
Scheda vestita(Scheda s, const Veste& v);          // la stessa auto, con addosso la veste

}  // namespace nucleo

#pragma once
// Una mod in un file solo: un normale archivio ZIP, che chiunque può aprire e fare con gli strumenti che ha già.
// Si legge con cura: niente percorsi che escono dalla cartella, niente collegamenti, misure limitate prima di allocare.
#include <cstdint>
#include <string>
#include <vector>

namespace nucleo {

struct Pacco {
  struct Voce { std::string nome, dati; };                   // nome con le barre normali, relativo
  struct Limiti { size_t file = 2000, uno = 8u << 20, tutti = 64u << 20; };
  std::vector<Voce> voci;
  static Pacco apri(const std::string& zip);                 // std::runtime_error col motivo
  static Pacco apri(const std::string& zip, const Limiti& l, const std::string& solo = "");      // solo: un file soltanto, senza aprire gli altri
  std::string zip() const;                                   // sempre gli stessi byte a parità di contenuto
};

bool percorso_sicuro(const std::string& nome);               // relativo, senza "..", senza nomi che Windows non accetta
std::uint32_t crc32(const std::string& dati);
std::string sgonfia(const std::string& dati, size_t da, size_t quanti, size_t attesi);      // deflate; std::runtime_error se non torna
std::string gonfia(const std::string& dati);                 // il contrario: LZ77 e codici fissi, semplice e sempre uguale

}  // namespace nucleo

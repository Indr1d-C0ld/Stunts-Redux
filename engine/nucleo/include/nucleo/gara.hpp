#pragma once
// La gara: partenza, cronometro, avanzamento sul percorso, incidenti e rimessa in pista.
#include <memory>
#include <string>
#include <vector>

#include "nucleo/pilota.hpp"

namespace nucleo {

enum class Fase : std::uint8_t { semaforo, corsa, incidente, arrivo };

struct Regole {
  bool danni = true;              // un urto violento ferma la corsa e costa una rimessa
  double penalita = 5.0;          // s per ogni rimessa in pista
  double conto = 3.0;             // s di semaforo
  bool aspetta = true;            // da soli il cronometro aspetta chi si è fermato; in un duello no
  Severita severita = Severita::reali;   // quanto si rompe l'auto: vale per tutti quelli in gara
  Meteo meteo{};                  // il tempo che fa
};

class Gara {
 public:
  Gara(const Pista& p, const Percorso& via, const Scheda& s, Regole r = {});

  void passo(const Comandi& c);
  void rimetti(const Vec3* occupato = nullptr);      // rimette l'auto sulla strada, con la penalità; di lato, se lì c'è già qualcuno
  void ricomincia();
  void parti_da(const Vec3& dove);                   // si comincia dal punto del percorso più vicino, col semaforo breve: serve a provare un pezzo di pista

  Veicolo auto_;
  double posto = 0;               // m di lato dal centro della strada sulla griglia: due auto partono affiancate
  Fase fase = Fase::semaforo;
  double tempo = 0;               // s di corsa, penalità comprese
  double penalita = 0;
  double conto = 0;               // s che mancano al via
  double tempo_finale = 0;
  double riparazione = 0;         // s spesi ai box nell'ultima rimessa, oltre alla penalità
  double officina = 0;            // s spesi in tutto a riparare
  double colpo_massimo = 0;       // m/s persi nel colpo più forte
  void severita(Severita s) { r_.severita = s; auto_.danni.severita = s; }
  const Meteo& meteo() const { return r_.meteo; }
  double cielo() const { return cielo_; }       // s da quando si è accesa la gara
  double orologio() const { return tempo - penalita; }    // s dal verde, uguali per tutti
  size_t indice = 0;              // punto del percorso
  double percorsi = 0;            // m utili dal via
  double velocita_massima = 0;    // km/h
  double g_massimo = 1;
  double volo = 0, volo_piu_lungo = 0;   // s
  double ultimo_atterraggio = 0;         // m/s di discesa all'ultimo atterraggio
  int salti = 0, rimesse = 0;
  std::string causa;              // perché si è fermata
  bool saltato = false;           // l'ultima rimessa ha portato oltre l'ostacolo (terzo errore nello stesso punto)
  const Andatura& andatura() const { return *and_; }
  const Percorso& via() const { return *via_; }
  const Pista& pista() const { return *pista_; }
  double avanzamento() const { return via_->via.empty() ? 0 : percorsi / via_->lunghezza; }
  double metri() const;           // come `percorsi`, ma senza lo scalino da un punto del percorso all'altro: serve a confrontare due corse al centesimo
  unsigned long long impronta() const;

 private:
  void schiera(size_t i, double indietro, double lato = 0);
  const Pista* pista_;
  const Percorso* via_;
  Regole r_;
  std::shared_ptr<const Andatura> and_ = std::make_shared<const Andatura>();      // velocità sostenibili dall'auto: serve alle rimesse lanciate e alle note; condivisa, perché chi registra copia la gara molte volte
  bool da_li_ = false; Vec3 li_; size_t inizio_ = 0;      // la partenza scelta con parti_da
  size_t sicuro_ = 0;              // ultimo punto dove l'auto era davvero sulla strada, e quanto aveva percorso
  double percorsi_sicuri_ = 0, su_strada_ = 0;
  bool altro_ramo_ = false;        // caduta su un'altra strada del giro: se è un incidente si riparte da sicuro_
  struct Guaio { size_t dove; int volte; };
  std::vector<Guaio> guai_;        // gli errori di questa corsa, punto per punto
  double fermo_ = 0, capovolta_ = 0, integrita_ = 0;
  double vy_ = 0;
  double cielo_ = 0;               // s da quando si è accesa la gara, semaforo compreso: il tempo atmosferico va con questo
};

}  // namespace nucleo

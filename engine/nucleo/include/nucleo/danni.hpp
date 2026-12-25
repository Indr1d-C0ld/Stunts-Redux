#pragma once
// I danni. L'auto è divisa in pezzi: pannelli, vetri, luci e ali da una parte, componenti meccanici dall'altra, ognuno col suo materiale,
// il suo posto e quanto regge (data/auto/<CODICE>.toml). Un urto porta energia: la struttura si schiaccia di tanto quanto basta ad
// assorbirla, e ciò che sta più vicino di quello schiacciamento viene raggiunto. Il resto lo fanno il calore, i giri e le botte alle ruote.
// Nessun caso: stesso urto, stesso danno. Un'auto intatta si comporta, bit per bit, come se questo file non ci fosse.
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "nucleo/mate.hpp"

namespace nucleo {

enum class Pezzo : std::uint8_t {
  // carrozzeria
  muso, cofano, parafango_as, parafango_ad, porta_s, porta_d, fiancata_ps, fiancata_pd, cofano_post, coda, tetto, fondo,
  parabrezza, lunotto, vetro_s, vetro_d, faro_s, faro_d, fanale_s, fanale_d, specchio_s, specchio_d, ala_ant, ala_post,
  // meccanica
  motore, raffreddamento, lubrificazione, turbo, scarico, frizione, cambio, trasmissione, sterzo, serbatoio, impianto,
  sosp_as, sosp_ad, sosp_ps, sosp_pd, freno_as, freno_ad, freno_ps, freno_pd, cerchio_as, cerchio_ad, cerchio_ps, cerchio_pd, gomma_as, gomma_ad, gomma_ps, gomma_pd,
  conteggio
};
inline constexpr size_t PEZZI = static_cast<size_t>(Pezzo::conteggio), CARROZZERIA = static_cast<size_t>(Pezzo::motore);
constexpr size_t n_di(Pezzo p) { return static_cast<size_t>(p); }
constexpr Pezzo di_ruota(Pezzo primo, size_t i) { return static_cast<Pezzo>(n_di(primo) + i); }
const char* nome(Pezzo p);                         // "radiatore", "sospensione ant. sinistra"

enum class Materia : std::uint8_t { acciaio, alluminio, vetroresina, kevlar, carbonio, plastica, stratificato, temprato, plexiglas, vetro };
const char* nome(Materia m);
constexpr bool lamiera(Materia m) { return m == Materia::acciaio || m == Materia::alluminio; }                    // si ammacca; il resto si crepa e si rompe
constexpr bool trasparente(Materia m) { return m >= Materia::stratificato; }

// Le zone che si schiacciano. Ognuna ricorda quanta energia ha assorbito per metro di larghezza.
enum class Zona : std::uint8_t { ant_s, ant_c, ant_d, fianco_sa, fianco_sp, fianco_da, fianco_dp, post_s, post_c, post_d, tetto, fondo, conteggio };
inline constexpr size_t ZONE = static_cast<size_t>(Zona::conteggio);

struct Robustezza {                                // la parte della scheda che riguarda i danni
  struct Rigida { double a = 55e3, b = 386e3; };   // Campbell: forza per metro di larghezza = a + b · schiacciamento (N/m, N/m²)
  struct Parte {
    bool presente = false;
    Materia di = Materia::acciaio;                 // pannelli: materiale e spessore
    double mm = 1;
    std::vector<Vec3> dove;                        // componenti: x dalla mezzeria (+ destra), y da terra, z distanza dal muso; più di uno se sono doppi
    double regge = 0.1;                            // m di schiacciamento, da quando lo tocca a quando è distrutto
    double strappo = 14;                           // m/s persi in un colpo solo oltre i quali cedono gli attacchi
  };
  std::string telaio;
  double muso = 0.9;                               // m, sbalzo anteriore
  std::array<double, 4> cabina{};                  // m dal muso: base e cima del parabrezza, fine del tetto, base del lunotto
  Rigida ant, fianco, post, tetto, fondo;
  std::array<Parte, PEZZI> parti;
  bool ad_aria = false;                            // raffreddata ad aria: a portare via il calore è l'olio
  double litri_acqua = 12, litri_olio = 6, litri_benzina = 60;
  double partenza = 0.5;                           // quanto è pieno il serbatoio in griglia
  double potenza_serie = 0;                        // W per cui sono fatti radiatori e trasmissione; 0: quelli della scheda
  double margine_termico = 1;                      // quanto il radiatore basta davvero, rispetto a una stradale ben riuscita
  double botta_sospensione = 9, botta_cerchio = 10, botta_gomma = 11;                      // m/s di caduta fermati da quella ruota in una botta sola
  double a_terra = 1;                              // quanto pesa una gomma sgonfia: 1 normale, meno se può viaggiare a terra
  double usura_gomma = 60e6;                       // J strisciati che consumano una gomma
  double limite_freno = 700;                       // °C oltre i quali si mangia le pastiglie
};

enum class Severita : std::uint8_t { spenti, vista, ridotti, reali };                      // niente; solo ciò che si vede; meccanica più paziente; tutto
const char* nome(Severita s);

// Ciò che la fisica legge. Da intatta moltiplica per uno e somma zero.
struct Effetti {
  double coppia = 1, giri = 1, turbo = 1, cambiata = 1, disco = 1, rendimento = 1, trascina = 1;
  double sterzo = 1, storto = 0;                   // frazione d'angolo che resta; rad di volante fuori centro
  double cx = 1, cz_ant = 0, cz_post = 0, suolo = 1;                                       // cz in più: chi perde un'ala perde deportanza
  std::array<double, 4> molla{1, 1, 1, 1}, smorza{1, 1, 1, 1}, freno{1, 1, 1, 1}, aderenza{1, 1, 1, 1}, cedevole{1, 1, 1, 1};
  std::array<double, 4> abbassa{}, convergenza{}, rotola{};                                // m, rad, coefficiente in più
  std::uint32_t marce_rotte = 0;                   // bit g: la marcia g non entra
  bool a_vuoto = false;                            // il motore non arriva più alle ruote
};

struct Uso {                                       // come è stata trattata l'auto in questo passo
  double potenza = 0, giri = 0, gas = 0, velocita = 0, frizione = 0;                       // W all'albero, giri/min, 0..1, m/s, W nel disco
  std::array<double, 4> striscia{}, sforzo{};      // W persi nel battistrada; accelerazione che la ruota dà alla sua parte d'auto, oltre il peso, m/s²
  std::array<double, 4> freno{};                   // °C
};

struct Segno {                                     // un colpo che resta sulla carrozzeria: serve a chi disegna
  Vec3 p, verso;                                   // come `dove`: x, y da terra, distanza dal muso; `verso` è da che parte spinge (x destra, y su, z verso la coda)
  double raggio = 0.3, fondo = 0, striscio = 0;    // m, m, 0..1
  std::uint32_t seme = 0;
};

struct Notizia { double quando; Pezzo chi; int grado; };                                   // 1 danneggiato, 2 grave, 3 fuori uso

struct Scheda;

class Danni {
 public:
  explicit Danni(const Scheda& s);

  Severita severita = Severita::reali;

  // energia in J, dv in m/s tolti all'auto; punto e verso come in Segno. `striscio`: J di attrito lungo la lamiera
  void urto(const Vec3& p, const Vec3& verso, double energia, double dv, double striscio);
  void passo(const Uso& u, double dt);
  double ripara();                                 // rimessa in pista: i meccanici rimettono in moto, la carrozzeria resta com'è; restituisce i secondi
  void nuova();                                    // come uscita dalla fabbrica
  void rompi(Pezzo p, double salute);              // per le prove e le dimostrazioni

  const Effetti& effetti() const { return e_; }
  double salute(Pezzo p) const { return s_[n_di(p)]; }
  bool presente(Pezzo p) const { return b_->r.parti[n_di(p)].presente; }
  bool staccato(Pezzo p) const { return via_[n_di(p)]; }
  double graffi(Pezzo p) const { return graffi_[n_di(p)]; }
  double schiaccia(Zona z) const { return c_[static_cast<size_t>(z)]; }                    // m
  double pressione(size_t ruota) const { return gonfia_[ruota]; }                          // 1 giusta, 0 a terra
  double usura(size_t ruota) const { return usura_[ruota]; }
  double acqua() const { return t_acqua_; }        // °C
  double olio() const { return t_olio_; }
  double pressione_olio() const { return p_olio_; }                                        // bar
  double benzina() const { return benzina_; }      // litri
  double livello_acqua() const { return acqua_; }  // 0..1
  double livello_olio() const { return olio_; }
  double tempo() const { return ora_; }
  double carica(Zona z) const { return carica_[static_cast<size_t>(z)]; }                   // J per metro che la struttura sta reggendo adesso
  double botta_piu_forte() const { return ultima_botta_; }                                 // m/s, su una ruota sola
  bool intatta() const { return intatta_; }
  double carrozzeria() const;                      // 0..1, media pesata di ciò che si vede
  double meccanica() const;                        // 0..1, conta di più ciò che serve ad andare avanti
  double prudenza() const { return prudenza_; }    // quanto della velocità normale regge ancora: lo usa il pilota automatico
  const char* fatale() const { return fatale_; }   // perché non può più correre; nullptr se può
  const std::vector<Segno>& segni() const { return segni_; }
  const std::vector<Notizia>& notizie() const { return notizie_; }                         // le ultime; quante in tutto lo dice `dette`
  size_t dette() const { return dette_; }
  struct Colpo_ { Vec3 p, verso; double energia = 0, striscio = 0, quando = -9; };         // J sommati sull'ultimo ventesimo di secondo
  const Colpo_& ultimo_colpo() const { return colpo_; }
  unsigned versione() const { return versione_; }  // cambia quando cambia ciò che si vede
  double rigidezza(const Vec3& p, const Vec3& verso) const;                                // N/m² dove si è colpiti: fra due auto cede di più la più tenera
  double rientro(const Vec3& p, const Vec3& verso) const;                                  // m di cui la pelle è rientrata in quel punto
  const Robustezza& robustezza() const { return b_->r; }
  // chi si trova in quel punto della pelle, per la fisica e per il disegno; `da`: verso della spinta
  Pezzo pannello(const Vec3& p, const Vec3& da) const;
  std::vector<double> stato() const;               // per l'impronta

 private:
  void togli(Pezzo p, double quanto);
  void schiacciata(size_t z);
  void componi();                                  // dallo stato agli effetti
  std::array<double, ZONE> pesi(const Vec3& p, const Vec3& verso) const;
  Vec3 centro(size_t z) const;
  double distanza(const Vec3& p, size_t z) const;  // m dalla pelle della zona, nel verso in cui rientra
  const Robustezza::Rigida& rigida(size_t z) const;

  struct Base { Robustezza r; double lungo, largo, alto, luce, passo, massa, potenza, limitatore, raggio_a, raggio_p, cz_ant, cz_post; int marce; std::array<Vec3, 4> ruota; };
  std::shared_ptr<const Base> b_;                  // ciò che non cambia, condiviso da tutte le copie della stessa auto
  Effetti e_;
  std::array<double, PEZZI> s_{}, graffi_{}, sentito_{};                                   // sentito: danno da schiacciamento già contato
  std::array<bool, PEZZI> via_{};
  std::array<double, ZONE> carica_{}, e_perm_{}, c_{};
  std::array<double, 4> gonfia_{}, usura_{}, storta_{}, caduta_{}, culmine_{}, onda_{}, striscia_{};
  double volante_ = 0, t_acqua_ = 20, t_olio_ = 20, p_olio_ = 0, acqua_ = 1, olio_ = 1, benzina_ = 0;
  double ora_ = 0, accumulo_ = 0, energia_ = 0, disco_ = 0, prudenza_ = 1, k_raffredda_ = 0, massa_termica_ = 0, k_olio_ = 0, massa_olio_ = 0;
  double ultima_botta_ = 0;
  int conta_ = 0;
  bool intatta_ = true, sporco_ = false;
  const char* fatale_ = nullptr;
  std::vector<Segno> segni_;
  std::vector<Notizia> notizie_;
  size_t dette_ = 0;
  Colpo_ colpo_;
  unsigned versione_ = 0;
};

}  // namespace nucleo

#pragma once
// Il disegnatore del mondo: triangoli con trama in prospettiva corretta, z-buffer, ombre portate, foschia e cielo.
// Tutto finisce in indici di tavolozza: la luce sposta i toni lungo la rampa, il retino lavora solo fra due toni vicini.
#include <array>
#include <cstdint>
#include <array>
#include <memory>
#include <string>
#include <vector>

#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "grafica/trame.hpp"
#include "nucleo/percorso.hpp"
#include "nucleo/pista.hpp"

namespace grafica {

struct Camera {
  nucleo::Vec3 pos;
  nucleo::Quat q;
  double campo = 72;                               // gradi, in orizzontale
  int x = 0, y = 0, w = LARGO, h = ALTO;           // riquadro sulla tela
  double orizzonte = 0.5;                          // altezza dell'asse ottico nel riquadro
  double focale() const { return w / 2.0 / std::tan(campo * nucleo::PI / 360); }
};

// Foglio dipinto di un modello: rampa e livello come nelle trame, più la finitura nei bit alti.
enum Finitura : std::uint16_t { OPACO = 0, LUCIDO = 1, CRISTALLO = 2, ACCESO = 3, STOP = 4, RETRO = 5, FARO = 6, CROMO = 7 };
inline constexpr std::uint16_t VUOTO = 0xffff;
inline constexpr std::uint8_t INTERNO = 5, FODERA = 6;      // il foglio del buio nei passaruota e dell'abitacolo; il rovescio di tetto e montanti. Dal posto di guida non si disegnano
constexpr std::uint16_t texel(Rampa r, float l, Finitura f = OPACO) {
  const int q = static_cast<int>(l * 16);
  return static_cast<std::uint16_t>((f << 12) | (r << 8) | (q < 0 ? 0 : q > 255 ? 255 : q));
}
struct Foglio {
  int w = 0, h = 0;
  std::vector<std::vector<std::uint16_t>> mip;
  void mipmappe();
};
struct VerticeM { float x, y, z, nx, ny, nz, u, v; };          // u, v in 0..1 sul foglio
struct TriangoloM { std::uint32_t a, b, c; std::uint8_t foglio; bool vetro = false; };      // vetro: ne ha almeno un punto, e va ridisegnato per ultimo
struct Modello {
  std::vector<VerticeM> v;
  std::vector<TriangoloM> t;
  std::vector<Foglio> fogli;
  std::uint8_t finitura = 0;                       // della vernice: 0 lucida, 1 metallizzata, 2 perlata, 3 cangiante, 4 satinata, 5 opaca, 6 cromata
};
// Nei punti di vetro la rampa non è un colore: dice che vetro è. VETRO è quello di serie; poi chiari, fumé, scuri, neri, e a specchio argento, oro e blu.
inline constexpr std::array<Rampa, 7> VETRI_SPECIALI = {CIELO, PRATO, SUOLO, CHIOMA, GRIGIO, ARANCIO, BLU};
void segna_vetri(Modello& m);                      // guarda i fogli e segna i triangoli da ridisegnare
struct Istanza {
  const Modello* m;
  nucleo::Vec3 pos;
  nucleo::Quat q;
  bool freni = false, retro = false, fari = false;
  bool da_dentro = false;                          // vista dal posto di guida: si saltano le parti interne
  std::uint8_t rado = 0;                           // 0 piena; da 1 a 63 quanti punti su 64 se ne disegnano: un fantasma, tutto in toni di vetro
};
struct Ombra {                                     // un'auto che fa ombra: due scatole in assi auto, più il buio sotto la scocca
  nucleo::Vec3 pos;
  nucleo::Quat q;
  double mezza_l, mezza_w, sotto, cintura, tetto, cab_z0, cab_z1, cab_w;
};
struct Sbuffo { nucleo::Vec3 pos; double raggio; double densita; Rampa rampa; double livello; std::uint32_t seme; };

struct Faro {                                      // un fascio di luce: pos e dir in assi mondo
  nucleo::Vec3 pos, dir, lato;
  float forza = 1, portata = 45, largo = 0.35f, alto = 0.10f;      // m a cui la luce si dimezza; tangenti di mezzo fascio
};
struct Alone { nucleo::Vec3 pos; double raggio; float forza; Rampa rampa; };      // il bagliore di una luce accesa che si guarda in faccia
struct Strisciata {                                     // un pezzo di strisciata: due capi, e la mezza larghezza a ciascuno
  nucleo::Vec3 a, b, la, lb;
  float forza = 0, metri = 0;
};
struct Cartone {                                   // una figura piatta che guarda sempre l'obiettivo: chi vive attorno alla pista
  nucleo::Vec3 base;                               // in mezzo, ai piedi
  float largo = 1, alto = 1;                       // m
  const Figurina* f = nullptr;
  float luce = 1;                                  // 1 al sole
  float ombra = 0;                                 // quanto è scura quella che getta a terra; 0 niente
  float terra = 0;                                 // m del terreno sotto la base, per chi sta in aria
  bool specchia = false, acceso = false;           // acceso: di notte si vede da sé
};
struct Atmosfera {                                 // ciò che cambia da un quadro all'altro
  nucleo::Clima clima;
  std::vector<Faro> fari;
  std::vector<Alone> aloni;
  const std::vector<Strisciata>* segni = nullptr;
  const std::vector<Cartone>* figure = nullptr;
  nucleo::Vec3 corre;                              // velocità di chi guarda: piega la pioggia
  float lampo = 0;                                 // 0..1
  bool precipita = true;
};

class Scena {
 public:
  Atmosfera aria;
  Scena(const nucleo::Pista& p, const nucleo::Percorso& via, const Tavolozza& t);
  ~Scena();
  // disegna il riquadro della camera: mondo, ombre delle auto, auto, sbuffi, cielo
  void disegna(Tela& t, const Camera& c, double tempo, const std::vector<Istanza>& auto_ = {}, const std::vector<Ombra>& ombre = {},
               const std::vector<Sbuffo>& sbuffi = {}, const std::uint8_t* coperto = nullptr);     // coperto: pixel che la plancia nasconderà
  void ridipingi(const Tavolozza& t);                           // stesso scenario: altro colore dell'auto. Con un'altra ora o un altro tempo ne serve una nuova: cielo e ombre nascono con lei
  void vetri_pieni() { for (size_t i = 0; i < vetri_.size(); ++i) vetri_[i] = static_cast<std::uint8_t>(VETRO * 16 + i / 256 % 16); }      // per le miniature: niente sfondo attraverso i finestrini
  float fari_in(const nucleo::Vec3& p) const;                   // quanta luce dei fari arriva lì
  bool al_sole(const nucleo::Vec3& p) const;
  const Tavolozza& tavolozza() const { return tav_; }
  int triangoli() const { return contati_; }       // finiti sullo schermo nell'ultimo quadro

 private:
  struct Interno;
  std::unique_ptr<Interno> i_;
  Tavolozza tav_;
  Trame trame_;
  int contati_ = 0;
  std::vector<std::uint8_t> vetri_;                // [copertura 0..2][tono 0..15][sotto]: che colore ha ciò che si vede attraverso un vetro
  Miscele mix_;                                    // solo se servono: di notte, con la pioggia, la neve, la sabbia
  std::uint8_t mesci(std::uint8_t sotto, std::uint8_t sopra, float k, int x, int y) const;
  void riflessi(Tela& t, const Camera& c, double tempo);
  void precipitazioni(Tela& t, const Camera& c, double tempo);
};

}  // namespace grafica

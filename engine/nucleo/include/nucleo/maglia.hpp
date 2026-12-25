#pragma once
// La maglia di triangoli del mondo. È una sola: la stessa che si guida, contro cui si urta e che si disegna.
#include <cstdint>
#include <vector>

#include "nucleo/mate.hpp"

namespace nucleo {

enum class Mat : std::uint8_t {
  erba, acqua, asfalto, terra, ghiaccio, neve,       // si guida
  cemento, impalcato, guardrail, muro, soffitto,     // strutture della strada
  tubo, sbarramento, traliccio,
  intonaco, mattoni, vetrata, tetto, legno, legno_rosso, metallo, bianco, rosso, giallo, blu, scacchi,
  tronco, fronda, chioma, cactus, campo_tennis, rete, vela, conteggio
};

enum class Fondo : std::uint8_t { asfalto, terra, ghiaccio, neve, erba, acqua, duro };
constexpr Fondo fondo_di(Mat m) {
  switch (m) {
    case Mat::erba: return Fondo::erba;
    case Mat::acqua: return Fondo::acqua;
    case Mat::terra: return Fondo::terra;
    case Mat::ghiaccio: return Fondo::ghiaccio;
    case Mat::neve: return Fondo::neve;
    case Mat::asfalto: case Mat::tubo: case Mat::campo_tennis: return Fondo::asfalto;
    default: return Fondo::duro;
  }
}

struct Vertice {
  float x, y, z;      // m
  float nx, ny, nz;   // normale di ombreggiatura e di appoggio
  float u, v;         // m: di traverso dal centro della carreggiata, lungo la strada
};

struct Triangolo {
  std::uint32_t a, b, c;
  Mat mat;
  std::uint8_t solido;     // 0: solo disegno (fronde, linee, bandiere)
  std::uint8_t doppio;     // 1: si vede da entrambe le parti
  std::uint8_t strada;     // larghezza utile in mezzi metri per il disegno delle linee; 0 senza linee
};

struct Colpo {
  double t = 0;            // distanza lungo il raggio
  Vec3 n;                  // normale rivolta contro il raggio
  Mat mat = Mat::erba;
  double bomba = 0;        // m lungo la normale: di quanto la strada vera, che è curva, sta sopra la faccia piatta che la disegna
};

class Maglia {
 public:
  std::vector<Vertice> vertici;
  std::vector<Triangolo> triangoli;

  std::uint32_t vertice(const Vec3& p, const Vec3& n, double u, double v) {
    vertici.push_back({static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z), static_cast<float>(n.x),
                       static_cast<float>(n.y), static_cast<float>(n.z), static_cast<float>(u), static_cast<float>(v)});
    return static_cast<std::uint32_t>(vertici.size() - 1);
  }
  void triangolo(std::uint32_t a, std::uint32_t b, std::uint32_t c, Mat m, bool solido = true, bool doppio = false, int strada = 0) {
    triangoli.push_back({a, b, c, m, solido, doppio, static_cast<std::uint8_t>(strada)});
  }
  // quadrilatero piano a, b, c, d in giro; u e v seguono i lati in metri
  void quadro(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, Mat m, bool solido = true, bool doppio = false);
  // parallelepipedo: centro della base, semilati, altezza, rotazione a quarti di giro
  void scatola(const Vec3& base, double sx, double h, double sz, Mat lati, Mat sopra, bool solido = true);

  void indicizza(double lato_mondo);   // da chiamare a maglia finita, prima di raggio()
  bool raggio(const Vec3& o, const Vec3& d, double tmax, Colpo& esito) const;
  double lato() const { return lato_; }

 private:
  double lato_ = 0, passo_ = 1;
  int n_ = 0;
  struct Scatola { float x0, y0, z0, x1, y1, z1; std::uint32_t quale; };   // ingombro, in fila per cella: scarta quasi tutto senza toccare i vertici
  std::vector<std::uint32_t> inizio_;
  std::vector<Scatola> casella_;
};

}  // namespace nucleo

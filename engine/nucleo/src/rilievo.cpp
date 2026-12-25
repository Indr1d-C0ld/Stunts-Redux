#include "nucleo/rilievo.hpp"

#include <cstdint>
#include <vector>

namespace nucleo {
namespace {
constexpr int LATO = 512;               // campioni: la mattonella è di 102,4 m e si ripete
constexpr double CELLA = 0.2;           // m

double dado(int x, int z, int k) {
  std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(z) * 668265263u + static_cast<std::uint32_t>(k) * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u;
  h = (h ^ (h >> 16)) * 2654435769u;
  return static_cast<double>(h ^ (h >> 15)) / 4294967295.0 * 2 - 1;
}

// Somma di onde con la distribuzione delle strade vere (ISO 8608): l'ampiezza cresce con la radice della lunghezza.
std::vector<float> stendi() {
  std::vector<double> m(static_cast<size_t>(LATO * LATO));
  for (int passo = 2, k = 0; passo <= 64; passo *= 2, ++k) {
    const int n = LATO / passo;
    const double peso = std::sqrt(static_cast<double>(passo));
    for (int z = 0; z < LATO; ++z) for (int x = 0; x < LATO; ++x) {
      const int a = x / passo, b = z / passo;
      const double u = liscissima(static_cast<double>(x % passo) / passo), v = liscissima(static_cast<double>(z % passo) / passo);
      const double su = mescola(dado(a, b, k), dado((a + 1) % n, b, k), u), giu = mescola(dado(a, (b + 1) % n, k), dado((a + 1) % n, (b + 1) % n, k), u);
      m[static_cast<size_t>(z * LATO + x)] += peso * mescola(su, giu, v);
    }
  }
  double media = 0, quadro = 0;
  for (const double v : m) media += v;
  media /= static_cast<double>(m.size());
  for (const double v : m) quadro += (v - media) * (v - media);
  const double scala = 1 / std::sqrt(quadro / static_cast<double>(m.size()));
  std::vector<float> f(m.size());
  for (size_t i = 0; i < m.size(); ++i) f[i] = static_cast<float>((m[i] - media) * scala);
  return f;
}
}  // namespace

double rilievo(const Vec3& p) {
  static const std::vector<float> M = stendi();
  const double x = (p.x + 0.37 * p.y) / CELLA, z = (p.z + 0.61 * p.y) / CELLA, fx = std::floor(x), fz = std::floor(z), u = x - fx, v = z - fz;
  const auto in = [&](long a, long b) { return static_cast<double>(M[static_cast<size_t>((b & (LATO - 1)) * LATO + (a & (LATO - 1)))]); };
  const long a = static_cast<long>(fx), b = static_cast<long>(fz);
  return mescola(mescola(in(a, b), in(a + 1, b), u), mescola(in(a, b + 1), in(a + 1, b + 1), u), v);
}

double ruvido(Fondo f) {
  switch (f) {
    case Fondo::asfalto: return 0.0022;
    case Fondo::duro: return 0.0030;
    case Fondo::terra: return 0.0080;
    case Fondo::ghiaccio: return 0.0035;
    case Fondo::neve: return 0.0060;
    case Fondo::erba: return 0.0140;
    case Fondo::acqua: return 0.0050;
  }
  return 0.0022;
}

}  // namespace nucleo

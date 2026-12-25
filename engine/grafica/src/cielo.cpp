#include "grafica/cielo.hpp"

#include <algorithm>
#include <cmath>

#include "grafica/squadra.hpp"
#include "grafica/trame.hpp"

namespace grafica {

using namespace nucleo;

namespace {
// profilo di una catena all'azimut az (gradi), ripetuto ogni 360
float catena(float az, int celle, std::uint32_t seme, int ottave) { return frattale(az / 360 * static_cast<float>(celle), 0.5f, celle, seme, ottave); }
float cresta(float az, int celle, std::uint32_t seme, int ottave) {        // cime aguzze
  float t = 0, k = 0.5f, x = az / 360 * static_cast<float>(celle), tot = 0;
  for (int i = 0; i < ottave; ++i) { t += (1 - std::fabs(rumore(x, 0.5f, celle, seme + static_cast<std::uint32_t>(i) * 31) * 2 - 1)) * k; tot += k; x *= 2; celle *= 2; k *= 0.5f; }
  return t / tot;
}
}  // namespace

Cielo Cielo::crea(const Tavolozza& t) {
  Cielo c;
  c.p_.assign(static_cast<size_t>(W) * H, 0);
  const int sc = t.scenario;
  const double az_sole = std::atan2(t.sole.x, t.sole.z) * 180 / PI, el_sole = std::asin(t.sole.y) * 180 / PI;
  // con la foschia bassa l'orizzonte si allontana, e con la nebbia non c'è più
  const float limpido = std::min(1.0f, t.visibilita / 1100);
  const auto velo = [&](int livello, std::uint8_t q) { return t.foschia[static_cast<size_t>(limpido < 1 ? 16 - static_cast<int>(static_cast<float>(16 - livello) * limpido) : livello)][q]; };
  using Ora = nucleo::Meteo::Ora;
  const bool rosa = t.coperto < 0.5f && (t.meteo.ora == Ora::alba || t.meteo.ora == Ora::tramonto || (sc == 3 && t.meteo.ora == Ora::solita)), scuro = t.buio > 0.6f && t.meteo.ora == Ora::notte;
  const float scoperto = 1 - t.coperto;
  squadra_disegno().esegui(H / 8, [&](int blocco) {
    for (int y = blocco * 8; y < blocco * 8 + 8; ++y) {
      const float el = static_cast<float>((H - 1 - y) * PASSO - SOTTO);
      for (int x = 0; x < W; ++x) {
        const float az = static_cast<float>(x * PASSO);
        std::uint8_t& out = c.p_[static_cast<size_t>(y) * W + static_cast<size_t>(x)];
        // gradiente: chiaro all'orizzonte, profondo in alto
        const float e = std::max(0.0f, el);
        float l = 14.2f - 12.4f * (1 - std::exp(-e / 30)) ;
        double da = std::fabs(az - az_sole); da = std::fmod(da + 720, 360.0); if (da > 180) da = 360 - da;
        const double ce = std::cos(el * PI / 180), ds = std::sqrt(std::pow(da * ce, 2) + std::pow(el - el_sole, 2));
        l += static_cast<float>(4.2 * std::exp(-ds / 13) + 1.6 * std::exp(-ds / 45)) * (t.luna ? 0.45f : 1.0f) * scoperto;
        Rampa ra = CIELO;
        if (t.stelle > 0 && t.coperto < 0.5f && el > 0.5f) {           // un cielo diverso per ogni punto cardinale, più fitto lungo una fascia
          const float via = frattale(az / 360 * 24, el / 15, 24, 960, 4), fitto = 0.9988f - 0.0022f * t.stelle - 0.004f * t.stelle * std::max(0.0f, via - 0.55f) * 5;
          const float q = a_caso(x, y, 961);
          if (via > 0.55f) l += (via - 0.55f) * 5 * t.stelle;
          if (q > fitto) { const float g = a_caso(x, y, 962); ra = g > 0.86f ? ARANCIO : g < 0.2f ? BLU : GRIGIO; l = 8.0f + 7.5f * a_caso(x, y, 963) * std::min(1.0f, el / 14); }
        }
        // nubi: cumuli bassi e veli alti, schiacciati dalla prospettiva
        if (t.coperto >= 0.5f) {                   // una coltre sola: pance scure e squarci chiari, più fitta verso il fondo
          const float pr = 1 / std::max(0.05f, std::sin((std::max(0.0f, el) + 5) * static_cast<float>(PI) / 180)), vx = az / 360 * 40, vy = pr * 1.5f;
          const float n = t.nubi > 0 ? frattale(vx, vy, 40, 940 + static_cast<std::uint32_t>(sc), 6) : 0.5f, giu = t.nubi > 0 ? frattale(vx, vy - 0.05f * pr, 40, 940 + static_cast<std::uint32_t>(sc), 6) : 0.5f;
          l = 11.5f - 5.2f * std::min(1.0f, e / 55) + ((n - 0.5f) * 20 + (giu - n) * 34) * std::min(1.0f, e / 7) * (t.nubi > 0 ? 1.0f : 0.0f);
          l = std::clamp(l, 0.5f, 14.5f);
        } else if (el > 1.0f && t.nubi > 0) {
          const float pr = 1 / std::max(0.05f, std::sin((el + 4) * static_cast<float>(PI) / 180));
          const float vx = az / 360 * 48, vy = pr * 1.7f;
          const float n = frattale(vx, vy, 48, 900 + static_cast<std::uint32_t>(sc), 6);
          const float soglia = (sc == 0 ? 0.62f : sc == 2 ? 0.52f : 0.55f) + 0.0010f * el + (1 - t.nubi) * (t.nubi < 1 ? 0.22f : 0.12f);
          if (n > soglia) {
            const float sotto = frattale(vx, vy - 0.10f * pr * 0.35f, 48, 900 + static_cast<std::uint32_t>(sc), 6);     // la luce viene dall'alto
            const float spess = (n - soglia) * 9;
            float lu = 13.6f + std::min(1.2f, spess) - std::clamp((sotto - n) * -26, -1.5f, 5.0f) + static_cast<float>(2 * std::exp(-ds / 25));
            if (scuro) { lu = l + std::min(1.0f, spess / 0.5f) * (3.4f + std::clamp((sotto - n) * 20, -2.0f, 1.5f)); ra = CIELO; }
            else if (rosa) { ra = spess > 0.9f ? ROSA : CIELO; lu = ra == ROSA ? 7.5f + (lu - 11) * 1.3f + static_cast<float>(3 * std::exp(-ds / 30)) : l + spess * 1.5f; }
            else if (spess < 0.35f) lu = l + (lu - l) * spess / 0.35f;
            if (!rosa && !scuro && spess >= 0.35f && lu < 13.2f) ra = VETRO;
            l = lu;
          } else if (el > 14) {
            const float cirro = frattale(vx * 0.5f + vy * 0.7f, vy * 4.5f, 24, 950, 4);
            if (cirro > 0.60f && l < 15) l += (cirro - 0.60f) * 14 * std::min(1.0f, t.nubi);
          }
        }
        if (t.coperto >= 0.5f) {}
        else if (t.luna) {                              // la luna è più grande del sole, coi suoi mari
          if (ds < 2.1) { ra = GRIGIO; l = 13.6f - 3.2f * std::max(0.0f, frattale(az * 1.6f, el * 1.6f, 576, 965, 3) - 0.46f) * 4 + static_cast<float>((el - el_sole) * 0.4); }
        } else if (ds < 1.5) { ra = ARANCIO; l = 15; }                // il disco
        else if (ds < 2.6) l = 15;
        out = tono(ra, l, x, y);
        if (t.arcobaleno && el > 0) {              // sta sempre dalla parte opposta al sole, a quarantadue gradi dalla propria ombra
          const double e1 = el * PI / 180, e0 = -el_sole * PI / 180, d = std::acos(std::clamp(std::sin(e1) * std::sin(e0) + std::cos(e1) * std::cos(e0) * std::cos((az - az_sole - 180) * PI / 180), -1.0, 1.0)) * 180 / PI;
          static constexpr Rampa BANDE[] = {ROSA, BLU, VERDE, ARANCIO, ROSSO};
          const double q = (d - 40.3) / 2.3, q2 = (53.4 - d) / 3.2;
          const float forza = std::min(1.0f, el / 5) * (el < 24 ? 1.0f : std::max(0.45f, 1 - (el - 24) / 30));
          if (q >= 0 && q < 1) { if (retino(x, y) < 0.50f * forza) out = tinta(BANDE[static_cast<int>(q * 5)], 13); }
          else if (q2 >= 0 && q2 < 1) { if (retino(x, y) < 0.16f * forza) out = tinta(BANDE[static_cast<int>(q2 * 5)], 13); }
          else if (d < 40.3) out = tono(ra, l + 0.7f, x, y);
        }
        if (el < -0.05f) { out = velo(15, tinta(sc == 1 ? ACQUA : PRATO, 7)); continue; }

        // l'orizzonte, dal fondo verso di noi
        const auto monte = [&](float h, Rampa r, float luce, int foschia) { if (el < h) out = velo(foschia, tono(r, scuro ? luce * 0.52f : luce, x, y)); return el < h; };
        const float lato = static_cast<float>(std::sin((az - az_sole) * PI / 180));       // versante al sole o in ombra
        switch (sc) {
          case 0: {                                // mesas: altipiani a gradoni con strati
            const float g = catena(az, 40, 31, 5), m = catena(az, 22, 41, 6);
            monte(1.2f + 2.4f * g, ROCCIA, 8.5f, 11);
            const float gr = std::clamp((m - 0.47f) * 16, 0.0f, 1.0f), h = 0.4f + 0.9f * catena(az, 60, 47, 4) + gr * (3.6f + 1.4f * std::floor(catena(az, 14, 43, 1) * 4) / 3);
            if (el < h) {
              const float strato = std::fmod(el * 3.1f + catena(az, 90, 44, 3) * 0.7f, 1.0f), gola = catena(az, 260, 45, 3);
              const float pie = std::clamp((h - el) / std::max(h, 0.1f), 0.0f, 1.0f);
              monte(h, ROCCIA, 9.2f + (strato < 0.28f ? -1.8f : 0.7f) + (gola - 0.5f) * 6 - pie * 1.2f - (catena(az + 0.4f, 22, 41, 6) - m) * 60 * lato, 6);
            }
            break;
          }
          case 1: {                                // isole vulcaniche sul mare
            const float a = std::max(0.0f, catena(az, 9, 51, 6) - 0.52f) * 26, b = std::max(0.0f, catena(az, 7, 57, 7) - 0.56f) * 46;
            if (el < 0.25f) out = velo(9, tono(ACQUA, 8.5f, x, y));
            monte(a, ROCCIA, 7.5f, 11);
            const float bs = std::max(0.0f, catena(az + 0.35f, 7, 57, 7) - 0.56f) * 46;
            monte(b, el < 0.45f ? SUOLO : CHIOMA, el < 0.45f ? 11.0f : 7.6f + (b - bs) * 5.5f * lato + (frattale(az * 2, el * 7, 720, 58, 3) - 0.5f) * 5, 5);
            break;
          }
          case 2: {                                // tre catene, la più lontana bianca
            const float a = 2.0f + 7.5f * cresta(az, 17, 61, 6), b = 0.8f + 5.4f * cresta(az, 23, 67, 6), d = 0.3f + 2.6f * catena(az, 45, 73, 6);
            const auto roccia = [&](float h, float h2, float neve, int fo, std::uint32_t seme) {
              if (el >= h) return;
              const float fianco = (h - h2) * 7 * lato + (cresta(az * 1.0f + el * 1.3f, 140, seme, 4) - 0.55f) * 9;
              const bool bianca = el + (cresta(az + el * 2, 200, seme + 5, 3) - 0.5f) * 2.4f > neve;
              monte(h, ROCCIA, bianca ? 13.4f + std::clamp(fianco, -4.5f, 1.5f) : 6.4f + std::clamp(fianco, -3.0f, 3.0f), fo);
            };
            roccia(a, 2.0f + 7.5f * cresta(az + 0.45f, 17, 61, 6), 3.6f, 8, 81);
            roccia(b, 0.8f + 5.4f * cresta(az + 0.4f, 23, 67, 6), 4.0f, 5, 91);
            const float punte = d + 0.35f * std::fabs(std::fmod(az * 5.5f, 1.0f) - 0.5f) + 0.25f * a_caso(static_cast<int>(az * 5.5f), 0, 74);
            monte(punte, CHIOMA, 4.6f + a_caso(static_cast<int>(az * 11), static_cast<int>(el * 9), 75) * 2.6f, 4);
            break;
          }
          case 3: {                                // la città al tramonto, a quinte, con le finestre accese
            monte(0.7f + 1.6f * catena(az, 30, 101, 4), ROCCIA, 7, 9);
            for (int q = 0; q < 3; ++q) {
              const float passo = q == 0 ? 0.95f : q == 1 ? 1.25f : 1.7f;
              const int n = static_cast<int>(360 / passo), b = static_cast<int>(az / 360 * static_cast<float>(n)) % n;
              const float centro = std::pow(rumore(static_cast<float>(b) / static_cast<float>(n) * 6, 0.5f, 6, 103), 2.0f);
              const float hh = (0.6f + (q == 0 ? 9.0f : q == 1 ? 6.0f : 3.0f) * centro * (0.45f + a_caso(b, q, 104))) + 0.6f * a_caso(b, q, 105);
              const float fx = az / 360 * static_cast<float>(n) - static_cast<float>(b);
              const bool antenna = a_caso(b, q, 106) > 0.7f && std::fabs(fx - 0.5f) < 0.03f && el < hh + 1.1f;
              if (!antenna && (el >= hh || fx < 0.06f)) continue;
              const int cx = static_cast<int>(az * 11.38f / 2), cy = static_cast<int>(el * 11.38f / 3);
              const bool luce = el < hh && static_cast<int>(az * 11.38f) % 2 && static_cast<int>(el * 11.38f) % 3 == 0 && a_caso(cx, cy, 107 + static_cast<std::uint32_t>(q)) > 0.55f;
              out = luce ? velo(q == 0 ? 5 : 2, tinta(ARANCIO, 13)) : velo(q == 0 ? 8 : q == 1 ? 5 : 3, tono(ROCCIA, 5.4f - fx * 1.8f + (lato > 0 ? 0.8f : 0) + el * 0.15f, x, y));
            }
            break;
          }
          default: {                               // colline a campi, con filari e un paese
            const float a = 0.8f + 3.2f * catena(az, 16, 111, 4), b = 0.4f + 2.2f * catena(az, 12, 113, 4);
            monte(a, ROCCIA, 7.5f + (catena(az + 0.6f, 16, 111, 4) - catena(az, 16, 111, 4)) * -60 * lato, 9);
            if (el < b) {
              const int campo = static_cast<int>(catena(az, 40, 114, 2) * 9 + el * 2.6f);
              const float s = a_caso(campo, static_cast<int>(az / 7), 115);
              const bool filare = std::fmod(el * 2.6f + catena(az, 40, 114, 2) * 9, 1.0f) < 0.16f;
              monte(b, filare ? CHIOMA : s > 0.4f ? PRATO : SUOLO, filare ? 5.0f : 7.5f + s * 3, 5);
            } else {
              const float t2 = std::fmod(az, 60.0f);
              if (t2 < 2.2f && el < b + 0.75f + (t2 > 1.0f && t2 < 1.3f ? 1.1f : 0.35f * a_caso(static_cast<int>(t2 * 4), 0, 116))) monte(b + 3, t2 > 1.0f && t2 < 1.3f ? CEMENTO : ROSSO, 9, 6);
            }
            if (el < b + 0.4f * a_caso(static_cast<int>(az * 3), 1, 117) && el > b && a_caso(static_cast<int>(az * 3), 2, 117) > 0.55f) monte(b + 0.5f, CHIOMA, 5, 5);
          }
        }
      }
    }
  });
  return c;
}

void Cielo::disegna(Tela& t, const std::vector<float>& z, const Vec3&, const Vec3& d, const Vec3& a, const Vec3& v, double f, double cx, double cy, int x0, int y0, int x1, int y1, int lampo) const {
  // azimut ed elevazione si calcolano ogni 8 pixel e si interpolano; vicino allo zenit pixel per pixel
  const auto angoli = [&](double x, double y, double& az, double& el) {
    const Vec3 r = d * ((x - cx) / f) + a * ((cy - y) / f) + v;
    az = std::atan2(r.x, r.z); el = std::atan2(r.y, std::sqrt(r.x * r.x + r.z * r.z));
  };
  const int righe = (y1 - y0 + 7) / 8;
  squadra_disegno().esegui(righe, [&](int j) {
    const int ya = y0 + j * 8, yb = std::min(y1, ya + 8);
    for (int xa = x0; xa < x1; xa += 8) {
      const int xb = std::min(x1, xa + 8);
      bool serve = false;
      for (int y = ya; y < yb && !serve; ++y) for (int x = xa; x < xb; ++x) if (z[static_cast<size_t>(y) * LARGO + static_cast<size_t>(x)] <= 0) { serve = true; break; }
      if (!serve) continue;
      double az[4], el[4];
      angoli(xa, ya, az[0], el[0]); angoli(xa + 8, ya, az[1], el[1]); angoli(xa, ya + 8, az[2], el[2]); angoli(xa + 8, ya + 8, az[3], el[3]);
      for (int i = 1; i < 4; ++i) { while (az[i] - az[0] > PI) az[i] -= 2 * PI; while (az[i] - az[0] < -PI) az[i] += 2 * PI; }
      const bool zenit = std::max({el[0], el[1], el[2], el[3]}) > 1.2;
      for (int y = ya; y < yb; ++y)
        for (int x = xa; x < xb; ++x) {
          if (z[static_cast<size_t>(y) * LARGO + static_cast<size_t>(x)] > 0) continue;
          double p, q;
          if (zenit) angoli(x + 0.5, y + 0.5, p, q);
          else {
            const double u = (x - xa + 0.5) / 8, w = (y - ya + 0.5) / 8;
            p = (az[0] * (1 - u) + az[1] * u) * (1 - w) + (az[2] * (1 - u) + az[3] * u) * w;
            q = (el[0] * (1 - u) + el[1] * u) * (1 - w) + (el[2] * (1 - u) + el[3] * u) * w;
          }
          const int px = static_cast<int>(std::floor(p * 180 / PI / PASSO)) & (W - 1);
          const int py = std::clamp(H - 1 - static_cast<int>((q * 180 / PI + SOTTO) / PASSO), 0, H - 1);
          std::uint8_t c = p_[static_cast<size_t>(py) * W + static_cast<size_t>(px)];
          if (lampo) c = static_cast<std::uint8_t>((c & 0xf0) | std::min(15, (c & 15) + lampo));
          t.riga(y)[x] = c;
        }
    }
  });
}

std::uint8_t Cielo::verso(float x, float y, float z) const {
  const auto arco = [](float b, float a) {         // arcotangente alla buona: un decimo di grado
    const float ax = std::fabs(a), ay = std::fabs(b), m = std::min(ax, ay) / std::max(1e-6f, std::max(ax, ay)), g = m * (57.2958f * 0.9724f - 57.2958f * 0.1919f * m * m);
    float r = ay > ax ? 90 - g : g;
    if (a < 0) r = 180 - r;
    return b < 0 ? -r : r;
  };
  const float p = arco(x, z), q = arco(y, std::sqrt(x * x + z * z));
  const int px = static_cast<int>(std::floor(p / static_cast<float>(PASSO))) & (W - 1), py = std::clamp(H - 1 - static_cast<int>((q + static_cast<float>(SOTTO)) / static_cast<float>(PASSO)), 0, H - 1);
  return p_[static_cast<size_t>(py) * W + static_cast<size_t>(px)];
}

}  // namespace grafica

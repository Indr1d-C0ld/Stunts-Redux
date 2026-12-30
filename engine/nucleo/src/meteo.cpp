#include "nucleo/meteo.hpp"

#include <algorithm>

#include "nucleo/rilievo.hpp"

namespace nucleo {
namespace {
constexpr const char* CHIAVE[] = {"sereno", "nuvoloso", "nebbia", "pioviggine", "pioggia", "temporale", "asciuga", "scroscio", "neve", "sabbia"};
constexpr const char* NOME[] = {"sereno", "nuvoloso", "nebbia", "pioggerella", "pioggia", "temporale", "ha appena smesso", "arriva un acquazzone", "neve", "tempesta di sabbia"};
constexpr const char* CHIAVE_ORA[] = {"solita", "alba", "giorno", "tramonto", "notte"};
constexpr const char* NOME_ORA[] = {"la solita", "alba", "pieno giorno", "tramonto", "notte"};
constexpr double CONCA = 1.05;     // sotto questo scarto del fondo l'acqua si ferma: circa un decimo della strada
}  // namespace

const char* chiave(Meteo::Che c) { return CHIAVE[static_cast<size_t>(c) % 10]; }
const char* chiave(Meteo::Ora o) { return CHIAVE_ORA[static_cast<size_t>(o) % 5]; }
const char* nome(Meteo::Che c) { return NOME[static_cast<size_t>(c) % 10]; }
const char* nome(Meteo::Ora o) { return NOME_ORA[static_cast<size_t>(o) % 5]; }
bool leggi(const std::string& k, Meteo::Che& c) { for (size_t i = 0; i < 10; ++i) if (k == CHIAVE[i]) { c = static_cast<Meteo::Che>(i); return true; } return false; }
bool leggi(const std::string& k, Meteo::Ora& o) { for (size_t i = 0; i < 5; ++i) if (k == CHIAVE_ORA[i]) { o = static_cast<Meteo::Ora>(i); return true; } return false; }
std::string Meteo::chiave() const { return asciutto() ? "" : nucleo::chiave(che); }

std::string chiave_pista(std::string nome) { for (auto& c : nome) if (c == ' ' || c == '\t') c = '+'; return nome; }
std::string con_meteo(const std::string& pista, const Meteo& m) { return pista.empty() || m.asciutto() ? pista : pista + "%" + m.chiave(); }

bool Meteo::possibile(int scenario) const {
  switch (che) {
    case Che::sabbia: return scenario == 0;
    case Che::neve: return scenario >= 2;
    case Che::nebbia: case Che::pioviggine: return scenario != 0;
    default: return true;
  }
}

Clima Meteo::clima(double t) const {
  Clima c;
  if (asciutto()) return c;
  c.attivo = true;
  double soffia = 0;
  switch (che) {
    case Che::pioviggine: c.pioggia = 1.5; c.film = 0.22; c.aria = 17; soffia = 1.5; break;
    case Che::pioggia: c.pioggia = 8; c.film = 0.75; c.aria = 15; soffia = 4; break;
    case Che::temporale: c.pioggia = 38 + 14 * std::sin(t * 0.19); c.film = 1.45 + 0.25 * std::sin(t * 0.19 - 0.9); c.aria = 18; soffia = 9; break;
    case Che::asciuga: c.film = 0.85 * std::exp(-t / 75); if (c.film < 0.01) c.film = 0; c.aria = 23; soffia = 2; break;
    case Che::scroscio: {          // asciutto per i primi venti secondi, poi in mezzo minuto viene giù tutto; dopo tre minuti è passato
      const double su = liscia((t - 20) / 30), giu = liscia((t - 170) / 25);
      c.pioggia = 30 * su * (1 - giu);
      c.film = 1.2 * liscia((t - 24) / 45) * (t > 180 ? std::exp(-(t - 180) / 75) : 1.0);
      c.aria = 22 - 5 * su; soffia = 2 + 6 * su * (1 - giu);
      break;
    }
    case Che::neve: c.neve = 1; c.aria = -3; soffia = 3; break;
    case Che::sabbia: c.sabbia = 1; c.aria = 38; soffia = 13; break;
    default: break;
  }
  c.densita = 298.15 / (273.15 + c.aria);
  const double raffica = soffia * (1 + 0.30 * std::sin(t * 0.83) + 0.22 * std::sin(t * 2.17 + 1.3) + 0.12 * std::sin(t * 4.9 + 0.4)), gira = 0.9 + 0.25 * std::sin(t * 0.11);
  c.vento = {std::sin(gira) * raffica, 0, std::cos(gira) * raffica};
  return c;
}
Clima Meteo::peggio() const {
  Clima c = clima(che == Che::scroscio ? 100 : che == Che::temporale ? 13 : 0);
  c.vento = {};
  return c;
}

const std::vector<float>& conche() {
  static const std::vector<float> M = [] {
    std::vector<float> m(512 * 512);
    for (int z = 0; z < 512; ++z) for (int x = 0; x < 512; ++x) m[static_cast<size_t>(z * 512 + x)] = static_cast<float>(std::max(0.0, -rilievo({x * 0.2 + 1e-6, 0, z * 0.2 + 1e-6}) - CONCA) * 5.5);
    return m;
  }();
  return M;
}

double acqua_in(const Vec3& p, double su, Mat m, const Clima& c) {
  if (c.film <= 0 || su <= 0.05) return 0;
  const double velo = c.film * (m == Mat::tubo ? 0.12 : 1) * std::min(1.0, su);
  // le pozze stanno in piano: con un dito di pendenza l'acqua se ne va
  const double piano = satura((su - 0.985) / 0.012);
  if (piano <= 0 || m == Mat::tubo) return velo;
  const double conca = -rilievo(p) - CONCA;
  return conca > 0 ? velo + piano * std::min(1.0, c.film / 0.6) * conca * 5.5 : velo;
}

Fondo fondo_in(Mat m, double su, const Clima& c) {
  const Fondo f = fondo_di(m);
  if (c.neve > 0 && su > 0.8 && m != Mat::tubo && (f == Fondo::asfalto || f == Fondo::duro || f == Fondo::terra || f == Fondo::erba)) return Fondo::neve;
  return f;
}

double presa_bagnata(Fondo f, const Scheda& s, double mm, double v, double bar, double* galleggia) {
  if (galleggia) *galleggia = 0;
  if (mm <= 0) return 1;
  switch (f) {
    case Fondo::terra: return mescola(1.0, 0.80, satura(mm / 0.8));      // fango
    case Fondo::erba: return mescola(1.0, 0.72, satura(mm / 0.5));
    case Fondo::ghiaccio: case Fondo::neve: return mescola(1.0, 0.86, satura(mm / 0.5));
    case Fondo::acqua: return 1;
    default: break;
  }
  v = std::fabs(v);
  double k = mescola(1.0, s.gom.bagnato, satura(mm / 0.25)) * (1 - 0.14 * satura((v - 10) / 40) * satura(mm / 0.8));
  // Acqua che il battistrada non fa in tempo a mandare via: sotto la gomma resta un cuneo che la solleva. La velocità a cui succede
  // cresce con la radice della pressione (Horne, NASA TN D-2056: 6,36 km/h per ogni radice di kPa)
  const double via = s.gom.drena * std::min(1.0, 24 / std::max(v, 1.0)), resta = mm - via;
  if (resta > 0) {
    const double critica = 1.767 * std::sqrt(std::max(0.3, bar) * 100), g = satura(resta / 1.5) * satura((v / critica - 0.72) / 0.5);
    if (galleggia) *galleggia = g;
    k *= 1 - 0.85 * g;
  }
  return k;
}

Fulmine fulmine(int k) {
  const auto dado = [&](std::uint32_t s) { std::uint32_t h = static_cast<std::uint32_t>(k) * 374761393u + s * 668265263u + 77u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return static_cast<double>(h & 0xffffff) / 16777216.0; };
  return {k * 9.0 + 2 + dado(1) * 6, 250 + 2600 * dado(2) * dado(2)};
}
double lampo(const Meteo& m, double t) {
  if (m.che != Meteo::Che::temporale || t < 0) return 0;
  double v = 0;
  for (int k = std::max(0, static_cast<int>(t / 9) - 1); k <= static_cast<int>(t / 9); ++k) {
    const Fulmine f = fulmine(k);
    const double d = t - f.quando, forte = mescola(1.0, 0.45, satura(f.lontano / 2600));
    if (d >= 0 && d < 0.6) v = std::max(v, forte * std::max(std::exp(-d * 16), d > 0.13 ? 0.8 * std::exp(-(d - 0.13) * 9) : 0.0));
  }
  return v;
}

Scheda monta(const Scheda& s0, const Meteo& m) {
  const char* serve = m.bagna() ? "da_pioggia" : m.che == Meteo::Che::neve ? "da_neve" : nullptr;
  if (!serve) return s0;
  for (const auto& c : s0.officina.scelte)
    for (size_t i = 1; i < c.effetti.size(); ++i) {
      const auto& e = c.effetti[i];
      if (std::none_of(e.begin(), e.end(), [&](const auto& v) { return v.first == serve && v.second > 0.5; })) continue;
      if (std::any_of(s0.reg.montate.begin(), s0.reg.montate.end(), [&](const auto& v) { return v.first == c.id; })) return s0;
      Scheda s = s0;
      for (const auto& [che, x] : e) {
        if (che == "presa") s.gom.mu *= x; else if (che == "terra") s.gom.sterrato *= x; else if (che == "neve") s.gom.ghiaccio *= x; else if (che == "erba") s.gom.erba *= x;
        else if (che == "usura") s.rob.usura_gomma *= x; else if (che == "bagnato") s.gom.bagnato = std::min(1.0, s.gom.bagnato * x); else if (che == "drena") s.gom.drena = std::max(0.0, s.gom.drena + x);
      }
      s.reg.montate.emplace_back(c.id, static_cast<int>(i));
      return s;
    }
  return s0;
}

}  // namespace nucleo

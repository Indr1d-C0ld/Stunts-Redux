#include "grafica/tavolozza.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "grafica/squadra.hpp"

namespace grafica {
namespace {

struct Lab { double l, a, b; };
double lineare(double c) { return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4); }
double gamma(double c) { return c <= 0.0031308 ? c * 12.92 : 1.055 * std::pow(c, 1 / 2.4) - 0.055; }
Lab oklab(std::uint32_t rgb) {
  const double r = lineare(((rgb >> 16) & 255) / 255.0), g = lineare(((rgb >> 8) & 255) / 255.0), b = lineare((rgb & 255) / 255.0);
  const double l = std::cbrt(0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b), m = std::cbrt(0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b),
               s = std::cbrt(0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b);
  return {0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s, 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s,
          0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s};
}
std::uint32_t rgb_di(const Lab& c) {
  const double l = std::pow(c.l + 0.3963377774 * c.a + 0.2158037573 * c.b, 3), m = std::pow(c.l - 0.1055613458 * c.a - 0.0638541728 * c.b, 3),
               s = std::pow(c.l - 0.0894841775 * c.a - 1.2914855480 * c.b, 3);
  const auto q = [](double v) { return static_cast<std::uint32_t>(std::lround(std::clamp(gamma(std::max(0.0, v)), 0.0, 1.0) * 255)); };
  return (q(4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s) << 16) | (q(-1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s) << 8) |
         q(-0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s);
}
Lab mescola(const Lab& a, const Lab& b, double t) { return {a.l + (b.l - a.l) * t, a.a + (b.a - a.a) * t, a.b + (b.b - a.b) * t}; }

using Chiavi = std::vector<std::uint32_t>;
void rampa(Tavolozza& t, Rampa r, const Chiavi& k) {
  for (int i = 0; i < 16; ++i) {
    const double x = i / 15.0 * static_cast<double>(k.size() - 1);
    const size_t j = std::min(static_cast<size_t>(x), k.size() - 2);
    t.rgb[static_cast<size_t>(r * 16 + i)] = rgb_di(mescola(oklab(k[j]), oklab(k[j + 1]), x - static_cast<double>(j)));
  }
}

struct Scenario {
  Chiavi cielo, prato, suolo, chioma, roccia, acqua;
  nucleo::Vec3 sole;
  float ambiente, diretta, visibilita;
  std::string nome;
  float nubi = 1, stelle = 0;                      // quante nubi (1: quelle di sempre) e quante stelle
  bool luna = false;
};
constexpr const char* CHIAVI_SC[5] = {"deserto", "tropicale", "alpino", "citta", "campagna"};      // i nomi dei file in scenari/
const std::array<Scenario, 5>& di_serie() {
  static const std::array<Scenario, 5> S = {{
      // deserto: sabbia calda, mesa rosse, cielo profondo
      {{0x1d4a94, 0x3f7fc6, 0x86b8dc, 0xc9d6cc, 0xf6deb0}, {0x4e2f22, 0x8d5a38, 0xc68d52, 0xe6bb78, 0xfae6b4}, {0x3a2018, 0x7a4a2c, 0xb57c48, 0xe2b67c, 0xf8e2b8},
       {0x0e2a22, 0x245038, 0x4e7e44, 0x90ac5e, 0xdce4a0}, {0x3a1a26, 0x743434, 0xb05e42, 0xd8946a, 0xf4cfa4}, {0x0a3050, 0x18648a, 0x3a9cae, 0x86ccc8, 0xe0f4e4},
       {0.55, 0.62, -0.45}, 0.40f, 0.66f, 1900, "deserto"},
      // tropicale: mare turchese, verde acceso
      {{0x0f4cb0, 0x2380dc, 0x55b2f0, 0xa4dcf6, 0xe6f6f2}, {0x0e3a2a, 0x1c6834, 0x3f9a38, 0x86c84a, 0xd8ee84}, {0x3a2416, 0x7c5230, 0xb88a54, 0xe2c088, 0xfaeac4},
       {0x06241e, 0x0f4c2e, 0x2a7c34, 0x68ac40, 0xc4e070}, {0x16323c, 0x2c5e5c, 0x5a9080, 0xa0c0a4, 0xe2eed4}, {0x052a5c, 0x0a5c98, 0x149cbc, 0x5cd4cc, 0xdcfcec},
       {-0.50, 0.72, 0.38}, 0.44f, 0.64f, 1700, "tropicale"},
      // alpino: abeti, neve in quota, aria fredda
      {{0x14326c, 0x2f62a8, 0x6c9cce, 0xb0cfe4, 0xecf2f4}, {0x122e26, 0x265236, 0x4c7c44, 0x86a85c, 0xd4dca0}, {0x2a221e, 0x5a4a3e, 0x8e7a64, 0xc2b094, 0xf0e6d0},
       {0x071c20, 0x10382e, 0x24583a, 0x4c8048, 0xa4bc74}, {0x1c2238, 0x3e4a66, 0x74829c, 0xb4c0d2, 0xfcfeff}, {0x08223c, 0x164a6c, 0x347c9c, 0x80b4c4, 0xe4f4f4},
       {0.48, 0.52, 0.60}, 0.42f, 0.62f, 1800, "alpino"},
      // città: tramonto, palazzi con le luci accese
      {{0x1a1648, 0x4a2a78, 0xa04878, 0xe8806c, 0xffcc88}, {0x141c30, 0x28403e, 0x4c6848, 0x889058, 0xdcc484}, {0x241828, 0x583a40, 0x946454, 0xd09c74, 0xf8dcac},
       {0x0a1428, 0x162e38, 0x2c5040, 0x647c48, 0xd4b868}, {0x100e28, 0x2a2450, 0x584478, 0x9c6e90, 0xe8b0a0}, {0x0c1440, 0x283070, 0x68589c, 0xc48aa0, 0xffd8b0},
       {-0.72, 0.36, -0.55}, 0.44f, 0.64f, 1500, "città"},
      // campagna: grano, colline dolci, pomeriggio
      {{0x24549e, 0x4a88cc, 0x86b8e2, 0xc4dcea, 0xf8f0d4}, {0x2c3a1a, 0x566e28, 0x909c3a, 0xccc058, 0xf6eaa0}, {0x32200e, 0x6e4a24, 0xaa7c42, 0xdab478, 0xf6e4b8},
       {0x12281a, 0x284c26, 0x4e7630, 0x8ca246, 0xe0d880}, {0x24383c, 0x466658, 0x7a9474, 0xb4bc90, 0xecead0}, {0x0c2c4c, 0x225c80, 0x4a92a8, 0x9cc8c4, 0xf0f8e4},
       {0.62, 0.60, 0.30}, 0.42f, 0.64f, 1800, "campagna"}}};
  return S;
}
// In uso adesso: quelli di serie, con sopra le mod. Si cambiano solo quando nessuno sta disegnando.
std::array<Scenario, 5>& in_uso() { static std::array<Scenario, 5> S = di_serie(); return S; }
const Scenario& dati_di(int s) { return in_uso()[static_cast<size_t>(s < 0 || s > 4 ? 0 : s)]; }

// scenari/NOME.txt: una voce per riga. Ciò che non si scrive resta com'era.
void leggi_scenario(const std::string& file, Scenario& s) {
  std::ifstream f(file);
  if (!f) throw std::runtime_error(file + ": non si apre");
  std::string riga;
  int n = 0;
  const auto guaio = [&](const std::string& m) { return std::runtime_error(file + ":" + std::to_string(n) + ": " + m); };
  while (std::getline(f, riga)) {
    if (++n > 400 || riga.size() > 1000) throw guaio("troppo lungo per essere uno scenario");
    if (!riga.empty() && riga.back() == '\r') riga.pop_back();
    std::istringstream i(riga);
    std::string k, t;
    if (!(i >> k) || k[0] == '#') continue;
    const auto numeri = [&](size_t quanti, double da, double a) {
      std::vector<double> v;
      while (i >> t && t[0] != '#') { char* fine = nullptr; const double x = std::strtod(t.c_str(), &fine); if (*fine || !(x >= da && x <= a)) throw guaio(k + ": " + t.substr(0, 20) + " non va"); v.push_back(x); }
      if (v.size() != quanti) throw guaio(k + ": servono " + std::to_string(quanti) + " numeri");
      return v;
    };
    Chiavi* c = k == "cielo" ? &s.cielo : k == "prato" ? &s.prato : k == "suolo" ? &s.suolo : k == "chioma" ? &s.chioma : k == "roccia" ? &s.roccia : k == "acqua" ? &s.acqua : nullptr;
    if (c) {
      Chiavi v;
      while (i >> t) {
        if (t.size() != 7 || t[0] != '#' || t.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos) throw guaio(k + ": un colore si scrive #rrggbb, non " + t.substr(0, 20));
        v.push_back(static_cast<std::uint32_t>(std::stoul(t.substr(1), nullptr, 16)));
      }
      if (v.size() < 2 || v.size() > 16) throw guaio(k + ": servono da 2 a 16 colori, dal buio alla luce");
      *c = v;
    } else if (k == "nome") { std::getline(i >> std::ws, t); if (t.empty() || t.size() > 24) throw guaio("nome: da 1 a 24 lettere"); s.nome = t; }
    else if (k == "sole") { const auto v = numeri(3, -1, 1); if (v[1] < 0.08 || v[0] * v[0] + v[1] * v[1] + v[2] * v[2] < 0.1) throw guaio("sole: il secondo numero è l'altezza, da 0.08 a 1"); s.sole = {v[0], v[1], v[2]}; }
    else if (k == "ambiente") s.ambiente = static_cast<float>(numeri(1, 0.05, 1)[0]);
    else if (k == "diretta") s.diretta = static_cast<float>(numeri(1, 0, 1.2)[0]);
    else if (k == "visibilita") s.visibilita = static_cast<float>(numeri(1, 200, 6000)[0]);
    else if (k == "nubi") s.nubi = static_cast<float>(numeri(1, 0, 2)[0]);
    else if (k == "stelle") s.stelle = static_cast<float>(numeri(1, 0, 1)[0]);
    else if (k == "astro") { i >> t; if (t != "sole" && t != "luna") throw guaio("astro: sole o luna"); s.luna = t == "luna"; }
    else throw guaio("parola non capita: " + k.substr(0, 24));
  }
}

// ---- l'ora e il tempo ----------------------------------------------------------------------------------------------
Lab vicino(const Chiavi& k, double x) {            // il colore della rampa in quel punto, da 0 a 1
  x *= static_cast<double>(k.size() - 1);
  const size_t j = std::min(static_cast<size_t>(x), k.size() - 2);
  return mescola(oklab(k[j]), oklab(k[j + 1]), x - static_cast<double>(j));
}
// porta una rampa verso un'altra: quanto lo decide una funzione del tono, 0 il buio e 1 la luce
template <class F> void verso(Chiavi& k, const Chiavi& a, F&& quanto) {
  Chiavi r;
  for (int i = 0; i < 9; ++i) { const double x = i / 8.0; r.push_back(rgb_di(mescola(vicino(k, x), vicino(a, x), quanto(x)))); }
  k = std::move(r);
}
void spegni(Chiavi& k, double luce, double vivo) { for (auto& c : k) { Lab q = oklab(c); q.l *= luce; q.a *= vivo; q.b *= vivo; c = rgb_di(q); } }

// Cambia i colori di uno scenario per quell'ora e quel tempo. Le tinte del terreno restano le sue: di notte è la luce a mancare, non il colore,
// e dove arrivano i fari torna. Restituisce quanto è buio e quanto è coperto.
void adatta(Scenario& s, int quale, const nucleo::Meteo& m, Tavolozza& t) {
  using Che = nucleo::Meteo::Che; using Ora = nucleo::Meteo::Ora;
  Chiavi* terra[] = {&s.prato, &s.suolo, &s.chioma, &s.roccia, &s.acqua};
  const bool gia_notte = s.luna;
  double luce_cielo = 1;                           // quanto è chiaro il grigio delle nubi, a quell'ora
  switch (m.ora) {
    case Ora::solita: t.buio = gia_notte ? 1.0f : quale == 3 ? 0.25f : 0.0f; luce_cielo = gia_notte ? 0.22 : quale == 3 ? 0.72 : 1; break;
    case Ora::alba:
      s.cielo = quale == 1 ? Chiavi{0x1c3c84, 0x4c74b0, 0xb898b8, 0xf8bc9c, 0xffecc4} : quale == 2 ? Chiavi{0x20305c, 0x54689c, 0xa894b4, 0xf0b4a4, 0xffe8cc} : Chiavi{0x22285c, 0x5c5c98, 0xb48aa8, 0xf4b490, 0xffe8b8};
      s.sole = {0.86, 0.24, 0.34}; s.ambiente = 0.35f; s.diretta = 0.50f; s.visibilita *= 0.62f; s.stelle = 0; s.luna = false; s.nubi = std::min(s.nubi, 0.8f);
      for (auto* k : terra) verso(*k, {0x141a34, 0x4a3a50, 0xa87868, 0xf0b888, 0xffe8b8}, [](double x) { return 0.10 + 0.12 * x; });
      t.buio = 0.30f; luce_cielo = 0.78;
      break;
    case Ora::giorno:
      if (quale == 3 || gia_notte) s.cielo = {0x1f4c9a, 0x4484cc, 0x84b6e2, 0xbcd8ec, 0xeef0e4};
      if (quale == 3) { s.prato = {0x18301e, 0x34582c, 0x5c8440, 0x98b05c, 0xdce0a0}; s.suolo = {0x2c2420, 0x5e5046, 0x928270, 0xc4b49c, 0xf0e8d4}; s.chioma = {0x0e2418, 0x204428, 0x3e6e34, 0x7a9c4c, 0xd0d88c}; s.roccia = {0x1c2034, 0x444a5c, 0x787c88, 0xb0b2b4, 0xecece4}; s.acqua = {0x0c2444, 0x1e5078, 0x4684a4, 0x94bcc8, 0xecf4ec}; }
      s.sole = {0.22, 0.95, -0.24}; s.ambiente = 0.44f; s.diretta = 0.62f; s.visibilita *= 1.1f; s.stelle = 0; s.luna = false;
      break;
    case Ora::tramonto:
      s.cielo = quale == 1 ? Chiavi{0x1a2a6c, 0x6a4490, 0xd45c74, 0xfc9850, 0xffe08c} : quale == 0 ? Chiavi{0x24205c, 0x6c3470, 0xc44c50, 0xf88c44, 0xffdc88} : Chiavi{0x1c1c50, 0x5c3278, 0xb84e6c, 0xf08a58, 0xffd48c};
      s.sole = {-0.80, 0.20, -0.42}; s.ambiente = 0.36f; s.diretta = 0.52f; s.visibilita *= 0.8f; s.stelle = 0; s.luna = false;
      for (auto* k : terra) verso(*k, {0x1a1030, 0x5a2c44, 0xb86048, 0xf4a458, 0xffe090}, [](double x) { return 0.12 + 0.14 * x; });
      t.buio = 0.35f; luce_cielo = 0.70;
      break;
    case Ora::notte:
      if (!gia_notte) {
        s.cielo = quale == 0 ? Chiavi{0x01030a, 0x050b20, 0x0c1a3c, 0x1a3058, 0x486488} : quale == 1 ? Chiavi{0x01040c, 0x041226, 0x082846, 0x124a68, 0x3e8494} : quale == 2 ? Chiavi{0x02040c, 0x081024, 0x101e40, 0x243a62, 0x5c7898}
                : quale == 3 ? Chiavi{0x05040e, 0x100c26, 0x221a40, 0x44304e, 0x885c58} : Chiavi{0x01030a, 0x060d1e, 0x0e1c38, 0x1c3452, 0x4a687c};
        s.stelle = quale == 3 ? 0.35f : 1.0f; s.luna = true; s.sole = {0.42, 0.72, -0.40}; s.nubi = std::min(s.nubi, 0.35f);
        for (auto* k : terra) verso(*k, {0x04060e, 0x0c1428, 0x1c2c48, 0x44587c, 0x90a4bc}, [](double x) { return x < 0.62 ? 0.80 - 0.9 * x : 0.24; });
      }
      s.ambiente = 0.21f; s.diretta = 0.17f; s.visibilita *= 0.9f;
      t.buio = 1; luce_cielo = 0.20;
      break;
  }
  const auto copri = [&](const Chiavi& grigio, double quanto) { Chiavi g = grigio; spegni(g, luce_cielo, luce_cielo < 0.5 ? 1.6 : 1.0); verso(s.cielo, g, [&](double) { return quanto; }); };
  const auto smorza = [&](double vivo, double luce) { for (auto* k : terra) spegni(*k, luce, vivo); };
  const Chiavi NUBI{0x59626e, 0x76808c, 0x98a1a9, 0xb6bcbe, 0xd6d8d2}, PIOGGIA{0x3a424c, 0x545e68, 0x727c84, 0x929a9e, 0xb6bab6}, NEVE_{0x26385a, 0x6a7e9e, 0xa8b8ce, 0xdae2ec, 0xfcfeff};
  const auto fosco = [&](float dir, float amb) { s.diretta *= dir; s.ambiente *= amb; };
  switch (m.che) {
    case Che::sereno: break;
    case Che::nuvoloso: copri(NUBI, 0.72); s.nubi = 1.75f; t.coperto = 0.9f; fosco(0.22f, 1.28f); smorza(0.86, 0.97); s.visibilita *= 0.85f; break;
    case Che::nebbia: copri({0xa6aeb2, 0xb2babc, 0xbec4c4, 0xc8cdcb, 0xd2d6d2}, 0.96); s.nubi = 0; t.coperto = 1; fosco(0.10f, 1.30f); smorza(0.75, 0.98); s.visibilita = 105; break;
    case Che::pioviggine: copri({0x4e5862, 0x6a747e, 0x8a949a, 0xa8b0b2, 0xc8ccc8}, 0.86); s.nubi = 1.8f; t.coperto = 1; fosco(0.10f, 1.22f); smorza(0.82, 0.93); s.visibilita = std::min(s.visibilita, 700.0f); break;
    case Che::pioggia: copri(PIOGGIA, 0.92); s.nubi = 1.9f; t.coperto = 1; fosco(0.05f, 1.12f); smorza(0.78, 0.89); s.visibilita = std::min(s.visibilita, 430.0f); t.buio = std::max(t.buio, 0.22f); break;
    case Che::temporale: copri({0x20262e, 0x363e48, 0x505a62, 0x707a7e, 0x949a98}, 0.95); s.nubi = 2; t.coperto = 1; fosco(0.02f, 0.94f); smorza(0.72, 0.84); s.visibilita = std::min(s.visibilita, 270.0f); t.buio = std::max(t.buio, 0.38f); break;
    case Che::asciuga: copri(NUBI, 0.25); s.nubi = std::max(s.nubi, 1.25f); fosco(0.92f, 1.05f); smorza(1.04, 0.92); if (!s.luna) s.sole = {s.sole.x, std::min(s.sole.y, 0.46 * std::hypot(s.sole.x, s.sole.z)), s.sole.z}; t.arcobaleno = m.ora != Ora::notte && !s.luna; break;
    case Che::scroscio: copri(PIOGGIA, 0.62); s.nubi = 1.65f; t.coperto = 0.85f; fosco(0.25f, 1.12f); smorza(0.88, 0.94); s.visibilita = std::min(s.visibilita, 600.0f); t.buio = std::max(t.buio, 0.22f); break;
    case Che::neve:
      copri({0x8a929c, 0x9ea6ae, 0xb2babe, 0xc6cccc, 0xd8dcda}, 0.92); s.nubi = 1.6f; t.coperto = 1; fosco(0.12f, 1.26f); s.visibilita = std::min(s.visibilita, 330.0f);
      verso(s.prato, NEVE_, [](double x) { return 0.80 + 0.14 * x; }); verso(s.suolo, NEVE_, [](double x) { return 0.45 + 0.25 * x; });
      verso(s.chioma, NEVE_, [](double x) { return x < 0.45 ? 0.12 : 0.12 + 1.3 * (x - 0.45); }); verso(s.roccia, NEVE_, [](double x) { return 0.25 + 0.55 * x; });
      t.buio = std::max(t.buio, 0.21f);
      break;
    case Che::sabbia:
      copri({0x74482a, 0xa06a3c, 0xc08c52, 0xd2a468, 0xdeb880}, 0.95); s.nubi = 0; t.coperto = 1; fosco(0.20f, 1.18f); s.visibilita = 150;
      for (auto* k : terra) verso(*k, {0x30180e, 0x704424, 0xb07c48, 0xd8ac74, 0xf0d4a4}, [](double) { return 0.35; });
      t.buio = std::max(t.buio, 0.21f);
      break;
  }
}

}  // namespace

const char* nome_scenario(int s) {
  return dati_di(s).nome.c_str();
}

void carica_scenari(const nucleo::Strati& dati) {
  std::array<Scenario, 5> s = di_serie();
  // ogni strato aggiunge il suo: una mod può cambiare solo il cielo e un'altra, sopra, solo il prato
  for (const auto& q : dati.tutti()) for (size_t i = 0; i < 5; ++i) if (const std::string f = q.cartella + "/scenari/" + CHIAVI_SC[i] + ".txt"; std::filesystem::is_regular_file(f)) leggi_scenario(f, s[i]);
  in_uso() = std::move(s);
}
int numero_scenario(const std::string& chiave) { for (int i = 0; i < 5; ++i) if (chiave == CHIAVI_SC[i]) return i; return -1; }
void prova_scenario(const std::string& file) { Scenario s = di_serie()[0]; leggi_scenario(file, s); }
std::string testo_scenario(int quale) {
  const Scenario& s = di_serie()[static_cast<size_t>(quale < 0 || quale > 4 ? 0 : quale)];
  std::ostringstream o;
  o << "# I colori di uno scenario. Ogni rampa va dal buio alla luce, con quanti colori si vuole da 2 a 16: il gioco ne ricava sedici toni.\n# Si può cancellare ciò che non interessa: resta com'è nel gioco.\nnome " << s.nome << '\n';
  for (const auto& [k, c] : {std::pair<const char*, const Chiavi*>{"cielo", &s.cielo}, {"prato", &s.prato}, {"suolo", &s.suolo}, {"chioma", &s.chioma}, {"roccia", &s.roccia}, {"acqua", &s.acqua}}) { o << k; for (const auto q : *c) { char b[16]; std::snprintf(b, sizeof b, " #%06x", q); o << b; } o << '\n'; }
  o << "# da dove viene la luce: est, altezza, nord\nsole " << s.sole.x << ' ' << s.sole.y << ' ' << s.sole.z << "\n# luce del cielo e luce diretta; metri a cui la foschia copre due terzi\nambiente " << s.ambiente << "\ndiretta " << s.diretta << "\nvisibilita " << s.visibilita
    << "\n# nubi: 1 come nel gioco, 0 sereno, 2 coperto; stelle da 0 a 1; astro: sole o luna\nnubi " << s.nubi << "\nstelle " << s.stelle << "\nastro " << (s.luna ? "luna" : "sole") << '\n';
  return o.str();
}

Miscele miscele(const Tavolozza& t) {
  Miscele m;
  for (auto& q : m) q.resize(65536);
  std::array<Lab, 256> lab;
  for (size_t i = 0; i < 256; ++i) lab[i] = oklab(t.rgb[i]);
  squadra_disegno().esegui(256, [&](int riga) {
    const auto a = static_cast<size_t>(riga);
    for (size_t b = 0; b < 256; ++b)
      for (size_t k = 0; k < 2; ++k) {
        const Lab c = mescola(lab[a], lab[b], k ? 0.5 : 0.25);
        double meglio = 1e9;
        size_t chi = a;
        for (size_t j = 0; j < 256; ++j) {
          if (j / 16 == VERNICE && a / 16 != VERNICE && b / 16 != VERNICE) continue;
          // fra due colori la tinta è già decisa: il rosso nella nebbia deve sbiadire, non diventare arancio
          const double croma = std::hypot(c.a, c.b), giro = croma > 0.02 ? (lab[j].a * c.b - lab[j].b * c.a) / croma : 0;
          const double dl = lab[j].l - c.l, da = lab[j].a - c.a, db = lab[j].b - c.b, d = dl * dl * 1.6 + da * da + db * db + 4 * giro * giro + (j / 16 == a / 16 ? 0 : 0.0002);
          if (d < meglio) { meglio = d; chi = j; }
        }
        m[k][a * 256 + b] = static_cast<std::uint8_t>(chi);
      }
  });
  return m;
}

std::vector<std::uint8_t> miscele_vetro(const Tavolozza& t) {
  std::vector<std::uint8_t> m(3 * 16 * 256);
  std::array<Lab, 256> lab;
  for (size_t i = 0; i < 256; ++i) lab[i] = oklab(t.rgb[i]);
  squadra_disegno().esegui(48, [&](int r) {
    const auto k = static_cast<size_t>(r);
    for (size_t a = 0; a < 256; ++a) {
      const Lab c = mescola(lab[a], lab[VETRO * 16 + k % 16], 0.25 * static_cast<double>(k / 16 + 1));
      double meglio = 1e9;
      for (size_t j = 0; j < 256; ++j) {
        if (j / 16 == VERNICE && a / 16 != VERNICE) continue;
        const double dl = lab[j].l - c.l, da = lab[j].a - c.a, db = lab[j].b - c.b, d = dl * dl * 1.6 + da * da + db * db + (j / 16 == a / 16 || j / 16 == VETRO ? 0 : 0.0003);
        if (d < meglio) { meglio = d; m[k * 256 + a] = static_cast<std::uint8_t>(j); }
      }
    }
  });
  return m;
}

namespace {
// La rampa di una carrozzeria: dal buio alla luce. "rosso", "#c0201c", e dopo la barra la finitura: "blu/perlata/#ffd0e0", "#301060/cangiante/#20c080".
Chiavi chiavi_auto(const std::string& tutto) {
  const auto a = tutto.find('/'), b = a == std::string::npos ? a : tutto.find('/', a + 1);
  const std::string colore = tutto.substr(0, a), finitura = a == std::string::npos ? "" : tutto.substr(a + 1, b == std::string::npos ? b : b - a - 1), altro = b == std::string::npos ? "" : tutto.substr(b + 1);
  Chiavi k{0x200208, 0x640614, 0xb80c18, 0xec2c24, 0xffc0a4};
  if (colore == "bianco") k = {0x262c3c, 0x68728a, 0xa8b0be, 0xdee2e4, 0xffffff};
  else if (colore == "nero") k = {0x020206, 0x0c0e16, 0x20242e, 0x545c6c, 0xdce8f4};
  else if (colore == "argento") k = {0x10141c, 0x3e4654, 0x7a8492, 0xb4bcc4, 0xfcfeff};
  else if (colore == "giallo") k = {0x2c1606, 0x805008, 0xd89c08, 0xf8d428, 0xfffcc0};
  else if (colore == "blu") k = {0x040620, 0x0a1c5c, 0x183ca8, 0x3c7ce4, 0xc4e6ff};
  else if (colore == "verde") k = {0x02140e, 0x06341e, 0x0c5c34, 0x2c9854, 0xc4f4c8};
  else if (e_tinta(colore)) {                      // una tinta qualunque: ombre fredde e luci calde come nelle altre
    const auto c = static_cast<std::uint32_t>(std::stoul(colore.substr(1), nullptr, 16));
    const Lab p = oklab(c);
    const auto tono_ = [&](double l, double vivo, double freddo) { return rgb_di({l, p.a * vivo, p.b * vivo - freddo}); };
    k = {tono_(p.l * 0.26, 0.55, 0.02), tono_(p.l * 0.58, 0.85, 0.01), c, tono_(p.l + (1 - p.l) * 0.42, 0.80, -0.01), tono_(p.l + (1 - p.l) * 0.86, 0.22, -0.02)};
  }
  if (finitura.empty() || finitura == "lucida") return k;
  std::array<Lab, 5> q;
  for (size_t i = 0; i < 5; ++i) q[i] = oklab(k[i]);
  const Lab m = q[2], r = oklab(e_tinta(altro) ? static_cast<std::uint32_t>(std::stoul(altro.substr(1), nullptr, 16)) : finitura == "cangiante" ? 0x2060c0u : 0xfff0ecu);
  const auto vivo = [](Lab c, double di, double l) { return Lab{l, c.a * di, c.b * di}; };
  if (finitura == "metallizzata") { q[0] = vivo(m, 0.5, m.l * 0.20); q[1] = vivo(m, 0.95, m.l * 0.55); q[3] = vivo(m, 0.80, m.l + (1 - m.l) * 0.34); q[4] = vivo(m, 0.30, m.l + (1 - m.l) * 0.90); }
  else if (finitura == "perlata") { q[3] = mescola(q[3], {std::max(q[3].l, r.l * 0.92), r.a, r.b}, 0.42); q[4] = mescola({0.97, 0, 0}, r, 0.45); }
  else if (finitura == "satinata") { q[3] = vivo(m, 0.92, m.l + (1 - m.l) * 0.26); q[4] = vivo(m, 0.60, m.l + (1 - m.l) * 0.58); }
  else if (finitura == "opaca") { q[0] = vivo(m, 0.7, m.l * 0.36); q[1] = vivo(m, 0.95, m.l * 0.66); q[3] = vivo(m, 0.95, m.l + (1 - m.l) * 0.16); q[4] = vivo(m, 0.80, m.l + (1 - m.l) * 0.36); }
  else if (finitura == "cromata") { q[0] = vivo(m, 0.4, 0.10); q[1] = vivo(m, 0.9, 0.30 + m.l * 0.10); q[2] = vivo(m, 1.0, 0.42 + m.l * 0.28); q[3] = vivo(m, 0.75, 0.80); q[4] = vivo(m, 0.10, 0.985); }
  else if (finitura == "cangiante") {              // di fronte un colore, di taglio l'altro
    const Lab s{std::min(r.l, 0.62), r.a, r.b};
    q[0] = vivo(s, 0.6, s.l * 0.30); q[1] = vivo(s, 1.0, s.l * 0.80); q[2] = mescola(s, m, 0.45); q[2].l = std::max(q[1].l + 0.06, (s.l + m.l) / 2); q[3] = vivo(m, 1.0, std::max(m.l, q[2].l + 0.10)); q[4] = vivo(m, 0.30, 0.96);
  }
  for (size_t i = 0; i < 5; ++i) k[i] = rgb_di(q[i]);
  return k;
}
}  // namespace

bool e_tinta(const std::string& c) { return c.size() == 7 && c[0] == '#' && c.find_first_not_of("0123456789abcdefABCDEF", 1) == std::string::npos; }
std::uint32_t rgb_auto(const std::string& colore) { return chiavi_auto(colore)[2]; }
void rampa_auto(Tavolozza& t, const std::string& colore) { rampa(t, VERNICE, chiavi_auto(colore)); }
std::string nome_vicino(const std::string& colore) {
  const Lab c = oklab(rgb_auto(colore));
  std::string s;
  double meglio = 1e9;
  for (const auto& [n, rgb] : {std::pair<const char*, std::uint32_t>{"rosso", 0xc01820}, {"bianco", 0xe8e8ea}, {"nero", 0x14161c}, {"argento", 0x8a929c}, {"giallo", 0xe8b818}, {"blu", 0x183ca8}, {"verde", 0x187040}, {"rosa", 0xe07090}, {"viola", 0x6a2874}}) {
    const Lab q = oklab(rgb);
    const double d = (q.l - c.l) * (q.l - c.l) * 0.6 + (q.a - c.a) * (q.a - c.a) * 3 + (q.b - c.b) * (q.b - c.b) * 3;
    if (d < meglio) { meglio = d; s = n; }
  }
  return s;
}

Tavolozza Tavolozza::crea(int quale, const std::string& colore, const nucleo::Meteo& meteo, bool in_mostra) {
  Tavolozza t;
  t.scenario = quale; t.meteo = meteo;
  Scenario s = dati_di(quale);
  adatta(s, quale, meteo, t);
  rampa(t, GRIGIO, {0x07080c, 0x24272f, 0x4b4f58, 0x7e828a, 0xb8bab9, 0xf8f8f0});
  rampa(t, CIELO, s.cielo);
  rampa(t, PRATO, s.prato);
  rampa(t, SUOLO, s.suolo);
  rampa(t, CHIOMA, s.chioma);
  rampa(t, ROCCIA, s.roccia);
  rampa(t, ACQUA, s.acqua);
  rampa(t, ROSSO, {0x24040e, 0x68081a, 0xb41820, 0xe84034, 0xffb49a});
  rampa(t, ARANCIO, {0x34100a, 0x86380c, 0xd8740e, 0xfcb428, 0xfff6a4});
  rampa(t, BLU, {0x060a2c, 0x0e2470, 0x1c50c0, 0x4c92f0, 0xbce6ff});
  rampa(t, VERDE, {0x041c10, 0x0a4a28, 0x188840, 0x54cc58, 0xd0ffa8});
  rampa(t, LEGNO, {0x180c0c, 0x44261c, 0x7a4c2e, 0xb27e4e, 0xeccc98});
  rampa(t, CEMENTO, {0x1e1c22, 0x4a4642, 0x827a6e, 0xbab09c, 0xf6eeda});
  rampa(t, VETRO, {0x080e18, 0x1c3044, 0x40627c, 0x7ea6b8, 0xe0f8fa});
  rampa(t, ROSA, {0x1c0a28, 0x5c2058, 0xb04478, 0xf08a94, 0xffe4d0});
  rampa(t, VERNICE, chiavi_auto(colore));
  t.sole = nucleo::normale(s.sole);
  t.ambiente = s.ambiente; t.diretta = s.diretta; t.visibilita = s.visibilita;
  t.nubi = s.nubi; t.stelle = s.stelle; t.luna = s.luna;

  std::array<Lab, 256> lab;
  for (size_t i = 0; i < 256; ++i) lab[i] = oklab(t.rgb[i]);
  const Lab lontano = mescola(lab[CIELO * 16 + 13], lab[CIELO * 16 + 9], 0.25);
  for (size_t k = 0; k <= 16; ++k)
    for (size_t i = 0; i < 256; ++i) {
      const bool campione = in_mostra && std::find(CAMPIONI.begin(), CAMPIONI.end(), static_cast<Rampa>(i / 16)) != CAMPIONI.end();
      if (k == 0 && !campione) { t.foschia[k][i] = static_cast<std::uint8_t>(i); continue; }
      const Lab c = mescola(lab[i], lontano, static_cast<double>(k) / 16);
      double meglio = 1e9;
      for (size_t j = 0; j < 256; ++j) {
        if (j / 16 == VERNICE) continue;                       // il mondo non prende mai il colore dell'auto
        if (in_mostra && std::find(CAMPIONI.begin(), CAMPIONI.end(), static_cast<Rampa>(j / 16)) != CAMPIONI.end()) continue;
        const double dl = lab[j].l - c.l, da = lab[j].a - c.a, db = lab[j].b - c.b;
        const double d = dl * dl * 1.6 + da * da + db * db + (j / 16 == i / 16 ? 0 : 0.00025);
        if (d < meglio) { meglio = d; t.foschia[k][i] = static_cast<std::uint8_t>(j); }
      }
    }
  return t;
}

}  // namespace grafica

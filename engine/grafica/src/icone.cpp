#include "grafica/icone.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "grafica/ritratto.hpp"

namespace grafica {
namespace {

constexpr double PI_ = 3.14159265358979323846;
constexpr double META = 24;                        // una scena sta in un quadrato di 48 unità col centro in mezzo
struct Rgb { float r = 0, g = 0, b = 0; };
Rgb operator*(Rgb a, float k) { return {a.r * k, a.g * k, a.b * k}; }
Rgb operator+(Rgb a, Rgb b) { return {a.r + b.r, a.g + b.g, a.b + b.b}; }
Rgb mescola(Rgb a, Rgb b, float k) { return a * (1 - k) + b * k; }

constexpr std::array<Rampa, 9> FISSE = {GRIGIO, ROSSO, ARANCIO, BLU, VERDE, LEGNO, CEMENTO, VETRO, ROSA};
constexpr const char* NOMI_FISSE[9] = {"grigio", "rosso", "arancio", "blu", "verde", "legno", "cemento", "vetro", "rosa"};

// ---- i colori --------------------------------------------------------------------------------------------------------
struct Colori {                                    // le nove rampe, e per ogni colore la casella più vicina
  std::array<Rgb, 256> c;
  std::vector<std::int16_t> piu_vicino = std::vector<std::int16_t>(64 * 64 * 64, -1);
  Colori() {
    const Tavolozza t = Tavolozza::crea(0, "rosso");
    for (size_t i = 0; i < 256; ++i) c[i] = {static_cast<float>(t.rgb[i] >> 16 & 255), static_cast<float>(t.rgb[i] >> 8 & 255), static_cast<float>(t.rgb[i] & 255)};
  }
  std::uint8_t indice(Rgb x) {
    const auto q = [](float v) { return static_cast<size_t>(std::clamp(v, 0.0f, 255.0f) * 63 / 255 + 0.5f); };
    auto& k = piu_vicino[q(x.r) << 12 | q(x.g) << 6 | q(x.b)];
    if (k < 0) {
      float meglio = 1e12f;
      const float mr = std::clamp(x.r, 0.0f, 255.0f), mg = std::clamp(x.g, 0.0f, 255.0f), mb = std::clamp(x.b, 0.0f, 255.0f);
      for (const Rampa r : FISSE) for (int l = 0; l < 16; ++l) {
        const auto i = tinta(r, l);
        const float m = (c[i].r + mr) / 2, dr = c[i].r - mr, dg = c[i].g - mg, db = c[i].b - mb;      // distanza pesata: l'occhio vede meglio il verde
        const float d = (2 + m / 256) * dr * dr + 4 * dg * dg + (2 + (255 - m) / 256) * db * db;
        if (d < meglio) { meglio = d; k = i; }
      }
    }
    return static_cast<std::uint8_t>(k);
  }
};
Colori& colori() { static Colori c; return c; }

struct Materia_ { Rampa r; float da, a; };
const std::map<std::string, Materia_>& materie() {
  static const std::map<std::string, Materia_> M = {
      {"oro", {ARANCIO, 4.5f, 15}}, {"argento", {GRIGIO, 5, 15}}, {"acciaio", {VETRO, 3, 14}}, {"ferro", {GRIGIO, 2, 10}}, {"rame", {ARANCIO, 1.5f, 10.5f}}, {"platino", {VETRO, 6, 15}},
      {"legno", {LEGNO, 3, 13}}, {"legno_scuro", {LEGNO, 1, 8}}, {"carta", {CEMENTO, 8, 15}}, {"bianco", {GRIGIO, 8, 15}}, {"nero", {GRIGIO, 1, 7}}, {"inchiostro", {GRIGIO, 0, 3}},
      {"rosso", {ROSSO, 3, 14}}, {"rosso_scuro", {ROSSO, 1, 8.5f}}, {"arancio", {ARANCIO, 4, 12}}, {"giallo", {ARANCIO, 7.5f, 15}}, {"verde", {VERDE, 4, 13.5f}}, {"verde_scuro", {VERDE, 1, 9}},
      {"ciano", {BLU, 8, 15}}, {"blu", {BLU, 4, 13}}, {"navy", {BLU, 1, 8}}, {"viola", {ROSA, 1, 8.5f}}, {"magenta", {ROSA, 4, 12}}, {"rosa", {ROSA, 8, 15}},
      {"pelle", {LEGNO, 8, 15}}, {"pelle2", {LEGNO, 4, 11}}, {"marrone", {LEGNO, 2, 9}}, {"grigio", {GRIGIO, 4, 11}}, {"ghiaccio", {VETRO, 8, 15}}, {"vetro", {VETRO, 5, 14}},
      {"lime", {VERDE, 8, 15}}, {"osso", {CEMENTO, 8, 15}}, {"petrolio", {VETRO, 2, 10}}, {"cuoio", {LEGNO, 3, 11}}, {"formaggio", {ARANCIO, 7, 14}}, {"sabbia", {CEMENTO, 6, 14}},
      {"schermo", {BLU, 0, 5}}, {"buio", {GRIGIO, 0, 4}}, {"corallo", {ROSSO, 6, 14}}, {"oliva", {VERDE, 2, 9}}, {"ardesia", {VETRO, 1, 8}}, {"asfalto", {GRIGIO, 2, 7}},
      {"cemento", {CEMENTO, 3, 12}}, {"terra", {LEGNO, 4, 12}}};
  return M;
}
bool esadecimale(const std::string& s) { return s.size() == 7 && s[0] == '#' && s.find_first_not_of("0123456789abcdefABCDEF", 1) == std::string::npos; }
Rgb rgb_di(const std::string& s) { const auto v = std::strtoul(s.c_str() + 1, nullptr, 16); return {static_cast<float>(v >> 16 & 255), static_cast<float>(v >> 8 & 255), static_cast<float>(v & 255)}; }

// ---- le lettere, 3 x 5 -----------------------------------------------------------------------------------------------
const std::map<char, std::vector<std::string>>& lettere() {
  static const std::map<char, std::vector<std::string>> F = {
      {'0', {"###", "#.#", "#.#", "#.#", "###"}}, {'1', {".#.", "##.", ".#.", ".#.", "###"}}, {'2', {"###", "..#", "###", "#..", "###"}}, {'3', {"###", "..#", ".##", "..#", "###"}},
      {'4', {"#.#", "#.#", "###", "..#", "..#"}}, {'5', {"###", "#..", "###", "..#", "###"}}, {'6', {"###", "#..", "###", "#.#", "###"}}, {'7', {"###", "..#", ".#.", ".#.", ".#."}},
      {'8', {"###", "#.#", "###", "#.#", "###"}}, {'9', {"###", "#.#", "###", "..#", "###"}}, {'A', {".#.", "#.#", "###", "#.#", "#.#"}}, {'B', {"##.", "#.#", "##.", "#.#", "##."}},
      {'C', {".##", "#..", "#..", "#..", ".##"}}, {'D', {"##.", "#.#", "#.#", "#.#", "##."}}, {'E', {"###", "#..", "##.", "#..", "###"}}, {'F', {"###", "#..", "##.", "#..", "#.."}},
      {'G', {".##", "#..", "#.#", "#.#", ".##"}}, {'H', {"#.#", "#.#", "###", "#.#", "#.#"}}, {'I', {"###", ".#.", ".#.", ".#.", "###"}}, {'J', {"..#", "..#", "..#", "#.#", ".#."}},
      {'K', {"#.#", "#.#", "##.", "#.#", "#.#"}}, {'L', {"#..", "#..", "#..", "#..", "###"}}, {'M', {"#...#", "##.##", "#.#.#", "#...#", "#...#"}}, {'N', {"#..#", "##.#", "#.##", "#..#", "#..#"}},
      {'O', {".#.", "#.#", "#.#", "#.#", ".#."}}, {'P', {"##.", "#.#", "##.", "#..", "#.."}}, {'Q', {".##.", "#..#", "#..#", ".##.", "...#"}}, {'R', {"##.", "#.#", "##.", "#.#", "#.#"}},
      {'S', {".##", "#..", ".#.", "..#", "##."}}, {'T', {"###", ".#.", ".#.", ".#.", ".#."}}, {'U', {"#.#", "#.#", "#.#", "#.#", "###"}}, {'V', {"#.#", "#.#", "#.#", "#.#", ".#."}},
      {'W', {"#...#", "#...#", "#.#.#", "##.##", "#...#"}}, {'X', {"#.#", "#.#", ".#.", "#.#", "#.#"}}, {'Y', {"#.#", "#.#", ".#.", ".#.", ".#."}}, {'Z', {"###", "..#", ".#.", "#..", "###"}},
      {'?', {"##.", "..#", ".#.", "...", ".#."}}, {'!', {"#", "#", "#", ".", "#"}}, {'#', {".#.#.", "#####", ".#.#.", "#####", ".#.#."}}, {':', {".", "#", ".", "#", "."}},
      {'%', {"#.#", "..#", ".#.", "#..", "#.#"}}, {'$', {".#.", "###", "#..", "###", "..#", "###", ".#."}}, {'>', {"#..", ".#.", "..#", ".#.", "#.."}}, {'_', {"...", "...", "...", "...", "###"}},
      {'+', {"...", ".#.", "###", ".#.", "..."}}, {'-', {"...", "...", "###", "...", "..."}}, {'*', {"...", "#.#", ".#.", "#.#", "..."}}, {'.', {".", ".", ".", ".", "#"}},
      {',', {"..", "..", "..", ".#", "#."}}, {'/', {"..#", "..#", ".#.", "#..", "#.."}}, {'=', {"...", "###", "...", "###", "..."}}, {'\'', {"#", "#", ".", ".", "."}}};
  return F;
}

// ---- le forme --------------------------------------------------------------------------------------------------------
// Una sagoma in notazione prefissa: "+ A B" unione, "* A B" intersezione, "! A" il contrario, e le forme semplici
//   e x y rx ry | r x y w h raggio | p n x y ... | l x0 y0 x1 y1 w | a x y r da a w | s n w x y ... (spezzata)
struct Sagoma {
  struct Nodo { char che; std::vector<float> v; };
  std::vector<Nodo> n;
};
struct Riga {
  enum class Che : std::uint8_t { forma, taglia, velo, punto, scritta, alone, immagine, stacca } che = Che::forma;
  Sagoma s;
  std::string mat, testo;
  float b = 2, t = 0, k = 1, x = 0, y = 0, w = 1, h = 1;
  bool c = true, piatto = false;
};
struct Oggetto : std::vector<Riga> { using std::vector<Riga>::vector; std::string colore; };      // colore: quello di "$" se la scena non ne dice un altro

void leggi_sagoma(std::istringstream& i, Sagoma& s, int fondo = 0) {
  if (fondo > 60) throw std::runtime_error("sagoma troppo annidata");
  std::string t;
  if (!(i >> t) || t.size() != 1) throw std::runtime_error("manca una sagoma: e, r, p, l, a, s, +, * oppure !");
  Sagoma::Nodo n{t[0], {}};
  size_t quanti = 0;
  const auto numero = [&] { double v; if (!(i >> v) || !(std::fabs(v) < 1e4)) throw std::runtime_error(std::string("a \"") + n.che + "\" manca un numero"); n.v.push_back(static_cast<float>(v)); };
  switch (n.che) {
    case '+': case '*': s.n.push_back(n); leggi_sagoma(i, s, fondo + 1); leggi_sagoma(i, s, fondo + 1); return;
    case '!': s.n.push_back(n); leggi_sagoma(i, s, fondo + 1); return;
    case 'e': quanti = 4; break;
    case 'r': case 'l': quanti = 5; break;
    case 'a': quanti = 6; break;
    case 'p': numero(); if (n.v[0] < 3 || n.v[0] > 64) throw std::runtime_error("un poligono ha da 3 a 64 punti"); quanti = 1 + 2 * static_cast<size_t>(n.v[0]); break;
    case 's': numero(); if (n.v[0] < 2 || n.v[0] > 64) throw std::runtime_error("una spezzata ha da 2 a 64 punti"); quanti = 2 + 2 * static_cast<size_t>(n.v[0]); break;
    default: throw std::runtime_error("sagoma non capita: " + t);
  }
  while (n.v.size() < quanti) numero();
  s.n.push_back(std::move(n));
}

bool materiale_buono(const std::string& m) { return m == "$" || esadecimale(m) || materie().count(m); }

Riga leggi_riga(const std::string& tutta) {
  const size_t due = tutta.find(" : ");
  const std::string prima = tutta.substr(0, due), dopo = due == std::string::npos ? "" : tutta.substr(due + 3);
  std::istringstream i(prima), j(dopo);
  Riga q;
  std::string parola;
  const auto passo = i.tellg();
  i >> parola;
  const auto numeri = [&](std::initializer_list<float*> v) { for (float* x : v) { double d; if (!(i >> d) || !(std::fabs(d) < 1e4)) throw std::runtime_error("a \"" + parola + "\" manca un numero"); *x = static_cast<float>(d); } };
  if (parola == "taglia") { q.che = Riga::Che::taglia; leggi_sagoma(i, q.s); return q; }
  if (parola == "stacca") { q.che = Riga::Che::stacca; return q; }
  if (parola == "velo") { q.che = Riga::Che::velo; q.k = 0.5f; leggi_sagoma(i, q.s); }
  else if (parola == "punto") { q.che = Riga::Che::punto; numeri({&q.x, &q.y, &q.w, &q.h}); }
  else if (parola == "scritta") { q.che = Riga::Che::scritta; numeri({&q.x, &q.y, &q.k}); std::getline(i >> std::ws, q.testo); while (!q.testo.empty() && q.testo.back() == ' ') q.testo.pop_back(); if (q.testo.empty() || q.testo.size() > 12) throw std::runtime_error("scritta: da 1 a 12 segni"); q.c = false; }
  else if (parola == "alone") { q.che = Riga::Che::alone; numeri({&q.x, &q.y, &q.w, &q.h, &q.k}); }
  else if (parola == "immagine") { q.che = Riga::Che::immagine; numeri({&q.x, &q.y, &q.k}); i >> q.testo; if (q.testo.empty() || q.testo.find("..") != std::string::npos) throw std::runtime_error("immagine: manca il nome del file"); return q; }
  else {
    i.clear(); i.seekg(passo);
    leggi_sagoma(i, q.s);
    const auto& n = q.s.n.front();                 // quanto è spesso: di solito lo dice la forma
    q.b = n.che == 'e' ? std::max(n.v[2], n.v[3]) : n.che == 'r' ? 1.4f : n.che == 'l' ? n.v[4] / 2 : n.che == 'a' ? n.v[5] / 2 : n.che == 's' ? n.v[1] / 2 : 2.0f;
  }
  if (std::string resto; i >> resto) throw std::runtime_error("\"" + resto.substr(0, 20) + "\" è di troppo");
  if (!(j >> q.mat)) throw std::runtime_error("manca il materiale, dopo \" : \"");
  if (!materiale_buono(q.mat)) throw std::runtime_error("materiale non capito: " + q.mat.substr(0, 24));
  while (j >> parola) {
    char* fine = nullptr;
    const float v = std::strtof(parola.c_str() + 1, &fine);
    const bool bene = parola.size() > 1 && !*fine && std::fabs(v) < 1e3f;
    if (parola == "netto") q.c = false;
    else if (parola == "contorno") q.c = true;
    else if (parola == "piatto") q.piatto = true;
    else if (parola[0] == 'b' && bene) q.b = v;
    else if (parola[0] == 't' && bene) q.t = v;
    else if (parola[0] == 'k' && bene) q.k = v;
    else throw std::runtime_error("parola non capita: " + parola.substr(0, 24));
  }
  return q;
}

using Libreria = std::map<std::string, Oggetto>;
bool nome_oggetto(const std::string& s) {
  if (s.empty() || s.size() > 40) return false;
  const size_t v = s.find(':');                     // dopo i due punti c'è la variante, che può essere anche una scritta: "tabellone:0:59"
  for (size_t i = 0; i < s.size(); ++i) {
    const char c = s[i];
    if (i > v ? c <= ' ' || c > '~' || c == ';' || c == '|' : !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == ':' || c == '-')) return false;
  }
  return v != 0;
}
void leggi_oggetti(const std::string& file, Libreria& l) {
  std::ifstream f(file);
  if (!f) throw std::runtime_error(file + ": non si apre");
  std::string riga;
  Oggetto* o = nullptr;
  for (int n = 1; std::getline(f, riga); ++n) {
    try {
      if (n > 40000 || riga.size() > 2000) throw std::runtime_error("troppo lungo");
      while (!riga.empty() && (riga.back() == '\r' || riga.back() == ' ')) riga.pop_back();
      const size_t i = riga.find_first_not_of(' ');
      if (i == std::string::npos || (riga[i] == '#')) continue;
      riga.erase(0, i);
      if (riga.rfind("oggetto ", 0) == 0) {
        std::string nome = riga.substr(8), base;     // "oggetto casco = rosso": il colore che ha se non se ne chiede un altro
        if (const size_t u = nome.find(" = "); u != std::string::npos) { base = nome.substr(u + 3); nome.erase(u); }
        if (!nome_oggetto(nome)) throw std::runtime_error("un oggetto si chiama con lettere, cifre e trattini bassi");
        o = &l[nome]; o->clear(); o->colore = base;
      } else if (!o) throw std::runtime_error("prima serve \"oggetto NOME\"");
      else if (o->size() > 400) throw std::runtime_error("un oggetto ha al massimo 400 forme");
      else o->push_back(leggi_riga(riga));
    } catch (const std::runtime_error& e) { throw std::runtime_error(file + ":" + std::to_string(n) + ": " + e.what()); }
  }
}

// ---- il foglio -------------------------------------------------------------------------------------------------------
using Maschera = std::vector<std::uint8_t>;

struct Foglio {                                    // l'icona che si sta disegnando
  int n; float s;                                  // lato in pixel; pixel per unità
  std::vector<Rgb> px;
  Maschera a;
  explicit Foglio(int lato) : n(lato), s(static_cast<float>(lato) / 48), px(static_cast<size_t>(lato * lato)), a(static_cast<size_t>(lato * lato), 0) {}
  size_t quanti() const { return px.size(); }
};
float bayer(int x, int y) { static constexpr int B[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}; return static_cast<float>(B[(y & 3) * 4 + (x & 3)]) / 16; }

// distanza da ciò che è fuori, esatta: due passate di parabole
std::vector<float> distanza(const Maschera& m, int n) {
  constexpr float LONTANO = 1e8f;
  const int L = n + 4;
  std::vector<float> d(static_cast<size_t>(L * L), 0);
  for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) if (m[static_cast<size_t>(y * n + x)]) d[static_cast<size_t>((y + 2) * L + x + 2)] = LONTANO;
  std::vector<float> f(static_cast<size_t>(L)), z(static_cast<size_t>(L) + 1);
  std::vector<int> v(static_cast<size_t>(L));
  const auto passata = [&](size_t inizio, size_t salto) {
    for (int q = 0; q < L; ++q) f[static_cast<size_t>(q)] = d[inizio + static_cast<size_t>(q) * salto];
    int k = 0; v[0] = 0; z[0] = -1e20f; z[1] = 1e20f;
    for (int q = 1; q < L; ++q) {
      float s;
      while (true) {
        const int p = v[static_cast<size_t>(k)];
        s = ((f[static_cast<size_t>(q)] + static_cast<float>(q * q)) - (f[static_cast<size_t>(p)] + static_cast<float>(p * p))) / static_cast<float>(2 * q - 2 * p);
        if (s > z[static_cast<size_t>(k)] || k == 0) break;
        --k;
      }
      if (s <= z[static_cast<size_t>(k)]) k = -1;
      ++k; v[static_cast<size_t>(k)] = q; z[static_cast<size_t>(k)] = k == 0 ? -1e20f : s; z[static_cast<size_t>(k) + 1] = 1e20f;
    }
    k = 0;
    for (int q = 0; q < L; ++q) {
      while (z[static_cast<size_t>(k) + 1] < static_cast<float>(q)) ++k;
      const int p = v[static_cast<size_t>(k)];
      d[inizio + static_cast<size_t>(q) * salto] = static_cast<float>((q - p) * (q - p)) + f[static_cast<size_t>(p)];
    }
  };
  for (int x = 0; x < L; ++x) passata(static_cast<size_t>(x), static_cast<size_t>(L));
  for (int y = 0; y < L; ++y) passata(static_cast<size_t>(y * L), 1);
  for (auto& q : d) q = std::sqrt(q);
  return d;                                        // con due pixel di margine per parte
}
void sfoca(std::vector<float>& h, int L, float sigma) {
  const int r = std::max(1, static_cast<int>(sigma * 4 + 0.5f));
  std::vector<float> k(static_cast<size_t>(r) + 1);
  float tot = 0;
  for (int i = 0; i <= r; ++i) { k[static_cast<size_t>(i)] = std::exp(-0.5f * static_cast<float>(i * i) / (sigma * sigma)); tot += k[static_cast<size_t>(i)] * (i ? 2 : 1); }
  std::vector<float> t(h.size());
  for (int giro = 0; giro < 2; ++giro) {
    for (int y = 0; y < L; ++y) for (int x = 0; x < L; ++x) {
      float s = 0;
      for (int i = -r; i <= r; ++i) { const int u = std::clamp(x + i, 0, L - 1); s += h[static_cast<size_t>(y * L + u)] * k[static_cast<size_t>(std::abs(i))]; }
      t[static_cast<size_t>(x * L + y)] = s / tot;                                  // scritta girata: la seconda volta torna dritta
    }
    h.swap(t);
  }
}

class Penna {                                      // un oggetto: scala, rotazione e specchio valgono per tutte le sue forme
 public:
  Penna(Foglio& f, float x, float y, float k, float gradi, bool specchio, const std::string& colore, const nucleo::Strati& dati)
      : f_(f), k_(k * f.s), cx_((static_cast<float>(META) + x) * f.s), cy_((static_cast<float>(META) + y) * f.s), co_(std::cos(gradi * static_cast<float>(PI_) / 180)), si_(std::sin(gradi * static_cast<float>(PI_) / 180)),
        specchio_(specchio), colore_(colore.empty() ? "oro" : colore), dati_(dati), u_(f.quanti()), v_(f.quanti()), c_(f.quanti()), m_(f.quanti(), 0), piatto_(f.quanti(), 0) {
    for (int j = 0; j < f.n; ++j) for (int i = 0; i < f.n; ++i) {
      const float dx = (static_cast<float>(i) + 0.5f - cx_) / k_, dy = (static_cast<float>(j) + 0.5f - cy_) / k_;
      const size_t q = static_cast<size_t>(j * f.n + i);
      u_[q] = (dx * co_ + dy * si_) * (specchio ? -1.0f : 1.0f);
      v_[q] = -dx * si_ + dy * co_;
    }
  }
  void disegna(const Oggetto& o) {
    for (const auto& r : o) switch (r.che) {
      case Riga::Che::forma: metti(sagoma(r.s), r.mat, r.b, r.t, r.c, r.piatto); break;
      case Riga::Che::taglia: { const Maschera q = sagoma(r.s); for (size_t i = 0; i < q.size(); ++i) if (q[i]) m_[i] = 0; break; }
      case Riga::Che::velo: { const Maschera q = sagoma(r.s); const Rgb c = piatta(r.mat); for (size_t i = 0; i < q.size(); ++i) if (q[i] && m_[i]) c_[i] = mescola(c_[i], c, r.k); break; }
      case Riga::Che::punto: punto(r); break;
      case Riga::Che::scritta: scritta(r); break;
      case Riga::Che::alone: alone(r); break;
      case Riga::Che::immagine: immagine(r); break;
      case Riga::Che::stacca: finisci(); std::fill(m_.begin(), m_.end(), std::uint8_t{0}); break;
    }
    finisci();
  }

 private:
  const std::string& mat(const std::string& m) const { return m == "$" ? colore_ : m; }
  Rgb piatta(const std::string& nome) const {
    const std::string& m = mat(nome);
    if (esadecimale(m)) return rgb_di(m);
    const auto i = materie().find(m);
    return i == materie().end() ? Rgb{255, 0, 255} : colori().c[tinta(i->second.r, static_cast<int>((i->second.da + i->second.a) / 2 + 0.5f))];
  }
  std::pair<float, float> dove(float x, float y) const {
    if (specchio_) x = -x;
    return {cx_ + k_ * (x * co_ - y * si_), cy_ + k_ * (x * si_ + y * co_)};
  }
  Maschera sagoma(const Sagoma& s) const { size_t i = 0; return nodo(s, i); }
  Maschera nodo(const Sagoma& s, size_t& i) const {
    const auto& n = s.n[i++];
    const auto& a = n.v;
    Maschera m(f_.quanti(), 0);
    const float minimo = 0.72f / k_, filo = 0.56f / k_;
    const auto tratto = [&](float x0, float y0, float x1, float y1, float w) {
      const float dx = x1 - x0, dy = y1 - y0, l2 = std::max(1e-6f, dx * dx + dy * dy), r = std::max(w / 2, filo);
      for (size_t q = 0; q < m.size(); ++q) {
        const float h = std::clamp(((u_[q] - x0) * dx + (v_[q] - y0) * dy) / l2, 0.0f, 1.0f), px = u_[q] - x0 - h * dx, py = v_[q] - y0 - h * dy;
        if (px * px + py * py <= r * r) m[q] = 1;
      }
    };
    switch (n.che) {
      case '+': { m = nodo(s, i); const Maschera b = nodo(s, i); for (size_t q = 0; q < m.size(); ++q) m[q] |= b[q]; break; }
      case '*': { m = nodo(s, i); const Maschera b = nodo(s, i); for (size_t q = 0; q < m.size(); ++q) m[q] &= b[q]; break; }
      case '!': { m = nodo(s, i); for (auto& q : m) q = !q; break; }
      case 'e': {
        const float rx = std::max(a[2], minimo), ry = std::max(a[3], minimo);
        for (size_t q = 0; q < m.size(); ++q) { const float x = (u_[q] - a[0]) / rx, y = (v_[q] - a[1]) / ry; m[q] = x * x + y * y <= 1; }
        break;
      }
      case 'r': {
        const float w2 = std::max(a[2], 1 / k_) / 2, h2 = std::max(a[3], 1 / k_) / 2, r = a[4];
        for (size_t q = 0; q < m.size(); ++q) {
          const float x = std::fabs(u_[q] - a[0] - a[2] / 2) - (w2 - r), y = std::fabs(v_[q] - a[1] - a[3] / 2) - (h2 - r);
          m[q] = r <= 0 ? x < 0.001f && y < 0.001f : std::hypot(std::max(x, 0.0f), std::max(y, 0.0f)) + std::min(std::max(x, y), 0.0f) <= r;
        }
        break;
      }
      case 'p': {
        const size_t quanti = static_cast<size_t>(a[0]);
        for (size_t j = 0; j < quanti; ++j) {
          const float x0 = a[1 + 2 * j], y0 = a[2 + 2 * j], x1 = a[1 + 2 * ((j + 1) % quanti)], y1 = a[2 + 2 * ((j + 1) % quanti)];
          if (y0 == y1) continue;
          for (size_t q = 0; q < m.size(); ++q) if ((y0 > v_[q]) != (y1 > v_[q]) && u_[q] < (x1 - x0) * (v_[q] - y0) / (y1 - y0) + x0) m[q] ^= 1;
        }
        break;
      }
      case 'l': tratto(a[0], a[1], a[2], a[3], a[4]); break;
      case 's': for (size_t j = 0; j + 1 < static_cast<size_t>(a[0]); ++j) tratto(a[2 + 2 * j], a[3 + 2 * j], a[4 + 2 * j], a[5 + 2 * j], a[1]); break;
      case 'a': {
        const float r = std::max(a[5] / 2, filo);
        const auto giro = [](float x) { x = std::fmod(x, 360.0f); return x < 0 ? x + 360 : x; };
        const float quanto = giro(a[4] - a[3]) == 0 ? 360 : giro(a[4] - a[3]);
        for (size_t q = 0; q < m.size(); ++q) {
          const float x = u_[q] - a[0], y = v_[q] - a[1];
          m[q] = std::fabs(std::hypot(x, y) - a[2]) <= r && giro(std::atan2(y, x) * 180 / static_cast<float>(PI_) - a[3]) <= quanto;
        }
        break;
      }
      default: break;
    }
    return m;
  }
  void metti(const Maschera& q, const std::string& nome, float b, float t, bool c, bool piatto) {
    const int n = f_.n;
    if (std::find(q.begin(), q.end(), std::uint8_t{1}) == q.end()) return;
    if (c)                                         // il segno scuro che stacca una forma da quella sotto
      for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
        const size_t i = static_cast<size_t>(y * n + x);
        if (!q[i] && m_[i] && !piatto_[i] && accanto(q, x, y)) c_[i] = mescola(c_[i], {10, 6, 22}, 0.58f);
      }
    const std::string& m = mat(nome);
    const auto r = materie().find(m);
    if (r == materie().end()) {
      const Rgb k = piatta(m);
      for (size_t i = 0; i < q.size(); ++i) if (q[i]) { c_[i] = k; piatto_[i] = piatto; m_[i] = 1; }
      return;
    }
    // dalla sagoma al tono: il bordo verso la luce sale, quello opposto scende
    std::vector<float> h;
    const int L = n + 4;
    const float s = b * std::max(0.6f * f_.s, k_);
    if (b > 0) {
      const float bb = std::max(1.0f, s);
      h = distanza(q, n);
      for (auto& d : h) { const float u = std::clamp(d / (bb + 0.5f), 0.0f, 1.0f); d = std::sqrt(std::clamp(1 - (1 - u) * (1 - u), 0.0f, 1.0f)) * bb * 0.9f; }
      sfoca(h, L, 0.55f * std::sqrt(f_.s));
    }
    for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
      const size_t i = static_cast<size_t>(y * n + x);
      if (!q[i]) continue;
      float tono_ = 3 + t;
      if (b > 0) {
        const size_t j = static_cast<size_t>((y + 2) * L + x + 2);
        const float gx = (h[j + 1] - h[j - 1]) / 2, gy = (h[j + static_cast<size_t>(L)] - h[j - static_cast<size_t>(L)]) / 2;
        tono_ += ((gx * 0.52f + gy * 0.72f + 0.46f) / std::sqrt(gx * gx + gy * gy + 1) - 0.46f) * 5.2f;
      }
      const float l = r->second.da + std::clamp(tono_, 0.0f, 6.0f) / 6 * (r->second.a - r->second.da);
      c_[i] = colori().c[tinta(r->second.r, static_cast<int>(l + 0.5f))];
      piatto_[i] = 0; m_[i] = 1;
    }
  }
  bool accanto(const Maschera& q, int x, int y) const {
    const int n = f_.n;
    return (x > 0 && q[static_cast<size_t>(y * n + x - 1)]) || (x + 1 < n && q[static_cast<size_t>(y * n + x + 1)]) || (y > 0 && q[static_cast<size_t>((y - 1) * n + x)]) || (y + 1 < n && q[static_cast<size_t>((y + 1) * n + x)]);
  }
  void punto(const Riga& r) {                      // riflessi, occhi, spie: non si rimpiccioliscono mai
    const auto [X, Y] = dove(r.x, r.y);
    const int e = static_cast<int>(f_.s + 0.5f), x0 = static_cast<int>(std::floor(X)), y0 = static_cast<int>(std::floor(Y));
    const Rgb c = piatta(r.mat);
    for (int y = y0; y < y0 + static_cast<int>(r.h) * e; ++y) for (int x = x0; x < x0 + static_cast<int>(r.w) * e; ++x)
      if (x >= 0 && y >= 0 && x < f_.n && y < f_.n) { const size_t i = static_cast<size_t>(y * f_.n + x); c_[i] = c; m_[i] = 1; }
  }
  void scritta(const Riga& r) {
    const int e = std::max(1, static_cast<int>(r.k * k_ + 0.45f));
    std::string s;
    if (r.testo == "$") s = colore_; else s = r.testo;
    int w = -1; size_t alto = 0;
    std::vector<const std::vector<std::string>*> g;
    for (char ch : s) {
      if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 32);
      auto i = lettere().find(ch);
      if (i == lettere().end()) i = lettere().find('?');
      g.push_back(&i->second); w += static_cast<int>(i->second[0].size()) + 1; alto = std::max(alto, i->second.size());
    }
    const auto [X, Y] = dove(r.x, r.y);
    int x0 = static_cast<int>(std::lround(X - static_cast<float>(w * e) / 2));
    const int y0 = static_cast<int>(std::lround(Y - static_cast<float>(alto) * static_cast<float>(e) / 2));
    Maschera q(f_.quanti(), 0);
    for (const auto* l : g) {
      for (size_t j = 0; j < l->size(); ++j) for (size_t i = 0; i < (*l)[j].size(); ++i) if ((*l)[j][i] == '#')
        for (int y = 0; y < e; ++y) for (int x = 0; x < e; ++x) {
          const int px = x0 + static_cast<int>(i) * e + x, py = y0 + static_cast<int>(j) * e + y;
          if (px >= 0 && py >= 0 && px < f_.n && py < f_.n) q[static_cast<size_t>(py * f_.n + px)] = 1;
        }
      x0 += (static_cast<int>((*l)[0].size()) + 1) * e;
    }
    metti(q, r.mat, 0, 0, r.c, true);
  }
  void alone(const Riga& r) {                      // una luce sul fondo, a gradini
    const auto [X, Y] = dove(r.x, r.y);
    const Rgb c = piatta(r.mat);
    for (int y = 0; y < f_.n; ++y) for (int x = 0; x < f_.n; ++x) {
      const float d = std::hypot((static_cast<float>(x) + 0.5f - X) / (r.w * k_), (static_cast<float>(y) + 0.5f - Y) / (r.h * k_));
      const float q = std::floor(std::clamp(1 - d, 0.0f, 1.0f) * r.k * 6 + bayer(x, y) * 0.9f) / 6;
      if (q <= 0) continue;
      const size_t i = static_cast<size_t>(y * f_.n + x);
      f_.px[i] = f_.px[i] + (c + f_.px[i] * -0.25f) * q;
    }
  }
  void immagine(const Riga& r) {                   // un BMP a 256 colori, il primo trasparente: si riduce facendo la media dei suoi pixel
    static std::map<std::string, Immagine> viste;
    std::string nome = r.testo;
    if (const size_t i = nome.find('$'); i != std::string::npos) nome.replace(i, 1, colore_);
    const std::string file = dati_.file(nome + ".bmp");
    auto v = viste.find(file);
    if (v == viste.end()) { Immagine b; try { b = Immagine::bmp(file); } catch (const std::exception&) {} v = viste.emplace(file, std::move(b)).first; }
    const Immagine& b = v->second;
    if (b.w <= 0) return;
    const bool pieno = nome.rfind("piloti/", 0) == 0;                                 // un ritratto non ha sfondo trasparente: si ritaglia tondo
    const float passo = 1 / (k_ * r.k);            // pixel dell'immagine per pixel dell'icona
    for (size_t i = 0; i < m_.size(); ++i) {
      const float x = (u_[i] - r.x) / r.k + static_cast<float>(b.w) / 2, y = (v_[i] - r.y) / r.k + static_cast<float>(b.h) / 2;
      const float h = std::max(passo / 2, 0.5f);
      Rgb s; float quanti = 0, tutti = 0;
      for (int py = static_cast<int>(std::floor(y - h + 0.5f)); py < static_cast<int>(std::floor(y + h + 0.5f)); ++py) for (int px = static_cast<int>(std::floor(x - h + 0.5f)); px < static_cast<int>(std::floor(x + h + 0.5f)); ++px) {
        ++tutti;
        if (px < 0 || py < 0 || px >= b.w || py >= b.h) continue;
        const auto k = b.p[static_cast<size_t>(py * b.w + px)];
        if (!pieno && k == 0) continue;
        const auto w = b.rgb[k];
        s = s + Rgb{static_cast<float>(w >> 16 & 255), static_cast<float>(w >> 8 & 255), static_cast<float>(w & 255)}; ++quanti;
      }
      if (tutti <= 0 || quanti < tutti * 0.5f) continue;
      c_[i] = s * (1 / quanti); m_[i] = 1; piatto_[i] = 0;
    }
  }
  void finisci() {
    const int n = f_.n, e = static_cast<int>(f_.s + 0.5f);
    for (int y = n - 1; y >= 0; --y) for (int x = n - 1; x >= 0; --x) {                 // l'ombra che cade sul fondo
      const size_t i = static_cast<size_t>(y * n + x);
      if (!m_[i] && x >= e && y >= 2 * e && m_[static_cast<size_t>((y - 2 * e) * n + x - e)]) f_.px[i] = f_.px[i] * 0.5f;
    }
    for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
      const size_t i = static_cast<size_t>(y * n + x);
      if (m_[i]) { f_.px[i] = c_[i]; f_.a[i] = 1; continue; }
      if (!accanto(m_, x, y)) continue;            // il contorno prende un po' del colore vicino: non è mai nero e basta
      Rgb s; float q = 0;
      const auto somma = [&](int a, int b) { if (a >= 0 && b >= 0 && a < n && b < n && m_[static_cast<size_t>(b * n + a)]) { s = s + c_[static_cast<size_t>(b * n + a)]; ++q; } };
      somma(x - 1, y); somma(x + 1, y); somma(x, y - 1); somma(x, y + 1);
      f_.px[i] = s * (0.16f / q) + Rgb{8, 6, 18}; f_.a[i] = 1;
    }
  }

  Foglio& f_;
  float k_, cx_, cy_, co_, si_;
  bool specchio_;
  std::string colore_;
  const nucleo::Strati& dati_;
  std::vector<float> u_, v_;
  std::vector<Rgb> c_;
  Maschera m_, piatto_;
};

// ---- il medaglione ---------------------------------------------------------------------------------------------------
constexpr const char* FORME[] = {"tondo", "ottagono", "scudo", "esagono", "quadrato", "dentato", "cartello", "targa", "coccarda", "goccia"};
constexpr const char* TRAME[] = {"raggi", "griglia", "righe", "rombi", "diagonali", "maglie", "punti", "onde", "stelle", "pioggia"};

bool dentro_poligono(const std::vector<std::pair<float, float>>& p, float x, float y) {
  for (size_t i = 0; i < p.size(); ++i) { const auto& a = p[i]; const auto& b = p[(i + 1) % p.size()]; if ((b.first - a.first) * (y - a.second) - (b.second - a.second) * (x - a.first) < 0) return false; }
  return true;
}
bool regolare(int n, float r, float rot, float x, float y) {
  std::vector<std::pair<float, float>> p;
  for (int i = 0; i < n; ++i) { const float a = rot + static_cast<float>(i) * 2 * static_cast<float>(PI_) / static_cast<float>(n); p.emplace_back(r * std::cos(a), r * std::sin(a)); }
  return dentro_poligono(p, x, y);
}
bool nella_forma(const std::string& f, float x, float y) {      // x e y in unità, dal centro
  const float r = std::hypot(x, y), a = std::atan2(y, x), ax = std::fabs(x), ay = std::fabs(y);
  const auto tondeggia = [&](float w, float h, float t) { return ax <= w && ay <= h && !(ax > w - t && ay > h - t && std::hypot(ax - w + t, ay - h + t) > t); };
  if (f == "ottagono") return regolare(8, 23.4f, static_cast<float>(PI_) / 8, x, y);
  if (f == "scudo") return dentro_poligono({{-21, -20}, {21, -20}, {21.5f, 3}, {15, 14.5f}, {0, 23}, {-15, 14.5f}, {-21.5f, 3}}, x, y);
  if (f == "esagono") return regolare(6, 23.4f, static_cast<float>(PI_) / 6, x, y);
  if (f == "quadrato") return tondeggia(21, 21, 5);
  if (f == "dentato") { const float d = std::cos(a * 12); return r <= (d > 0.15f ? 22.6f : 19.8f); }
  if (f == "cartello") return ax + ay <= 28.6f && ax <= 22.4f && ay <= 22.4f;                 // il rombo dei cartelli americani
  if (f == "targa") return tondeggia(22.4f, 19.4f, 4);
  if (f == "goccia") { if (y > -9) return std::hypot(x, y - 1.6f) <= 21.4f; const float k = (y + 23.6f) / 14.6f; return k >= 0 && ax <= 18.6f * std::pow(k, 0.62f); }
  if (f == "coccarda") return r <= 20.6f + 1.8f * std::fabs(std::cos(a * 8));
  return r <= 22.2f;
}
bool nella_trama(const std::string& t, float x, float y) {
  const float r = std::hypot(x, y), a = std::atan2(y, x);
  const int i = static_cast<int>(std::floor(x + 24)), j = static_cast<int>(std::floor(y + 24));
  if (t == "griglia") return i % 6 == 0 || j % 6 == 0;
  if (t == "righe") return j % 4 == 0;
  if (t == "rombi") return (i + j) % 8 == 0 || (i - j + 48) % 8 == 0;
  if (t == "diagonali") return (i + j) % 8 < 3;
  if (t == "maglie") return (i + (j / 5) % 2 * 4) % 8 == 0 || j % 5 == 0;
  if (t == "punti") return i % 5 < 2 && j % 5 < 2 && (i / 5 + j / 5) % 2 == 0;
  if (t == "onde") return static_cast<int>(r / 3) % 2 == 0;
  if (t == "pioggia") return (i * 2 + j) % 14 < 2 && (j + i / 7 * 5) % 11 < 6;
  if (t == "stelle") return (i * 31 + j * 57) % 47 == 0 || (i * 13 + j * 29) % 83 == 0;
  return static_cast<int>(std::floor((a + PI_) / (2 * PI_) * 24)) % 2 == 0;
}

struct Metallo { Rampa r; float da, a; };
constexpr Metallo METALLI[4] = {{ARANCIO, 1, 9}, {GRIGIO, 4, 15}, {ARANCIO, 4, 15}, {VETRO, 5, 15}};
constexpr const char* NOMI_METALLI[4] = {"rame", "argento", "oro", "platino"};

struct Cornice { Maschera s, a; std::vector<Rgb> px; };

Cornice cornice(const Medaglia& md, const Foglio& f) {
  const int n = f.n, L = n + 4, g = std::clamp(md.grado, 0, 3);
  Cornice c{Maschera(f.quanti(), 0), Maschera(f.quanti(), 0), std::vector<Rgb>(f.quanti())};
  for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x)
    c.s[static_cast<size_t>(y * n + x)] = nella_forma(md.forma, (static_cast<float>(x) + 0.5f) / f.s - 24, (static_cast<float>(y) + 0.5f) / f.s - 24);
  const auto d = distanza(c.s, n);
  auto lis = d;
  sfoca(lis, L, f.s);
  constexpr float LARGA[4] = {3.2f, 3.8f, 4.4f, 4.4f};
  const float larga = LARGA[g] * f.s;
  const Metallo& m = METALLI[g];
  const auto tono_ = [&](float v) { return colori().c[tinta(m.r, static_cast<int>(m.da + std::clamp(v, 0.0f, 6.0f) / 6 * (m.a - m.da) + 0.5f))]; };
  const Rgb smalto = colori().c[tinta(md.smalto, g == 3 ? 9 : 6)];
  for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
    const size_t i = static_cast<size_t>(y * n + x), j = static_cast<size_t>((y + 2) * L + x + 2);
    if (!c.s[i] || d[j] > larga) continue;
    c.a[i] = 1;
    const float gx = (lis[j + 1] - lis[j - 1]) / 2, gy = (lis[j + static_cast<size_t>(L)] - lis[j - static_cast<size_t>(L)]) / 2;
    const float luce = (gx * 0.55f + gy * 0.83f) / (std::hypot(gx, gy) + 1e-6f);      // il bordo che guarda in alto a sinistra è in luce
    const float q = d[j] / f.s;
    float v = 3 + luce * 2.1f;
    if (q <= 1.05f) v += 0.8f;
    if (q > LARGA[g] - 1) v = 3 - luce * 2.4f;       // il gradino interno guarda dall'altra parte
    if (g >= 1 && q > 1.9f && q <= 2.8f) {
      if (g >= 2) { c.px[i] = smalto * (0.8f + 0.5f * std::clamp(luce, -0.4f, 1.0f)); continue; }
      v -= 1.7f;
    }
    c.px[i] = tono_(v);
  }
  return c;
}

std::pair<float, float> bordo(const std::string& forma, float gradi) {      // il punto della cornice in quella direzione
  const float a = gradi * static_cast<float>(PI_) / 180;
  for (float r = 30; r > 4; r -= 0.25f) if (nella_forma(forma, r * std::cos(a), r * std::sin(a)) && std::fabs(r * std::cos(a)) < 23.5f && std::fabs(r * std::sin(a)) < 23.5f) return {(r - 2) * std::cos(a), (r - 2) * std::sin(a)};
  return {0, 0};
}
const char* gemma(Rampa smalto) { switch (smalto) { case ROSSO: return "ghiaccio"; case BLU: return "rosso"; case VERDE: return "magenta"; case ROSA: return "lime"; case LEGNO: return "verde"; case VETRO: return "arancio"; case CEMENTO: return "blu"; case ARANCIO: return "blu"; default: return "rosso"; } }

Riga forma(const std::string& s) { return leggi_riga(s); }
std::string num(float v) { char b[24]; std::snprintf(b, sizeof b, "%.3f", static_cast<double>(v)); return b; }

}  // namespace

bool Medaglia::forma_nota(const std::string& s) { for (const char* f : FORME) if (s == f) return true; return false; }
bool Medaglia::trama_nota(const std::string& s) { for (const char* f : TRAME) if (s == f) return true; return false; }
int Medaglia::rampa(const std::string& nome) { for (size_t i = 0; i < 9; ++i) if (nome == NOMI_FISSE[i]) return FISSE[i]; return -1; }

struct Icone::Dati {
  nucleo::Strati strati;
  Libreria oggetti;
  std::map<std::string, Disegno> fatte;
  struct Posa { const Oggetto* o; std::string colore; float x = 0, y = 0, k = 1, gradi = 0; bool specchio = false; };
  std::vector<Posa> leggi(const std::string& scena) const;     // std::runtime_error
};

std::vector<Icone::Dati::Posa> Icone::Dati::leggi(const std::string& scena) const {
  std::vector<Posa> r;
  std::istringstream pezzi(scena);
  std::string uno;
  while (std::getline(pezzi, uno, ';')) {
    std::istringstream i(uno);
    std::string nome, t;
    if (!(i >> nome)) continue;
    Posa p{};
    // "nome:variante" se c'è un oggetto che si chiama così; altrimenti ciò che segue i due punti è il colore, o la scritta
    auto o = oggetti.find(nome);
    if (o == oggetti.end()) { if (const size_t c = nome.find(':'); c != std::string::npos) { p.colore = nome.substr(c + 1); o = oggetti.find(nome.substr(0, c)); } }
    if (o == oggetti.end()) throw std::runtime_error("non c'è nessun oggetto \"" + nome.substr(0, 40) + "\"");
    p.o = &o->second;
    if (p.colore.empty()) p.colore = p.o->colore;
    int posti = 0;
    while (i >> t) {
      if (t == "~") { p.specchio = true; continue; }
      const char* c = t.c_str() + (t[0] == '*' || t[0] == '@' ? 1 : 0);
      char* fine = nullptr;
      const float v = std::strtof(c, &fine);
      if (fine == c || *fine || !(std::fabs(v) < 1000)) throw std::runtime_error("\"" + t.substr(0, 20) + "\" non è un numero");
      if (t[0] == '*') { if (v < 0.05f || v > 8) throw std::runtime_error("la grandezza va da 0.05 a 8"); p.k = v; }
      else if (t[0] == '@') p.gradi = v;
      else if (posti == 0) { p.x = v; ++posti; }
      else if (posti == 1) { p.y = v; ++posti; }
      else throw std::runtime_error("di troppo: " + t.substr(0, 20));
    }
    if (posti == 1) throw std::runtime_error("a \"" + nome.substr(0, 40) + "\" manca un numero: il posto si dice con due");
    r.push_back(std::move(p));
    if (r.size() > 16) throw std::runtime_error("una scena ha al massimo 16 oggetti");
  }
  if (r.empty()) throw std::runtime_error("la scena è vuota");
  return r;
}

Icone::Icone(const nucleo::Strati& dati) : d_(std::make_unique<Dati>()) {
  d_->strati = dati;
  for (const auto& s : dati.tutti()) {             // ogni strato aggiunge i suoi: una mod può rifare un oggetto del gioco
    std::vector<std::string> f;
    std::error_code e;
    for (std::filesystem::directory_iterator i(s.cartella + "/icone", e), fine; !e && i != fine; i.increment(e)) if (i->path().extension() == ".txt") f.push_back(i->path().string());
    std::sort(f.begin(), f.end());
    for (const auto& q : f) leggi_oggetti(q, d_->oggetti);
  }
}
Icone::~Icone() = default;
Icone::Icone(Icone&&) noexcept = default;
Icone& Icone::operator=(Icone&&) noexcept = default;
void Icone::prova(const std::string& file) { Libreria l; leggi_oggetti(file, l); if (l.empty()) throw std::runtime_error(file + ": non c'è nessun oggetto"); }

std::vector<std::string> Icone::oggetti() const { std::vector<std::string> v; for (const auto& [k, o] : d_->oggetti) v.push_back(k); return v; }
std::string Icone::difetto(const std::string& scena) const { try { d_->leggi(scena[0] == '^' ? scena.substr(1) : scena); return ""; } catch (const std::exception& e) { return e.what(); } }

namespace { std::string chiave(const std::string& scena, const Medaglia& m, int lato) { return scena + "|" + m.forma + "|" + m.trama + "|" + std::to_string(m.smalto) + "|" + std::to_string(m.grado) + "|" + std::to_string(lato); } }
bool Icone::pronta(const std::string& scena, const Medaglia& m, int lato) const { return d_->fatte.count(chiave(scena, m, lato)) > 0; }

const Icone::Disegno& Icone::icona(const std::string& scena, const Medaglia& md, int lato) {
  const std::string k = chiave(scena, md, lato);
  if (const auto i = d_->fatte.find(k); i != d_->fatte.end()) return i->second;
  Foglio f(lato == 96 ? 96 : 48);
  const int n = f.n, g = std::clamp(md.grado, 0, 3);
  const Cornice c = cornice(md, f);
  const auto in = [&](int x, int y) { return x >= 0 && y >= 0 && x < n && y < n ? static_cast<size_t>(y * n + x) : size_t{0}; };
  // il fondo: smalto con la luce dietro l'oggetto, a gradini, che si spegne verso il bordo
  constexpr float FORZA[4] = {0.80f, 0.95f, 1.06f, 1.18f};
  const Rgb chiaro = colori().c[tinta(md.smalto, md.smalto == GRIGIO || md.smalto == CEMENTO ? 6 : 7)], scuro = colori().c[tinta(md.smalto, 1)];
  for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
    const size_t i = in(x, y);
    if (!c.s[i]) continue;
    const float u = (static_cast<float>(x) + 0.5f) / f.s - 24, v = (static_cast<float>(y) + 0.5f) / f.s - 24;
    const float q = std::clamp(std::floor(std::clamp(std::hypot(u + 2, v + 4) / 24, 0.0f, 1.0f) * 7 + bayer(x, y) * 0.95f) / 7, 0.0f, 1.0f);
    Rgb p = mescola(chiaro, scuro, q) * FORZA[g];
    if (nella_trama(md.trama, u, v)) p = p * 1.16f + Rgb{7, 7, 11};
    if (g >= 2) {                                  // oro e platino: i raggi dietro la scena
      const int raggi = g == 2 ? 12 : 16;
      if (static_cast<int>(std::floor((std::atan2(v + 1, u) + PI_ + 0.13) / (2 * PI_) * raggi * 2)) % 2 == 0) {
        const float r = std::floor(std::clamp(1 - std::hypot(u, v) / 22, 0.0f, 1.0f) * (g == 2 ? 0.42f : 0.5f) * 6 + bayer(x, y) * 0.9f) / 6;
        p = mescola(p, g == 2 ? Rgb{255, 214, 106} : Rgb{190, 240, 250}, r);
      }
    }
    f.px[i] = p; f.a[i] = 1;
  }
  // la cornice, con l'ombra che butta dentro
  const int e = static_cast<int>(f.s + 0.5f);
  for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
    const size_t i = in(x, y);
    if (!c.s[i] || c.a[i]) continue;
    if ((x >= 1 && c.a[in(x - 1, y)]) || (y >= 1 && c.a[in(x, y - 1)])) f.px[i] = f.px[i] * 0.55f;
    else if (x >= 2 * e && y >= 2 * e && c.a[in(x - 2 * e, y - 2 * e)]) f.px[i] = f.px[i] * 0.74f;
  }
  for (size_t i = 0; i < c.a.size(); ++i) if (c.a[i]) f.px[i] = c.px[i];
  const auto metti = [&](float x, float y, const Oggetto& o, const std::string& col = "") { Penna(f, x, y, 1, 0, false, col, d_->strati).disegna(o); };
  const auto borchia = [&](float gradi, float r, bool con_gemma) {
    const auto [x, y] = bordo(md.forma, gradi);
    Oggetto o{forma("e 0 0 " + num(r) + " " + num(r) + " : " + NOMI_METALLI[g] + " b2")};
    if (con_gemma) { o.push_back(forma("e 0 0 " + num(r - 1.1f) + " " + num(r - 1.1f) + " : " + gemma(md.smalto) + " b1.4")); o.push_back(forma("punto -1 -1 1 1 : #ffffff")); }
    metti(x, y, o);
  };
  if (g == 1) for (const float a : {-90.0f, 0.0f, 90.0f, 180.0f}) borchia(a, 1.9f, false);
  if (g == 2) for (const float a : {0.0f, 90.0f, 180.0f}) borchia(a, 2.3f, true);
  if (g == 3) { for (const float a : {-45.0f, 45.0f, 135.0f, 225.0f}) borchia(a, 1.9f, false); for (const float a : {0.0f, 90.0f, 180.0f}) borchia(a, 2.5f, true); }
  // il contorno di tutto
  { const Maschera m = f.a; for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) { const size_t i = in(x, y); if (!m[i] && ((x > 0 && m[in(x - 1, y)]) || (x + 1 < n && m[in(x + 1, y)]) || (y > 0 && m[in(x, y - 1)]) || (y + 1 < n && m[in(x, y + 1)]))) { f.px[i] = {10, 7, 20}; f.a[i] = 1; } } }
  // la scena: con "^" davanti resta dentro la cornice, come vista da una finestra; altrimenti può sporgere
  const bool finestra = !scena.empty() && scena[0] == '^';
  try {
    const auto pose = d_->leggi(finestra ? scena.substr(1) : scena);
    const auto prima = f.px;
    for (const auto& p : pose) Penna(f, p.x, p.y, p.k, p.gradi, p.specchio, p.colore, d_->strati).disegna(*p.o);
    if (finestra) for (size_t i = 0; i < c.s.size(); ++i) if (!c.s[i] || c.a[i]) f.px[i] = prima[i];
    if (finestra) for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) { const float u = (static_cast<float>(x) + 0.5f) / f.s - 24, v = (static_cast<float>(y) + 0.5f) / f.s - 24; if (!nella_forma(md.forma, u * 0.955f, v * 0.955f)) f.a[in(x, y)] = c.s[in(x, y)] || (prima[in(x, y)].b > 0); }
  } catch (const std::exception&) { metti(0, 0, {forma("scritta 0 0 4 ? : #f8f8f0")}); }
  // in cima, sopra la scena: una punta d'oro, o la corona di platino con la gemma
  if (g >= 2) {
    const auto [x, y] = bordo(md.forma, -90);
    const std::string gm = gemma(md.smalto);
    if (g == 2) metti(x, y, {forma("p 5 -5 2 -3.4 -1.6 0 -3 3.4 -1.6 5 2 : oro b1.6"), forma("e 0 0 1.7 1.7 : " + gm + " b1.4")});
    else metti(x, y, {forma("p 7 -7 2.4 -6.4 -2 -3 -0.4 0 -3.6 3 -0.4 6.4 -2 7 2.4 : platino b1.6"), forma("e 0 0.4 2 2 : " + gm + " b1.6"), forma("punto -1 -0.6 1 1 : #ffffff")});
    // il riflesso che scivola sul metallo
    struct Luccica { int x, y, r; };
    const std::vector<Luccica> v = g == 2 ? std::vector<Luccica>{{7, 9, 1}, {40, 38, 1}} : std::vector<Luccica>{{6, 8, 2}, {41, 12, 1}, {39, 39, 2}, {9, 40, 1}};
    for (const auto& q : v) for (int i = -q.r * e; i <= q.r * e; ++i) for (const auto& [px, py] : {std::pair{q.x * e + i, q.y * e}, std::pair{q.x * e, q.y * e + i}})
      if (px >= 0 && py >= 0 && px < n && py < n && f.a[in(px, py)]) f.px[in(px, py)] = mescola(f.px[in(px, py)], {255, 255, 255}, 1 - static_cast<float>(std::abs(i)) / (static_cast<float>(q.r * e) + 0.8f));
  }
  Disegno r{n, std::vector<std::uint8_t>(f.quanti(), VUOTO)};
  for (size_t i = 0; i < r.p.size(); ++i) if (f.a[i]) r.p[i] = colori().indice(f.px[i]);
  if (d_->fatte.size() > 1500) d_->fatte.clear();
  return d_->fatte.emplace(k, std::move(r)).first->second;
}

void Icone::disegna(Tela& t, int x, int y, const Disegno& d, double quanto) {
  static const std::array<std::uint8_t, 256> SPENTA = [] {      // ciò che non si è ancora ottenuto: in grigio, e più buio
    std::array<std::uint8_t, 256> s{};
    for (size_t i = 0; i < 256; ++i) { const Rgb c = colori().c[i]; s[i] = tinta(GRIGIO, static_cast<int>(1 + (c.r * 0.3f + c.g * 0.59f + c.b * 0.11f) / 255 * 7.5f)); }
    return s;
  }();
  const int grigie = static_cast<int>((1 - std::clamp(quanto, 0.0, 1.0)) * d.lato + 0.5);
  for (int j = 0; j < d.lato; ++j) for (int i = 0; i < d.lato; ++i) {
    const auto c = d.p[static_cast<size_t>(j * d.lato + i)];
    if (c != VUOTO) t.pixel(x + i, y + j, j < grigie ? SPENTA[c] : c);
  }
}

}  // namespace grafica

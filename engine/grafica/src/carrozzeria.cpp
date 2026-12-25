#include "grafica/carrozzeria.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

#include "grafica/corredo.hpp"
#include "grafica/livrea.hpp"
#include "grafica/squadra.hpp"

namespace grafica {

using namespace nucleo;

namespace {

struct Curva {                                     // cubica monotona per punti; due punti alla stessa ascissa fanno uno spigolo
  std::vector<double> x, y, m;
  void prepara() {
    const size_t n = x.size();
    m.assign(n, 0);
    const auto pend = [&](size_t i) { return (y[i + 1] - y[i]) / std::max(1e-9, x[i + 1] - x[i]); };
    for (size_t i = 0; i < n; ++i) {
      const bool sx = i > 0 && x[i] - x[i - 1] > 1e-6, dx = i + 1 < n && x[i + 1] - x[i] > 1e-6;
      if (sx && dx) {
        const double a = pend(i - 1), b = pend(i), ha = x[i] - x[i - 1], hb = x[i + 1] - x[i];
        m[i] = a * b <= 0 ? 0 : 3 * (ha + hb) / ((2 * hb + ha) / a + (hb + 2 * ha) / b);
      } else if (sx) m[i] = pend(i - 1);
      else if (dx) m[i] = pend(i);
    }
  }
  double operator()(double s) const {
    if (x.empty()) return 0;
    if (s <= x.front()) return y.front();
    if (s >= x.back()) return y.back();
    size_t i = static_cast<size_t>(std::upper_bound(x.begin(), x.end(), s) - x.begin()) - 1;
    const double h = x[i + 1] - x[i];
    if (h < 1e-6) return y[i + 1];
    const double t = (s - x[i]) / h, t2 = t * t, t3 = t2 * t;
    return y[i] * (2 * t3 - 3 * t2 + 1) + m[i] * h * (t3 - 2 * t2 + t) + y[i + 1] * (3 * t2 - 2 * t3) + m[i + 1] * h * (t3 - t2);
  }
};

struct P2 { double a, b; };
struct Solo { std::string id; std::vector<int> a; };      // si vede solo se quella scelta del garage è su una di queste posizioni
struct Toppa { std::string col; std::vector<P2> p; double a0, a1, b0, b1; Solo solo; };
struct Riga { std::vector<P2> p; double spessa; std::string col; Solo solo; };
struct Dipinto { std::vector<Toppa> lato, sopra, muso, coda; std::vector<Riga> riga_lato, riga_sopra, riga_muso, riga_coda; };      // ciò che sta sotto vetri, fughe e prese: la livrea
struct Tinte {                                     // i colori di quest'auto
  Livrea prima, seconda{GRIGIO, 13.4f}, terza{GRIGIO, 1.8f}, casco{GRIGIO, 12.0f}, fascia;
  bool gialli = false;                             // i fari
  int vetri = VETRO;                               // nei punti di vetro la rampa dice che vetro è: vedi scena.hpp
  Tinte(Livrea v = {}) : prima(v), fascia(v) {}
};
struct Prisma { std::string col; double x0, x1; std::vector<P2> p; int ala = -1; Solo solo; };      // ala: gira col suo asse, 0 davanti e 1 dietro
struct Sfera { std::string col; double s, y, x, rs, ry, rx, squadro; Solo solo; };      // squadro: 2 tonda, di più verso la scatola coi bordi smussati
struct Disco { std::string col, orlo; double s, y, x, r; Vec3 guarda; double bomba; Solo solo; };      // una lente tonda col suo anello
struct Tubo { std::string col; double s0, s1, y, x, r; Solo solo; };                                  // un cilindro lungo l'auto, aperto dietro: gli scarichi
struct Forma {
  std::map<std::string, Curva> c;
  std::map<std::string, std::vector<double>> n;
  std::map<std::string, std::string> parola;
  std::vector<Toppa> lato, sopra, muso, coda;
  std::vector<Riga> riga_lato, riga_sopra, riga_muso, riga_coda;
  std::vector<Prisma> prismi;
  std::vector<Sfera> sfere;
  std::vector<Disco> dischi;
  std::vector<Tubo> tubi;
  struct Braccio { int asse; double s0, x0, y0, s1, x1, y1, grosso; };       // un tubo della sospensione, dal telaio alla ruota
  std::vector<Braccio> bracci;
};

bool dentro(const Toppa& t, double a, double b) {
  if (a < t.a0 || a > t.a1 || b < t.b0 || b > t.b1) return false;
  bool d = false;
  for (size_t i = 0, j = t.p.size() - 1; i < t.p.size(); j = i++)
    if ((t.p[i].b > b) != (t.p[j].b > b) && a < (t.p[j].a - t.p[i].a) * (b - t.p[i].b) / (t.p[j].b - t.p[i].b) + t.p[i].a) d = !d;
  return d;
}
double distanza(const Riga& r, double a, double b) {
  double m = 1e9;
  for (size_t i = 0; i + 1 < r.p.size(); ++i) {
    const double da = r.p[i + 1].a - r.p[i].a, db = r.p[i + 1].b - r.p[i].b, q = da * da + db * db;
    const double t = q > 0 ? std::clamp(((a - r.p[i].a) * da + (b - r.p[i].b) * db) / q, 0.0, 1.0) : 0;
    m = std::min(m, std::hypot(a - r.p[i].a - da * t, b - r.p[i].b - db * t));
  }
  return m;
}

std::uint16_t colore(const std::string& c, double a, double b, const Tinte& t, double bordo = 1, double alto = 0.5);
bool da_accessorio(const std::string& c);

// Ogni riga si legge tutta o si rifiuta, dicendo quale: chi disegna una forma nuova deve capire al volo dove ha sbagliato.
void leggi_righe(std::istream& f, const std::string& file, int n, Forma& q, bool pezzo = false) {      // pezzo: solo disegno, viene da un corredo
  std::string riga;
  const auto guai = [&](const std::string& m) { return std::runtime_error(file + ":" + std::to_string(n) + ": " + m); };
  const auto numero = [&](const std::string& t, double massimo = 50) {
    char* fine = nullptr;
    const double v = std::strtod(t.c_str(), &fine);
    if (t.empty() || *fine || !std::isfinite(v)) throw guai("atteso un numero, trovato \"" + t.substr(0, 24) + "\"");
    if (std::fabs(v) > massimo) throw guai(t.substr(0, 24) + ": fuori misura, le quote sono in metri");
    return v;
  };
  // parole con soli numeri: quanti ne servono almeno, e quanti al massimo
  static const std::map<std::string, std::pair<size_t, size_t>> NUMERI = {{"sbalzo", {1, 1}}, {"occhi", {2, 3}}, {"gomme", {2, 2}}, {"spigolo", {1, 1}}, {"archi", {2, 2}}, {"targa_coda", {2, 2}}, {"targa_muso", {2, 2}}, {"ruote_scoperte", {1, 1}},
    {"tondo", {1, 2}}, {"muso_tondo", {2, 3}}, {"coda_tondo", {2, 3}}, {"parafanghi", {3, 3}}, {"incavo", {2, 2}}, {"sedili", {1, 1}}};
  while (std::getline(f, riga)) {
    ++n;
    if (riga.size() > 4000 || n > 4000) throw guai("troppo lungo per essere una forma");
    if (const auto c = riga.find('#'); c != std::string::npos) riga.resize(c);
    std::istringstream i(riga);
    std::string k;
    if (!(i >> k)) continue;
    Solo solo;                                     // [alettone=1] prisma ...
    if (k.front() == '[') {
      const auto u = k.find('=');
      if (k.back() != ']' || u == std::string::npos || u < 2) throw guai("fra quadre va una scelta del garage con le posizioni in cui il pezzo si vede, come [alettone=1] o [corpo=0,2]");
      solo.id = k.substr(1, u - 1);
      std::istringstream w(k.substr(u + 1, k.size() - u - 2));
      std::string t;
      while (std::getline(w, t, ',')) solo.a.push_back(static_cast<int>(numero(t, 20)));
      if (solo.a.empty()) throw guai("fra quadre manca la posizione");
      if (!(i >> k)) throw guai("dopo la condizione fra quadre manca la parola");
    }
    static const std::set<std::string> DISEGNO = {"prisma", "sfera", "disco", "scarico", "ala_ant", "ala_post", "lato", "sopra", "muso", "coda", "riga_lato", "riga_sopra", "riga_muso", "riga_coda"};
    if ((!solo.id.empty() || pezzo) && !DISEGNO.count(k)) throw guai(pezzo ? "qui vanno solo parole di disegno, non " + k.substr(0, 24) : "una condizione fra quadre vale solo per le parole di disegno: prisma, sfera, disco, scarico, ali, toppe e righe");
    const auto resto = [&](double massimo = 50) { std::vector<double> v; std::string t; while (i >> t) v.push_back(numero(t, massimo)); return v; };
    const auto parola = [&] { std::string t; if (!(i >> t)) throw guai(k + ": manca il colore"); return t; };
    const auto prova = [&](const std::string& c) { try { colore(c, 0, 0, {}); } catch (const std::exception& e) { throw guai(e.what()); } return c; };
    const auto punti = [&](size_t minimo) {
      const auto v = resto();
      if (v.size() % 2) throw guai(k + ": i punti sono coppie, e un numero resta da solo");
      if (v.size() / 2 < minimo || v.size() > 400) throw guai(k + ": servono almeno " + std::to_string(minimo) + " punti");
      std::vector<P2> p;
      for (size_t a = 0; a < v.size(); a += 2) p.push_back({v[a], v[a + 1]});
      return p;
    };
    if (k == "alto" || k == "cintura" || k == "fianco" || k == "fondo" || k == "largo" || k == "largo_cintura" || k == "largo_tetto" || k == "spalla" || k == "muso_profilo" || k == "coda_profilo") {
      Curva c;
      std::string t;
      while (i >> t) {
        const auto d = t.find(':');
        if (d == std::string::npos) throw guai("atteso ascissa:valore, trovato \"" + t.substr(0, 24) + "\"");
        c.x.push_back(numero(t.substr(0, d))); c.y.push_back(numero(t.substr(d + 1), 4));
        if (c.x.size() > 1 && c.x.back() < c.x[c.x.size() - 2]) throw guai(k + (k == "muso_profilo" || k == "coda_profilo" ? ": le quote devono salire" : ": le ascisse devono andare dal muso alla coda"));
        if (c.y.back() < 0) throw guai(k + ": sotto terra");
      }
      if (c.x.size() < 2 || c.x.size() > 60) throw guai(k + ": servono da 2 a 60 punti");
      c.prepara();
      q.c[k] = c;
    } else if (k == "lato" || k == "sopra" || k == "muso" || k == "coda") {
      Toppa t;
      t.solo = solo; t.col = prova(parola());
      t.p = punti(2);
      if (t.p.size() == 2) { const P2 a = t.p[0], b = t.p[1]; t.p = {{a.a, a.b}, {b.a, a.b}, {b.a, b.b}, {a.a, b.b}}; }       // due punti: rettangolo
      t.a0 = t.b0 = 1e9; t.a1 = t.b1 = -1e9;
      for (const auto& p : t.p) { t.a0 = std::min(t.a0, p.a); t.a1 = std::max(t.a1, p.a); t.b0 = std::min(t.b0, p.b); t.b1 = std::max(t.b1, p.b); }
      auto& v = k == "lato" ? q.lato : k == "sopra" ? q.sopra : k == "muso" ? q.muso : q.coda;
      if (v.size() >= 120) throw guai(k + ": più di 120 toppe");
      v.push_back(t);
    } else if (k == "riga_lato" || k == "riga_sopra" || k == "riga_muso" || k == "riga_coda") {
      Riga r;
      r.solo = solo; r.col = prova(parola());
      std::string t; i >> t; r.spessa = numero(t, 1);
      r.p = punti(2);
      auto& v = k == "riga_lato" ? q.riga_lato : k == "riga_sopra" ? q.riga_sopra : k == "riga_muso" ? q.riga_muso : q.riga_coda;
      if (v.size() >= 120) throw guai(k + ": più di 120 righe");
      v.push_back(r);
    } else if (k == "prisma" || k == "ala_ant" || k == "ala_post") {
      Prisma p;
      p.solo = solo; p.ala = k == "ala_ant" ? 0 : k == "ala_post" ? 1 : -1;
      p.col = parola();
      if (!da_accessorio(p.col)) throw guai("colore non ammesso per gli accessori: " + p.col);
      std::string a, b; i >> a >> b; p.x0 = numero(a, 4); p.x1 = numero(b, 4);
      p.p = punti(3);
      if (q.prismi.size() >= 200) throw guai("più di 200 prismi");
      q.prismi.push_back(p);
    } else if (k == "braccio") {
      const auto v = resto(12);
      if (v.size() != 8) throw guai("braccio: asse (0 davanti, 1 dietro), poi posto, lato e altezza dell'attacco al telaio e di quello alla ruota, e lo spessore");
      if ((v[0] != 0 && v[0] != 1) || v[2] < 0 || v[5] < v[2] + 0.1 || v[7] < 0.005 || v[7] > 0.2) throw guai("braccio: l'asse è 0 o 1, la ruota sta almeno 10 centimetri più in fuori del telaio, lo spessore va da 5 millimetri a 20 centimetri");
      if (q.bracci.size() >= 24) throw guai("più di 24 bracci");
      q.bracci.push_back({static_cast<int>(v[0]), v[1], v[2], v[3], v[4], v[5], v[6], v[7]});
    } else if (k == "sfera") {
      Sfera s;
      s.solo = solo;
      s.col = parola();
      if (!da_accessorio(s.col)) throw guai("colore non ammesso per gli accessori: " + s.col);
      const auto v = resto(12);
      if (v.size() != 6 && v.size() != 7) throw guai("sfera: servono posto (dal muso, alto, di lato) e tre raggi, e se serve quanto è squadrata, da 2 a 12");
      s.squadro = v.size() > 6 ? v[6] : 2;
      if (s.squadro < 2) throw guai("sfera: squadrata da 2, tonda, a 12, una scatola");
      s.s = v[0]; s.y = v[1]; s.x = v[2]; s.rs = v[3]; s.ry = v[4]; s.rx = v[5];
      if (q.sfere.size() >= 60) throw guai("più di 60 sfere");
      q.sfere.push_back(s);
    } else if (k == "disco") {
      Disco d;
      d.solo = solo; d.col = parola(); d.orlo = parola();
      for (const auto& c : {d.col, d.orlo}) if (!da_accessorio(c)) throw guai("colore non ammesso per gli accessori: " + c);
      const auto v = resto(12);
      if (v.size() != 8) throw guai("disco: dopo i colori della lente e dell'anello servono posto (dal muso, alto, di lato), raggio, dove guarda (avanti, su, fuori) e quanto sporge");
      d.s = v[0]; d.y = v[1]; d.x = v[2]; d.r = v[3]; d.guarda = {v[6], v[5], v[4]}; d.bomba = v[7];
      if (d.r < 0.01 || d.r > 0.6 || norma(d.guarda) < 1e-3) throw guai("disco: raggio da 1 a 60 centimetri, e una direzione vera");
      d.guarda = normale(d.guarda);
      if (q.dischi.size() >= 40) throw guai("più di 40 dischi");
      q.dischi.push_back(d);
    } else if (k == "scarico") {
      Tubo u;
      u.solo = solo; u.col = parola();
      if (!da_accessorio(u.col)) throw guai("colore non ammesso per gli accessori: " + u.col);
      const auto v = resto(12);
      if (v.size() != 5 || v[4] < 0.01 || v[4] > 0.3 || v[1] <= v[0]) throw guai("scarico: servono inizio e fine dal muso, altezza, lato e raggio da 1 a 30 centimetri");
      u.s0 = v[0]; u.s1 = v[1]; u.y = v[2]; u.x = v[3]; u.r = v[4];
      if (q.tubi.size() >= 20) throw guai("più di 20 scarichi");
      q.tubi.push_back(u);
    } else if (k == "targa") {
      const std::string t = parola();
      if (t.size() > 9 || t.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-") != std::string::npos) throw guai("targa: al massimo nove fra lettere maiuscole, cifre e trattini");
      q.parola["targa"] = t;
    } else if (k == "interno") {
      const std::string a = parola(), b = parola();
      for (const auto& c : {a, b}) if (!da_accessorio(c)) throw guai("colore non ammesso per gli interni: " + c);
      q.parola["interno"] = a; q.parola["sedili"] = b;
    } else if (k == "cerchio") {
      static constexpr const char* TIPI[] = {"fori", "stella", "razze", "piena", "slick", "rete", "turbina", "doppie", "tre", "lama", "petali"};
      std::string& t = q.parola[k];
      if (!(i >> t) || std::none_of(std::begin(TIPI), std::end(TIPI), [&](const char* c) { return t == c; })) throw guai("cerchio: fori, stella, razze, piena, slick, rete, turbina, doppie, tre, lama o petali");
      auto& v = q.n[k] = resto();
      if (v.size() < 4 || v.size() > 5) throw guai("cerchio: dopo il tipo servono razze, chiaro, raggio davanti e raggio dietro");
      if (v[0] < 1 || v[2] < 0.03 || v[3] < 0.03) throw guai("cerchio: almeno una razza, e raggi da 3 centimetri in su");
    } else if (const auto w = NUMERI.find(k); w != NUMERI.end()) {
      auto& v = q.n[k] = resto(k == "spigolo" ? 180 : 12);
      if (v.size() < w->second.first || v.size() > w->second.second) throw guai(k + ": servono " + std::to_string(w->second.first) + " numeri");
      if ((k == "muso_tondo" || k == "coda_tondo") && (v[0] < 0 || v[1] < 0.05)) throw guai(k + ": quanto rientrano gli angoli, e in quanti metri si raccorda");
      if (k == "gomme" && (v[0] < 0.03 || v[1] < 0.03 || v[0] > 1 || v[1] > 1)) throw guai("gomme: larghezze da 0.03 a 1 metro");
    } else throw guai("parola non capita: " + k);
  }
}
Forma leggi(const std::string& file) {
  std::ifstream f(file);
  if (!f) throw std::runtime_error("forma mancante: " + file);
  Forma q;
  leggi_righe(f, file, 0, q);
  for (const char* k : {"alto", "cintura", "fianco", "fondo", "largo", "largo_cintura", "largo_tetto"}) if (!q.c.count(k)) throw std::runtime_error(file + ": manca " + k);
  for (const char* k : {"sbalzo", "occhi", "gomme", "cerchio"}) if (!q.n.count(k)) throw std::runtime_error(file + ": manca " + k);
  return q;
}

// una passata di vernice: 8,4 è il tono pieno, il resto sono ombre e filetti; una livrea chiara o scura sposta tutto insieme
std::uint16_t mano(const Livrea& v, float l) { return texel(v.rampa, l >= 8 ? v.chiaro + (l - 8.4f) : v.chiaro * l / 8.4f, LUCIDO); }

// il colore di un punto: a e b in metri servono alle trame (griglie, targhe)
// bordo: metri dal contorno della toppa; alto: 0 in basso e 1 in cima. Danno spessore a ciò che è solo dipinto
std::uint16_t colore(const std::string& c, double a, double b, const Tinte& ti, double bordo, double alto) {
  const Livrea& vernice = ti.prima;
  const auto h = static_cast<float>(alto);
  const auto passo = [](double v, double p) { const double q = v / p; return q - std::floor(q); };
  if (c == "VERNICE") return mano(vernice, 8.4f);
  if (c == "SCURA") return mano(vernice, 5.4f);
  if (c == "SECONDA") return mano(ti.seconda, 8.4f);
  if (c == "TERZA") return mano(ti.terza, 8.4f);
  if (c == "CASCO") return mano(ti.casco, 8.4f);
  if (c == "CASCO2") return mano(ti.fascia, 8.4f);
  if (c == "VETRO") return bordo < 0.011 ? texel(GRIGIO, 1.0f) : texel(VETRO, 1.6f, CRISTALLO);
  if (c == "NERO") return texel(GRIGIO, bordo < 0.012 ? 0.7f : 1.9f - 0.8f * h);
  if (c == "LACCA") return texel(GRIGIO, 1.8f, LUCIDO);
  if (c == "GRIGIO") return texel(GRIGIO, 6.5f);
  if (c == "ARGENTO") return texel(GRIGIO, 9.0f, LUCIDO);
  if (c == "GRIGLIA") { const double q = passo(b, 0.032); return texel(GRIGIO, bordo < 0.006 ? 0.5f : q > 0.30 && q < 0.46 ? 6.4f : q < 0.46 ? 3.6f : 0.5f); }
  if (c == "LAMELLE") { const double q = passo(a, 0.075); return texel(GRIGIO, bordo < 0.008 ? 0.6f : q < 0.14 ? 7.0f : q < 0.50 ? 4.0f : q < 0.60 ? 1.6f : 0.4f); }
  if (c == "LAMELLEV") return passo(a, 0.085) < 0.5 ? mano(vernice, 8.0f) : texel(GRIGIO, 0.6f);
  if (c == "RETE") return passo(a, 0.03) < 0.35 || passo(b, 0.03) < 0.35 ? texel(GRIGIO, 4.2f) : texel(GRIGIO, 0.5f);
  if (c == "LENTE") return ti.gialli ? texel(ARANCIO, bordo < 0.006 ? 5.0f : 12.2f + 1.2f * h, FARO) : texel(GRIGIO, bordo < 0.006 ? 5.0f : 12.6f + 1.4f * h, FARO);      // il vetro tondo di un faro: chiaro, senza righe
  if (c == "FARO" && ti.gialli) return bordo < 0.007 ? texel(ARANCIO, 3.0f, FARO) : texel(ARANCIO, (passo(a, 0.040) < 0.22 ? 9.0f : 11.4f) + 1.6f * h, FARO);
  if (c == "FARO") return bordo < 0.007 ? texel(GRIGIO, 3.0f, FARO) : texel(GRIGIO, (passo(a, 0.040) < 0.22 ? 8.6f : 11.4f) + 2.6f * h, FARO);
  if (c == "STOP") return bordo < 0.006 ? texel(ROSSO, 2.6f, STOP) : texel(ROSSO, (passo(a, 0.030) < 0.24 || passo(b, 0.030) < 0.24 ? 4.8f : 6.6f) + 1.8f * h, STOP);
  if (c == "FRECCIA") return bordo < 0.006 ? texel(ARANCIO, 3.4f) : texel(ARANCIO, (passo(a, 0.026) < 0.25 ? 6.6f : 8.0f) + 1.6f * h);
  if (c == "RETRO") return bordo < 0.005 ? texel(GRIGIO, 4, RETRO) : texel(GRIGIO, 10.6f + 2.4f * h, RETRO);
  if (c == "CROMO") return texel(GRIGIO, 10, CROMO);
  if (c == "BIANCO") return texel(GRIGIO, 13.0f, LUCIDO);
  if (c == "RIFLESSO") return texel(ROSSO, bordo < 0.006 ? 2.0f : 4.2f + 1.6f * h, LUCIDO);
  if (c == "ROSSO") return texel(ROSSO, 8.4f, LUCIDO);
  if (c == "BLU") return texel(BLU, 7.0f, LUCIDO);
  if (c == "AZZURRO") return texel(BLU, 10.5f, LUCIDO);
  if (c == "GIALLO") return texel(ARANCIO, 11.8f, LUCIDO);
  if (c == "ORO") return texel(ARANCIO, 9.0f, LUCIDO);
  if (c == "VIOLA") return texel(ROSA, 5.0f, LUCIDO);
  if (c == "VERDE") return texel(VERDE, 7.0f, LUCIDO);
  if (c == "LEGNO") return texel(LEGNO, 6);
  if (c == "PELLE") return texel(LEGNO, 9);
  if (c == "TARGA") return a_caso(static_cast<int>(a * 45 + 90), static_cast<int>(b * 28), 5) > 0.45f && passo(b, 0.11) > 0.25 && passo(b, 0.11) < 0.8 ? texel(GRIGIO, 3) : texel(GRIGIO, 13.5f);
  if (c == "FIBRA") return passo(a + b, 0.024) < 0.5 ? texel(GRIGIO, 2.6f) : texel(GRIGIO, 1.4f);
  if (c == "BUCO") return VUOTO;
  throw std::runtime_error("colore sconosciuto nella forma: " + c);
}

struct Fabbrica {                                  // raccoglie facce e poi calcola le normali con un angolo di spigolo
  struct Faccia { std::array<Vec3, 3> p; std::array<P2, 3> uv; std::uint8_t foglio; };
  std::vector<Faccia> f;
  void tri(const Vec3& a, const Vec3& b, const Vec3& c, P2 ua, P2 ub, P2 uc, int foglio, const Vec3& fuori) {
    const Vec3 n = cross(b - a, c - a);
    if (norma(n) < 1e-9) return;
    if (dot(n, fuori) >= 0) f.push_back({{a, b, c}, {ua, ub, uc}, static_cast<std::uint8_t>(foglio)});
    else f.push_back({{a, c, b}, {ua, uc, ub}, static_cast<std::uint8_t>(foglio)});
  }
  void salda(Modello& m, double spigolo) const {
    const double cs = std::cos(spigolo * PI / 180);
    std::vector<Vec3> n(f.size());
    std::map<std::array<int, 3>, std::vector<std::uint32_t>> chi;
    const auto chiave = [](const Vec3& p) { return std::array<int, 3>{static_cast<int>(std::lround(p.x * 2000)), static_cast<int>(std::lround(p.y * 2000)), static_cast<int>(std::lround(p.z * 2000))}; };
    for (std::uint32_t i = 0; i < f.size(); ++i) { n[i] = cross(f[i].p[1] - f[i].p[0], f[i].p[2] - f[i].p[0]); for (const auto& p : f[i].p) chi[chiave(p)].push_back(i); }
    for (std::uint32_t i = 0; i < f.size(); ++i) {
      const Vec3 mia = normale(n[i]);
      const auto b = static_cast<std::uint32_t>(m.v.size());
      for (int k = 0; k < 3; ++k) {
        Vec3 s{};
        for (const auto j : chi[chiave(f[i].p[static_cast<size_t>(k)])]) if (dot(normale(n[j]), mia) > cs) s += n[j];
        s = normale(s, mia);
        const Vec3& p = f[i].p[static_cast<size_t>(k)];
        const P2 u = f[i].uv[static_cast<size_t>(k)];
        m.v.push_back({static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z), static_cast<float>(s.x), static_cast<float>(s.y), static_cast<float>(s.z), static_cast<float>(u.a), static_cast<float>(u.b)});
      }
      m.t.push_back({b, b + 1, b + 2, f[i].foglio});
    }
  }
};

constexpr std::array<double, 9> GIRO = {0, 0.05, 0.09, 0.26, 0.46, 0.50, 0.70, 0.77, 1};      // dove cade ogni punto della sezione sul foglio
constexpr size_t FITTO = 3, NS = 8 * FITTO + 1;                                              // ogni lato della sezione si divide in tre: gli spigoli diventano curve
double giro_di(size_t k) { const size_t j = std::min<size_t>(k / FITTO, 7); return GIRO[j] + (GIRO[j + 1] - GIRO[j]) * static_cast<double>(k - j * FITTO) / FITTO; }
using Sezione = std::array<P2, NS>;

struct Costruttore {
  const Forma& f;
  const Scheda& sc;
  Tinte vernice;
  Dipinto sotto{};                                 // la livrea disegnata: quella di serie, o una del corredo
  int quale = 0;                                   // la livrea comune, 0 nessuna
  const Corredo& corredo;
  double L = 0, assale_a = 0, assale_p = 0, z0 = 0;                                            // z = z0 - s

  double fattore(double s) const { return liscia((f.c.at("alto")(s) - f.c.at("cintura")(s) - 0.05) / 0.15); }
  double num(const char* k, size_t i, double se_no = 0) const { const auto a = f.n.find(k); return a != f.n.end() && a->second.size() > i ? a->second[i] : se_no; }
  double curva(const char* k, double x) const { const auto a = f.c.find(k); return a == f.c.end() ? 0 : a->second(x); }
  // Il muso e la coda visti dall'alto non sono dritti: verso gli angoli rientrano, e in altezza seguono il loro profilo.
  double piega(double x, double y, double s, bool profilo = true) const {
    const double r = std::min(1.15, std::fabs(x) / (sc.dim.larghezza / 2)), a = num("muso_tondo", 1, 0.45), b = num("coda_tondo", 1, 0.45);
    double o = s;
    if (s < a) o += (1 - s / a) * (1 - s / a) * (num("muso_tondo", 0) * std::pow(r, num("muso_tondo", 2, 2.6)) + (profilo ? curva("muso_profilo", y) : 0));
    if (L - s < b) { const double t = 1 - std::max(0.0, L - s) / b; o -= t * t * (num("coda_tondo", 0) * std::pow(r, num("coda_tondo", 2, 2.6)) + (profilo ? curva("coda_profilo", y) : 0)); }
    return o;
  }
  double dritto(double x, double y, double s) const { double q = s; for (int i = 0; i < 6; ++i) q += s - piega(x, y, q); return q; }      // il contrario
  double raggio_arco(int a) const { const auto k = f.n.find("archi"); return k != f.n.end() ? k->second[static_cast<size_t>(a)] : (a ? sc.gom.raggio_post : sc.gom.raggio_ant) + 0.055; }
  Sezione sezione(double s) const {
    const auto b = ossa(s);
    const double tb = num("tondo", 0), ta = num("tondo", 1, tb);
    std::array<P2, 9> t;                           // le tangenti: a metà fra i due lati
    const auto verso = [&](size_t i) { const double x = b[i + 1].a - b[i].a, y = b[i + 1].b - b[i].b, n = std::max(1e-6, std::hypot(x, y)); return P2{x / n, y / n}; };
    t[0] = {1, 0}; t[8] = {-1, 0};
    for (size_t i = 1; i < 8; ++i) { const P2 p = verso(i - 1), q = verso(i); const double n = std::max(1e-6, std::hypot(p.a + q.a, p.b + q.b)); t[i] = {(p.a + q.a) / n, (p.b + q.b) / n}; }
    Sezione o;
    const bool gonfia = f.n.count("parafanghi") != 0;
    for (size_t k = 0; k < NS; ++k) {
      const size_t j = std::min<size_t>(k / FITTO, 7);
      const double u = static_cast<double>(k - j * FITTO) / FITTO, u2 = u * u, u3 = u2 * u, l = std::hypot(b[j + 1].a - b[j].a, b[j + 1].b - b[j].b), q = j == 0 ? 0 : j < 4 ? tb : ta;
      const auto asse = [&](double p0, double p1, double m0, double m1) { return (p0 + (p1 - p0) * u) * (1 - q) + q * (p0 * (2 * u3 - 3 * u2 + 1) + m0 * l * (u3 - 2 * u2 + u) + p1 * (3 * u2 - 2 * u3) + m1 * l * (u3 - u2)); };
      P2 p{std::max(0.0, asse(b[j].a, b[j + 1].a, t[j].a, t[j + 1].a)), asse(b[j].b, b[j + 1].b, t[j].b, t[j + 1].b)};
      if (gonfia && k >= FITTO && j <= 4)          // il parafango si allarga attorno alla ruota
        for (int a = 0; a < 2; ++a) {
          const double d = std::hypot(s - (a ? assale_p : assale_a), p.b - (a ? sc.gom.raggio_post : sc.gom.raggio_ant)) - raggio_arco(a), w = satura(1 - std::max(0.0, d) / f.n.at("parafanghi")[2]);
          p.a += f.n.at("parafanghi")[static_cast<size_t>(a)] * w * w * (3 - 2 * w) * (k < 2 * FITTO ? static_cast<double>(k - FITTO) / FITTO : j == 4 ? 1 - u : 1);
        }
      o[k] = p;
    }
    return o;
  }
  struct Pelle { double x, v; };                   // sul fianco, a quell'altezza: quanto è in fuori, e dove cade sul foglio
  Pelle pelle(double s, double y) const {
    const Sezione z = sezione(std::clamp(s, 0.0, L));
    size_t k = 2 * FITTO;
    while (k + 1 < 5 * FITTO && z[k + 1].b < y) ++k;
    const double u = satura((y - z[k].b) / std::max(1e-6, z[k + 1].b - z[k].b));
    return {z[k].a + (z[k + 1].a - z[k].a) * u, giro_di(k) + (giro_di(k + 1) - giro_di(k)) * u};
  }
  std::array<P2, 9> ossa(double s) const {         // (x, y) dal fondo al tetto: i nove punti che la forma decide
    const auto q = [&](const char* k) { return f.c.at(k)(s); };
    const double yt = q("alto"), yc = std::min(q("cintura"), yt), yb = q("fondo"), yf = std::clamp(q("fianco"), yb + 0.03, yc), w = q("largo"), wc = std::min(q("largo_cintura"), w), wt = std::min(q("largo_tetto"), wc);
    const double g = fattore(s), h = yt - yc;
    const double su = curva("spalla", s);          // il dorso del parafango, più alto del cofano che ha accanto
    const auto m = [&](P2 a, P2 b, double quota = 0) { return P2{a.a + (b.a - a.a) * g, a.b + (b.b - a.b) * g + su * quota * (1 - g)}; };
    return {P2{0, yb}, {std::max(0.02, w - 0.10), yb}, {w - 0.012, std::min(yb + 0.06, yf)}, {w, yf}, {wc, yc},
            m({std::max(0.0, wc - 0.05), yc + h * 0.45}, {wc - 0.03, yc + 0.012}, 0.55), m({wc * 0.66, yc + h * 0.8}, {wt, yt - 0.07}, 1), m({wc * 0.33, yc + h * 0.95}, {std::max(0.02, wt - 0.09), yt - 0.012}, 0.12), {0, yt}};
  }
};

std::uint16_t scurisci(std::uint16_t c, float di);
std::uint16_t dipingi(const std::vector<Toppa>& toppe, const std::vector<Riga>& righe, double a, double b, const Tinte& v, std::uint16_t base) {
  std::uint16_t t = base;
  for (const auto& q : toppe) if (dentro(q, a, b)) {
    double m = 1e9;                                // quanto manca al contorno
    for (size_t i = 0, j = q.p.size() - 1; i < q.p.size(); j = i++) {
      const double da = q.p[i].a - q.p[j].a, db = q.p[i].b - q.p[j].b, l = da * da + db * db, u = l > 0 ? satura(((a - q.p[j].a) * da + (b - q.p[j].b) * db) / l) : 0;
      if (q.p[i].a == 0 && q.p[j].a == 0) continue;      // sulla mezzeria non c'è contorno: di là continua
      m = std::min(m, std::hypot(a - q.p[j].a - da * u, b - q.p[j].b - db * u));
    }
    if (q.col == "VERNICE") t = base;              // la carrozzeria, livrea compresa
    else if (q.col == "SCURA") t = scurisci(base, static_cast<float>(base & 255) / 16 * 0.36f);
    else if (q.col == "VETRO") { t = colore(q.col, a, b, v, m); if (((t >> 12) & 7) == CRISTALLO) t = static_cast<std::uint16_t>((t & 0xf0ff) | v.vetri << 8); }
    else t = colore(q.col, a, b, v, m, (b - q.b0) / std::max(1e-6, q.b1 - q.b0));
  }
  for (const auto& r : righe) if (t != VUOTO && distanza(r, a, b) < std::max(r.spessa, 0.011) / 2) t = r.col == "VERNICE" ? base : r.col == "SCURA" ? scurisci(base, static_cast<float>(base & 255) / 16 * 0.36f) : colore(r.col, a, b, v);
  return t;
}

Foglio foglio(int w, int h) { Foglio f; f.w = w; f.h = h; f.mip.emplace_back(static_cast<size_t>(w) * static_cast<size_t>(h), texel(GRIGIO, 2)); return f; }

const char* const TAVOLOZZA_ACC[] = {"VERNICE", "SCURA", "VETRO", "NERO", "LACCA", "GRIGIO", "ARGENTO", "FARO", "STOP", "FRECCIA", "CROMO", "BIANCO", "ROSSO", "BLU", "AZZURRO", "GIALLO", "ORO", "VIOLA", "VERDE", "FIBRA", "PELLE", "GRIGLIA", "LENTE", "RIFLESSO", "SECONDA", "TERZA", "CASCO", "CASCO2"};
constexpr const char* RIVESTITI[] = {"@specchi", "@ali", "@interno", "@sedili"};      // i tasselli in più, dopo quelli: ci sono sempre, si usano solo se chi gioca li ha scelti

bool da_accessorio(const std::string& c) { return std::any_of(std::begin(TAVOLOZZA_ACC), std::end(TAVOLOZZA_ACC), [&](const char* q) { return c == q; }); }

std::uint16_t scurisci(std::uint16_t c, float di) { const int l = std::clamp(static_cast<int>(c & 255) - static_cast<int>(di * 16), 8, 255); return static_cast<std::uint16_t>((c & 0xff00) | l); }

// Le fughe fra i pannelli e i bordi delle prese prendono luce da un lato e ombra dall'altro: è questo che le fa sembrare incise.
void rilievo(Foglio& f, bool y_in_giu = false) {
  const auto prima = f.mip[0];
  const auto in = [&](int x, int y) { return prima[static_cast<size_t>(std::clamp(y, 0, f.h - 1) * f.w + std::clamp(x, 0, f.w - 1))]; };
  const auto fuga = [&](std::uint16_t c) { return c != VUOTO && ((c >> 12) & 7) == OPACO && ((c >> 8) & 15) == GRIGIO && (c & 255) < 48; };
  const int su = y_in_giu ? -1 : 1;
  for (int y = 0; y < f.h; ++y)
    for (int x = 0; x < f.w; ++x) {
      const std::uint16_t c = in(x, y);
      if (c == VUOTO || ((c >> 12) & 7) != LUCIDO) continue;
      float l = 0;
      if (fuga(in(x, y + su)) || fuga(in(x, y + 2 * su))) l += 2.2f;       // sotto una fuga il bordo guarda in alto
      if (fuga(in(x, y - su)) || fuga(in(x, y - 2 * su))) l -= 1.3f;
      if (fuga(in(x - 1, y))) l += 1.2f;
      if (fuga(in(x + 1, y))) l -= 0.9f;
      if (l != 0) f.mip[0][static_cast<size_t>(y * f.w + x)] = scurisci(c, -l);
    }
}

// L'abitacolo visto da fuori: pianale, fianchi delle porte, plancia, volante, sedili, ripiano dietro. Le misure sono quelle della cabina e di chi guida.
template <class U, class T, class P>
void arreda(const Costruttore& k, Fabbrica& g, const U& uovo, const T& tassello, const P& pv) {
  const Forma& f = k.f;
  const auto& cab = k.sc.rob.cabina;
  const auto& oc = f.n.at("occhi");
  const auto detto = [&](const char* c, const char* se_no) { const auto a = f.parola.find(c); return tassello(a == f.parola.end() ? se_no : a->second); };
  const P2 scuro = k.sc.veste.di("interno").empty() ? detto("interno", "NERO") : tassello("@interno"), stoffa = k.sc.veste.di("sedili").empty() ? detto("sedili", "GRIGIO") : tassello("@sedili"), nero = tassello("NERO"), ferro = tassello("GRIGIO");
  const double so = oc[0], yo = oc[1], xo = oc.size() > 2 ? std::fabs(oc[2]) : 0, fondo = std::max(f.c.at("fondo")(so) + 0.05, 0.16), dietro = std::max(cab[3], so + 0.45);
  const auto cintura = [&](double s) { return std::min(f.c.at("cintura")(s), f.c.at("alto")(s) - 0.02) - 0.015; };
  const auto scatola = [&](double x0, double x1, double y0, double y1, double s0, double s1, P2 c, double pende = 0) {      // pende: quanto la cima sta più indietro
    const auto q = [&](int i) { const bool su = (i & 2) != 0; return pv(i & 1 ? x1 : x0, su ? y1 : y0, (i & 4 ? s1 : s0) + (su ? pende : 0)); };
    static constexpr int FA[6][4] = {{0, 1, 3, 2}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 3, 7, 6}, {0, 2, 6, 4}, {1, 3, 7, 5}};
    Vec3 o{}; for (int i = 0; i < 8; ++i) o += q(i) * 0.125;
    for (const auto& e : FA) { const Vec3 a = q(e[0]), b = q(e[1]), d = q(e[2]), h = q(e[3]), fu = (a + b + d + h) * 0.25 - o; g.tri(a, b, d, c, c, c, INTERNO, fu); g.tri(a, d, h, c, c, c, INTERNO, fu); }
  };
  constexpr int N = 8;
  for (int i = 0; i < N; ++i) {
    const double s0 = cab[0] - 0.02 + (dietro - cab[0] + 0.02) * i / N, s1 = cab[0] - 0.02 + (dietro - cab[0] + 0.02) * (i + 1) / N;
    const auto lato = [&](double s) { return std::max(0.2, std::min(f.c.at("largo_cintura")(s), f.c.at("largo")(s)) - 0.055); };
    const auto sotto = [&](double s) {             // dove c'è la ruota il pannello parte da sopra il passaruota
      double y = fondo;
      for (int a = 0; a < 2; ++a) { const double r = k.raggio_arco(a) + 0.05, d = s - (a ? k.assale_p : k.assale_a); if (std::fabs(d) < r) y = std::max(y, (a ? k.sc.gom.raggio_post : k.sc.gom.raggio_ant) + std::sqrt(r * r - d * d)); }
      return std::min(y, cintura(s));
    };
    for (int l = 0; l < 2; ++l) {                  // il fianco della porta, visto dall'altro finestrino
      const double sg = l ? -1 : 1;
      const Vec3 a = pv(sg * lato(s0), sotto(s0), s0), b = pv(sg * lato(s1), sotto(s1), s1), c = pv(sg * lato(s1), cintura(s1), s1), d = pv(sg * lato(s0), cintura(s0), s0);
      g.tri(a, b, c, scuro, scuro, scuro, INTERNO, {-sg, 0, 0}); g.tri(a, c, d, scuro, scuro, scuro, INTERNO, {-sg, 0, 0});
    }
    const Vec3 a = pv(-lato(s0), fondo, s0), b = pv(lato(s0), fondo, s0), c = pv(lato(s1), fondo, s1), d = pv(-lato(s1), fondo, s1);
    g.tri(a, b, c, nero, nero, nero, INTERNO, {0, 1, 0}); g.tri(a, c, d, nero, nero, nero, INTERNO, {0, 1, 0});
  }
  const double lp = std::min(f.c.at("largo_cintura")(cab[0] + 0.2), f.c.at("largo")(cab[0] + 0.2)) - 0.07, yp = std::min({cintura(cab[0] + 0.05), cintura(so - 0.5), yo - 0.20});
  scatola(-lp, lp, fondo, yp, cab[0] - 0.02, std::min(so - 0.52, cab[0] + 0.55), scuro);                               // la plancia
  scatola(-0.11, 0.11, fondo, fondo + 0.20, cab[0], so + 0.25, scuro);                                                  // il tunnel
  { const double s0 = std::max(so + 0.38, cab[3] - 0.28), alto = std::min(cintura(dietro), yo - 0.12), x = dietro > k.assale_p - k.raggio_arco(1) - 0.05 ? std::min(lp, k.sc.dim.carreggiata_post / 2 - f.n.at("gomme")[1] / 2 - 0.08) : lp;
    scatola(-x, x, fondo, alto, s0, dietro, scuro); if (x < lp) scatola(-lp, lp, alto - 0.03, alto, s0, dietro, scuro); }      // il ripiano dietro
  const bool doppio = xo > 0.12;
  for (int l = 0; l < (doppio ? 2 : 1); ++l) {     // i sedili: cuscino, schienale coi fianchi, poggiatesta
    const double x = doppio ? (l ? -xo : xo) : 0;
    uovo(pv(x, fondo + 0.14, so - 0.12), {0.235, 0.09, 0.27}, 5, Quat{}, stoffa, INTERNO);
    uovo(pv(x, (fondo + 0.16 + yo - 0.10) / 2, so + 0.17), {0.225, std::max(0.15, (yo - 0.10 - fondo - 0.10) / 2), 0.075}, 5, Quat::asse({1, 0, 0}, -0.30), stoffa, INTERNO);
    uovo(pv(x, yo - 0.03, so + 0.27), {0.12, 0.085, 0.045}, 4, Quat::asse({1, 0, 0}, -0.2), stoffa, INTERNO, 6, 10);
  }
  if (f.n.count("sedili") && f.n.at("sedili")[0] > 2) uovo(pv(0, fondo + 0.42, std::min(dietro - 0.12, so + 0.85)), {std::min(lp - 0.05, 0.62), 0.24, 0.09}, 6, Quat::asse({1, 0, 0}, -0.3), stoffa, INTERNO);
  {                                                // il volante, dal lato di chi guida
    const double x = oc.size() > 2 ? oc[2] : 0;
    const Vec3 o = pv(x, yo - 0.27, so - 0.43), n = normale(Vec3{0, 0.42, -0.9}), su = normale(Vec3{0, 1, 0} - n * n.y), la{1, 0, 0};
    constexpr int S = 14;
    const auto pt = [&](double r, int i) { const double a = 2 * PI * i / S; return o + (su * std::cos(a) + la * std::sin(a)) * r; };
    for (int i = 0; i < S; ++i) for (const double v : {1.0, -1.0}) { const Vec3 a = pt(0.185, i), b = pt(0.185, i + 1), c = pt(0.158, i + 1), d = pt(0.158, i); g.tri(a, b, c, nero, nero, nero, INTERNO, n * v); g.tri(a, c, d, nero, nero, nero, INTERNO, n * v); }
    for (const double a : {PI / 2, -PI / 2, PI}) for (const double v : {1.0, -1.0}) { const Vec3 d = su * std::cos(a) + la * std::sin(a), e = cross(n, d) * 0.014; g.tri(o - e, o + e, o + d * 0.165 + e, ferro, ferro, ferro, INTERNO, n * v); g.tri(o - e, o + d * 0.165 + e, o + d * 0.165 - e, ferro, ferro, ferro, INTERNO, n * v); }
  }
}

// Le lettere di una targa, 5 × 7: x e y da -1 a 1 sulla lamiera.
bool inciso(const std::string& testo, double x, double y) {
  static const std::map<char, std::array<std::uint8_t, 7>> L = {
      {'A', {14, 17, 17, 31, 17, 17, 17}}, {'B', {30, 17, 17, 30, 17, 17, 30}}, {'C', {14, 17, 16, 16, 16, 17, 14}}, {'D', {30, 17, 17, 17, 17, 17, 30}}, {'E', {31, 16, 16, 30, 16, 16, 31}}, {'F', {31, 16, 16, 30, 16, 16, 16}},
      {'G', {14, 17, 16, 23, 17, 17, 14}}, {'H', {17, 17, 17, 31, 17, 17, 17}}, {'I', {14, 4, 4, 4, 4, 4, 14}}, {'J', {7, 2, 2, 2, 2, 18, 12}}, {'K', {17, 18, 20, 24, 20, 18, 17}}, {'L', {16, 16, 16, 16, 16, 16, 31}},
      {'M', {17, 27, 21, 21, 17, 17, 17}}, {'N', {17, 25, 21, 19, 17, 17, 17}}, {'O', {14, 17, 17, 17, 17, 17, 14}}, {'P', {30, 17, 17, 30, 16, 16, 16}}, {'Q', {14, 17, 17, 17, 21, 18, 13}}, {'R', {30, 17, 17, 30, 20, 18, 17}},
      {'S', {15, 16, 16, 14, 1, 1, 30}}, {'T', {31, 4, 4, 4, 4, 4, 4}}, {'U', {17, 17, 17, 17, 17, 17, 14}}, {'V', {17, 17, 17, 17, 17, 10, 4}}, {'W', {17, 17, 17, 21, 21, 27, 17}}, {'X', {17, 17, 10, 4, 10, 17, 17}},
      {'Y', {17, 17, 10, 4, 4, 4, 4}}, {'Z', {31, 1, 2, 4, 8, 16, 31}}, {'0', {14, 17, 19, 21, 25, 17, 14}}, {'1', {4, 12, 4, 4, 4, 4, 14}}, {'2', {14, 17, 1, 6, 8, 16, 31}}, {'3', {30, 1, 1, 14, 1, 1, 30}},
      {'4', {2, 6, 10, 18, 31, 2, 2}}, {'5', {31, 16, 30, 1, 1, 17, 14}}, {'6', {14, 16, 16, 30, 17, 17, 14}}, {'7', {31, 1, 2, 4, 8, 8, 8}}, {'8', {14, 17, 17, 14, 17, 17, 14}}, {'9', {14, 17, 17, 15, 1, 1, 14}}, {'-', {0, 0, 0, 14, 0, 0, 0}}};
  const double n = static_cast<double>(testo.size()) * 6 - 1, col = (x / 0.90 + 1) / 2 * n, rig = (0.74 - y) / 1.48 * 7;
  if (col < 0 || col >= n || rig < 0 || rig >= 7) return false;
  const int c = static_cast<int>(col), g = c % 6;
  const auto l = L.find(testo[static_cast<size_t>(c / 6)]);
  return g < 5 && l != L.end() && ((l->second[static_cast<size_t>(rig)] >> (4 - g)) & 1);
}

Livrea scelta(const Veste& v, const char* voce, const std::string& se_no, Livrea altro = {}) {      // un colore della veste, o quello dell'auto, o niente
  const ColoreFisso* c = colore_fisso(v.di(voce));
  if (!c) c = colore_fisso(se_no);
  return c ? Livrea{c->tono.rampa, c->tono.chiaro} : altro;
}
std::uint16_t piatto(const Livrea& v) { return texel(v.rampa, v.chiaro); }

// Il numero di gara con la sua tabella, e le scritte: u verso destra e v verso l'alto di chi legge, in metri dal centro.
struct Decalco {
  std::string numero, tabella, carattere, scritta, dove;
  bool fianchi = false, cofano = false;
  std::uint16_t cifra = 0, fondo = 0, lettera = 0;
  explicit Decalco(const Veste& v, const Tinte& t) : numero(v.di("numero")), tabella(v.di("tabella")), carattere(v.di("carattere")), scritta(v.di("scritta")), dove(v.di("scritta_dove")) {
    const std::string& q = v.di("numero_dove");
    fianchi = !numero.empty() && q != "cofano"; cofano = !numero.empty() && q != "fianchi";
    cifra = mano(scelta(v, "numero_colore", "nero"), 8.4f); fondo = mano(scelta(v, "tabella_colore", "bianco"), 8.4f); lettera = mano(scelta(v, "scritta_colore", "", t.seconda), 8.4f);
  }
  bool su_un_lato() const { return fianchi || cofano || !scritta.empty(); }
  std::uint16_t segna(double u, double v, double r, std::uint16_t base) const {
    u /= r; v /= r;
    if (std::fabs(u) > 1.9 || std::fabs(v) > 1.3) return base;
    double d;                                      // 1 sul bordo della tabella
    if (tabella == "nessuna") d = 9; else if (tabella == "quadra") d = std::max(std::fabs(u) / 1.08, std::fabs(v) / 0.90); else if (tabella == "stondata") d = std::pow(std::pow(std::fabs(u) / 1.16, 5) + std::pow(std::fabs(v) / 0.88, 5), 0.2);
    else if (tabella == "rombo") d = (std::fabs(u) + std::fabs(v)) / 1.32; else d = std::hypot(u, v);
    std::uint16_t c = d < 1 ? fondo : base;
    if (tabella == "anello" && d > 0.86 && d < 1) c = cifra;
    const double largo = larga(numero), spazio = tabella == "nessuna" ? 2.6 : tabella == "rombo" ? 1.25 : tabella == "quadra" || tabella == "stondata" ? 1.80 : 1.42, h = std::min(tabella == "nessuna" ? 1.75 : tabella == "rombo" ? 0.95 : 1.12, spazio / std::max(0.4, largo));
    const double pende = carattere == "corsivo" ? 0.24 : 0, mezzo = carattere == "grosso" ? 0.125 : carattere == "sottile" ? 0.050 : 0.088;
    const double t = dal_tratto(numero, (u - v * pende) / h + largo / 2, v / h + 0.5);
    if (t < mezzo) return cifra;
    if (carattere == "contorno" && t < mezzo + 0.065) return d < 1 ? base : fondo;
    return c;
  }
  std::uint16_t scrivi(double u, double v, double h, double spazio, std::uint16_t base) const {      // spazio: quanto può essere larga
    const double largo = larga(scritta), q = std::min(h, spazio / std::max(0.4, largo));
    return std::fabs(v) < q * 0.7 && dal_tratto(scritta, u / q + largo / 2, v / q + 0.5) < 0.085 ? lettera : base;
  }
};

Modello scocca(const Costruttore& k, Mappa* mappa) {
  Modello m;
  const Forma& f = k.f;
  const Decalco segni(k.sc.veste, k.vernice);
  const Corredo& cor = k.corredo;
  const bool storta = segni.su_un_lato() || livrea_storta(k.quale);      // i due fianchi non sono uno lo specchio dell'altro
  // stazioni: più fitte dove le curve hanno i loro punti
  std::vector<double> st;
  for (double s = 0; s < k.L; s += 0.06) st.push_back(s);
  st.push_back(k.L);
  for (const auto& c : f.c) for (const double x : c.second.x) if (x > 0 && x < k.L) { st.push_back(x); st.push_back(x + 1e-5); }
  std::sort(st.begin(), st.end());
  st.erase(std::unique(st.begin(), st.end(), [](double a, double b) { return b - a < 1e-6; }), st.end());
  std::vector<Sezione> sez;
  const auto& cab = k.sc.rob.cabina;
  const bool abitata = !f.n.count("ruote_scoperte") && cab[3] > cab[0] + 0.3;
  std::vector<double> arco{0};
  for (const double s : st) sez.push_back(k.sezione(s));
  for (size_t i = 1; i < st.size(); ++i) {
    double d = st[i] - st[i - 1], mx = 0;
    for (size_t j = 2 * FITTO; j < NS; ++j) mx = std::max(mx, std::hypot(sez[i][j].a - sez[i - 1][j].a, sez[i][j].b - sez[i - 1][j].b));
    arco.push_back(arco.back() + std::hypot(d, mx * 0.8));
  }
  const double tot = arco.back();
  constexpr int W = 1280, H = 512;
  for (int lato = 0; lato < 2; ++lato) m.fogli.push_back(foglio(W, H));
  if (mappa) { constexpr size_t A = static_cast<size_t>(W) * H; mappa->w = W; mappa->h = H; mappa->s.resize(A); mappa->x.resize(A); mappa->y.resize(A); mappa->sopra.resize(A); }
  const double ra = k.sc.gom.raggio_ant, rp = k.sc.gom.raggio_post;
  const bool archi = !f.n.count("ruote_scoperte");
  const double archi_a = k.raggio_arco(0), archi_p = k.raggio_arco(1);
  const auto cintura = [&](double s) { return std::min(f.c.at("cintura")(s), f.c.at("alto")(s)); };
  // dove cadono numero e scritta se il corredo non lo dice: sulla porta, a metà del cofano, sopra il sottoporta
  const double sp = (k.assale_a + k.assale_p) / 2, vano = std::max(0.2, cintura(sp) - f.c.at("fondo")(sp));
  const Corredo::Posto nl = cor.numero_lato.r > 0 ? cor.numero_lato : Corredo::Posto{sp, cintura(sp) - 0.04 - std::min(0.21, vano * 0.40), std::min(0.21, vano * 0.40)};
  const Corredo::Posto ns = cor.numero_sopra.r > 0 ? cor.numero_sopra : Corredo::Posto{std::max(0.35, cab[0] * 0.55), 0, 0.21};
  const Corredo::Posto sl = cor.scritta_lato.r > 0 ? cor.scritta_lato : Corredo::Posto{sp, f.c.at("fondo")(sp) + 0.13, 0.085};
  const double spazio_lato = std::max(0.4, k.assale_p - archi_p - k.assale_a - archi_a - 0.12);
  // la livrea in un punto della pelle: sotto a vetri, fughe e prese
  const auto fondo = [&](PuntoPelle::Dove d, double s, double x, double y) {
    PuntoPelle p{d, s, x, y, 0, k.L, k.sc.dim.larghezza, k.sc.dim.altezza, cintura(s)};
    if (d == PuntoPelle::sopra) { const double g = k.fattore(s), wc = std::min(f.c.at("largo_cintura")(s), f.c.at("largo")(s)), wt = std::min(f.c.at("largo_tetto")(s), wc); p.giro = (1 - g) * (wc - std::fabs(x)) + g * (y - p.cintura + std::max(0.0, wt - std::fabs(x))); } else p.giro = y - p.cintura;
    const int n = k.quale > 0 ? strato(k.quale, p) : 0;
    const std::uint16_t c = mano(n == 1 ? k.vernice.seconda : n == 2 ? k.vernice.terza : k.vernice.prima, 8.4f);
    const auto& q = k.sotto;
    return d == PuntoPelle::sopra ? dipingi(q.sopra, q.riga_sopra, s, std::fabs(x), k.vernice, c) : d == PuntoPelle::lato ? dipingi(q.lato, q.riga_lato, s, y, k.vernice, c) : d == PuntoPelle::muso ? dipingi(q.muso, q.riga_muso, std::fabs(x), y, k.vernice, c) : dipingi(q.coda, q.riga_coda, std::fabs(x), y, k.vernice, c);
  };
  // il parabrezza, lungo la mezzeria: serve a chi ci mette la fascia
  double pb = 0;
  const bool fascia_su = colore_fisso(k.sc.veste.di("parasole")) != nullptr, scritta_su = segni.dove == "parasole" && !segni.scritta.empty();
  if (fascia_su || scritta_su) for (double s = std::max(0.0, cab[0] - 0.15); s < k.L; s += 0.01) { const bool v = ((dipingi(f.sopra, {}, s, 0.02, k.vernice, 0) >> 12) & 7) == CRISTALLO; if (v) pb = s; else if (pb > 0) break; }
  const std::uint16_t col_fascia = mano(scelta(k.sc.veste, "parasole", ""), 8.4f);
  for (int lato = 0; lato < (storta ? 2 : 1); ++lato)
  squadra_vernice().esegui(W, [&](int x) {
    const double u = (x + 0.5) / W * tot;
    const size_t i = std::min(st.size() - 2, static_cast<size_t>(std::max<std::ptrdiff_t>(0, std::upper_bound(arco.begin(), arco.end(), u) - arco.begin() - 1)));
    const double t = (u - arco[i]) / std::max(1e-9, arco[i + 1] - arco[i]), s = st[i] + (st[i + 1] - st[i]) * t;
    const double casa = k.fattore(s);
    for (int y = 0; y < H; ++y) {
      const double v = (y + 0.5) / H;
      size_t j = 0;
      while (j < 7 && v >= GIRO[j + 1]) ++j;
      const double q_ = (v - GIRO[j]) / (GIRO[j + 1] - GIRO[j]) * FITTO;
      const size_t fine = std::min<size_t>(static_cast<size_t>(q_), FITTO - 1), jj = j * FITTO + fine;
      const double q = q_ - static_cast<double>(fine);
      const auto pt = [&](size_t a) { return P2{sez[i][a].a + (sez[i + 1][a].a - sez[i][a].a) * t, sez[i][a].b + (sez[i + 1][a].b - sez[i][a].b) * t}; };
      const P2 a = pt(jj), b = pt(jj + 1), p{a.a + (b.a - a.a) * q, a.b + (b.b - a.b) * q};
      const bool sopra = j >= 6 || (j >= 4 && casa < 0.5);
      const double sx = lato ? -p.a : p.a;         // il primo foglio è il lato destro, il secondo il sinistro
      std::uint16_t c = j == 0 ? texel(GRIGIO, 1.2f) : fondo(sopra ? PuntoPelle::sopra : PuntoPelle::lato, s, sx, p.b);
      if (j >= 1 && !sopra) {                      // da destra il muso sta a destra di chi legge, da sinistra a sinistra
        const double verso = lato ? 1 : -1;
        if (!segni.scritta.empty() && segni.dove.empty() && std::fabs(p.b - sl.a) < 0.2) c = segni.scrivi(verso * (s - sl.s), p.b - sl.a, sl.r, spazio_lato, c);
        if (segni.fianchi) c = segni.segna(verso * (s - nl.s), p.b - nl.a, nl.r, c);
      } else if (j >= 1 && segni.cofano) c = segni.segna(-(sx - ns.a), s - ns.s, ns.r, c);      // si legge da davanti
      const std::uint16_t sua = c;                 // la vernice, senza fughe né prese
      if (j >= 1) c = sopra ? dipingi(f.sopra, f.riga_sopra, s, p.a, k.vernice, c) : dipingi(f.lato, f.riga_lato, s, p.b, k.vernice, c);
      if (pb > 0 && sopra && s < pb + 0.01 && s > pb - 0.17 && c != VUOTO && ((c >> 12) & 7) == CRISTALLO) {
        if (fascia_su) c = col_fascia;
        if (scritta_su) c = segni.scrivi(-sx, s - pb + 0.085, 0.105, 0.95, c);
      }
      if (j >= 1 && j < 4 && ((c >> 12) & 7) == LUCIDO) {      // in basso la luce del cielo non arriva
        const double basso = (p.b - sez[i][0].b) / 0.22;
        if (basso < 1) c = scurisci(c, static_cast<float>(1 - std::max(0.0, basso)) * 1.5f);
      }
      if (archi && j <= 4) {                       // passaruota: il buco, e l'ombra che il labbro si fa attorno
        for (const auto& [z, r, h] : {std::tuple{k.assale_a, archi_a, ra}, std::tuple{k.assale_p, archi_p, rp}}) {
          if (std::fabs(s - z) > r + 0.3) continue;
          const double d = std::hypot(k.piega(p.a, p.b, s) - z, p.b - h);
          if (d < r && p.b < h + r) c = VUOTO; else if (d < r + 0.030 && c != VUOTO) c = sua; else if (d < r + 0.050 && c != VUOTO && ((c >> 12) & 7) == LUCIDO) c = scurisci(c, 1.8f);
        }
      }
      m.fogli[static_cast<size_t>(lato)].mip[0][static_cast<size_t>(y * W + x)] = c;
      if (mappa && !lato) { const size_t n = static_cast<size_t>(y * W + x); mappa->s[n] = static_cast<float>(s); mappa->x[n] = static_cast<float>(p.a); mappa->y[n] = static_cast<float>(p.b); mappa->sopra[n] = j == 0 ? 0 : sopra ? 2 : 1; }
    }
  });
  rilievo(m.fogli[0]);
  if (storta) rilievo(m.fogli[1]); else m.fogli[1] = m.fogli[0];
  // musi e code: fogli piani di 2,2 m per 1,1
  constexpr int CW = 704, CH = 352;
  constexpr double PM = 2.2 / CW;
  const Corredo::Posto scoda = cor.scritta_coda.r > 0 ? cor.scritta_coda : Corredo::Posto{0, cintura(k.L) - 0.06, 0.07};
  struct Lastra { std::uint16_t fondo, lettere, bordo; bool banda; };
  const std::string& stile = k.sc.veste.di("targa_stile");
  const Lastra lam = stile == "nera" ? Lastra{texel(GRIGIO, 1.4f), texel(GRIGIO, 13.4f), texel(GRIGIO, 9), false} : stile == "gialla" ? Lastra{texel(ARANCIO, 12.0f), texel(GRIGIO, 1.0f), texel(GRIGIO, 3), false} : stile == "europea" ? Lastra{texel(GRIGIO, 14.4f), texel(GRIGIO, 1.0f), texel(GRIGIO, 3), true}
      : stile == "notte" ? Lastra{texel(BLU, 3.0f), texel(ARANCIO, 11.6f), texel(ARANCIO, 9.6f), false} : stile == "verde" ? Lastra{texel(GRIGIO, 13.8f), texel(VERDE, 4.6f), texel(VERDE, 5.0f), false} : stile == "prova" ? Lastra{texel(GRIGIO, 14.0f), texel(ROSSO, 7.0f), texel(ROSSO, 7.0f), false} : Lastra{texel(GRIGIO, 14.0f), texel(GRIGIO, 1.5f), texel(GRIGIO, 5), false};
  const std::string scritta_targa = !k.sc.veste.di("targa").empty() ? k.sc.veste.di("targa") : f.parola.count("targa") ? f.parola.at("targa") : "STUNTS";
  for (int c = 0; c < 2; ++c) {
    Foglio q = foglio(CW, CH);
    squadra_vernice().esegui(CH, [&](int y) {
      for (int x = 0; x < CW; ++x) {
        const double px = (x + 0.5) * PM - 1.1, py = 1.1 - (y + 0.5) * PM;
        std::uint16_t t = dipingi(c ? f.coda : f.muso, c ? f.riga_coda : f.riga_muso, std::fabs(px), py, k.vernice, fondo(c ? PuntoPelle::coda : PuntoPelle::muso, c ? k.L : 0, px, py));
        if (c && segni.dove == "coda" && !segni.scritta.empty()) t = segni.scrivi(px - cor.scritta_coda.s, py - scoda.a, scoda.r, 1.3, t);
        const bool targa = f.n.count(c ? "targa_coda" : "targa_muso") != 0;
        if (targa) { const auto& g = f.n.at(c ? "targa_coda" : "targa_muso"); if (std::fabs(px) < g[1] && std::fabs(py - g[0]) < 0.055) {
          const double u = c ? px : -px, w = g[1] - 0.012, banda = lam.banda ? 0.034 : 0;      // la banda blu sta a sinistra di chi legge
          t = std::fabs(px) > w || std::fabs(py - g[0]) > 0.045 ? lam.bordo : u < -w + banda ? texel(BLU, 5.6f) : inciso(scritta_targa, (u - banda / 2) / (w - banda / 2), (py - g[0]) / 0.045) ? lam.lettere : lam.fondo;
        } }
        q.mip[0][static_cast<size_t>(y * CW + x)] = t;
      }
    });
    rilievo(q, true);
    m.fogli.push_back(q);
  }
  const int nt = static_cast<int>(std::size(TAVOLOZZA_ACC)), nr = static_cast<int>(std::size(RIVESTITI)), nc = nt + nr;
  {
    Foglio q = foglio(nc * 8, 8);
    for (int y = 0; y < 8; ++y) for (int x = 0; x < nt * 8; ++x) { auto& t = q.mip[0][static_cast<size_t>(y * nc * 8 + x)]; t = colore(TAVOLOZZA_ACC[x / 8], (x % 8) * 0.01, y * 0.01, k.vernice); if (((t >> 12) & 7) == CRISTALLO) t = static_cast<std::uint16_t>((t & 0xf0ff) | k.vernice.vetri << 8); }
    for (int i = 0; i < nr; ++i) {                 // specchietti, ali, interni e sedili di chi li ha voluti diversi
      const std::string& v = k.sc.veste.di(RIVESTITI[i] + 1);
      for (int y = 0; y < 8; ++y) for (int x = 0; x < 8; ++x) q.mip[0][static_cast<size_t>(y * nc * 8 + (nt + i) * 8 + x)] = v == "fibra" ? colore("FIBRA", x * 0.01, y * 0.01, k.vernice) : v == "tinta" ? mano(k.vernice.prima, 8.4f) : i < 2 ? mano(scelta(k.sc.veste, RIVESTITI[i] + 1, ""), 8.4f) : piatto(scelta(k.sc.veste, RIVESTITI[i] + 1, ""));
    }
    m.fogli.push_back(q);
    m.fogli.push_back(q);                          // INTERNO: stessi colori, ma dal posto di guida non si disegna
    Foglio fo = m.fogli[0];                        // FODERA: il rovescio di tetto e montanti, coi vetri aperti
    for (auto& c : fo.mip[0]) c = ((c >> 12) & 7) == CRISTALLO && c != VUOTO ? VUOTO : c == VUOTO ? c : texel(GRIGIO, 2.6f);
    m.fogli.push_back(fo);
  }
  const auto tassello = [&](const std::string& c) {
    for (int i = 0; i < nr; ++i) if (c == RIVESTITI[i]) return P2{((nt + i) * 8 + 4.5) / (nc * 8), 0.5625};
    for (int i = 0; i < nt; ++i) if (c == TAVOLOZZA_ACC[i]) return P2{(i * 8 + 4.5) / (nc * 8), 0.5625};
    throw std::runtime_error("colore non ammesso per gli accessori: " + c);
  };

  Fabbrica g;
  const auto pv = [&](double x, double y, double s) { return Vec3{x, y, k.z0 - s}; };
  const auto pp = [&](double x, double y, double s) { return Vec3{x, y, k.z0 - k.piega(x, y, s)}; };          // la pelle, con muso e coda che girano
  const auto pa = [&](double x, double y, double s) { return Vec3{x, y, k.z0 - k.piega(x, y, s, false)}; };   // i pezzi montati sopra: seguono la pianta, non il profilo
  for (size_t i = 0; i + 1 < st.size(); ++i) {
    if (st[i + 1] - st[i] < 1e-4) {                // uno scalino fra due punti alla stessa ascissa: se non c'è salto non serve
      double salto = 0;
      for (size_t j = 0; j < NS; ++j) salto = std::max(salto, std::hypot(sez[i][j].a - sez[i + 1][j].a, sez[i][j].b - sez[i + 1][j].b));
      if (salto < 0.002) { sez[i + 1] = sez[i]; st[i + 1] = st[i]; continue; }
    }
    for (size_t j = 0; j + 1 < NS; ++j)
      for (int l = 0; l < 2; ++l) {
        const double sg = l ? -1 : 1, v0 = giro_di(j), v1 = giro_di(j + 1);
        const Vec3 a = pp(sg * sez[i][j].a, sez[i][j].b, st[i]), b = pp(sg * sez[i][j + 1].a, sez[i][j + 1].b, st[i]), c = pp(sg * sez[i + 1][j + 1].a, sez[i + 1][j + 1].b, st[i + 1]), d = pp(sg * sez[i + 1][j].a, sez[i + 1][j].b, st[i + 1]);
        const P2 ua{arco[i] / tot, v0}, ub{arco[i] / tot, v1}, uc{arco[i + 1] / tot, v1}, ud{arco[i + 1] / tot, v0};
        const Vec3 centro = pv(0, (sez[i][0].b + sez[i][NS - 1].b) / 2, (st[i] + st[i + 1]) / 2), fuori = (a + b + c + d) * 0.25 - centro;
        g.tri(a, b, c, ua, ub, uc, l, fuori); g.tri(a, c, d, ua, uc, ud, l, fuori);
        if (abitata && j >= 4 * FITTO && st[i] > cab[0] - 0.05 && st[i + 1] < cab[3] + 0.05) {      // il cielo dell'abitacolo, visto da dentro
          const Vec3 o = normale(fuori) * 0.012;
          g.tri(a - o, b - o, c - o, ua, ub, uc, FODERA, fuori * -1); g.tri(a - o, c - o, d - o, ua, uc, ud, FODERA, fuori * -1);
        }
      }
  }
  for (int c = 0; c < 2; ++c) {                    // chiusure davanti e dietro, a colonne: anche loro girano verso gli angoli
    const auto& q = c ? sez.back() : sez.front();
    const double s = c ? k.L : 0;
    const Vec3 fuori{0, 0, c ? -1.0 : 1.0};
    constexpr int COL = 12;
    const auto uv = [&](double x, double y) { return P2{(x + 1.1) / 2.2, (1.1 - y) / 1.1}; };
    for (size_t j = 0; j + 1 < NS; ++j)
      for (int i = 0; i < COL; ++i) {
        const double u0 = 2.0 * i / COL - 1, u1 = 2.0 * (i + 1) / COL - 1, x00 = q[j].a * u0, x01 = q[j].a * u1, x10 = q[j + 1].a * u0, x11 = q[j + 1].a * u1, y0 = q[j].b, y1 = q[j + 1].b;
        const Vec3 a = pp(x00, y0, s), b = pp(x01, y0, s), d = pp(x11, y1, s), e = pp(x10, y1, s);
        g.tri(a, b, d, uv(x00, y0), uv(x01, y0), uv(x11, y1), 2 + c, fuori); g.tri(a, d, e, uv(x00, y0), uv(x11, y1), uv(x10, y1), 2 + c, fuori);
      }
  }
  if (archi) {                                     // il labbro del passaruota, e il buio dentro
    const P2 n = tassello("NERO");
    const auto u_di = [&](double s) { const size_t i = std::min(st.size() - 2, static_cast<size_t>(std::max<std::ptrdiff_t>(0, std::upper_bound(st.begin(), st.end(), s) - st.begin() - 1))); return (arco[i] + (arco[i + 1] - arco[i]) * satura((s - st[i]) / std::max(1e-9, st[i + 1] - st[i]))) / tot; };
    for (int l = 0; l < 2; ++l)
      for (int a = 0; a < 2; ++a) {
        const double sg = l ? -1 : 1, s = a ? k.assale_p : k.assale_a, bocca = a ? archi_p : archi_a, r = bocca + 0.02, h = a ? rp : ra;
        const double x = (a ? k.sc.dim.carreggiata_post : k.sc.dim.carreggiata_ant) / 2 - f.n.at("gomme")[static_cast<size_t>(a)] / 2 - 0.05;
        const auto sulla = [&](double t, double rr, double fuori, Vec3& p, P2& uv) {      // un punto della pelle attorno alla ruota
          const double y = std::max(h + rr * std::sin(t), f.c.at("fondo")(s) + 0.045), ss = std::clamp(s + rr * std::cos(t), 0.02, k.L - 0.02);
          auto pe = k.pelle(ss, y);
          const double q = std::clamp(k.dritto(pe.x, y, ss), 0.0, k.L);
          pe = k.pelle(q, y);
          p = pp(sg * (pe.x + fuori), y, q); uv = {u_di(q), pe.v};
        };
        constexpr int SP = 22;
        for (int i = 0; i < SP; ++i) {
          const double giu = std::asin(std::clamp((h - f.c.at("fondo")(s) - 0.045) / bocca, 0.0, 0.95)), t0 = -giu + (PI + 2 * giu) * i / SP, t1 = -giu + (PI + 2 * giu) * (i + 1) / SP;
          Vec3 e0, e1, f0, f1; P2 u0, u1, w;
          sulla(t0, bocca + 0.032, 0.001, e0, u0); sulla(t1, bocca + 0.032, 0.001, e1, u1); sulla(t0, bocca - 0.002, 0.013, f0, w); sulla(t1, bocca - 0.002, 0.013, f1, w);
          P2 v0, v1; Vec3 z;
          sulla(t0, bocca + 0.014, 0, z, v0); sulla(t1, bocca + 0.014, 0, z, v1);
          g.tri(e0, e1, f1, v0, v1, v1, l, {sg, 0, 0}); g.tri(e0, f1, f0, v0, v1, v0, l, {sg, 0, 0});
          const Vec3 dentro{-sg * 0.032, 0, 0}, dn = pv(sg * x, h, s) - (f0 + f1) * 0.5;
          g.tri(f0, f1, f1 + dentro, v0, v1, v1, l, {0, dn.y, dn.z}); g.tri(f0, f1 + dentro, f0 + dentro, v0, v1, v0, l, {0, dn.y, dn.z});
        }
        for (int i = 0; i < 16; ++i) {
          const double t0 = PI * i / 16, t1 = PI * (i + 1) / 16;
          const Vec3 c = pv(sg * x, h, s), p = pv(sg * x, h + r * std::sin(t0), s + r * std::cos(t0)), q = pv(sg * x, h + r * std::sin(t1), s + r * std::cos(t1));
          g.tri(c, p, q, n, n, n, INTERNO, {sg, 0, 0});
          const auto orlo = [&](double t) { Vec3 o; P2 w; sulla(t, r, -0.028, o, w); return o; };      // il bordo esterno resta sotto la lamiera
          const Vec3 pf = orlo(t0), qf = orlo(t1), dn = c - (p + q) * 0.5;
          g.tri(p, q, qf, n, n, n, INTERNO, dn); g.tri(p, qf, pf, n, n, n, INTERNO, dn);
        }
        for (const double v : {-1.0, 1.0}) {       // davanti e dietro la ruota, sotto il mozzo: senza queste pareti si vedrebbe il prato
          Vec3 su, giu; P2 w;
          sulla(v > 0 ? 0 : PI, r, -0.028, su, w);
          const double yb = f.c.at("fondo")(std::clamp(s + v * r, 0.0, k.L)) + 0.005;
          giu = su; giu.y = yb;
          const Vec3 a0 = pv(sg * x, h, s + v * r), a1 = pv(sg * x, yb, s + v * r), dn{0, 0, v};
          g.tri(a0, a1, giu, n, n, n, INTERNO, dn); g.tri(a0, giu, su, n, n, n, INTERNO, dn);
        }
        const Vec3 c0 = pv(sg * x, k.sc.dim.luce, s - r), c1 = pv(sg * x, k.sc.dim.luce, s + r), c2 = pv(sg * x, h, s + r), c3 = pv(sg * x, h, s - r);
        g.tri(c0, c1, c2, n, n, n, INTERNO, {sg, 0, 0}); g.tri(c0, c2, c3, n, n, n, INTERNO, {sg, 0, 0});
      }
  }
  // una scatola coi bordi smussati, o un uovo: serve a specchi, sedili, caschi
  const auto uovo = [&](const Vec3& o, const Vec3& r, double squadro, const Quat& gira, P2 c, int foglio, int n1 = 8, int n2 = 12) {
    const auto q = [&](int i, int j) {
      const double a = PI * i / n1, e = 2 * PI * j / n2;
      Vec3 d{std::sin(a) * std::cos(e), std::cos(a), std::sin(a) * std::sin(e)};
      const double lungo = std::pow(std::pow(std::fabs(d.x), squadro) + std::pow(std::fabs(d.y), squadro) + std::pow(std::fabs(d.z), squadro), 1 / squadro);
      return o + gira.ruota({d.x / lungo * r.x, d.y / lungo * r.y, d.z / lungo * r.z});
    };
    for (int i = 0; i < n1; ++i) for (int j = 0; j < n2; ++j) { const Vec3 p = q(i, j), t = q(i + 1, j), s = q(i + 1, j + 1), w = q(i, j + 1), fu = (p + t + s + w) * 0.25 - o; g.tri(p, t, s, c, c, c, foglio, fu); g.tri(p, s, w, c, c, c, foglio, fu); }
  };
  if (abitata) arreda(k, g, uovo, tassello, pv);
  for (Prisma p : f.prismi) {
    if (p.ala >= 0 && k.sc.reg.ala[p.ala] != 0) {  // più carico: il bordo d'uscita sale
      P2 o{0, 0};
      for (const auto& q : p.p) { o.a += q.a / static_cast<double>(p.p.size()); o.b += q.b / static_cast<double>(p.p.size()); }
      const double c = std::cos(k.sc.reg.ala[p.ala]), n = std::sin(k.sc.reg.ala[p.ala]);
      for (auto& q : p.p) q = {o.a + (q.a - o.a) * c - (q.b - o.b) * n, o.b + (q.b - o.b) * c + (q.a - o.a) * n};
    }
    for (int l = 0; l < (p.x0 >= 0 ? 2 : 1); ++l) {
      const double sg = l ? -1 : 1;
      const P2 c = tassello(p.col);
      P2 med{0, 0};
      for (const auto& q : p.p) { med.a += q.a / static_cast<double>(p.p.size()); med.b += q.b / static_cast<double>(p.p.size()); }
      const Vec3 mz = pv(sg * (p.x0 + p.x1) / 2, med.b, med.a);
      for (size_t i = 0; i < p.p.size(); ++i) {
        const auto &a = p.p[i], &b = p.p[(i + 1) % p.p.size()];
        const int fette = std::fabs(p.x1 - p.x0) > 0.25 ? 8 : 1;
        for (int z = 0; z < fette; ++z) {
          const double xa = p.x0 + (p.x1 - p.x0) * z / fette, xb = p.x0 + (p.x1 - p.x0) * (z + 1) / fette;
          const Vec3 a0 = pa(sg * xa, a.b, a.a), b0 = pa(sg * xa, b.b, b.a), a1 = pa(sg * xb, a.b, a.a), b1 = pa(sg * xb, b.b, b.a), fu = (pv(0, a.b, a.a) + pv(0, b.b, b.a)) * 0.5 - pv(0, mz.y, k.z0 - mz.z);
          g.tri(a0, b0, b1, c, c, c, 4, fu); g.tri(a0, b1, a1, c, c, c, 4, fu);
        }
        if (i >= 1 && i + 1 < p.p.size()) {
          const auto &o = p.p[0], &d = p.p[i + 1], &e = p.p[i];
          for (const double x : {p.x0, p.x1}) g.tri(pa(sg * x, o.b, o.a), pa(sg * x, e.b, e.a), pa(sg * x, d.b, d.a), c, c, c, 4, Vec3{sg * x, 0, 0} - Vec3{sg * (p.x0 + p.x1) / 2, 0, 0});
        }
      }
    }
  }
  for (const auto& b : f.sfere) {
    for (int l = 0; l < (b.x > 0.01 ? 2 : 1); ++l) uovo(pv(l ? -b.x : b.x, b.y, b.s), {b.rx, b.ry, b.rs}, b.squadro, Quat{}, tassello(b.col), 4);
  }
  for (const auto& d : f.dischi) {
    for (int l = 0; l < (d.x > 0.01 ? 2 : 1); ++l) {
      const double sg = l ? -1 : 1;
      const Vec3 o = pv(sg * d.x, d.y, d.s), n = Vec3{sg * d.guarda.x, d.guarda.y, d.guarda.z}, su = normale(Vec3{0, 1, 0} - n * n.y, {0, 0, 1}), la = cross(su, n);
      const P2 cl = tassello(d.col), co = tassello(d.orlo), cs{cl.a - 4.0 / (nc * 8), cl.b};      // cs: la prima colonna del tassello, la riga più scura della lente
      constexpr int S = 20;
      const auto pt = [&](double r, int i, double avanti) { const double a = 2 * PI * i / S; return o + (su * std::cos(a) + la * std::sin(a)) * r + n * avanti; };
      for (int i = 0; i < S; ++i) {
        const auto anello = [&](double r0, double a0, double r1, double a1, P2 c, const Vec3& verso) {
          const Vec3 p = pt(r0, i, a0), q = pt(r0, i + 1, a0), s = pt(r1, i + 1, a1), t = pt(r1, i, a1);
          g.tri(p, q, s, c, c, c, 4, verso); g.tri(p, s, t, c, c, c, 4, verso);
        };
        const Vec3 r = pt(1, i, 0) - o;
        anello(d.r * 1.14, -0.05, d.r * 1.12, 0.004, co, r); anello(d.r * 1.12, 0.004, d.r * 1.00, 0.010, co, n); anello(d.r * 1.00, 0.010, d.r * 0.97, 0.002, co, r * -1);
        anello(d.r * 0.97, 0.002, d.r * 0.80, d.bomba * 0.42, cs, n); anello(d.r * 0.80, d.bomba * 0.42, d.r * 0.55, d.bomba * 0.72, cl, n); anello(d.r * 0.55, d.bomba * 0.72, 0, d.bomba, cl, n);
      }
    }
  }
  for (const auto& u : f.tubi) {
    for (int l = 0; l < (u.x > 0.01 ? 2 : 1); ++l) {
      const double sg = l ? -1 : 1;
      const P2 c = tassello(u.col), n = tassello("NERO");
      constexpr int S = 10;
      const auto pt = [&](double r, int i, double s) { const double a = 2 * PI * i / S; return pv(sg * u.x + r * std::sin(a), u.y + r * std::cos(a), s); };
      for (int i = 0; i < S; ++i) {
        const Vec3 fu = pt(1, i, 0) - pv(sg * u.x, u.y, 0), dietro{0, 0, -1};
        const auto fascia = [&](double r0, double s0, double r1, double s1, P2 q, const Vec3& v) { const Vec3 a = pt(r0, i, s0), b = pt(r0, i + 1, s0), d = pt(r1, i + 1, s1), e = pt(r1, i, s1); g.tri(a, b, d, q, q, q, 4, v); g.tri(a, d, e, q, q, q, 4, v); };
        fascia(u.r, u.s0, u.r, u.s1, c, fu); fascia(u.r, u.s1, u.r * 0.80, u.s1, c, dietro); fascia(u.r * 0.80, u.s1, u.r * 0.78, u.s1 - 0.05, n, fu * -1); fascia(u.r * 0.78, u.s1 - 0.05, 0, u.s1 - 0.05, n, dietro);
      }
    }
  }
  g.salda(m, f.n.count("spigolo") ? f.n.at("spigolo")[0] : 34);
  for (auto& q : m.fogli) if (q.w > 200) q.mipmappe();
  segna_vetri(m);
  return m;
}

// Chi guida, visto da fuori: casco con la visiera, spalle, braccia verso il volante.
Modello pilota(const Forma& f, double z0, const Tinte& t_, const Livrea& tuta) {
  Modello m;
  const std::array<std::uint16_t, 4> col{mano(t_.casco, 8.4f), mano(t_.fascia, 8.0f), texel(GRIGIO, 1.0f, LUCIDO), piatto(tuta)};      // casco, striscia, visiera, tuta
  Foglio q = foglio(32, 8);
  for (int y = 0; y < 8; ++y) for (int x = 0; x < 32; ++x) q.mip[0][static_cast<size_t>(y * 32 + x)] = col[static_cast<size_t>(x / 8)];
  m.fogli.push_back(q);
  Fabbrica g;
  const auto t = [](int i) { return P2{(i * 8 + 4.5) / 32, 0.5625}; };
  const auto& o = f.n.at("occhi");
  const Vec3 testa{o.size() > 2 ? o[2] : 0, o[1] - 0.005, z0 - o[0] - 0.06};
  const auto palla = [&](const Vec3& c, const Vec3& r, const Quat& gira, const auto& tinta_) {
    const auto p = [&](int i, int j) { const double a = PI * i / 10, e = 2 * PI * j / 14; return c + gira.ruota({r.x * std::sin(a) * std::cos(e), r.y * std::cos(a), r.z * std::sin(a) * std::sin(e)}); };
    for (int i = 0; i < 10; ++i) for (int j = 0; j < 14; ++j) { const Vec3 a = p(i, j), b = p(i + 1, j), d = p(i + 1, j + 1), e = p(i, j + 1), fu = (a + b + d + e) * 0.25 - c; const P2 u = t(tinta_(fu)); g.tri(a, b, d, u, u, u, 0, fu); g.tri(a, d, e, u, u, u, 0, fu); }
  };
  palla(testa, {0.118, 0.130, 0.140}, Quat{}, [](const Vec3& d) { return d.z > 0.055 && d.y > -0.035 && d.y < 0.055 ? 2 : std::fabs(d.x) < 0.030 && d.y > 0 ? 1 : 0; });
  palla(testa + Vec3{0, -0.33, -0.10}, {0.215, 0.21, 0.12}, Quat::asse({1, 0, 0}, -0.25), [](const Vec3&) { return 3; });
  for (const double s : {-1.0, 1.0}) palla(testa + Vec3{s * 0.17, -0.30, 0.17}, {0.048, 0.050, 0.20}, Quat::asse({0, 1, 0}, -s * 0.18), [](const Vec3&) { return 3; });
  g.salda(m, 60);
  return m;
}

Modello ruota(const Forma& f, double R, double larga, int asse, bool mossa, const Tinte& ti, const Veste& ve, bool liscia_) {
  Modello m;
  const std::string& tipo = f.parola.at("cerchio");
  const auto& n = f.n.at("cerchio");               // razze, livello, raggio ant, raggio post, [oro]
  const double rc = n[static_cast<size_t>(2 + asse)] / R, razze = n[0];
  const std::string &vc = ve.di("cerchi_colore"), &vb = ve.di("bordo"), &vg = ve.di("gomme");
  const Livrea serie_{n.size() > 4 && n[4] > 0 ? ARANCIO : GRIGIO, static_cast<float>(n[1])}, razza = vc == "tinta" ? ti.prima : scelta(ve, "cerchi_colore", "", serie_), labbro = vb == "lucido" ? Livrea{GRIGIO, 11.6f} : vb == "secondo" ? ti.seconda : vb == "unito" ? razza : vc.empty() ? serie_ : Livrea{GRIGIO, std::max(8.0f, serie_.chiaro)};
  const Rampa metallo = razza.rampa;
  const float chiaro = razza.chiaro;
  constexpr int D = 256;
  Foglio q = foglio(D, D), g = foglio(64, 32);
  const double canale = f.n.count("incavo") ? f.n.at("incavo")[static_cast<size_t>(asse)] : 0.03;      // m, quanto il disco sta dentro al bordo
  const double cd = canale > 0.05 ? 0.80 : 0.90;     // dove finisce il canale e comincia il disco, in parti di cerchio
  std::vector<float> pieno(D * D), alto(D * D);
  static const double larga_testo = grafica::larga("STUNTS");
  const auto dove = [&](int x, int y) { const double dx = (x + 0.5) / D * 2 - 1, dy = 1 - (y + 0.5) / D * 2; return std::array<double, 4>{dx, dy, std::hypot(dx, dy) / rc, std::atan2(dx, dy)}; };
  for (int y = 0; y < D; ++y)
    for (int x = 0; x < D; ++x) {
      const auto [dx, dy, c, a] = dove(x, y);
      const size_t i = static_cast<size_t>(y * D + x);
      if (c > 1) continue;
      const double giro = a / (2 * PI) + 1, fase = giro * razze - std::floor(giro * razze), k = std::fabs(fase - 0.5) * 2, r = c / cd, largo = k * r * PI / razze;      // k: 0 al centro della razza; largo: distanza dalla sua mezzeria
      double p = 1;                                // quanto metallo c'è, coi bordi un po' tondi
      const auto morbido = [](double d) { return satura(0.5 + d * 14); };
      if (r < 1) {
        if (tipo == "fori") p = morbido(std::hypot((1 - k) * PI / razze * 0.62, r - 0.62) - std::min(0.21, 1.05 / razze));
        else if (tipo == "stella") p = morbido(0.25 - 0.05 * r - largo);
        else if (tipo == "doppie") p = morbido(0.085 - std::fabs(largo - 0.135 * (0.55 + 0.45 * r)));      // due razze strette affiancate
        else if (tipo == "tre") p = morbido(0.40 - 0.16 * r - largo);
        else if (tipo == "lama") { const double z = giro * razze + r * 0.42, e = std::fabs(z - std::floor(z) - 0.5) * 2 * r * PI / razze; p = morbido(0.11 + 0.13 * r - e); }      // razze che curvano nel verso del giro
        else if (tipo == "petali") p = morbido(std::hypot((1 - k) * PI / razze * r * 1.05, (r - 0.60) * 0.72) - 0.155);      // aperture a goccia
        else if (tipo == "razze") p = morbido(0.56 * r * PI / razze - largo);
        else if (tipo == "piena" || tipo == "slick") p = r > 0.60 && r < 0.80 ? morbido(0.45 * r * PI / razze - (r * PI / razze - largo)) < 0.5 ? 1 : 1 - morbido(0.10 - std::fabs(r - 0.70)) : 1;
        else if (tipo == "rete") { const double s1 = std::fabs(std::fmod(giro * razze + r * 1.6, 1.0) - 0.5), s2 = std::fabs(std::fmod(giro * razze - r * 1.6 + 8, 1.0) - 0.5); p = satura((0.17 - std::min(s1, s2)) * 14); }
        else if (tipo == "turbina") p = morbido((0.58 - std::fmod(giro * razze + r * 0.5, 1.0)) * r * 2.4 / razze * 2);
        if (r > 0.93) p = 1;
        if (r < 0.25) p = 1;
        if (mossa && r >= 0.25 && r < 0.93) p = tipo == "piena" || tipo == "slick" ? 0.88 : tipo == "fori" ? 0.72 : 0.55;
      }
      pieno[i] = static_cast<float>(p);
      alto[i] = static_cast<float>(p * (r < 0.25 ? 1.25 : 1.0) + (r > 0.93 && r < 1 ? 0.35 : 0) - (r < 0.12 ? 0.4 : 0));
    }
  for (int y = 0; y < D; ++y)
    for (int x = 0; x < D; ++x) {
      const auto [dx, dy, c, a] = dove(x, y);
      const size_t i = static_cast<size_t>(y * D + x);
      const double rr = c * rc, r = c / cd;
      std::uint16_t t;
      if (c > 1) {                                 // il fianco della gomma: cordolo, scritte in rilievo, spalla
        float l = c < 1.025 ? 0.5f : 1.9f;
        if (std::fabs(rr - 0.955) < 0.010) l += 1.0f; else if (std::fabs(rr - (rc + 1) / 2 - 0.02) < (1 - rc) * 0.13 && std::fmod(a + 7, PI) < 1.15 && a_caso(static_cast<int>((a + 4) * 26), 3, 9) > 0.35f && !mossa) l += 0.8f;
        const bool lettere = std::fabs(c - 1.17) < 0.045 && std::fabs(std::fmod(a + 7, PI) - 1.57) < 0.55;
        if (liscia_ && vg.empty() && lettere) l += 10;
        t = texel(GRIGIO, l);
        const double giu = (rr - rc) / (1 - rc);   // 0 al cerchio, 1 al battistrada
        if (vg == "scritte" || vg == "gialle") {   // le lettere girano attorno alla gomma, due volte
          const double alta = (1 - rc) * 0.46, arco = std::fmod(a + 7, PI) * (rc + 1) / 2 / alta;
          const std::string testo = "STUNTS";
          const double u = arco - (PI * (rc + 1) / 2 / alta - larga_testo) / 2;
          if (mossa ? std::fabs(giu - 0.52) < 0.23 : dal_tratto(testo, u, (giu - 0.29) / 0.46) < 0.095) t = mossa ? texel(GRIGIO, 3.6f) : vg == "gialle" ? texel(ARANCIO, 11.6f) : texel(GRIGIO, 12.6f);
        } else if (vg == "banda" && giu > 0.24 && giu < 0.56) t = texel(GRIGIO, 13.0f);
        else if ((vg == "rosso" || vg == "giallo") && giu > 0.40 && giu < 0.53) t = vg == "rosso" ? texel(ROSSO, 8.0f) : texel(ARANCIO, 11.4f);
      } else if (c > 0.955) t = texel(labbro.rampa, labbro.chiaro + 2.2f - (c > 0.985 ? 3.0f : 0.0f), LUCIDO);      // il bordo tornito
      else if (r > 1) {                            // il canale: più scuro in fondo, coi bulloni se il cerchio è scomponibile
        t = texel(labbro.rampa, 2.2f + std::max(1.0f, labbro.chiaro - 4.0f) * static_cast<float>(std::pow((r - 1) / (0.955 / cd - 1), 1.6)), OPACO);
        if (canale > 0.05 && std::fabs(r - 1.05) < 0.022 && std::fmod((a / (2 * PI) + 1) * 20, 1.0) < 0.36 && !mossa) t = texel(GRIGIO, 13);
      } else {
        const auto h = [&](int xx, int yy) { return alto[static_cast<size_t>(std::clamp(yy, 0, D - 1) * D + std::clamp(xx, 0, D - 1))]; };
        const float bordo = (h(x + 2, y + 2) - h(x - 2, y - 2)) * 3.4f, disco = r > 0.34 && r < 0.86 ? 4.4f + (std::fmod(r * 16, 1.0) < 0.3 ? -0.7f : 0.0f) : 1.0f;      // luce da in alto a sinistra; dietro, il disco del freno
        const float lu = chiaro - static_cast<float>(1 - r) * 1.6f + static_cast<float>(dy) * 1.2f + bordo;
        t = pieno[i] < 0.5f && !mossa ? texel(GRIGIO, disco - 1.6f * pieno[i]) : texel(metallo, pieno[i] * (lu - 1.2f) + (1 - pieno[i]) * disco, LUCIDO);
        if (r < 0.12) t = texel(GRIGIO, 2.4f + 1.5f * static_cast<float>(dy > 0)); else if (r < 0.235 && std::fabs(r - 0.18) < 0.032 && std::fmod((a / (2 * PI) + 1) * 5, 1.0) < 0.24 && !mossa) t = texel(GRIGIO, 1.6f);
      }
      q.mip[0][i] = t;
    }
  for (int y = 0; y < 32; ++y)
    for (int x = 0; x < 64; ++x) {
      const bool solco = y == 9 || y == 16 || y == 23, taglio = ((x + (y < 16 ? y : 32 - y) / 2) % 8) == 0;
      g.mip[0][static_cast<size_t>(y * 64 + x)] = texel(GRIGIO, liscia_ ? 1.9f : mossa ? 2.0f - (solco ? 1.2f : 0.0f) : solco || taglio ? 0.5f : 2.4f);
    }
  m.fogli = {q, g};
  Fabbrica b;
  constexpr int S = 32;
  const double w = larga / 2;
  const std::array<P2, 6> prof{P2{w * 0.90, rc * R}, {w, rc * R + (R - rc * R) * 0.35}, {w, R * 0.945}, {w * 0.90, R}, {-w * 0.90, R}, {-w, R * 0.93}};
  const auto pt = [&](double x, double r, int i) { const double a = 2 * PI * i / S; return Vec3{x, r * std::cos(a), r * std::sin(a)}; };
  const auto uv = [&](const Vec3& p) { return P2{0.5 + p.z / R / 2 * 0.999, 0.5 - p.y / R / 2 * 0.999}; };
  for (int i = 0; i < S; ++i) {
    // il cerchio ha una profondità vera: bordo, canale che scende, disco, mozzo che torna in fuori
    const double xb = w * 0.90, xd = std::max(-w * 0.2, xb - canale), xm = xd + std::min(0.025, canale * 0.5);
    const std::array<P2, 5> cer{P2{xb, rc * R}, {xb, rc * R * 0.955}, {xd, rc * R * cd}, {xd - 0.004, rc * R * cd * 0.35}, {xm, rc * R * cd * 0.22}};
    for (size_t j = 0; j + 1 < cer.size(); ++j) {
      const Vec3 a0 = pt(cer[j].a, cer[j].b, i), a1 = pt(cer[j].a, cer[j].b, i + 1), c0 = pt(cer[j + 1].a, cer[j + 1].b, i), c1 = pt(cer[j + 1].a, cer[j + 1].b, i + 1);
      b.tri(a0, a1, c1, uv(a0), uv(a1), uv(c1), 0, {1, 0, 0}); b.tri(a0, c1, c0, uv(a0), uv(c1), uv(c0), 0, {1, 0, 0});
    }
    { const Vec3 c{xm, 0, 0}, o0 = pt(xm, rc * R * cd * 0.22, i), o1 = pt(xm, rc * R * cd * 0.22, i + 1); b.tri(c, o0, o1, uv(c), uv(o0), uv(o1), 0, {1, 0, 0}); }
    for (size_t j = 0; j + 1 < prof.size(); ++j) {
      const Vec3 a0 = pt(prof[j].a, prof[j].b, i), a1 = pt(prof[j].a, prof[j].b, i + 1), c0 = pt(prof[j + 1].a, prof[j + 1].b, i), c1 = pt(prof[j + 1].a, prof[j + 1].b, i + 1);
      const Vec3 fu = (a0 + a1 + c0 + c1) * 0.25 + Vec3{j < 2 ? 5.0 : j == 4 ? -5.0 : 0.0, 0, 0};
      if (j == 3) { const double u0 = (i % 8) / 8.0, u1 = u0 + 1 / 8.0; b.tri(a0, a1, c1, {u0, 0.02}, {u1, 0.02}, {u1, 0.98}, 1, fu); b.tri(a0, c1, c0, {u0, 0.02}, {u1, 0.98}, {u0, 0.98}, 1, fu); }
      else { b.tri(a0, a1, c1, uv(a0), uv(a1), uv(c1), 0, fu); b.tri(a0, c1, c0, uv(a0), uv(c1), uv(c0), 0, fu); }
    }
    const Vec3 r0 = pt(-w, R * 0.93, i), r1 = pt(-w, R * 0.93, i + 1), rc0{-w * 0.6, 0, 0};
    b.tri(rc0, r0, r1, {0.5, 0.02}, {0.5, 0.02}, {0.5, 0.02}, 0, {-1, 0, 0});
  }
  b.salda(m, 40);
  for (auto& t : m.fogli) t.mipmappe();
  return m;
}

// Un tubo schiacciato come un'ala, dal telaio alla ruota: il modello parte dall'attacco al telaio, attorno a cui gira.
Modello tubo(const Vec3& fino, double grosso) {
  Modello m;
  Foglio g{8, 8, {std::vector<std::uint16_t>(64, texel(GRIGIO, 5.6f, LUCIDO))}};
  m.fogli = {g};
  Fabbrica b;
  const Vec3 d = normale(fino), avanti = normale(Vec3{0, 0, 1} - d * d.z), su = cross(avanti, d);
  const std::array<Vec3, 4> giro{avanti * grosso, su * (grosso * 0.42), avanti * -grosso, su * (-grosso * 0.42)};
  for (size_t i = 0; i < 4; ++i) {
    const Vec3 a = giro[i], c = giro[(i + 1) % 4], fu = a + c;
    b.tri(a, c, fino + c, {0.5, 0.5}, {0.5, 0.5}, {0.5, 0.5}, 0, fu);
    b.tri(a, fino + c, fino + a, {0.5, 0.5}, {0.5, 0.5}, {0.5, 0.5}, 0, fu);
  }
  b.salda(m, 50);
  for (auto& t : m.fogli) t.mipmappe();
  return m;
}

}  // namespace

// Le due sagome che si possono rivestire: quelle che sporgono accanto al parabrezza, e quelle che stanno sopra la coda
namespace {
template <class V, class F> void togli(V& v, const F& si_vede) { v.erase(std::remove_if(v.begin(), v.end(), [&](const auto& q) { return !si_vede(q.solo); }), v.end()); }
void rivesti(Forma& f, const Scheda& s) {
  const bool specchi = !s.veste.di("specchi").empty(), ali = !s.veste.di("ali").empty();
  static const std::set<std::string> GUSCIO = {"VERNICE", "SCURA", "NERO", "LACCA", "GRIGIO", "FIBRA", "BIANCO", "ROSSO", "BLU", "AZZURRO", "SECONDA", "TERZA", "GIALLO", "VERDE"};
  const double c0 = s.rob.cabina[0], c3 = s.rob.cabina[3];
  const auto alto = [&](double q) { return f.c.at("alto")(std::clamp(q, 0.0, s.dim.lunghezza)); };
  const auto specchio = [&](double q, double y, double x) { return q > c0 - 0.35 && q < c0 + 1.0 && x > f.c.at("largo_cintura")(q) * 0.88 && y > f.c.at("cintura")(q) - 0.06; };
  for (auto& p : f.prismi) {
    if (!GUSCIO.count(p.col)) continue;
    double a = 0, b = 0;
    for (const auto& q : p.p) { a += q.a / static_cast<double>(p.p.size()); b += q.b / static_cast<double>(p.p.size()); }
    if (specchi && p.x1 - p.x0 < 0.30 && specchio(a, b, (p.x0 + p.x1) / 2)) p.col = "@specchi";
    else if (ali && (p.ala >= 0 || (a > std::max(c3 - 0.25, s.dim.lunghezza * 0.72) && b > alto(a) - 0.03))) p.col = "@ali";
  }
  if (specchi) for (auto& p : f.sfere) if (GUSCIO.count(p.col) && specchio(p.s, p.y, p.x)) p.col = "@specchi";
}
}  // namespace

Carrozzeria::Carrozzeria(const Scheda& come, const std::string& file, Livrea vernice, bool si_rompe, std::shared_ptr<const Corredo> corredo) {
  static const Corredo VUOTO_;
  const Corredo& c = corredo ? *corredo : VUOTO_;
  Scheda s = come;
  s.veste = ripulita(come, c, come.veste);         // un cerchio o una livrea che qui non ci sono (la mod è spenta, il file è scritto male) non fermano la corsa: resta quello di serie
  const Veste& ve = s.veste;
  Forma f = leggi(file);
  Tinte ti(vernice);
  ti.seconda = scelta(ve, "seconda", c.seconda); ti.terza = scelta(ve, "terza", c.terza);
  ti.casco = scelta(ve, "casco", c.casco); ti.fascia = scelta(ve, "casco_fascia", c.fascia, vernice);
  ti.gialli = ve.di("fari") == "gialli";
  { const auto& q = vetri_possibili(); for (size_t i = 1; i < q.size(); ++i) if (q[i].id == ve.di("vetri")) ti.vetri = static_cast<int>(VETRI_SPECIALI[i - 1]); }
  Forma sua;                                       // la livrea del corredo e gli accessori scelti, con le parole delle forme
  const auto aggiungi = [&](const Corredo::Pezzo& p) { std::string t; for (const auto& r : p.righe) t += r + "\n"; std::istringstream i(t); leggi_righe(i, c.file, p.da - 1, sua, true); };
  Costruttore k{f, s, ti, {}, 0, c};
  const std::string& liv = ve.di("livrea");
  if (liv.rfind("sua.", 0) == 0) { for (const auto& p : c.livree) if (liv.compare(4, std::string::npos, p.id) == 0) aggiungi(p); } else k.quale = std::max(0, quale_livrea(liv));
  const auto si_vede = [&](const Solo& q) {        // [livrea=0]: solo con la livrea di serie; [numero=0]: solo senza un numero proprio
    if (q.id.empty()) return true;
    int ora = 0;
    if (q.id == "livrea") ora = !liv.empty(); else if (q.id == "numero") ora = !ve.di("numero").empty(); else for (const auto& [id, n] : s.reg.montate) if (id == q.id) ora = n;
    return std::find(q.a.begin(), q.a.end(), ora) != q.a.end();
  };
  const auto sfoltisci = [&](Forma& q) { togli(q.lato, si_vede); togli(q.sopra, si_vede); togli(q.muso, si_vede); togli(q.coda, si_vede); togli(q.riga_lato, si_vede); togli(q.riga_sopra, si_vede); togli(q.riga_muso, si_vede); togli(q.riga_coda, si_vede); togli(q.prismi, si_vede); togli(q.sfere, si_vede); togli(q.dischi, si_vede); togli(q.tubi, si_vede); };
  sfoltisci(sua);
  k.sotto = {sua.lato, sua.sopra, sua.muso, sua.coda, sua.riga_lato, sua.riga_sopra, sua.riga_muso, sua.riga_coda};
  sfoltisci(f);
  rivesti(f, s);
  Forma pezzi; std::swap(sua, pezzi);
  for (const auto& a : c.accessori) for (const auto& p : a.posizioni) if (!p.id.empty() && ve.di("pezzo." + a.id) == p.id) aggiungi(p);
  sfoltisci(sua);
  const auto unisci = [](auto& a, const auto& b) { a.insert(a.end(), b.begin(), b.end()); };
  for (const Forma* q : {&pezzi, &sua}) { unisci(f.prismi, q->prismi); unisci(f.sfere, q->sfere); unisci(f.dischi, q->dischi); unisci(f.tubi, q->tubi); }
  unisci(f.lato, sua.lato); unisci(f.sopra, sua.sopra); unisci(f.muso, sua.muso); unisci(f.coda, sua.coda); unisci(f.riga_lato, sua.riga_lato); unisci(f.riga_sopra, sua.riga_sopra); unisci(f.riga_muso, sua.riga_muso); unisci(f.riga_coda, sua.riga_coda);
  // i cerchi: cambia il disegno, i raggi restano quelli dell'auto
  const bool liscia = f.parola.at("cerchio") == "slick";
  if (std::string q = ve.di("cerchi"); !q.empty()) {
    if (q.rfind("sua.", 0) == 0) { const std::string id = q.substr(4); q.clear(); for (const auto& e : c.cerchi) if (e.id == id) q = e.dice; }
    if (!q.empty()) {
      std::istringstream i(q);
      std::string tipo, r0, r1; i >> tipo >> r0 >> r1;
      auto n = f.n.at("cerchio");
      std::ostringstream o; o.imbue(std::locale::classic()); o << "cerchio " << tipo << ' ' << r0 << ' ' << (r1.empty() ? "9.6" : r1) << ' ' << n[2] << ' ' << n[3];
      std::string oro; i >> oro; if (!oro.empty()) o << " 1";
      std::istringstream l(o.str()); leggi_righe(l, c.file.empty() ? "cerchi" : c.file, 0, f);
    }
  }
  k.L = s.dim.lunghezza;
  if (f.n.at("sbalzo")[0] < 0 || f.n.at("sbalzo")[0] + s.dim.passo > k.L + 0.3) throw std::runtime_error(file + ": sbalzo: con il passo di " + s.breve + " le ruote finiscono fuori dall'auto");
  k.assale_a = f.n.at("sbalzo")[0]; k.assale_p = k.assale_a + s.dim.passo;
  k.z0 = k.assale_a + s.dim.passo / 2;
  Mappa mappa;
  scocca_ = scocca(k, si_rompe ? &mappa : nullptr);
  { const auto& q = finiture(); for (size_t i = 0; i < q.size(); ++i) if (q[i].id == ve.di("finitura") && !q[i].id.empty() && vernice.rampa == VERNICE) scocca_.finitura = static_cast<std::uint8_t>(i); }
  if (ve.di("cerchi_colore") != "tinta") {} else for (auto& a : ruota_) for (auto& b : a) b.finitura = scocca_.finitura;
  if (si_rompe) ammaccature_ = std::make_shared<Ammaccature>(scocca_, mappa, k.z0, s);
  for (double x = 0; x <= k.L + 1e-9; x += k.L / 40) contorno_.push_back({x, f.c.at("largo")(std::min(x, k.L))});
  for (double x = 0; x <= k.L + 1e-9; x += k.L / 80) fianco_.push_back({x, f.c.at("alto")(std::min(x, k.L)), f.c.at("fondo")(std::min(x, k.L))});
  passo_ = s.dim.passo;
  scoperte_ = f.n.count("ruote_scoperte") != 0;
  raggio_[0] = s.gom.raggio_ant; raggio_[1] = s.gom.raggio_post;
  carreggiata_[0] = s.dim.carreggiata_ant; carreggiata_[1] = s.dim.carreggiata_post;
  for (int a = 0; a < 2; ++a) { larga_[a] = f.n.at("gomme")[static_cast<size_t>(a)]; for (int b = 0; b < 2; ++b) ruota_[a][b] = ruota(f, raggio_[a], larga_[a], a, b == 1, ti, ve, liscia); }
  for (const auto& b : f.bracci) {
    Braccio q{b.asse, {b.x0, b.y0, k.z0 - b.s0}, b.x1 - b.x0, {}};
    for (int l = 0; l < 2; ++l) q.m[l] = tubo({(l ? 1 : -1) * (b.x1 - b.x0), b.y1 - b.y0, b.s0 - b.s1}, b.grosso / 2);
    bracci_.push_back(std::move(q));
  }
  if (!f.n.count("ruote_scoperte")) {
    const double s0 = s.rob.cabina[0] - 0.03, s1 = f.n.at("occhi")[0] - 0.30, y0 = f.c.at("alto")(s0) - 0.012, y1 = y0 - 0.05;
    vetro_.fogli = {Foglio{8, 8, {std::vector<std::uint16_t>(64, texel(GRIGIO, 1.3f))}}};
    Fabbrica b;
    constexpr int N = 8;
    for (int i = 0; i < N; ++i) {
      const auto q = [&](int j, double x, double y) { const double u = 2.0 * j / N - 1; return Vec3{u * f.c.at("largo_cintura")(x) * 0.94, y - 0.05 * u * u, k.z0 - x}; };
      b.tri(q(i, s0, y0), q(i + 1, s0, y0), q(i + 1, s1, y1), {0.5, 0.5}, {0.5, 0.5}, {0.5, 0.5}, 0, {0, 1, 0});
      b.tri(q(i, s0, y0), q(i + 1, s1, y1), q(i, s1, y1), {0.5, 0.5}, {0.5, 0.5}, {0.5, 0.5}, 0, {0, 1, 0});
    }
    if (s1 > s0 + 0.05) b.salda(vetro_, 60);
    for (auto& t : vetro_.fogli) t.mipmappe();
  }
  altezza_bar_ = s.massa.baricentro;
  if (!scoperte_ && s.rob.cabina[3] > s.rob.cabina[0] + 0.3) pilota_ = pilota(f, k.z0, k.vernice, scelta(s.veste, "tuta", c.tuta, {BLU, 4.6f}));
  regola(s);
  z_bar_ = s.dim.passo * (s.massa.anteriore - 0.5);             // il baricentro rispetto a metà passo
  const auto& o = f.n.at("occhi");                 // s, y, x
  occhi_ = {o.size() > 2 ? o[2] : 0, o[1], k.z0 - o[0]};
  const double yc = f.c.at("cintura")(k.L * 0.5), yt = f.c.at("alto")(k.assale_a + s.dim.passo * 0.5);
  double c0 = k.L, c1 = 0;
  for (double x = 0; x < k.L; x += 0.05) if (f.c.at("alto")(x) > (yc + yt) / 2) { c0 = std::min(c0, x); c1 = std::max(c1, x); }
  ombra_ = {{}, {}, k.L / 2, s.dim.larghezza / 2 - 0.05, s.dim.luce, yc, yt, k.z0 - c1, k.z0 - c0, f.c.at("largo_tetto")(k.L * 0.5) + 0.08};
}

void Carrozzeria::istanze(const Veicolo& v, std::vector<Istanza>& dove, bool freni, bool fari, bool da_dentro) const {
  const Vec3 base = v.pos + v.q.ruota({0, -altezza_bar_, -z_bar_});
  const bool guasta = ammaccature_ && !v.danni.intatta() && !ammaccature_->modello().t.empty();
  dove.push_back({guasta ? &ammaccature_->modello() : &scocca_, base, v.q, freni, v.marcia < 0, fari, da_dentro});
  if (!da_dentro && !pilota_.t.empty()) dove.push_back({&pilota_, base, v.q});
  if (guasta)                                      // cofani e portiere rimasti appesi alle cerniere
    for (const auto& k : ammaccature_->sciolti())
      for (const auto& s : v.sportelli.tutti) if (s.chi == k.che) {
        const Vec3 asse = s.chi == Pezzo::cofano || s.chi == Pezzo::cofano_post ? Vec3{1, 0, 0} : Vec3{0, 1, 0};
        const double verso = s.chi == Pezzo::cofano || s.chi == Pezzo::porta_d ? -1 : 1;
        dove.push_back({&k.m, base + v.q.ruota(k.cerniera), v.q * Quat::asse(asse, verso * s.angolo)});
      }
  for (const auto& b : bracci_)
    for (int l = 0; l < 2; ++l) {
      const int i = b.asse * 2 + l;
      const double sale = v.sale(i), gira = std::asin(limita(sale / b.lungo, -0.9, 0.9));
      dove.push_back({&b.m[l], base + v.q.ruota({(l ? 1 : -1) * b.perno.x, b.perno.y, b.perno.z}), v.q * Quat::asse({0, 0, 1}, (l ? 1 : -1) * gira)});
    }
  if (da_dentro && !vetro_.t.empty()) dove.push_back({&vetro_, base, v.q});
  if (da_dentro && !scoperte_) return;             // le ruote coperte dai parafanghi dal posto di guida non si vedono
  for (int i = 0; i < 4; ++i) {
    const auto& r = v.ruote[static_cast<size_t>(i)];
    const int a = i / 2;
    const bool sx = i % 2 == 0, mossa = std::fabs(r.omega) > 38;
    // la ruota sta dove la mette la sospensione: inclinata e puntata come dicono i bracci. Una sospensione piegata la inclina di più, un cerchio storto la fa sbandierare
    const auto n = static_cast<size_t>(i);
    const double so = 1 - v.danni.salute(di_ruota(Pezzo::sosp_as, n)), ce = 1 - v.danni.salute(di_ruota(Pezzo::cerchio_as, n)), st = r.punta + v.danni.effetti().convergenza[n];
    const Quat piega = Quat::asse({0, 0, 1}, (sx ? 1 : -1) * so * 0.30 + ce * 0.09 * std::sin(r.angolo) - r.inclina) * Quat::asse({0, 1, 0}, ce * 0.07 * std::cos(r.angolo));
    Quat q = v.q * piega * Quat::asse({0, 1, 0}, st) * Quat::asse({1, 0, 0}, r.angolo);
    if (sx) q = v.q * piega * Quat::asse({0, 1, 0}, st + PI) * Quat::asse({1, 0, 0}, -r.angolo);
    dove.push_back({&ruota_[a][mossa], v.mozzo(i), q});
  }
}
void Carrozzeria::ferma(const Vec3& suolo, const Quat& q, std::vector<Istanza>& dove, double sterzo, bool fari, bool guasta, bool guidata) const {
  // la scocca sta all'altezza dell'assetto, col muso giù se dietro è più alta; le ruote restano a terra, inclinate e puntate com'è registrata
  const Vec3 base = suolo + q.ruota({0, (alza_[0] + alza_[1]) / 2, 0});
  const Quat o = alza_[0] == alza_[1] ? q : q * Quat::asse({1, 0, 0}, std::atan((alza_[1] - alza_[0]) / passo_));
  dove.push_back({guasta && ammaccature_ && !ammaccature_->modello().t.empty() ? &ammaccature_->modello() : &scocca_, base, o, false, false, fari});
  if (guasta && ammaccature_) for (const auto& k : ammaccature_->sciolti()) dove.push_back({&k.m, base + o.ruota(k.cerniera), o});
  if (guidata && !pilota_.t.empty()) dove.push_back({&pilota_, base, o});
  for (const auto& b : bracci_) for (int l = 0; l < 2; ++l) dove.push_back({&b.m[l], base + o.ruota({(l ? 1 : -1) * b.perno.x, b.perno.y, b.perno.z}), o * Quat::asse({0, 0, 1}, (l ? -1 : 1) * std::asin(limita(alza_[b.asse] / b.lungo, -0.9, 0.9)))});
  for (int i = 0; i < 4; ++i) {
    const int a = i / 2;
    const double sg = i % 2 ? 1 : -1;
    const Vec3 p = suolo + q.ruota({sg * carreggiata_[a] / 2, raggio_[a], a ? -passo_ / 2 : passo_ / 2});
    dove.push_back({&ruota_[a][0], p, q * Quat::asse({0, 0, 1}, -sg * pende_[a]) * Quat::asse({0, 1, 0}, (a ? 0 : sterzo) - sg * chiude_[a] + (sg < 0 ? PI : 0)) * Quat::asse({1, 0, 0}, 0.3 + i)});
  }
}
Ombra Carrozzeria::ombra(const Veicolo& v) const { return ombra_ferma(v.pos + v.q.ruota({0, -altezza_bar_, -z_bar_}), v.q); }
Ombra Carrozzeria::ombra_ferma(const Vec3& suolo, const Quat& q) const { Ombra o = ombra_; o.pos = suolo; o.q = q; return o; }

}  // namespace grafica

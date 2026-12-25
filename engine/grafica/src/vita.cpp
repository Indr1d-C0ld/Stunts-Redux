#include "grafica/vita.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

#include "grafica/squadra.hpp"

namespace grafica {

using namespace nucleo;

// ---- i file --------------------------------------------------------------------------------------------------------
const char* file_vita(int s) { static constexpr const char* F[5] = {"vita/deserto.txt", "vita/tropicale.txt", "vita/alpino.txt", "vita/citta.txt", "vita/campagna.txt"}; return F[s < 0 || s > 4 ? 0 : s]; }

Abitanti Abitanti::leggi(const std::string& file) {
  std::ifstream f(file);
  if (!f) throw std::runtime_error(file + ": non si apre");
  Abitanti a;
  std::string riga;
  int n = 0;
  const auto guaio = [&](const std::string& m) { return std::runtime_error(file + ":" + std::to_string(n) + ": " + m); };
  const auto numero = [&](const std::string& t, double da, double fino) {
    char* fine = nullptr;
    const double x = std::strtod(t.c_str(), &fine);
    if (t.empty() || *fine || !(x >= da && x <= fino)) throw guaio("\"" + t.substr(0, 20) + "\" non è un numero buono");
    return x;
  };
  const auto spezza = [](const std::string& t, char c) { std::vector<std::string> v; std::stringstream s(t); for (std::string q; std::getline(s, q, c);) v.push_back(q); return v; };
  const auto colore = [&](const std::vector<std::string>& v, size_t da) {      // rampa:tono[:motivo:rampa:tono]
    Colore c;
    if (v.size() != da + 2 && v.size() != da + 5) throw guaio("un colore si scrive rampa:tono, oppure rampa:tono:motivo:rampa:tono");
    const auto r = [&](const std::string& t) { const int k = rampa_di(t); if (k < 0) throw guaio("colore non conosciuto: " + t.substr(0, 20)); return static_cast<Rampa>(k); };
    c.r = r(v[da]); c.l = static_cast<float>(numero(v[da + 1], 0, 15));
    if (v.size() > da + 2) { const int m = motivo_di(v[da + 2]); if (m < 0) throw guaio("motivo non conosciuto: " + v[da + 2].substr(0, 20)); c.m = static_cast<Motivo>(m); c.r2 = r(v[da + 3]); c.l2 = static_cast<float>(numero(v[da + 4], 0, 15)); }
    return c;
  };
  const auto quando = [&](const std::string& t) { if (t == "sempre") return Quando::sempre; if (t == "giorno") return Quando::giorno; if (t == "notte") return Quando::notte; throw guaio("quando: sempre, giorno o notte, non " + t.substr(0, 20)); };
  while (std::getline(f, riga)) {
    if (++n > 400 || riga.size() > 600) throw guaio("troppo lungo");
    if (const auto k = riga.find('#'); k != std::string::npos) riga.resize(k);
    std::istringstream i(riga);
    std::vector<std::string> p;
    for (std::string t; i >> t;) p.push_back(t);
    if (p.empty()) continue;
    const std::string& k = p[0];
    if (k == "folla" && p.size() == 2) a.folla = numero(p[1], 0, 3);
    else if ((k == "veste" || k == "commissario") && p.size() >= 2) {
      Vestito v;
      v.nome = p[1];
      for (size_t j = 2; j < p.size(); ++j) {
        const auto e = p[j].find('=');
        if (e == std::string::npos) throw guaio("serve nome=valore: " + p[j].substr(0, 30));
        const std::string q = p[j].substr(0, e);
        const auto w = spezza(p[j].substr(e + 1), ':');
        if (w.empty()) throw guaio(q + ": manca il valore");
        const auto capo = [&](int (*che)(const std::string&), const char* di) { const int r = che(w[0]); if (r < 0) throw guaio(std::string(di) + " non conosciuto: " + w[0].substr(0, 20)); return r; };
        if (q == "peso") v.peso = static_cast<float>(numero(w[0], 0, 100));
        else if (q == "alto") v.alto = static_cast<float>(numero(w[0], 0.8, 2.1));
        else if (q == "cappello") { v.cappello = static_cast<Cappello>(capo(cappello_di, "cappello")); if (v.cappello != Cappello::niente) v.testa = colore(w, 1); }
        else if (q == "sopra") { v.sopra = static_cast<Sopra>(capo(sopra_di, "sopra")); v.busto = colore(w, 1); }
        else if (q == "sotto") { v.sotto = static_cast<Sotto>(capo(sotto_di, "sotto")); v.gambe = colore(w, 1); }
        else if (q == "scarpe") v.scarpe = colore(w, 0);
        else if (q == "porta") v.porta = static_cast<Porta>(capo(porta_di, "porta"));
        else throw guaio("parola non capita: " + q.substr(0, 20));
      }
      if (k == "veste") { if (a.gente.size() >= 24) throw guaio("troppi vestiti: al più 24"); a.gente.push_back(v); } else a.commissario = v;
    } else if (k == "barriera" || k == "roba") {
      for (size_t j = 1; j < p.size(); ++j) {
        const auto w = spezza(p[j], '@');
        const int c = cosa(w[0]);
        if (c < 0) throw guaio("cosa non conosciuta: " + w[0].substr(0, 20));
        if (k == "barriera") a.barriere.push_back(static_cast<Cosa>(c)); else a.roba.push_back({static_cast<Cosa>(c), w.size() > 1 ? quando(w[1]) : Quando::sempre});
      }
    } else if (k == "mezzo" && p.size() >= 3) {
      const int m = mezzo(p[1]);
      if (m < 0) throw guaio("mezzo non conosciuto: " + p[1].substr(0, 20));
      if (p.size() > 3 && p[3] != "lavora") throw guaio("dopo il numero può esserci solo: lavora");
      a.mezzi.push_back({static_cast<Mezzo>(m), static_cast<int>(numero(p[2], 0, 12)), p.size() > 3});
    } else if ((k == "animale" || k == "stormo") && (p.size() == 5 || p.size() == 6)) {
      const int s = specie(p[1]);
      if (s < 0) throw guaio("animale non conosciuto: " + p[1].substr(0, 20));
      if (k == "stormo" && !razza(static_cast<Specie>(s)).vola) throw guaio(p[1] + " non vola");
      const int da = static_cast<int>(numero(p[3], 1, 20)), fino = static_cast<int>(numero(p[4], 1, 20));
      if (fino < da) throw guaio("il secondo numero è il più grande");
      a.animali.push_back({static_cast<Specie>(s), static_cast<int>(numero(p[2], 0, 20)), da, fino, p.size() > 5 ? quando(p[5]) : Quando::sempre, k == "stormo"});
    } else if (k == "cielo" && p.size() == 3) {
      const int v = volo(p[1]);
      if (v < 0) throw guaio("non vola niente che si chiami " + p[1].substr(0, 20));
      a.cielo.push_back({static_cast<Volo>(v), static_cast<int>(numero(p[2], 0, 12))});
    } else if (k == "suono" && p.size() == 3) {
      static constexpr const char* S[] = {"uccelli", "cicale", "grilli", "mare", "citta", "vento"};
      size_t s = 0;
      while (s < std::size(S) && p[1] != S[s]) ++s;
      if (s == std::size(S)) throw guaio("suono non conosciuto: " + p[1].substr(0, 20));
      a.suoni[s] = static_cast<float>(numero(p[2], 0, 1));
    } else throw guaio("riga non capita: " + k.substr(0, 24));
  }
  if (a.gente.empty()) throw std::runtime_error(file + ": serve almeno una riga veste");
  return a;
}

const std::vector<Avvistabile>& avvistabili() {
  static const std::vector<Avvistabile> V = [] {
    std::vector<Avvistabile> v;
    for (size_t i = 0; i < SPECIE; ++i) v.push_back({razza(static_cast<Specie>(i)).chiave, razza(static_cast<Specie>(i)).nome, static_cast<int>(i), -1});
    for (size_t i = 0; i < VOLI; ++i) v.push_back({velivolo(static_cast<Volo>(i)).chiave, velivolo(static_cast<Volo>(i)).nome, -1, static_cast<int>(i)});
    return v;
  }();
  return V;
}
std::vector<bool> abitano(const Strati& dati, int scenario) {
  std::vector<bool> v(avvistabili().size(), false);
  const Abitanti a = Abitanti::leggi(dati.file(file_vita(scenario)));
  for (const auto& b : a.animali) if (b.branchi > 0) v[static_cast<size_t>(b.s)] = true;
  for (const auto& c : a.cielo) if (c.second > 0) v[SPECIE + static_cast<size_t>(c.first)] = true;
  return v;
}

namespace {
// Il guardaroba e lo zoo di uno scenario: disegnarli costa, quindi si tengono finché non cambia chi ci abita.
struct Atelier {
  std::string impronta;
  std::vector<std::pair<size_t, Persona>> gente;   // quale vestito, e la persona che lo porta
  Persona commissario_;
  std::array<std::vector<Giro>, static_cast<size_t>(Drappo::conteggio)> bandiere;
  std::map<int, std::vector<Animale>> animali;
  std::map<int, std::vector<std::vector<Giro>>> cose, voli;
  std::map<int, std::shared_ptr<const Modellino>> mezzi;
};
constexpr int VARIE = 3;                           // quante versioni di ogni animale, cosa e velivolo

std::shared_ptr<const Atelier> atelier(const Abitanti& a, int scenario, const std::string& impronta) {
  static std::mutex m;
  static std::shared_ptr<const Atelier> ultimo;
  const std::lock_guard<std::mutex> chiuso(m);
  if (ultimo && ultimo->impronta == impronta) return ultimo;
  auto q = std::make_shared<Atelier>();
  q->impronta = impronta;
  // chi è comune ha tre facce, chi è raro due; e dalla seconda in poi cambia anche il colore di ciò che ha addosso
  static constexpr Rampa GIRO[] = {ROSSO, BLU, VERDE, ARANCIO, VETRO, ROSA, CEMENTO};
  std::vector<Vestito> panni;
  float tutto = 0;
  for (const auto& v : a.gente) tutto += v.peso;
  for (size_t i = 0; i < a.gente.size(); ++i) for (int k = 0; k < (a.gente[i].peso * static_cast<float>(a.gente.size()) >= tutto * 0.9f ? 3 : 2); ++k) {
    q->gente.push_back({i, {}});
    Vestito v = a.gente[i];
    const auto altro = [&](Colore& c, int passo) { for (size_t j = 0; j < std::size(GIRO); ++j) if (c.r == GIRO[j]) { c.r = GIRO[(j + static_cast<size_t>(passo)) % std::size(GIRO)]; if (c.r == c.r2) c.r = GIRO[(j + static_cast<size_t>(passo) + 1) % std::size(GIRO)]; return; } if (c.r == GRIGIO || c.r == LEGNO) c.l = std::clamp(c.l + (c.l > 8 ? -2.5f : 2.5f) * static_cast<float>(passo % 2), 2.0f, 14.0f); };
    if (k) { altro(v.busto, k * 2 + static_cast<int>(i % 2)); altro(v.testa, k + 2); if (k == 2) altro(v.gambe, 1); v.alto *= k == 1 ? 0.96f : 1.03f; }
    panni.push_back(v);
  }
  std::vector<std::function<void()>> lavori;
  for (size_t i = 0; i < q->gente.size(); ++i) lavori.push_back([&, i] { q->gente[i].second = vesti(panni[i], static_cast<std::uint32_t>(i * 7919 + 13 + static_cast<size_t>(scenario) * 101)); });
  lavori.push_back([&] { q->commissario_ = commissario(a.commissario, 77, q->bandiere); });
  for (const auto& b : a.animali) { auto& v = q->animali[static_cast<int>(b.s)]; if (!v.empty()) continue; v.resize(VARIE); for (int k = 0; k < VARIE; ++k) lavori.push_back([&v, b, k] { v[static_cast<size_t>(k)] = alleva(b.s, static_cast<std::uint32_t>(k * 4241 + 11 + static_cast<int>(b.s))); }); }
  std::vector<Cosa> cose = a.barriere;
  for (const auto& r : a.roba) cose.push_back(r.first);
  for (const Cosa c : {Cosa::cono, Cosa::faro, Cosa::striscione, Cosa::transenna, Cosa::falo, Cosa::sdraio}) cose.push_back(c);
  for (const Cosa c : cose) { auto& v = q->cose[static_cast<int>(c)]; if (!v.empty()) continue; v.resize(VARIE); for (int k = 0; k < VARIE; ++k) lavori.push_back([&v, c, k, scenario] { v[static_cast<size_t>(k)] = foggia(c, scenario, static_cast<std::uint32_t>(k * 6151 + 29)); }); }
  for (const auto& c : a.cielo) { auto& v = q->voli[static_cast<int>(c.first)]; if (!v.empty()) continue; v.resize(VARIE); for (int k = 0; k < VARIE; ++k) lavori.push_back([&v, c, k] { v[static_cast<size_t>(k)] = velo(c.first, static_cast<std::uint32_t>(k * 5333 + 7)); }); }
  std::vector<Mezzo> mezzi = {Mezzo::ambulanza, Mezzo::autopompa};
  for (const auto& p : a.mezzi) mezzi.push_back(p.m);
  for (const Mezzo z : mezzi) { auto& v = q->mezzi[static_cast<int>(z)]; if (v) continue; lavori.push_back([&v, z, scenario] { v = modellino(z, static_cast<std::uint32_t>(scenario * 31 + 5)); }); v = std::make_shared<Modellino>(); }
  Squadra squadra(7);                              // sua: quella del disegno può essere occupata, e allora si farebbe tutto in fila
  squadra.esegui(static_cast<int>(lavori.size()), [&](int i) { lavori[static_cast<size_t>(i)](); });
  return ultimo = q;
}

double caso(std::uint32_t a, std::uint32_t b, std::uint32_t c) { return a_caso(static_cast<int>(a & 0xfffff), static_cast<int>(b & 0xfffff), c); }
Vec3 piano(const Vec3& v) { return {v.x, 0, v.z}; }

struct Moto {                                      // chi si è spostato dal suo posto, e perché
  Vec3 via, verso;                                 // m dal posto; dove va
  double paura = 0, quota = 0, terra = -1e9;       // s che restano; m da terra; quota del terreno sotto di lui, se si è mosso
  bool mosso() const { return via.x != 0 || via.z != 0; }
};
}  // namespace

// ---- chi c'è -------------------------------------------------------------------------------------------------------
struct Vita::Interno {
  const Pista* pista;
  const Percorso* via;
  Abitanti ab;
  std::shared_ptr<const Atelier> at;
  int scenario;
  bool notte, brutto, pioggia, neve, sabbia, coperto;
  double ora = 0, dal_salto = 0;

  struct Gruppo { Vec3 c; double raggio; float entusiasmo = 0, paura = 0; bool traguardo = false; bool passata[2] = {false, false}; double vicina[2] = {1e9, 1e9}; };
  struct Uno { Vec3 p, guarda; std::uint32_t seme; int chi, gruppo; bool seduto; Moto m; };
  struct Commissario { Vec3 p, guarda; std::uint32_t seme; size_t dove; Moto m; int drappo = -1; bool spegne = false; };
  struct Bestia { Vec3 p; std::uint32_t seme; Specie s; double raggio; Moto m; bool vola; bool visto = false; double in_vista = 0; Vec3 ora_qui{}; double verso = 0; Fare fa = Fare::fermo; double fase = 0; };
  struct Oggetto { Vec3 p; double giro; Cosa c; int quale; bool giu = false, fermo = false; Vec3 d, v; };
  struct Parcheggiato { Vec3 p; Quat q; Mezzo m; bool lavora; double corsa = 0; };
  struct Aereo { Volo v; std::uint32_t seme; Vec3 c; double raggio, quota; bool visto = false; double in_vista = 0; Vec3 qui{}; double verso = 0; };
  std::vector<Gruppo> gruppi;
  std::vector<Uno> gente;
  std::vector<Commissario> commissari;
  std::vector<Bestia> bestie;
  std::vector<Oggetto> cose;
  std::vector<Parcheggiato> mezzi;
  std::vector<Aereo> aerei;
  std::vector<Cartone> figure;

  struct Auto { Vec3 pos, vel; Quat q; double volo = 0; bool aria = false, guaio = false, arrivo = false, presente = false; double metri = 0; size_t indice = 0; double mezza_l = 2.2, mezza_w = 0.95; bool brucia = false; } auto_[2];
  double davanti = 0;                              // chi era avanti nel quadro prima

  // ---- la strada, per starne lontani
  std::unordered_map<std::int64_t, std::vector<std::pair<Vec3, float>>> strada;
  static constexpr double MAGLIA = 16;
  static std::int64_t chiave(int x, int z) { return (static_cast<std::int64_t>(x) << 32) ^ static_cast<std::uint32_t>(z); }
  double dalla_strada(const Vec3& p) const {       // m dal bordo, fino a 32
    double d = 32;
    const int cx = static_cast<int>(std::floor(p.x / MAGLIA)), cz = static_cast<int>(std::floor(p.z / MAGLIA));
    for (int j = -3; j <= 3; ++j) for (int i = -3; i <= 3; ++i) if (const auto k = strada.find(chiave(cx + i, cz + j)); k != strada.end()) for (const auto& q : k->second) d = std::min(d, norma(piano(q.first - p)) - q.second);
    return d;
  }
  // un posto dove stare: prato, quasi piano, all'aperto, lontano da strade, alberi e muri
  bool posto(double x, double z, double largo, Vec3& qui, Mat che = Mat::erba, double piatto = 0.93) const {
    if (x < 3 || z < 3 || x > LATO * CELLA - 3 || z > LATO * CELLA - 3) return false;
    Colpo c;
    if (!pista->maglia.raggio({x, 90, z}, {0, -1, 0}, 120, c) || c.mat != che || c.n.y < piatto) return false;
    qui = {x, 90 - c.t, z};
    if (dalla_strada(qui) < largo) return false;
    for (const auto& s : pista->sagome) if (std::fabs(s.base.x - x) < 1.6 && std::fabs(s.base.z - z) < 1.6) return false;
    for (const Vec3 d : {Vec3{1, 0, 0}, Vec3{-1, 0, 0}, Vec3{0, 0, 1}, Vec3{0, 0, -1}}) if (pista->maglia.raggio(qui + Vec3{0, 0.9, 0}, d, 1.2, c)) return false;
    return true;
  }
  double terra(double x, double z, double vicino_a) const { Colpo c; return pista->maglia.raggio({x, vicino_a + 6, z}, {0, -1, 0}, 40, c) ? vicino_a + 6 - c.t : vicino_a; }

  void popola(double affluenza);
  void scappa(Moto& m, const Vec3& casa, double largo, double corsa, double passo, double dt, double raggio, double timido, double lontano);
  void vola_via(Bestia& b, double dt);
  bool c_e(std::uint32_t seme, int quanto) const { return quanto >= 2 || (quanto == 1 && (seme & 1)); }
};

void Vita::Interno::popola(double affluenza) {
  for (const auto& t : pista->tratti)
    for (size_t i = 0; i + 1 < t.sez.size() || (i == 0 && t.sez.size() == 1); ++i) {
      const auto &a = t.sez[i], &b = t.sez[std::min(i + 1, t.sez.size() - 1)];
      const int n = std::max(1, static_cast<int>(norma(b.c - a.c) / 3));
      for (int k = 0; k <= n; ++k) { const Vec3 p = a.c + (b.c - a.c) * (static_cast<double>(k) / n); strada[chiave(static_cast<int>(std::floor(p.x / MAGLIA)), static_cast<int>(std::floor(p.z / MAGLIA)))].push_back({p, static_cast<float>(std::max(a.m, b.m))}); }
    }
  std::uint32_t seme = 17;
  for (const char c : pista->nome) seme = seme * 131 + static_cast<unsigned char>(c);
  seme = seme * 31 + static_cast<std::uint32_t>(pista->elementi.size());
  const auto& v = via->via;
  const auto n = v.size();
  std::uint32_t giro = 0;
  const auto r = [&](std::uint32_t k) { return caso(seme + giro * 37, k, 601); };
  const auto adatta = [&](Quando q) { return q == Quando::sempre || (q == Quando::notte) == notte; };
  const double tempo = sabbia ? 0.30 : pioggia ? 0.62 : neve ? 0.75 : 1, sera = notte ? 0.65 : 1, densa = ab.folla * affluenza * tempo * sera;

  // i pesi del guardaroba
  std::vector<double> soglia;
  double somma = 0;
  for (const auto& g : at->gente) { somma += ab.gente[g.first].peso / (std::count_if(at->gente.begin(), at->gente.end(), [&](const auto& q) { return q.first == g.first; })); soglia.push_back(somma); }
  const auto chi = [&](double x) { size_t i = 0; while (i + 1 < soglia.size() && x * somma > soglia[i]) ++i; return static_cast<int>(i); };

  const auto metti = [&](Cosa c, const Vec3& p, double g) { cose.push_back({p, g, c, static_cast<int>(caso(seme, static_cast<std::uint32_t>(cose.size()), 602) * (VARIE - 0.01)), false, false, {}, {}}); };
  // un gruppo di gente accanto al punto i della strada, dal lato s
  const auto raduna = [&](size_t i, double s, int quanti, double largo, bool grande) {
    ++giro;
    const int g = static_cast<int>(gruppi.size());
    Gruppo gr;
    int messi = 0;
    Vec3 centro;
    const int file = grande ? 3 : quanti > 7 ? 2 : 1, per_fila = std::max(1, (quanti + file - 1) / file);
    const bool sedie = !brutto && r(1) < 0.30 && !grande;
    for (int k = 0; k < quanti; ++k) {
      const double lungo = (k % per_fila - (per_fila - 1) / 2.0) * 0.86 + (r(100 + static_cast<std::uint32_t>(k)) - 0.5) * 0.5 + (k / per_fila & 1) * 0.4, dentro = largo + (k / per_fila) * 1.05 + r(200 + static_cast<std::uint32_t>(k)) * 0.5;
      const auto j = static_cast<size_t>((static_cast<long>(i + n) + std::lround(lungo / PASSO_VIA)) % static_cast<long>(n));
      const Vec3 av = normale(piano(v[j].v), {0, 0, 1}), de = normale(piano(v[j].d), {1, 0, 0});
      const Vec3 q = v[j].c + av * (lungo - std::lround(lungo / PASSO_VIA) * PASSO_VIA) + de * (s * (v[j].m + dentro));
      Vec3 p;
      if (!posto(q.x, q.z, largo - 1.2, p) || v[j].c.y - p.y > 16) continue;
      const auto se = static_cast<std::uint32_t>(seme * 13 + gente.size() * 2654435u);
      gente.push_back({p, normale(-de * s), se ^ (se >> 9), chi(r(300 + static_cast<std::uint32_t>(k))), g, sedie && k < per_fila && (k & 1) == 0, {}});
      if (gente.back().seduto) metti(Cosa::sdraio, p, std::atan2(-de.x * s, -de.z * s));
      centro += p; ++messi;
    }
    if (messi < 2) { gente.resize(gente.size() - static_cast<size_t>(messi)); while (!cose.empty() && cose.back().c == Cosa::sdraio && messi-- > 0) cose.pop_back(); return false; }
    gr.c = centro / static_cast<double>(messi); gr.raggio = per_fila * 0.5 + 1; gr.traguardo = grande;
    gruppi.push_back(gr);
    const Vec3 av = normale(piano(v[i].v), {0, 0, 1}), de = normale(piano(v[i].d), {1, 0, 0});
    const double g0 = std::atan2(-de.x * s, -de.z * s);
    const auto intorno = [&](Cosa c, double lungo, double dentro) { const Vec3 q = v[i].c + av * lungo + de * (s * (v[i].m + dentro)); Vec3 p; if (posto(q.x, q.z, std::min(dentro - 0.7, 3.0), p)) metti(c, p, g0 + (r(400 + static_cast<std::uint32_t>(cose.size() & 63)) - 0.5) * (c == Cosa::transenna || c == Cosa::striscione ? 0.05 : 0.7)); };
    if (!ab.barriere.empty()) {                    // davanti a tutti, qualcosa che tenga la gente indietro
      const Cosa c = grande ? Cosa::transenna : ab.barriere[static_cast<size_t>(r(2) * (static_cast<double>(ab.barriere.size()) - 0.01))];
      const double passo = c == Cosa::transenna ? 2.2 : c == Cosa::balla ? 1.15 : 1.9;
      for (double l = -gr.raggio; l <= gr.raggio; l += passo) intorno(c, l, largo - 1.6);
    }
    std::vector<Cosa> dietro;
    for (const auto& q : ab.roba) if (adatta(q.second)) dietro.push_back(q.first);
    if (!dietro.empty()) for (std::uint32_t k = 0; k < (grande ? 3u : 1u + (r(3) > 0.6)); ++k) {
      const Cosa c = dietro[static_cast<size_t>(r(4 + k) * (static_cast<double>(dietro.size()) - 0.01))];
      if (brutto && (c == Cosa::ombrellone || c == Cosa::falo)) continue;
      if (c == Cosa::striscione) intorno(c, (r(8 + k) - 0.5) * gr.raggio, largo + file * 1.05 + 1.6); else intorno(c, (r(8 + k) - 0.5) * gr.raggio * 2, largo + file * 1.05 + (c == Cosa::tenda ? 4.0 : 1.9) + r(12 + k));
    }
    if (notte && r(20) < (grande ? 1.0 : 0.35)) intorno(Cosa::faro, gr.raggio + 1.5, largo + 1);
    return true;
  };

  if (n > 40) {
    // alla partenza c'è più gente che altrove
    if (densa > 0) for (const double s : {-1.0, 1.0}) for (const int d : {-9, 3, 15, 27}) if (caso(seme, static_cast<std::uint32_t>(d + 40), s > 0 ? 603 : 604) < 0.35 + densa * 0.6) raduna((n + static_cast<size_t>(d + 40) - 40) % n, s, static_cast<int>(12 + 9 * std::min(1.5, densa)), 5.4, true);
    // e poi dove succede qualcosa: dove si atterra, attorno alle acrobazie, in curva. Sui dritti pochi
    std::vector<float> vale(n, 0.16f);
    for (size_t i = 0; i < n; ++i) switch (v[i].tipo) {
      case Tipo::giro_della_morte: case Tipo::avvitamento: case Tipo::tubo: case Tipo::imbocco_tubo: case Tipo::chiocciola: vale[i] = 1; break;
      case Tipo::chicane: case Tipo::slalom: vale[i] = 0.8f; break;
      case Tipo::curva_stretta: case Tipo::curva_larga: case Tipo::curva_sopraelevata: vale[i] = 0.55f; break;
      case Tipo::rampa: vale[i] = 0.5f; break;
      default: break;
    }
    for (const auto& s : via->salti) for (int k = -8; k < 26; ++k) vale[(s.arrivo + n + static_cast<size_t>(k + 40) - 40) % n] = 1.2f;
    size_t ultimo = 30;
    for (size_t i = 45; i + 20 < n; i += 9) {
      ++giro;
      if (i - ultimo < 20 || r(1) > vale[i] * densa * 0.62) continue;
      const double s = r(2) < 0.5 ? -1 : 1;
      const int quanti = static_cast<int>(3 + r(3) * 9 * std::min(1.4, vale[i] * densa + 0.35));
      if (raduna(i, s, quanti, 5.6 + 3 * r(4), false) || raduna(i, -s, quanti, 5.6 + 3 * r(5), false)) ultimo = i;
    }
    // i commissari: uno ogni duecento metri, più uno prima di ogni salto, e quello del traguardo con le bandiere
    std::vector<size_t> dove = {3};
    for (size_t i = 60; i + 40 < n; i += 100) dove.push_back(i);
    for (const auto& s : via->salti) dove.push_back((s.stacco + n - 22) % n);
    for (const size_t i : dove) {
      ++giro;
      for (int k = 0; k < 8; ++k) {
        const size_t j = (i + static_cast<size_t>(k / 2) * 4) % n;
        const double s = ((k + static_cast<int>(r(1) * 2)) & 1) ? 1 : -1;
        const Vec3 de = normale(piano(v[j].d), {1, 0, 0}), q = v[j].c + de * (s * (v[j].m + 3.4));
        Vec3 p;
        if (!posto(q.x, q.z, 3.0, p) || v[j].c.y - p.y > 5) continue;
        commissari.push_back({p, normale(-de * s - piano(v[j].v) * 0.7), static_cast<std::uint32_t>(seme + giro * 911), j, {}});
        const Vec3 c = p + normale(piano(v[j].v)) * 1.3;
        if (Vec3 u; posto(c.x, c.z, 2.6, u)) metti(Cosa::cono, u, 0);
        break;
      }
    }
    // coni prima delle curve strette
    for (size_t i = 60; i + 10 < n; i += 5) if (v[i].tipo == Tipo::curva_stretta && v[i - 5].tipo != Tipo::curva_stretta) for (int k = 0; k < 5; ++k) { const auto& q = v[(i - 5 + static_cast<size_t>(k)) % n]; const double s = q.kl > 0 ? -1 : 1; const Vec3 c = q.c + normale(piano(q.d)) * (s * (q.m + 1.6)); if (Vec3 u; posto(c.x, c.z, 1.2, u)) metti(Cosa::cono, u, 0); }
  }
  // i mezzi: soccorsi e televisione vicino al via, gli altri dietro la gente
  const auto parcheggia = [&](Mezzo m, bool lavora, std::uint32_t k0) {
    for (std::uint32_t k = 0; k < 40; ++k) {
      ++giro;
      Vec3 q, verso_{0, 0, 1};
      if (n > 40 && !lavora) {
        const bool soccorso = m == Mezzo::ambulanza || m == Mezzo::autopompa || m == Mezzo::tv;
        const size_t i = soccorso ? (static_cast<size_t>(r(1) * 80) + n - 30) % n : gruppi.empty() ? static_cast<size_t>(r(1) * static_cast<double>(n - 1)) : via->vicino(gruppi[static_cast<size_t>(r(2) * (static_cast<double>(gruppi.size()) - 0.01))].c);
        const double s = r(3) < 0.5 ? -1 : 1;
        q = v[i].c + normale(piano(v[i].d)) * (s * (v[i].m + 12.5 + 7 * r(4))) + normale(piano(v[i].v)) * ((r(5) - 0.5) * 14);
        verso_ = normale(piano(v[i].v) * (r(6) < 0.5 ? 1 : -1) + piano(v[i].d) * ((r(7) - 0.5) * 0.7));
      } else { q = {r(1) * LATO * CELLA, 0, r(2) * LATO * CELLA}; verso_ = {std::cos(r(3) * 6.28), 0, std::sin(r(3) * 6.28)}; }
      Vec3 p, u;
      const double l = at->mezzi.at(static_cast<int>(m))->lungo / 2;
      if (!posto(q.x, q.z, lavora ? 20 : 11.5, p, Mat::erba, 0.985) || !posto(q.x + verso_.x * l, q.z + verso_.z * l, 9, u, Mat::erba, 0.985) || std::fabs(u.y - p.y) > 0.35 || !posto(q.x - verso_.x * l, q.z - verso_.z * l, 9, u, Mat::erba, 0.985) || std::fabs(u.y - p.y) > 0.35) continue;
      if (lavora && (!posto(q.x + verso_.x * 40, q.z + verso_.z * 40, 12, u, Mat::erba, 0.985) || std::fabs(u.y - p.y) > 0.3 || !posto(q.x + verso_.x * 20, q.z + verso_.z * 20, 12, u, Mat::erba, 0.985) || std::fabs(u.y - p.y) > 0.3)) continue;
      if (std::any_of(mezzi.begin(), mezzi.end(), [&](const auto& z) { return norma(z.p - p) < 11; }) || std::any_of(gente.begin(), gente.end(), [&](const auto& z) { return norma(z.p - p) < l + 1.2; }) || std::any_of(cose.begin(), cose.end(), [&](const auto& z) { return norma(z.p - p) < l + 1.2; })) continue;
      mezzi.push_back({p, Quat::guarda(verso_, {0, 1, 0}), m, lavora});
      return;
    }
    (void)k0;
  };
  if (n > 40) { parcheggia(Mezzo::ambulanza, false, 0); parcheggia(Mezzo::autopompa, false, 1); }
  for (const auto& p : ab.mezzi) for (int k = 0; k < p.quanti; ++k) parcheggia(p.m, p.lavora, static_cast<std::uint32_t>(k));

  // gli animali: abbastanza vicini alla strada da vederli, abbastanza lontani da stare tranquilli
  for (const auto& b : ab.animali) {
    if (!adatta(b.quando) || (brutto && b.in_volo && (sabbia || pioggia))) continue;
    const int branchi = static_cast<int>(std::lround(b.branchi * limita(static_cast<double>(n) / 1500, 1, 3)));      // una pista lunga attraversa più campagna
    for (int k = 0; k < branchi; ++k)
      for (std::uint32_t prova = 0; prova < 50; ++prova) {
        ++giro;
        Vec3 q, p;
        const Razza& z = razza(b.s);
        if (n > 40) { const size_t i = static_cast<size_t>(r(1) * static_cast<double>(n - 1)); q = v[i].c + normale(piano(v[i].d)) * ((r(2) < 0.5 ? -1 : 1) * (v[i].m + 11 + z.timido * 0.35 + 34 * r(3))); }
        else q = {r(1) * LATO * CELLA, 0, r(2) * LATO * CELLA};
        const bool acqua = b.s == Specie::delfino;
        if (acqua && scenario == 1 && prova > 8) q = {r(4) * LATO * CELLA, 0, r(5) < 0.5 ? -12 - 40 * r(6) : LATO * CELLA + 12 + 40 * r(6)};      // attorno all'isola c'è il mare
        const bool largo_ = q.x < 0 || q.z < 0 || q.x > LATO * CELLA || q.z > LATO * CELLA;
        if (!b.in_volo && !(acqua && largo_) && !posto(q.x, q.z, acqua ? 2 : 9 + z.timido * 0.2, p, acqua ? Mat::acqua : Mat::erba, 0.90)) continue;
        if (acqua && largo_) p = {q.x, 0, q.z};
        if (b.in_volo) p = {q.x, terra(q.x, q.z, 40), q.z};
        const int capi = b.da + static_cast<int>(r(7) * (b.a - b.da + 0.99));
        for (int c = 0; c < capi; ++c) {
          const double g = r(20 + static_cast<std::uint32_t>(c)) * 6.283, d = std::sqrt(r(50 + static_cast<std::uint32_t>(c))) * (1.2 + z.alto * 1.6) * std::sqrt(static_cast<double>(capi));
          Vec3 u = p;
          if (!b.in_volo && !acqua && !posto(p.x + std::cos(g) * d, p.z + std::sin(g) * d, 7, u, Mat::erba, 0.90)) continue;
          if (acqua) u = p + Vec3{std::cos(g) * d, 0, std::sin(g) * d};
          Bestia e{u, static_cast<std::uint32_t>(seme + giro * 7717 + static_cast<std::uint32_t>(c) * 97), b.s, 0, {}, b.in_volo};
          if (b.in_volo) { e.p = p + Vec3{0, 9 + 26 * r(8), 0}; e.raggio = 16 + 34 * r(9) + (b.s == Specie::rondine ? -8 : 0); }
          e.ora_qui = e.p;
          bestie.push_back(e);
        }
        break;
      }
  }
  // e il cielo
  for (const auto& c : ab.cielo) {
    const Velivolo& z = velivolo(c.first);
    if ((z.vento && brutto) || (notte && !z.notte)) continue;
    for (int k = 0; k < c.second; ++k) {
      ++giro;
      Aereo a{c.first, static_cast<std::uint32_t>(seme + giro * 313), {}, 0, 0};
      if (c.first == Volo::aquilone) { if (gruppi.empty()) continue; a.c = gruppi[static_cast<size_t>(r(1) * (static_cast<double>(gruppi.size()) - 0.01))].c; a.quota = 14 + 12 * r(2); }
      else {
        const Vec3 m = n > 40 ? v[static_cast<size_t>(r(1) * static_cast<double>(n - 1))].c : Vec3{LATO * CELLA / 2, 0, LATO * CELLA / 2};
        a.c = m + Vec3{(r(2) - 0.5) * 380, 0, (r(3) - 0.5) * 380};
        a.quota = c.first == Volo::mongolfiera ? 45 + 95 * r(4) : c.first == Volo::dirigibile ? 130 + 40 * r(4) : c.first == Volo::aereo ? 85 + 40 * r(4) : c.first == Volo::parapendio ? 50 + 60 * r(4) : 40;
        a.raggio = c.first == Volo::mongolfiera ? 60 : c.first == Volo::parapendio ? 55 + 30 * r(5) : 260 + 160 * r(5);
      }
      aerei.push_back(a);
    }
  }
}

Vita::Vita(const Pista& p, const Percorso& via, const Tavolozza& t, const Strati& dati, double affluenza) : i_(std::make_unique<Interno>()) {
  Interno& s = *i_;
  s.pista = &p; s.via = &via; s.scenario = p.scenario;
  const std::string file = dati.file(file_vita(p.scenario));
  s.ab = Abitanti::leggi(file);
  std::ifstream f(file, std::ios::binary);
  const std::string testo((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  s.at = atelier(s.ab, p.scenario, std::to_string(p.scenario) + impronta_breve(testo));
  using Che = Meteo::Che;
  s.notte = t.buio > 0.6f; s.coperto = t.coperto >= 0.5f;
  s.pioggia = t.meteo.che == Che::pioggia || t.meteo.che == Che::temporale || t.meteo.che == Che::scroscio || t.meteo.che == Che::pioviggine;
  s.neve = t.meteo.che == Che::neve; s.sabbia = t.meteo.che == Che::sabbia;
  s.brutto = s.pioggia || s.neve || s.sabbia;
  s.popola(affluenza);
}
Vita::~Vita() = default;

void Vita::salta() {
  Interno& s = *i_;
  for (auto& g : s.gruppi) { g.entusiasmo = g.paura = 0; g.passata[0] = g.passata[1] = false; g.vicina[0] = g.vicina[1] = 1e9; }
  for (auto& u : s.gente) u.m = {};
  for (auto& u : s.commissari) { u.m = {}; u.drappo = -1; u.spegne = false; }
  for (auto& u : s.bestie) { u.m = {}; u.visto = false; u.in_vista = 0; }
  for (auto& u : s.aerei) { u.visto = false; u.in_vista = 0; }
  for (auto& o : s.cose) { o.giu = o.fermo = false; o.d = o.v = {}; }
  for (auto& a : s.auto_) a = {};
  s.dal_salto = 0; s.davanti = 0;
}

// Nessuno si fa investire: chi vede arrivare un'auto si toglie dalla sua strada, e se non fa in tempo a correre si butta di lato.
void Vita::Interno::scappa(Moto& m, const Vec3& casa, double largo, double corsa, double passo, double dt, double raggio, double timido, double lontano) {
  Vec3 qui = casa + m.via, spinta;
  bool pericolo = false;
  for (const Auto& a : auto_) {
    if (!a.presente) continue;
    const Vec3 d = piano(qui - a.pos), v = piano(a.vel);
    const double dist2 = dot(d, d);
    if (dist2 > 60.0 * 60 && dist2 > timido * timido) continue;
    const double vv = dot(v, v), t = vv > 1 ? limita(dot(d, v) / vv, 0, 1.7) : 0;
    const Vec3 c = d - v * t;                      // dove si troverebbe l'auto nel momento in cui passa più vicino
    const double q = norma(c);
    if (q < largo && (vv > 4 || dist2 < largo * largo)) { spinta += normale(c, normale(cross({0, 1, 0}, v), {1, 0, 0})) * (largo + 0.8 - q); pericolo = true; }
    if (timido > 0 && dist2 < timido * timido && vv > 9) { spinta += normale(d, {1, 0, 0}) * lontano; pericolo = true; }
  }
  if (pericolo) { m.verso = m.via + spinta; m.paura = timido > 0 ? 9 : 3.5; if (const double k = norma(m.verso); k > lontano + 8) m.verso *= (lontano + 8) / k; }
  else if ((m.paura -= dt) <= 0) { m.paura = 0; m.verso = {}; }
  const Vec3 d = m.verso - m.via;
  const double n = norma(d), v = (m.paura > 0 ? corsa : passo) * dt;
  m.via = n <= v ? m.verso : m.via + d * (v / n);
  for (const Auto& a : auto_) {                    // l'ultima difesa: fuori dalla sagoma dell'auto, subito
    if (!a.presente) continue;
    qui = casa + m.via;
    Vec3 l = a.q.antiruota(qui + Vec3{0, 0.6, 0} - a.pos);
    if (std::fabs(l.y) > 4) continue;
    const double mx = a.mezza_w + raggio, mz = a.mezza_l + raggio;
    if (std::fabs(l.x) < mx && std::fabs(l.z) < mz) { const double s = l.x < 0 ? -1 : 1; const Vec3 fuori = piano(a.q.ruota({s * (mx + 0.05 - std::fabs(l.x)), 0, 0})); m.via += fuori; m.verso = m.via + normale(fuori, {1, 0, 0}) * 1.5; m.paura = std::max(m.paura, 3.0); }
  }
  if (m.mosso()) { const Vec3 u = casa + m.via; m.terra = terra(u.x, u.z, casa.y); } else m.terra = -1e9;
}

// Dove si trova adesso un animale, se nessuno lo disturba, è una funzione dell'ora: a turni di qualche secondo sceglie se brucare, stare o spostarsi.
void Vita::Interno::vola_via(Bestia& b, double dt) {
  const Razza& z = razza(b.s);
  const double t = ora + (b.seme % 977) * 0.031;
  if (b.s == Specie::delfino) {                    // un balzo ogni tanto, sempre lungo la stessa rotta
    const double giro = 11 + b.seme % 5, f = std::fmod(t, giro), k = f / 1.5, g = (b.seme % 628) * 0.01 + std::floor(t / giro) * 0.7;
    b.fa = Fare::vola; b.verso = g; b.fase = std::min(3.0, k * 4);
    b.ora_qui = b.p + Vec3{std::sin(g), 0, std::cos(g)} * ((k - 0.5) * 6) + Vec3{0, k < 1 ? 1.9 * 4 * k * (1 - k) - 1.0 : -50, 0};
    return;
  }
  if (b.vola) {                                    // in cerchio, ognuno con la sua fase; un'auto che salta vicino li fa salire
    const double w = z.corsa * 0.75 / b.raggio * ((b.seme >> 3) & 1 ? 1 : -1), a = t * w + (b.seme % 100) * 0.05;
    const double q = b.raggio * (1 + 0.18 * std::sin(t * 0.23 + b.seme % 7));
    b.ora_qui = b.p + Vec3{std::cos(a) * q, 2.2 * std::sin(t * 0.4 + b.seme % 11), std::sin(a) * q};
    b.verso = std::atan2(-std::sin(a) * w, std::cos(a) * w);
    const bool plana = std::fmod(t * 0.31 + (b.seme % 13) * 0.4, 3) < (z.alto > 0.6 ? 2.3 : 0.9);
    b.fa = plana ? Fare::plana : Fare::vola; b.fase = t * (z.alto > 0.6 ? 7 : 13);
    return;
  }
  constexpr double TURNO = 6.5;
  const auto turno = static_cast<std::uint32_t>(t / TURNO);
  const auto meta = [&](std::uint32_t k) { const double g = caso(b.seme, k, 701) * 6.283, d = caso(b.seme, k, 702) * (1.0 + z.alto * 1.8); return Vec3{std::cos(g) * d, 0, std::sin(g) * d}; };
  const auto muove = [&](std::uint32_t k) { return caso(b.seme, k, 703) < 0.45; };
  std::uint32_t era = turno;                       // l'ultimo posto dove si era fermato
  for (int k = 0; k < 6 && era > 0 && !muove(era - 1); ++k) --era;
  const Vec3 da = era > 0 ? meta(era - 1) : Vec3{}, a = meta(turno);
  const double f = std::fmod(t, TURNO);
  Vec3 dove = da;
  b.fase = t * 6;
  const double paura0 = b.m.paura;
  scappa(b.m, b.p + da, 2.6, z.corsa, z.passo, dt, 0.5 + z.alto * 0.25, z.timido, z.vola ? 14 : 24);
  if (z.vola) b.m.quota += ((b.m.paura > 1.5 ? 7.0 + b.seme % 5 : 0) - b.m.quota) * std::min(1.0, dt * (b.m.paura > 1.5 ? 1.6 : 0.7)); 
  if (b.m.quota < 0.04 && b.m.paura <= 0) b.m.quota = 0;
  if (b.m.mosso() || b.m.quota > 0) {
    const Vec3 d = b.m.verso - b.m.via;
    if (norma(d) > 0.05) b.verso = std::atan2(d.x, d.z);
    b.fa = b.m.quota > 0.15 ? Fare::vola : norma(d) < 0.05 ? Fare::fermo : b.m.paura > 0 ? Fare::corre : Fare::cammina;
    b.fase = t * (b.fa == Fare::vola ? 14 : b.fa == Fare::corre ? 13 : 6);
    b.ora_qui = b.p + da + b.m.via; b.ora_qui.y = (b.m.terra > -1e8 ? b.m.terra : b.p.y) + b.m.quota;
    if (paura0 <= 0 && b.m.paura > 0) b.m.paura += caso(b.seme, turno, 704) * 3;
    return;
  }
  if (muove(turno)) {
    const Vec3 d = a - da;
    const double n = norma(d), k = std::min(1.0, f * z.passo / std::max(0.05, n));
    dove = da + d * k; b.verso = std::atan2(d.x, d.z); b.fa = k < 1 ? Fare::cammina : Fare::fermo;
  } else {
    const double k = caso(b.seme, turno, 705);
    b.fa = k < 0.55 ? Fare::bruca : k > 0.9 && !z.vola ? Fare::riposa : Fare::fermo;
    b.fase = t * 1.4; b.verso = caso(b.seme, era, 706) * 6.283;
  }
  b.ora_qui = b.p + dove;
  if (norma(dove) > 0.05) b.ora_qui.y = terra(b.ora_qui.x, b.ora_qui.z, b.p.y);
}

void Vita::avanza(double dt, double ora, const Gara& io, const Gara* lui) {
  Interno& s = *i_;
  s.ora = ora; s.dal_salto += dt;
  if (!quanto) return;
  const auto nota = [&](const char* k, double v = 1) { novita_.push_back({k, v}); };
  const auto vicini = [&](const Vec3& p, double r, auto&& fai) { for (auto& g : s.gruppi) if (const double d = norma(g.c - p); d < r) fai(g, d); };
  const Gara* corre[2] = {&io, lui};
  for (int i = 0; i < 2; ++i) {
    Interno::Auto& a = s.auto_[i];
    if (!corre[i]) { a.presente = false; continue; }
    const Gara& g = *corre[i];
    const Veicolo& v = g.auto_;
    const bool prima = !a.presente, guaio = g.fase == Fase::incidente, arrivo = g.fase == Fase::arrivo;
    a.presente = true; a.pos = v.pos; a.vel = v.vel; a.q = v.q; a.metri = g.percorsi; a.indice = g.indice; a.mezza_l = v.scheda().dim.lunghezza / 2; a.mezza_w = v.scheda().dim.larghezza / 2;
    a.brucia = v.danni.salute(Pezzo::raffreddamento) < 0.35 || v.danni.salute(Pezzo::motore) < 0.35;
    if (prima) { a.guaio = guaio; a.arrivo = arrivo; continue; }
    if (v.appoggi() == 0) { a.volo += dt; a.aria = true; if (a.volo > 0.5) vicini(a.pos, 80, [&](auto& q, double) { q.entusiasmo = std::max(q.entusiasmo, 0.55f); }); }
    else {
      if (a.aria && a.volo > 0.55 && !guaio && g.fase != Fase::semaforo) { bool si = false; vicini(a.pos, 95, [&](auto& q, double) { q.entusiasmo = std::min(1.3f, 0.7f + static_cast<float>(a.volo) * 0.3f); si = true; }); if (si && i == 0) nota("ovazioni"); }
      a.aria = false; a.volo = 0;
    }
    if (guaio && !a.guaio) { bool si = false; vicini(a.pos, 130, [&](auto& q, double) { q.paura = 3.2f; q.entusiasmo = 0; si = true; }); if (si && i == 0) nota("spaventi"); }
    if (!guaio && a.guaio) vicini(a.pos, 130, [&](auto& q, double) { q.paura = 0; q.entusiasmo = 0.8f; });      // l'auto riparte: sollievo
    if (arrivo && !a.arrivo) for (auto& q : s.gruppi) if (q.traguardo) q.entusiasmo = i == 0 ? 3.5f : 2.0f;
    a.guaio = guaio; a.arrivo = arrivo;
    // il passaggio: più si va forte e vicino, più ci si scalda
    const double vel = norma(a.vel);
    for (auto& q : s.gruppi) {
      const double d = norma(q.c - a.pos);
      if (d > 75) { q.passata[i] = false; q.vicina[i] = 1e9; continue; }
      if (vel > 15 && d < 55 && !guaio) q.entusiasmo = std::max(q.entusiasmo, static_cast<float>(limita((vel - 8) / 45, 0, 1) * (1.15 - d / 75)));
      if (!q.passata[i] && d > q.vicina[i] + 1 && q.vicina[i] < 32) { q.passata[i] = true; if (i == 0 && vel > 22) nota("applausi"); }
      q.vicina[i] = std::min(q.vicina[i], d);
    }
  }
  if (lui) {                                       // un sorpasso lo vede chi sta lì
    const double ora_ = s.auto_[0].metri - s.auto_[1].metri;
    if (s.davanti * ora_ < 0 && s.dal_salto > 1 && std::fabs(ora_) < 30) vicini(s.auto_[0].pos, 90, [&](auto& q, double) { q.entusiasmo = std::max(q.entusiasmo, 1.1f); });
    if (std::fabs(ora_) > 0.5) s.davanti = ora_;
  }
  for (auto& g : s.gruppi) { g.entusiasmo = std::max(0.0f, g.entusiasmo - static_cast<float>(dt) * (g.entusiasmo > 1 ? 0.22f : 0.30f)); g.paura = std::max(0.0f, g.paura - static_cast<float>(dt)); }

  const double pv = norma(s.auto_[0].vel);
  for (auto& u : s.gente) {
    if (!s.c_e(u.seme, quanto)) continue;
    bool conta = u.m.mosso() || u.m.paura > 0;
    for (const auto& a : s.auto_) conta = conta || (a.presente && norma(u.p - a.pos) < 75);
    if (!conta) continue;
    const bool prima = u.m.paura > 0;
    s.scappa(u.m, u.p, 2.7, 6.2, 1.5, dt, 0.55, 0, 7);
    if (!prima && u.m.paura > 0) { s.gruppi[static_cast<size_t>(u.gruppo)].paura = 2; if (pv > 3) nota("scansati"); }
  }
  // i commissari: bandiera gialla prima di chi è fermo, blu a chi sta per essere raggiunto, e chi è vicino corre a dare una mano
  const auto n = static_cast<double>(s.via->via.size());
  for (auto& c : s.commissari) {
    c.drappo = -1; c.spegne = false;
    Vec3 corri;
    bool aiuta = false;
    for (int i = 0; i < 2; ++i) {
      const auto& a = s.auto_[i];
      if (!a.presente || n < 1) continue;
      const double avanti = (static_cast<double>(a.indice) - static_cast<double>(c.dove)) * PASSO_VIA;      // quanto l'auto è oltre il commissario
      const bool ferma = a.guaio || (corre[i]->fase == Fase::corsa && corre[i]->tempo > 6 && norma(a.vel) < 1.5);
      if (ferma && avanti > -25 && avanti < 320) c.drappo = static_cast<int>(Drappo::giallo);
      if (a.guaio && norma(a.pos - c.p) < 75 && std::fabs(a.pos.y - c.p.y) < 6) { aiuta = true; const Vec3 d = piano(c.p - a.pos); corri = a.pos + normale(d, {1, 0, 0}) * (a.mezza_l + 1.4) - c.p; corri.y = 0; c.spegne = a.brucia && norma(c.m.via - corri) < 1.2; }
      if (const auto& b = s.auto_[1 - i]; b.presente && c.drappo < 0 && avanti < 0 && avanti > -120 && a.metri > b.metri + 1 && a.metri - b.metri < 25 && norma(b.vel) > norma(a.vel) + 3) c.drappo = static_cast<int>(Drappo::blu);
      if (c.drappo < 0 && (s.pioggia || s.neve) && avanti < 0 && avanti > -110) c.drappo = static_cast<int>(Drappo::scivoloso);
      if (c.dove < 12) {                           // quello del via: verde quando si parte, a scacchi quando si arriva
        if (corre[i]->fase == Fase::corsa && corre[i]->tempo < 5) c.drappo = static_cast<int>(Drappo::verde);
        if (a.arrivo || (corre[i]->fase == Fase::corsa && corre[i]->avanzamento() > 0.93)) c.drappo = static_cast<int>(Drappo::scacchi);
      }
    }
    if (aiuta) {
      const Vec3 d = corri - c.m.via; const double q = norma(d), v = 5.4 * dt;
      c.m.via = q <= v ? corri : c.m.via + d * (v / q); c.m.verso = corri; c.m.paura = 0;
      const Vec3 u = c.p + c.m.via; c.m.terra = s.terra(u.x, u.z, c.p.y + 1);
      if (q > 1) c.drappo = -1;
    } else s.scappa(c.m, c.p, 2.4, 6.4, 2.6, dt, 0.55, 0, 7);
  }
  for (auto& b : s.bestie) if (s.c_e(b.seme, quanto)) s.vola_via(b, dt);
  // le cose leggere volano via; l'auto non se ne accorge
  for (auto& o : s.cose) {
    if (!arnese(o.c).leggero) continue;
    if (!o.giu) {
      for (const auto& a : s.auto_) {
        if (!a.presente || dot(o.p - a.pos, o.p - a.pos) > 36) continue;
        const Vec3 l = a.q.antiruota(o.p + Vec3{0, 0.4, 0} - a.pos);
        const double r = arnese(o.c).raggio;
        if (std::fabs(l.x) > a.mezza_w + r || std::fabs(l.z) > a.mezza_l + r || std::fabs(l.y) > 1.4) continue;
        const double v = norma(a.vel), k = caso(static_cast<std::uint32_t>(&o - s.cose.data()), 1, 707);
        o.giu = true; o.fermo = false;
        o.v = a.vel * (0.55 + 0.4 * k) + a.q.ruota({l.x < 0 ? -1.0 : 1.0, 0, 0}) * (v * 0.18) + Vec3{0, std::min(7.0, 1.0 + v * 0.16 * (0.6 + k)), 0};
        if (&a == &s.auto_[0]) { novita_.push_back({std::string("abbattuti/cosa:") + arnese(o.c).chiave, 1}); nota("abbattuti"); }
      }
      continue;
    }
    if (o.fermo) continue;
    o.d += o.v * dt; o.v.y -= 9.81 * dt; o.giro += dt * norma(o.v) * 0.9;
    const Vec3 q = o.p + o.d;
    if (const double y = s.terra(q.x, q.z, std::max(o.p.y, q.y)); q.y <= y) { o.d.y = y - o.p.y; o.v.y = std::fabs(o.v.y) > 1.5 ? -o.v.y * 0.35 : 0; o.v.x *= 0.62; o.v.z *= 0.62; if (norma(o.v) < 0.6) o.fermo = true; }
  }
  for (auto& m : s.mezzi) if (m.lavora) m.corsa = ora;
  // il cielo
  for (auto& a : s.aerei) {
    const double t = ora + (a.seme % 1000) * 0.7, f = (a.seme % 628) * 0.01;
    switch (a.v) {
      case Volo::mongolfiera: a.qui = a.c + Vec3{std::sin(t * 0.021 + f) * a.raggio, a.quota + 7 * std::sin(t * 0.05 + f), std::cos(t * 0.017 + f) * a.raggio}; a.verso = f; break;
      case Volo::aquilone: a.qui = a.c + Vec3{5 * std::sin(t * 0.7 + f) + 9 * std::sin(f), a.quota + 1.6 * std::sin(t * 1.3), 4 * std::sin(t * 0.5) + 9 * std::cos(f)}; a.verso = t * 0.05 + f; break;
      case Volo::elicottero: {                     // segue la corsa dall'alto, di lato
        const Vec3 meta = s.auto_[0].pos + Vec3{std::cos(t * 0.06 + f) * 75, 38, std::sin(t * 0.06 + f) * 75};
        if (s.dal_salto <= dt * 1.5 || norma(a.qui - meta) > 400) a.qui = meta;
        const Vec3 d = meta - a.qui; a.qui += d * std::min(1.0, dt * 0.8);
        const Vec3 g = s.auto_[0].pos - a.qui; a.verso = std::atan2(g.x, g.z) + 0.9;
        break;
      }
      default: { const double w = velivolo(a.v).veloce / a.raggio, g = t * w + f; a.qui = a.c + Vec3{std::cos(g) * a.raggio, a.quota + 5 * std::sin(t * 0.09 + f), std::sin(g) * a.raggio}; a.verso = std::atan2(-std::sin(g), std::cos(g)); }
    }
  }
}

// ---- da vedere -----------------------------------------------------------------------------------------------------
void Vita::mostra(const Camera& c, const Scena& sc, Atmosfera& at, std::vector<Istanza>& is, std::vector<Ombra>& om) {
  Interno& s = *i_;
  s.figure.clear();
  at.figure = nullptr;
  if (!quanto) return;
  const Vec3 avanti = c.q.ruota({0, 0, 1}), destra = c.q.ruota({1, 0, 0});
  const double tan_ = std::tan(c.campo * PI / 360) * 1.05 + 0.02, f = c.focale();
  const auto in_vista = [&](const Vec3& p, double r) { const Vec3 d = p - c.pos; const double z = dot(d, avanti); return z > -r && std::fabs(dot(d, destra)) < std::max(0.0, z) * tan_ + r * 1.6 + 1; };
  const bool ombre = !s.coperto && !s.notte;
  // da che lato si guarda qualcuno che è rivolto verso `g`
  const auto lato = [&](const Vec3& p, double g) { const Vec3 d = c.pos - p; const double a = std::atan2(d.x, d.z) - g; return static_cast<size_t>(static_cast<int>(std::lround(a / (PI / 4))) & 7); };
  const auto metti = [&](const Vec3& p, const Ritaglio2& r, double sopra = 0, bool acceso = false, bool niente_ombra = false) {
    const bool sole = acceso || sc.al_sole(p + Vec3{0, std::min(1.2, r.alto * 0.5), 0});
    s.figure.push_back({p - Vec3{0, r.sotto, 0}, r.largo, r.alto, &r.f, sole || s.coperto ? 1.0f : 0.66f, ombre && sole && !niente_ombra ? 0.38f : 0.0f, static_cast<float>(sopra - r.sotto), false, acceso});
  };
  const auto sotto = [&](const Vec3& p) { return c.pos.y - p.y > 2.1 && norma(piano(c.pos - p)) < 4.5; };      // le teste proprio sotto a una telecamera alta coprirebbero tutto
  std::vector<std::pair<double, Faro>> luci;
  const auto verso_di = [](const Vec3& d) { return std::atan2(d.x, d.z); };
  const auto quadro = [](double t, size_t n) { return static_cast<size_t>(static_cast<long long>(std::floor(t))) % n; };

  for (const auto& u : s.gente) {
    if (!s.c_e(u.seme, quanto)) continue;
    const Vec3 p0 = u.p + u.m.via, p{p0.x, u.m.terra > -1e8 ? u.m.terra : u.p.y, p0.z};
    const double d = norma(p - c.pos);
    if (d > 330 || d < 0.7 || sotto(p) || !in_vista(p, 2)) continue;
    const auto& g = s.gruppi[static_cast<size_t>(u.gruppo)];
    const auto& [tipo, sagoma] = s.at->gente[static_cast<size_t>(u.chi)];
    const Porta porta = s.ab.gente[tipo].porta;
    const double mio = (u.seme % 1000) * 0.001, altro = ((u.seme / 1000) % 1000) * 0.001;
    double vicina = 1e9; Vec3 dove;
    for (const auto& a : s.auto_) if (a.presente) if (const double q = norma(a.pos - p); q < vicina) { vicina = q; dove = a.pos - p; }
    double g0 = vicina < 110 ? verso_di(dove) : verso_di(u.guarda) + (mio - 0.5) * 0.9;
    Atto a = Atto::fermo; double ritmo = 0.35 + altro * 0.3;
    const Vec3 passo = u.m.verso - u.m.via;
    if (norma(passo) > 0.08) { a = Atto::corre; ritmo = u.m.paura > 0 ? 11 : 4.5; g0 = verso_di(passo); }
    else if (s.sabbia && mio < 0.8) a = Atto::riparo;
    else if (g.paura > 0) { a = altro < 0.7 ? Atto::spavento : Atto::indica; }
    else if (g.entusiasmo > 0.22 + mio * 0.45) {
      ritmo = 3.2 + 2.5 * altro;
      const bool porta_su = porta == Porta::cartello || porta == Porta::tromba || porta == Porta::palloncino || porta == Porta::bibita;
      a = porta == Porta::bandiera ? Atto::bandiera : porta_su ? Atto::mostra : u.seduto ? Atto::siede_esulta : altro < 0.45 || g.entusiasmo > 1 ? Atto::esulta : altro < 0.8 ? Atto::applaude : Atto::saluta;
      if (a == Atto::bandiera) ritmo = 5;
    } else if (u.seduto) a = Atto::siede;
    else if ((s.pioggia || s.neve) && altro < 0.62) a = Atto::ombrello;
    else if (porta == Porta::bandiera && altro < 0.6) { a = Atto::bandiera; ritmo = 2.2; }
    else if (vicina < 120 || porta == Porta::binocolo) a = mio < 0.55 ? Atto::guarda : mio < 0.7 ? Atto::indica : Atto::fermo;
    else if (std::fmod(s.ora * 0.11 + mio * 7, 1) < 0.08) { a = Atto::saluta; ritmo = 3; }
    const auto& v = sagoma.atti[static_cast<size_t>(a)];
    if (v.empty()) continue;
    metti(p, v[quadro(s.ora * ritmo + mio * 9, v.size())][lato(p, g0)]);
    if (s.notte && porta == Porta::macchina && vicina < 70 && std::fmod(s.ora * (0.9 + altro) + mio * 5, 1) < 0.045) at.aloni.push_back({p + Vec3{0, 1.6, 0}, 1.1, 1.0f, GRIGIO});      // un lampo di fotografia
  }
  for (const auto& u : s.commissari) {
    const Vec3 p0 = u.p + u.m.via, p{p0.x, u.m.terra > -1e8 ? u.m.terra : u.p.y, p0.z};
    const double d = norma(p - c.pos);
    if (d > 330 || d < 0.7 || sotto(p) || !in_vista(p, 3)) continue;
    const Vec3 passo = u.m.verso - u.m.via;
    double g0 = verso_di(u.guarda);
    const double mio = (u.seme % 1000) * 0.001;
    if (norma(passo) > 0.08) { metti(p, s.at->commissario_.atti[static_cast<size_t>(Atto::corre)][quadro(s.ora * 11, 4)][lato(p, verso_di(passo))]); continue; }
    if (u.m.mosso()) g0 = verso_di(-u.m.via) + PI;
    if (u.spegne) {
      const auto& a = s.auto_[0].guaio ? s.auto_[0] : s.auto_[1];
      metti(p, s.at->commissario_.atti[static_cast<size_t>(Atto::spegne)][quadro(s.ora * 5, 2)][lato(p, verso_di(a.pos - p))]); continue;
    }
    if (u.drappo >= 0) { metti(p, s.at->bandiere[static_cast<size_t>(u.drappo)][quadro(s.ora * 6 + mio * 4, 4)][lato(p, g0)]); continue; }
    const Atto a = s.sabbia ? Atto::riparo : (s.pioggia || s.neve) && mio < 0.4 ? Atto::ombrello : mio + 0.0002 * std::floor(s.ora / 7) < 0.3 ? Atto::guarda : Atto::fermo;
    const auto& v = s.at->commissario_.atti[static_cast<size_t>(a)];
    metti(p, v[quadro(s.ora * 0.4 + mio * 5, v.size())][lato(p, g0)]);
  }
  // chi si è fatto guardare per un secondo buono, abbastanza grande nel quadro, è avvistato
  const auto avvista = [&](auto& q, const Vec3& p, double alto, const char* chiave_) {
    if (q.visto || c.w < LARGO) return;
    const Vec3 d = p - c.pos;
    const double z = dot(d, avanti);
    if (z < 1 || f * alto / z < 11 || std::fabs(dot(d, destra)) > z * tan_ * 0.9) { q.in_vista = std::max(0.0, q.in_vista - 0.004); return; }
    if ((q.in_vista += 0.02) < 0.6) return;
    Colpo k;
    const double n = norma(d);
    if (s.pista->maglia.raggio(c.pos, d / n, std::max(0.1, n - 1.5), k)) { q.in_vista = 0.3; return; }
    q.visto = true;
    novita_.push_back({std::string("avvistati/specie:") + chiave_, 1});
  };
  for (auto& b : s.bestie) {
    if (!s.c_e(b.seme, quanto)) continue;
    const Razza& z = razza(b.s);
    const Vec3& p = b.ora_qui;
    const double d = norma(p - c.pos);
    if (d > 120 + z.alto * 220 || p.y < -20 || !in_vista(p, 3)) continue;
    const auto& tutte = s.at->animali.at(static_cast<int>(b.s))[b.seme % VARIE];
    const auto& v = tutte.atti[static_cast<size_t>(b.fa)];
    if (v.empty()) continue;
    const double sopra = b.vola ? 30 : b.m.quota;
    metti(p, v[quadro(b.fase, v.size())][lato(p, b.verso)], sopra, false, sopra > 12 || z.in_acqua);
    avvista(b, p + Vec3{0, z.alto * 0.5, 0}, std::max<double>(z.alto, b.fa == Fare::vola || b.fa == Fare::plana ? z.alto * 1.6 : 0), z.chiave);
  }
  const double fuoco = s.ora * 9;
  for (const auto& o : s.cose) {
    if (quanto == 1 && !arnese(o.c).leggero && (&o - s.cose.data()) % 2) continue;
    const Vec3 p = o.p + o.d;
    const double d = norma(p - c.pos);
    if (d > (o.c == Cosa::faro || o.c == Cosa::striscione || o.c == Cosa::tenda ? 420 : 190) || d < 0.6 || !in_vista(p, 5)) continue;
    const auto& v = s.at->cose.at(static_cast<int>(o.c))[static_cast<size_t>(o.quale)];
    const bool falo = o.c == Cosa::falo, faro = o.c == Cosa::faro;
    metti(p, v[falo ? quadro(fuoco + o.p.x, 4) : o.giu ? 1 : 0][lato(p, o.giro)], o.giu ? std::max(0.0, o.d.y) : 0, falo && s.notte);
    if (s.notte && falo) { at.aloni.push_back({p + Vec3{0, 0.6, 0}, 2.6, 0.55f + 0.12f * static_cast<float>(std::sin(fuoco)), ARANCIO}); if (d < 120) luci.push_back({d, {p + Vec3{0, 5, 0}, {0, -1, 0}, {1, 0, 0}, 0.75f + 0.08f * static_cast<float>(std::sin(fuoco * 1.7)), 9, 1.5f, 1.5f}}); }
    if (s.notte && faro) { const Vec3 v_ = Quat::asse({0, 1, 0}, o.giro).ruota({0, -0.75, 0.66}); at.aloni.push_back({p + Vec3{0, 8.4, 0}, 1.7, 0.75f, GRIGIO}); if (d < 160) luci.push_back({d, {p + Vec3{0, 8.4, 0}, v_, Quat::asse({0, 1, 0}, o.giro).ruota({1, 0, 0}), 0.95f, 22, 0.8f, 0.6f}}); }
  }
  for (const auto& m : s.mezzi) {
    const auto& q = *s.at->mezzi.at(static_cast<int>(m.m));
    Vec3 p = m.p; Quat g = m.q;
    if (m.lavora) {                                // avanti e indietro sul suo solco, girandosi in fondo
      const double giro = 40 / 2.2, t = std::fmod(m.corsa, giro * 2 + 6), av = t < giro ? t * 2.2 : t < giro + 3 ? 40 : t < 2 * giro + 3 ? 40 - (t - giro - 3) * 2.2 : 0;
      p = m.p + m.q.ruota({0, 0, 1}) * av;
      p.y = s.terra(p.x, p.z, m.p.y);
      const double r = t < giro ? 0 : t < giro + 3 ? (t - giro) / 3 : t < 2 * giro + 3 ? 1 : 1 + (t - 2 * giro - 3) / 3;
      g = m.q * Quat::asse({0, 1, 0}, r * PI);
    }
    const double d = norma(p - c.pos);
    if (d > 420 || !in_vista(p, q.lungo)) continue;
    double vicina = 1e9;                           // non è solido, e se qualcuno ci finisce contro lo si vede svanire invece di farlo sembrare un muro
    for (const auto& a : s.auto_) if (a.presente) { const Vec3 l = g.antiruota(a.pos - p); vicina = std::min(vicina, std::max(std::fabs(l.x) - q.largo / 2, std::fabs(l.z) - q.lungo / 2) - 1); }
    if (vicina < 0.2) continue;
    Istanza e{&q.m, p, g};
    if (vicina < 4) e.rado = static_cast<std::uint8_t>(8 + 13 * vicina);
    e.fari = s.notte && m.m != Mezzo::roulotte;
    is.push_back(e);
    if (d < 130 && !e.rado) om.push_back({p, g, q.lungo / 2, q.largo / 2, 0.45, q.alto * 0.62, q.alto, -q.lungo * 0.4, q.lungo * 0.4, q.largo * 0.45});
    if (q.lampeggia.y > 0 && s.notte && std::fmod(s.ora * 1.7 + p.x, 1) < 0.5) at.aloni.push_back({p + g.ruota(q.lampeggia), 1.3, 0.8f, BLU});
  }
  for (auto& a : s.aerei) {
    if (quanto == 1 && (a.seme & 1) && a.v != Volo::elicottero) continue;
    if (a.qui.y < 1 || !in_vista(a.qui, 30)) continue;
    const auto& v = s.at->voli.at(static_cast<int>(a.v))[a.seme % VARIE];
    metti(a.qui, v[quadro(s.ora * 17, v.size())][lato(a.qui, a.verso)], 60, false, true);
    s.figure.back().luce = 1;
    if (s.notte) at.aloni.push_back({a.qui + Vec3{0, 1.5, 0}, 0.9, std::fmod(s.ora, 1.2) < 0.25 ? 0.9f : 0.25f, a.v == Volo::elicottero ? ROSSO : GRIGIO});
    avvista(a, a.qui + Vec3{0, velivolo(a.v).alto * 0.5, 0}, velivolo(a.v).alto, velivolo(a.v).chiave);
  }
  std::sort(luci.begin(), luci.end(), [](const auto& a, const auto& b) { return a.first < b.first; });      // solo le cinque più vicine rischiarano davvero: ogni fascio in più costa
  for (size_t k = 0; k < std::min<size_t>(5, luci.size()); ++k) at.fari.push_back(luci[k].second);
  at.figure = &s.figure;
}

Ascolto Vita::ascolta(const Vec3& o) const {
  const Interno& s = *i_;
  Ascolto a;
  if (!quanto) return a;
  double folla = 0, app = 0, pau = 0, tro = 0;
  for (const auto& g : s.gruppi) {
    const double d = norma(g.c - o);
    if (d > 160) continue;
    const double k = g.raggio * 0.12 / (1 + d * d / 500);
    folla += k; app += k * std::min(1.2, g.entusiasmo * 1.4); pau += k * std::min(1.0, g.paura * 0.6); if (g.entusiasmo > 0.5f) tro += k * 0.7;
  }
  const double meta = quanto == 1 ? 0.6 : 1;
  a.folla = static_cast<float>(std::min(1.0, folla * meta)); a.applauso = static_cast<float>(std::min(1.0, app * meta)); a.spavento = static_cast<float>(std::min(1.0, pau * meta)); a.trombe = static_cast<float>(std::min(1.0, tro * meta));
  for (const auto& b : s.bestie) if (b.s == Specie::mucca) a.campane = std::max(a.campane, static_cast<float>(1 / (1 + dot(b.ora_qui - o, b.ora_qui - o) / 900)));
  for (const auto& v : s.aerei) if (v.v == Volo::elicottero || v.v == Volo::aereo) a.elica = std::max(a.elica, static_cast<float>(0.8 / (1 + dot(v.qui - o, v.qui - o) / 9000)));
  a.natura = s.ab.suoni;
  auto& n = a.natura;
  const auto spegni = [&](Natura q, float k) { n[static_cast<size_t>(q)] *= k; };
  if (s.notte) { spegni(Natura::uccelli, 0); spegni(Natura::cicale, 0); } else spegni(Natura::grilli, 0);
  if (s.brutto) { spegni(Natura::uccelli, 0.1f); spegni(Natura::cicale, 0); spegni(Natura::grilli, 0.2f); n[static_cast<size_t>(Natura::vento)] = std::max(n[static_cast<size_t>(Natura::vento)], s.sabbia ? 0.9f : 0.3f); }
  return a;
}

Vita::Conto Vita::conto() const {
  const Interno& s = *i_;
  Conto c;
  c.persone = static_cast<int>(s.gente.size()); c.commissari = static_cast<int>(s.commissari.size()); c.mezzi = static_cast<int>(s.mezzi.size()); c.cose = static_cast<int>(s.cose.size()); c.velivoli = static_cast<int>(s.aerei.size()); c.gruppi = static_cast<int>(s.gruppi.size());
  for (const auto& b : s.bestie) ++(b.vola ? c.stormi : c.animali);
  return c;
}
double Vita::piu_vicino(const Gara& g) const {
  const Interno& s = *i_;
  double d = 1e9;
  const Veicolo& v = g.auto_;
  const double ml = v.scheda().dim.lunghezza / 2, mw = v.scheda().dim.larghezza / 2;
  const auto guarda = [&](const Vec3& p) { const Vec3 l = v.q.antiruota(p + Vec3{0, 0.6, 0} - v.pos); if (std::fabs(l.y) < 3) d = std::min(d, std::hypot(std::max(0.0, std::fabs(l.x) - mw), std::max(0.0, std::fabs(l.z) - ml))); };
  for (const auto& u : s.gente) if (s.c_e(u.seme, quanto)) guarda({u.p.x + u.m.via.x, u.m.terra > -1e8 ? u.m.terra : u.p.y, u.p.z + u.m.via.z});
  for (const auto& u : s.commissari) guarda({u.p.x + u.m.via.x, u.m.terra > -1e8 ? u.m.terra : u.p.y, u.p.z + u.m.via.z});
  for (const auto& b : s.bestie) if (s.c_e(b.seme, quanto) && !b.vola) guarda(b.ora_qui);
  return d;
}
double Vita::dalla_strada() const {
  const Interno& s = *i_;
  double d = 1e9;
  for (const auto& u : s.gente) d = std::min(d, s.dalla_strada(u.p));
  for (const auto& u : s.commissari) d = std::min(d, s.dalla_strada(u.p));
  return d;
}
std::vector<std::pair<std::string, Vec3>> Vita::creature() const {
  std::vector<std::pair<std::string, Vec3>> v;
  for (const auto& b : i_->bestie) v.push_back({razza(b.s).chiave, b.ora_qui});
  for (const auto& m : i_->mezzi) v.push_back({chiave(m.m), m.p});
  for (const auto& a : i_->aerei) v.push_back({velivolo(a.v).chiave, a.qui});
  return v;
}
std::vector<Vec3> Vita::luoghi() const { std::vector<Vec3> v; for (const auto& g : i_->gruppi) v.push_back(g.c); return v; }

}  // namespace grafica

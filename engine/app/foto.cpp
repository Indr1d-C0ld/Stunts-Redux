// Prove della grafica senza finestra: disegna e salva un BMP a 256 colori.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>

#include "grafica/carrozzeria.hpp"
#include "grafica/regia.hpp"
#include "nucleo/assetto.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/gara.hpp"

using namespace nucleo;
using namespace grafica;

static const Strati& dati() { static const Strati q = Strati::con_ambiente(STUNTS_DATI); return q; }

static void salva(const std::string& file, const Tela& t, const Tavolozza& p) {
  std::ofstream f(file, std::ios::binary);
  const std::uint32_t off = 54 + 1024, dim = off + LARGO * ALTO;
  std::uint8_t h[54]{};
  const auto p32 = [&](int o, std::uint32_t v) { for (int i = 0; i < 4; ++i) h[o + i] = static_cast<std::uint8_t>(v >> (8 * i)); };
  h[0] = 'B'; h[1] = 'M'; p32(2, dim); p32(10, off); p32(14, 40); p32(18, LARGO); p32(22, ALTO); h[26] = 1; h[28] = 8; p32(34, LARGO * ALTO); p32(46, 256);
  f.write(reinterpret_cast<char*>(h), 54);
  for (const auto c : p.rgb) { const char q[4] = {static_cast<char>(c), static_cast<char>(c >> 8), static_cast<char>(c >> 16), 0}; f.write(q, 4); }
  for (int y = ALTO - 1; y >= 0; --y) f.write(reinterpret_cast<const char*>(t.riga(y)), LARGO);
}

// Quattro viste di un'auto ferma sulla strada
static void giostra(Scena& s, Tela& t, const Percorso& v, const Scheda& a, double metri, int quale = -1, const Danni* rotta = nullptr) {
  Carrozzeria c(a, dati().file("forme/" + a.corpo + ".txt"), {}, rotta != nullptr, Corredo::di(dati(), a.corpo));
  if (rotta) {
    c.ammacca(Danni(*rotta));
    const auto t0 = std::chrono::steady_clock::now();
    Danni altra = *rotta;
    altra.urto({0, 0.4, 0}, {0, 0, 1}, 500, 0.1, 0);
    c.ammacca(altra);
    std::printf("%s: ammaccata in %.1f ms\n", a.id.c_str(), std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
  }
  const auto& q = v.via[static_cast<size_t>(metri / PASSO_VIA) % v.via.size()];
  const Quat o = Quat::guarda(q.v, q.a);
  std::vector<Istanza> is;
  c.ferma(q.c, o, is, 0.25, false, rotta != nullptr);
  const double giri[4] = {0.62, 2.55, 1.5708, 3.6}, alti[4] = {1.5, 1.7, 0.9, 3.4}, lontani[4] = {5.6, 5.6, 6.2, 5.6};
  for (int i = 0; i < 4; ++i) {
    if (quale >= 0 && i != quale) continue;
    Camera k;
    if (quale < 0) { k.x = i % 2 * 480; k.y = i / 2 * 270; k.w = 480; k.h = 270; }
    k.campo = 46;
    const Vec3 dir = o.ruota({std::sin(giri[i]), 0, std::cos(giri[i])});
    k.pos = q.c + dir * lontani[i] * (a.dim.lunghezza / 4.3) + q.a * alti[i];
    k.q = Quat::guarda(q.c + q.a * 0.5 - k.pos, q.a);
    s.disegna(t, k, 1.0, is, {c.ombra_ferma(q.c, o)});
  }
}

// colpi scritti a mano, x:y:z:nx:ny:nz:kmh[,...]: x, y, z in frazioni di larghezza, altezza e lunghezza; oppure Pezzo=salute, col numero del pezzo
static void colpisci(Danni& d, const Scheda& q, const std::string& colpi) {
  std::stringstream lista(colpi);
  for (std::string k; std::getline(lista, k, ',');) {
    if (const auto e = k.find('='); e != std::string::npos) { d.rompi(static_cast<Pezzo>(std::atoi(k.c_str())), std::atof(k.c_str() + e + 1)); continue; }
    double w[7]{};
    std::sscanf(k.c_str(), "%lf:%lf:%lf:%lf:%lf:%lf:%lf", w, w + 1, w + 2, w + 3, w + 4, w + 5, w + 6);
    const double vel = w[6] / 3.6, en = 0.5 * q.massa.totale * vel * vel;
    d.urto({w[0] * q.dim.larghezza, w[1] * q.dim.altezza, w[2] * q.dim.lunghezza}, normale(Vec3{w[3], w[4], w[5]}), en, vel, en * 0.3);
    d.passo({}, PASSO);
  }
}

// foto PISTA metri uscita.bmp [dietro] [alto] [gradi]
// foto auto ID[,ID...] cartella [PISTA] [metri] [vista]
int main(int n, char** a) {
  if (n < 4) { std::puts("foto PISTA metri uscita.bmp [dietro] [alto] [gradi]\nfoto auto ID[,ID...] cartella [PISTA] [metri] [vista]"); return 2; }
  carica_scenari(dati());
  if (std::string(a[1]) == "gara") {               // foto gara PISTA ID secondi vista uscita.bmp [colpi] [secondi prima] [rapporto]: il pilota automatico corre, poi si scatta
    if (n < 7) return 2;
    const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, a[2]));
    const Percorso v = Percorso::traccia(p);
    const Scheda q = leggi_scheda(dati().file(std::string("auto/") + a[3] + ".toml"));
    Gara g(p, v, q);
    Pilota pil(v, q);
    const Caratteri f = Caratteri::carica(dati());
    Regia r(p, v, g, dati(), f);
    r.vista = static_cast<Vista>(std::atoi(a[5]));
    if (const std::string g5 = a[5]; g5.find(':') != std::string::npos) r.sguardo = std::atof(g5.c_str() + g5.find(':') + 1);      // 0:-1.4 guarda a sinistra
    Comandi c;
    const double fino = std::atof(a[4]);
    const double colpo = n > 8 ? std::atof(a[8]) : 1.0;
    r.rapporto = n > 9 ? std::max(1, std::atoi(a[9])) : 0;
    for (int i = 0; i < fino * 480 && g.fase != Fase::arrivo; ++i) {
      if (n > 7 && i == static_cast<int>((fino - colpo) * 480)) { colpisci(g.auto_.danni, q, a[7]); std::string dove = a[7]; for (auto& ch : dove) if (ch == ':' || ch == ',') ch = ' '; std::istringstream l(dove); double x = 0; for (int k = 0; l >> x; ++k) if (k % 7 == 6) g.colpo_massimo = std::max(g.colpo_massimo, x / 3.6); }
      c = pil.guida(g.auto_, g.indice);
      g.passo(c);
      if (g.fase == Fase::incidente && i < fino * 480 - 480) { g.rimetti(); pil.ripresa(); r.azzera(); }
      if (i % 8 == 7) r.avanza(8 * PASSO, c);
    }
    Tela t;
    const auto t0 = std::clock();
    r.disegna(t);
    std::printf("%s %s: %.1f s, %.0f km/h, punto %.0f m, %s, quadro %.1f ms di CPU\n", a[2], a[3], g.tempo, g.auto_.kmh(), static_cast<double>(g.indice) * PASSO_VIA, nome(v.via[g.indice].tipo), 1000.0 * static_cast<double>(std::clock() - t0) / CLOCKS_PER_SEC);
    salva(a[6], t, r.tavolozza());
    return 0;
  }
  if (std::string(a[1]) == "duello") {             // foto duello PISTA ID PILOTA ID2 vista cartella secondi,secondi,... [margine] [seme]
    if (n < 9) return 2;
    const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, a[2]));
    const Percorso v = Percorso::traccia(p);
    const Scheda mia = leggi_scheda(dati().file(std::string("auto/") + a[3] + ".toml")), sua = vestita(leggi_scheda(dati().file(std::string("auto/") + a[5] + ".toml")), leggi_stile(dati().file(std::string("piloti/") + a[4] + ".toml")).veste);
    const unsigned seme = n > 10 ? static_cast<unsigned>(std::atoi(a[10])) : 1;
    Duello d(p, v, mia, sua, leggi_stile(dati().file(std::string("piloti/") + a[4] + ".toml")), seme);
    Pilota pil(v, mia, n > 9 ? std::atof(a[9]) : 0.8);
    const Caratteri f = Caratteri::carica(dati());
    const Album album(dati(), {a[4]});
    Regia r(p, v, d.io, dati(), f, &d, &album);
    r.vista = static_cast<Vista>(std::atoi(a[6]));
    r.bilancio = "contro " + d.stile().nome + ": 2 vinte, 1 persa";
    std::stringstream quando(a[8]);
    std::string s;
    Comandi c;
    Tela t;
    long i = 0;
    while (std::getline(quando, s, ',')) {
      for (const double fino = std::atof(s.c_str()); static_cast<double>(i) * PASSO < fino; ++i) {
        c = pil.guida(d.io.auto_, d.io.indice);
        d.passo(c);
        if (d.io.fase == Fase::incidente && i % 480 == 0) { d.rimetti(); pil.ripresa(); r.azzera(); }
        if (i % 8 == 7) r.avanza(8 * PASSO, c);
      }
      const auto t0 = std::clock();
      r.disegna(t);
      std::printf("%s s: io %.0f m, lui %.0f m, distanza %.1f m, distacco %+.2f s, quadro %.1f ms di CPU\n", s.c_str(), d.io.percorsi, d.lui.percorsi, norma(d.io.auto_.pos - d.lui.auto_.pos), d.distacco(), 1000.0 * static_cast<double>(std::clock() - t0) / CLOCKS_PER_SEC);
      salva(std::string(a[7]) + "/duello_" + s + ".bmp", t, r.tavolozza());
    }
    return 0;
  }
  if (std::string(a[1]) == "danni") {              // foto danni ID x:y:z:nx:ny:nz:kmh[,...] uscita.bmp [vista]: x, y, z in frazioni di larghezza, altezza e lunghezza
    const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, "DEFAULT"));
    const Percorso v = Percorso::traccia(p);
    const Scheda q = leggi_scheda(dati().file(std::string("auto/") + a[2] + ".toml"));
    const Tavolozza tav = Tavolozza::crea(p.scenario, q.colore);
    Scena s(p, v, tav);
    Danni d(q);
    colpisci(d, q, a[3]);
    Tela t;
    giostra(s, t, v, q, 1500, n > 5 ? std::atoi(a[5]) : -1, &d);
    salva(a[4], t, tav);
    return 0;
  }
  if (std::string(a[1]) == "auto") {
    const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, n > 4 ? a[4] : "DEFAULT"));
    const Percorso v = Percorso::traccia(p);
    std::stringstream lista(a[2]);
    std::string id;
    std::unique_ptr<Scena> s;
    std::string colore;
    while (std::getline(lista, id, ',')) {
      Scheda q = leggi_scheda(dati().file(std::string("auto/") + id + ".toml"));
      if (const char* ve = std::getenv("STUNTS_VESTE")) {
        const auto co = Corredo::di(dati(), q.corpo);
        Veste w = veste_da_parole(ve);
        for (const auto& k : co->pronte) if (std::string("pronta ") + k.id == ve) w = k.veste;
        if (std::string(ve).rfind("caso ", 0) == 0) w = veste_a_caso(q, *co, static_cast<unsigned>(std::atoi(ve + 5)));
        q = vestita(q, w);
      }      // "tinta=#102030 livrea=strisce numero=7", "pronta suzuka" o "caso 12"
      const Tavolozza tav = Tavolozza::crea(p.scenario, q.colore);
      if (!s || colore != q.colore) { s = std::make_unique<Scena>(p, v, tav); colore = q.colore; }
      Tela t;
      const char* e = std::getenv("STUNTS_ASSETTO");      // "Suzuka", o "altezza=-20 alettone=1": com'è regolata
      giostra(*s, t, v, regola(q, a_parole(q, e ? e : "")), n > 5 ? std::atof(a[5]) : 1500, n > 6 ? std::atoi(a[6]) : -1);
      salva(std::string(a[3]) + "/auto_" + id + ".bmp", t, tav);
    }
    return 0;
  }
  const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, a[1]));
  const Percorso v = Percorso::traccia(p);
  const auto t0 = std::chrono::steady_clock::now();
  const Tavolozza tav = Tavolozza::crea(p.scenario, "rosso");
  Scena s(p, v, tav);
  const auto t1 = std::chrono::steady_clock::now();
  const auto& q = v.via[static_cast<size_t>(std::atof(a[2]) / PASSO_VIA) % v.via.size()];
  Camera c;
  const double dietro = n > 4 ? std::atof(a[4]) : 0, alto = n > 5 ? std::atof(a[5]) : 1.1, giu = n > 6 ? std::atof(a[6]) : 0;
  c.pos = q.c - q.v * dietro + q.a * alto;
  c.q = Quat::guarda(q.v, q.a) * Quat::asse({1, 0, 0}, giu * PI / 180);
  Tela t;
  double ms = 1e9;
  const auto cpu0 = std::clock();
  for (int i = 0; i < 8; ++i) {
    const auto a0 = std::chrono::steady_clock::now();
    s.disegna(t, c, 1.0);
    ms = std::min(ms, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a0).count());
  }
  const double cpu = 1000.0 * static_cast<double>(std::clock() - cpu0) / CLOCKS_PER_SEC / 8;
  std::printf("%s: preparazione %.0f ms, quadro %.1f ms (CPU %.1f ms), %d triangoli\n", a[1], std::chrono::duration<double, std::milli>(t1 - t0).count(), ms, cpu, s.triangoli());
  salva(a[3], t, tav);
}

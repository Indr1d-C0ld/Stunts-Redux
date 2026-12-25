// Prove degli avversari: la scala di forza dell'originale, le stesse regole per tutti, urti, scia, ritratti, suono e il giro completo dei menu.
#include "doctest.h"
#include "originali.hpp"

#include <atomic>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <thread>

#include "gioco.hpp"
#include "nucleo/duello.hpp"
#include "piattaforma/sintesi.hpp"

using namespace nucleo;

static const std::string DATI = STUNTS_DATI;
static Scheda auto_di(const char* id) { return leggi_scheda(DATI + "/auto/" + id + ".toml"); }
template <class F> static void in_parallelo(size_t n, F f) {
  std::atomic<size_t> k{0};
  std::vector<std::thread> t;
  for (int i = 0; i < 6; ++i) t.emplace_back([&] { for (size_t j; (j = k++) < n;) f(j); });
  for (auto& x : t) x.join();
}
struct Strada {                                    // una pista già tracciata: la pista non si copia, il percorso la segue
  Pista p;
  Percorso v;
  explicit Strada(const char* n) : p(Pista::leggi(Pista::trova(STUNTS_PISTE, n))), v(Percorso::traccia(p)) {}
};
// il pilota di base al posto del giocatore, con le rimesse che farebbe una persona
static void corri(Duello& d, Pilota& pil, double fino = 900) {
  double meglio = 0, da = 0, ferma = 0;
  while ((d.io.fase != Fase::arrivo || d.lui.fase != Fase::arrivo) && d.ora < fino) {
    d.passo(pil.guida(d.io.auto_, d.io.indice));
    if (std::fabs(d.io.percorsi - meglio) > 15) { meglio = d.io.percorsi; da = d.ora; }
    ferma = d.io.fase == Fase::incidente ? ferma + PASSO : 0;
    if (ferma > 1.6 || (d.io.fase == Fase::corsa && (d.ora - da > 14 || pil.si_arrende()))) { d.rimetti(); pil.ripresa(); da = d.ora; }
  }
}

TEST_CASE("i sei avversari arrivano in fondo, nell'ordine e coi distacchi del gioco del 1990" VUOLE_IL_1990) {
  const Strada s("DEFAULT");
  const auto sei = leggi_piloti(DATI + "/piloti");
  REQUIRE(sei.size() == 6);
  const Scheda q = auto_di("COUN");
  std::vector<double> t(6);
  in_parallelo(6, [&](size_t i) {
    Pilota pil(s.v, q, sei[i], 1);
    Gara g(s.p, s.v, q);
    while (g.fase == Fase::semaforo || (g.fase == Fase::corsa && g.tempo < 300)) g.passo(pil.guida(g.auto_, g.indice));
    t[i] = g.fase == Fase::arrivo && g.rimesse == 0 ? g.tempo : 0;
  });
  const double originali[6] = {173.55, 148.90, 153.15, 171.70, 152.50, 135.05};            // due Countach sulla stessa pista
  for (size_t i = 0; i < 6; ++i) {
    CAPTURE(sei[i].nome); CAPTURE(t[i]);
    REQUIRE(t[i] > 0);
    CHECK(sei[i].numero == static_cast<int>(i) + 1);
    CHECK(t[i] / originali[i] == doctest::Approx(t[5] / originali[5]).epsilon(0.08));      // stessa scala per tutti
    if (i < 5) CHECK(t[i] > t[5] * 1.04);                                                  // nessuno batte il numero sei
  }
}

TEST_CASE("un duello con lo stesso seme è identico, con un altro seme no" VUOLE_IL_1990) {
  const Strada s("EXERCISE");
  const auto sei = leggi_piloti(DATI + "/piloti");
  const Scheda a = auto_di("ANSX"), b = auto_di("AUDI");
  unsigned long long h[3];
  in_parallelo(3, [&](size_t i) {
    Duello d(s.p, s.v, a, b, sei[4], i == 2 ? 8 : 7);
    Pilota pil(s.v, a, 0.75);
    corri(d, pil);
    h[i] = d.impronta();
    CHECK(d.lui.fase == Fase::arrivo);
    CHECK(d.lui.tempo_finale == doctest::Approx(d.lui.orologio() + d.lui.penalita));       // le sue penalità contano come le mie
    CHECK(d.esito() != Esito::in_corso);
    CHECK((d.esito() == Esito::vinta) == (d.io.tempo_finale < d.lui.tempo_finale));
  });
  CHECK(h[0] == h[1]);
  CHECK(h[0] != h[2]);
}

TEST_CASE("due auto che si toccano si scambiano la spinta e non si attraversano" VUOLE_IL_1990) {
  const Strada s("DEFAULT");
  const auto sei = leggi_piloti(DATI + "/piloti");
  const Scheda a = auto_di("COUN"), b = auto_di("LM02");
  const auto& q = s.v.via[20];
  for (const bool tampona : {false, true}) {
    CAPTURE(tampona);
    Duello d(s.p, s.v, a, b, sei[0], 1, {true, 5.0, 0.0});
    d.passo({});
    // di fianco a due metri e mezzo, oppure in coda; la prima si avvicina
    const Quat o = Quat::guarda(q.v, q.a);
    d.io.auto_.posa(q.c - q.d * (tampona ? 0.0 : 1.0) - (tampona ? q.v * 2.4 : Vec3{}), o);
    d.lui.auto_.posa(q.c + q.d * (tampona ? 0.0 : 1.25) + (tampona ? q.v * 2.6 : Vec3{}), o);
    d.io.indice = d.lui.indice = 20;
    const Vec3 verso = tampona ? q.v : q.d;
    d.io.auto_.vel = q.v * 20 + verso * 4;
    d.lui.auto_.vel = q.v * 20;
    const double ma = d.io.auto_.massa(), mb = d.lui.auto_.massa();
    double scambio = 0, perso = 0, dentro = 0;
    for (int i = 0; i < 480; ++i) {
      const int prima = d.contatti;
      const Vec3 va = d.io.auto_.vel, vb = d.lui.auto_.vel;
      d.passo({});
      if (d.contatti > prima && scambio == 0) {
        const double da = dot(d.io.auto_.vel - va, verso), db = dot(d.lui.auto_.vel - vb, verso);
        scambio = db;
        perso = std::fabs(ma * da + mb * db) / (mb * std::fabs(db));
      }
      if (Incrocio e; i > 100 && incrocio(d.io.auto_, d.lui.auto_, e)) dentro = std::max(dentro, e.fondo);
    }
    CHECK(d.contatti >= 1);
    CHECK(scambio > 0.5);                          // la seconda parte nel verso della spinta
    CHECK(perso < 0.12);                           // la quantità di moto resta, a parte l'attrito delle gomme in quel passo
    CHECK(dentro < 0.06);
    CHECK(d.io.fase == Fase::corsa);               // una spallata non è un incidente
  }
}

TEST_CASE("in scia si va più forte, e solo in scia" VUOLE_IL_1990) {
  const Strada s("DEFAULT");
  const auto sei = leggi_piloti(DATI + "/piloti");
  const Scheda a = auto_di("COUN");
  const auto& q = s.v.via[10];
  double v[3];
  for (int caso = 0; caso < 3; ++caso) {           // vicino, lontano, di fianco
    Duello d(s.p, s.v, a, a, sei[0], 1, {true, 5.0, 0.0});
    d.passo({});
    const Quat o = Quat::guarda(q.v, q.a);
    d.io.auto_.posa(q.c - q.d * (caso == 2 ? 2.7 : 0.0), o);
    d.lui.auto_.posa(q.c + q.v * (caso == 1 ? 110.0 : 10.0) + q.d * (caso == 2 ? 2.7 : 0.0), o);
    d.io.auto_.lancia(60); d.lui.auto_.lancia(60);
    d.io.indice = d.lui.indice = 10;
    for (int i = 0; i < 480; ++i) d.passo({1, 0, 0, false, 0});
    v[caso] = norma(d.io.auto_.vel);
    if (caso == 0) CHECK(d.scia_mia() > 0.2);
    if (caso > 0) CHECK(d.scia_mia() < 0.05);
  }
  CHECK(v[0] > v[1] + 0.15);
  CHECK(std::fabs(v[2] - v[1]) < 0.1);
}

TEST_CASE("chi è più veloce passa senza tamponare" VUOLE_IL_1990) {
  const Strada s("DEFAULT");
  const auto sei = leggi_piloti(DATI + "/piloti");
  const Scheda q = auto_di("COUN");
  std::atomic<int> sorpassi{0};
  std::array<double, 6> forte{};
  in_parallelo(6, [&](size_t k) {
    Duello d(s.p, s.v, q, q, sei[k % 2 ? 5 : 4], static_cast<unsigned>(k) + 1);
    Pilota pil(s.v, q, 0.58);                      // chi gioca parte bene ma poi va piano
    corri(d, pil, 170);
    sorpassi += d.sorpassi_suoi > 0;
    forte[k] = d.urto.forza;
    CHECK(d.lui.fase == Fase::arrivo);
    CHECK(d.lui.rimesse == 0);
  });
  CHECK(sorpassi >= 5);
  for (const double f : forte) CHECK(f < 2.5);
}

TEST_CASE("un'auto ferma si scansa dove c'è posto e non fa da tappo dove non ce n'è" VUOLE_IL_1990) {
  const Strada s("DEFAULT");
  const auto sei = leggi_piloti(DATI + "/piloti");
  const Scheda q = auto_di("COUN");
  size_t vite = 0;
  while (vite < s.v.via.size() && s.v.via[vite].tipo != Tipo::avvitamento) ++vite;
  REQUIRE(vite < s.v.via.size());
  in_parallelo(4, [&](size_t k) {
    const size_t dove = k < 2 ? 60 : vite + 2;      // in pieno rettilineo, oppure all'imbocco dell'avvitamento
    Duello d(s.p, s.v, q, q, sei[k % 2 ? 5 : 4], 3);
    const auto& w = s.v.via[dove];
    double vicino = 1e9;
    while (d.lui.percorsi < static_cast<double>(dove) * PASSO_VIA + 120 && d.ora < 90) {
      if (d.ora < 5) { d.io.auto_.posa(w.linea + w.a * 0.62, Quat::guarda(w.v, w.a)); d.io.indice = dove; }
      Comandi m; m.freno_mano = true;
      d.passo(m);
      if (d.ora > 5) vicino = std::min(vicino, norma(d.io.auto_.pos - d.lui.auto_.pos));
    }
    CHECK(d.lui.percorsi > static_cast<double>(dove) * PASSO_VIA + 119);
    CHECK(d.lui.rimesse == 0);
    CHECK(d.contatti == 0);
    if (k < 2) CHECK(vicino > 2.0); else CHECK(vicino < 1.0);
  });
}

TEST_CASE("chi segue nell'avvitamento si fa spazio prima e non frena in salita" VUOLE_IL_1990) {
  const Strada s("DEFAULT");
  const auto sei = leggi_piloti(DATI + "/piloti");
  size_t vite = 0;
  while (vite < s.v.via.size() && s.v.via[vite].tipo != Tipo::avvitamento) ++vite;
  REQUIRE(vite < s.v.via.size());
  struct Caso { const char* auto_; size_t pilota; double mio; };
  static const Caso casi[] = {{"AUDI", 5, 0.74}, {"VETT", 5, 0.74}, {"FGTO", 1, 0.62}, {"ANSX", 1, 0.62}};     // chi gioca sta davanti e va piano
  std::atomic<int> in_coda{0}, passati{0};
  in_parallelo(12, [&](size_t k) {
    const Caso& c = casi[k % 4];
    const Scheda q = auto_di(c.auto_);
    Duello d(s.p, s.v, q, q, sei[c.pilota], static_cast<unsigned>(k) + 1);
    Pilota pil(s.v, q, c.mio);
    bool visto = false;
    while (d.lui.indice < vite + 75 && d.lui.rimesse == 0 && d.ora < 90) {
      d.passo(pil.guida(d.io.auto_, d.io.indice));
      if (d.lui.indice == vite) { const Vicino v = d.visto_da(d.lui, d.io); visto = v.presente && v.avanti > 0 && v.avanti < 25; }
    }
    in_coda += visto;
    passati += d.lui.rimesse == 0 && d.lui.indice >= vite + 75;
  });
  MESSAGE("in coda " << in_coda.load() << ", passati " << passati.load() << " su 12");
  CHECK(in_coda.load() >= 9);                         // altrimenti la prova non prova niente
  CHECK(passati.load() == 12);
}

TEST_CASE("i ritratti: ventiquattro immagini, ognuna coi soli colori che le spettano") {
  std::vector<std::string> sigle;
  for (const auto& p : leggi_piloti(DATI + "/piloti")) {
    sigle.push_back(p.id);
    CAPTURE(p.id);
    REQUIRE(p.colori.size() == 2);
    const auto a = grafica::livrea_di(p.colori, ""), b = grafica::livrea_di(p.colori, p.colori[0]);
    CHECK((a.rampa != b.rampa || std::fabs(a.chiaro - b.chiaro) > 3));                     // le due auto non sono mai dello stesso colore
    CHECK(p.voci.size() == 7);
    for (int m = 0; m < 7; ++m) CHECK(!p.battuta(nome(static_cast<Momento>(m)), 1).empty());
  }
  const grafica::Album album(DATI + "/piloti/ritratti", sigle);
  const auto fissa = grafica::Tavolozza::crea(3, "blu");
  for (const auto& id : sigle) {
    CAPTURE(id);
    const auto* g = album.grande(id);
    REQUIRE(g);
    CHECK(g->w == 224); CHECK(g->h == 280);
    for (const auto c : g->p) if (c < grafica::PRIMO_COLORE || c >= grafica::PRIMO_COLORE + grafica::COLORI_RITRATTO) { FAIL_CHECK("colore fuori posto"); break; }
    for (const char* aria : {"neutro", "lieto", "cupo"}) {
      const auto* q = album.piccolo(id, aria);
      REQUIRE(q);
      CHECK(q->w == 72); CHECK(q->h == 88);
      for (const auto c : q->p) if (c == 0 || q->rgb[c] != fissa.rgb[c]) { FAIL_CHECK("un colore che cambia con lo scenario"); break; }
    }
  }
}

TEST_CASE("il secondo motore si sente dalla sua parte, più acuto se arriva" VUOLE_IL_1990) {
  Veicolo a(auto_di("COUN")), b(auto_di("PMIN"));
  a.posa({0, 1, 0}, Quat{});
  b.posa({4, 1, 1}, Quat{});
  b.passo({1, 0, 0, true, 0}, Pista::leggi(Pista::trova(STUNTS_PISTE, "DEFAULT")).maglia);
  const double giri = b.giri();
  b.vel = {};
  const auto accanto = Altrui::da(a, b, false);
  CHECK(accanto.lato > 0.4); CHECK(accanto.volume > 0.5);
  b.pos = {-4, 1, 1};
  CHECK(Altrui::da(a, b, false).lato < -0.4);
  b.pos = {0, 1, 100}; b.vel = {0, 0, -50};
  const auto arriva = Altrui::da(a, b, false);
  b.vel = {0, 0, 50};
  const auto va = Altrui::da(a, b, false);
  CHECK(arriva.s.giri > giri * 1.1); CHECK(va.s.giri < giri * 0.92);
  CHECK(arriva.volume < accanto.volume * 0.1);
}

TEST_CASE("dai menu alla sfida: si sceglie, si corre, il risultato resta scritto" VUOLE_IL_1990) {
  const auto casa = std::filesystem::temp_directory_path() / ("stunts_prove_" + std::to_string(std::hash<std::thread::id>{}(std::this_thread::get_id())));
  std::filesystem::create_directories(casa);
  {
    Gioco g(DATI, STUNTS_PISTE, (casa / "primati.txt").string());
    grafica::Tela t;
    const auto premi = [&](auto quale, int volte = 1) { for (int i = 0; i < volte; ++i) { Tasti k; k.*quale = true; g.passo(k, 1.0 / 60); } };
    premi(&Tasti::conferma); CHECK(g.dove() == Gioco::Dove::garage);
    premi(&Tasti::conferma); CHECK(g.dove() == Gioco::Dove::piste);
    premi(&Tasti::conferma); CHECK(g.dove() == Gioco::Dove::avversario);
    g.disegna(t);
    const auto da_solo = g.tavolozza().rgb;
    premi(&Tasti::giu);
    g.disegna(t);
    CHECK(g.tavolozza().rgb != da_solo);           // i colori del ritratto
    premi(&Tasti::su, 2); premi(&Tasti::giu, 3);   // il giro della lista riporta a Bernie più uno
    premi(&Tasti::indietro); CHECK(g.dove() == Gioco::Dove::piste);
    g.parti("EXERCISE", "P962", false, "BR", "LM02");
    for (int i = 0; i < 6000 && g.dove() == Gioco::Dove::carico; ++i) { g.passo({}, 1.0 / 60); std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
    REQUIRE(g.dove() == Gioco::Dove::gara);
    REQUIRE(g.duello());
    CHECK(g.duello()->stile().id == "BR");
    CHECK(g.duello()->lui.auto_.scheda().id == "LM02");
    Pilota pil(g.gara()->via(), g.scheda(), 0.80);
    for (int i = 0; i < 60 * 240 && g.duello()->lui.fase != Fase::arrivo; ++i) {
      Tasti k;
      k.guida = pil.guida(g.gara()->auto_, g.gara()->indice);
      if (g.gara()->fase == Fase::incidente) { k.conferma = true; pil.ripresa(); }
      g.passo(k, 1.0 / 60);
    }
    CHECK(g.gara()->fase == Fase::arrivo);
    CHECK(g.duello()->esito() == Esito::vinta);
    for (int i = 0; i < 30; ++i) g.passo({}, 1.0 / 60);
    g.disegna(t);
    // rivincita, pausa, da capo, uscita: niente di tutto questo tocca il conto delle sfide
    premi(&Tasti::conferma);
    CHECK(g.gara()->fase == Fase::semaforo); CHECK(g.duello()->lui.fase == Fase::semaforo); CHECK(g.duello()->contatti == 0);
    for (int i = 0; i < 60 * 8; ++i) g.passo({}, 1.0 / 60);
    CHECK(g.duello()->lui.percorsi > 20);          // l'avversario parte anche se io resto fermo
    premi(&Tasti::pausa); CHECK(g.dove() == Gioco::Dove::pausa);
    const auto ferma = g.duello()->impronta();
    for (int i = 0; i < 60; ++i) g.passo({}, 1.0 / 60);
    g.disegna(t);
    CHECK(g.duello()->impronta() == ferma);
    premi(&Tasti::indietro); CHECK(g.dove() == Gioco::Dove::gara);
    premi(&Tasti::pausa); premi(&Tasti::giu); premi(&Tasti::conferma);
    CHECK(g.dove() == Gioco::Dove::gara); CHECK(g.gara()->fase == Fase::semaforo); CHECK(g.duello()->lui.percorsi < 5);
    premi(&Tasti::pausa); premi(&Tasti::su); premi(&Tasti::conferma);
    CHECK(g.dove() == Gioco::Dove::avversario); CHECK(!g.duello());
    g.disegna(t);
  }
  const Sfide s((casa / "sfide.txt").string());
  CHECK(s.di("BR").vinte == 1); CHECK(s.di("BR").perse == 0); CHECK(s.di("SV").vinte == 0);
  CHECK(Primati((casa / "primati.txt").string()).di("EXERCISE", "P962") > 0);
  std::filesystem::remove_all(casa);
}

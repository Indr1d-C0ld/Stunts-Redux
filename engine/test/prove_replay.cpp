// Il replay e il fantasma: ciò che si rivede è ciò che è successo, bit per bit; indietro, avanti, da un file, e da dove si vuole si riprende.
#include "doctest.h"
#include "originali.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>
#include <memory>
#include <random>

#include "nucleo/duello.hpp"
#include "nucleo/pilota.hpp"
#include "nucleo/replay.hpp"

using namespace nucleo;

namespace {
const std::vector<Scheda>& garage() { static const auto g = leggi_garage(Strati(STUNTS_DATI)); return g; }
const Scheda& auto_(const std::string& id) { return *std::find_if(garage().begin(), garage().end(), [&](const Scheda& s) { return s.id == id; }); }
const std::vector<Stile>& piloti() { static const auto p = leggi_piloti(Strati(STUNTS_DATI)); return p; }

struct Mondo {
  Pista pista; Percorso via;
  explicit Mondo(const std::string& nome) { for (const auto& f : Pista::elenco(STUNTS_PISTE)) if (f.find("/" + nome + ".") != std::string::npos) pista = Pista::leggi(f); via = Percorso::traccia(pista); }
};
const Mondo& mondo(const std::string& n) { static std::map<std::string, std::unique_ptr<Mondo>> m; auto& q = m[n]; if (!q) q = std::make_unique<Mondo>(n); return *q; }

struct Corsa {                                     // uno che guida bene ma ogni tanto sbaglia, tocca gli aiuti, si fa rimettere in pista
  const Mondo& m;
  std::unique_ptr<Gara> sola; std::unique_ptr<Duello> due;
  Campo c;
  Pilota pilota;
  std::unique_ptr<Ripresa> r;
  std::mt19937 caso{7};
  double storto = 0; int per = 0, i = 0;                // i: passi fatti in tutto
  Corsa(const std::string& pista, const std::string& a, const std::string& contro = "", unsigned seme = 5) : m(mondo(pista)), pilota(m.via, auto_(a)) {
    if (contro.empty()) { sola = std::make_unique<Gara>(m.pista, m.via, auto_(a)); c.sola = sola.get(); }
    else { due = std::make_unique<Duello>(m.pista, m.via, auto_(a), auto_(a), *std::find_if(piloti().begin(), piloti().end(), [&](const Stile& s) { return s.id == contro; }), seme); c.due = due.get(); }
    r = std::make_unique<Ripresa>(c);
  }
  Gara& g() { return c.io(); }
  Comandi mani(bool sbaglia) {
    Comandi k = due ? pilota.guida(g().auto_, g().indice, due->visto_da(due->io, due->lui)) : pilota.guida(g().auto_, g().indice);
    if (sbaglia && per <= 0 && caso() % 2400 == 0) { storto = (caso() % 2 ? 1 : -1) * 0.8; per = 200 + static_cast<int>(caso() % 200); }
    if (per > 0) { --per; k.sterzo += storto; k.gas = 1; k.freno = 0; }
    return k;
  }
  void corri(int passi, bool sbaglia) {
    int fermo = 0;
    for (int k = 0; k < passi; ++k, ++i) {
      if (sbaglia && i == 480 * 9) g().auto_.aiuti.antislittamento = false;
      if (sbaglia && i == 480 * 14 + 3) { g().severita(Severita::ridotti); if (due) due->lui.severita(Severita::ridotti); }
      if (sbaglia && i == 480 * 21) g().auto_.aiuti = {false, false, true, true};
      if (sbaglia && i == 480 * 23) g().auto_.aiuti = {};
      if (g().fase == Fase::incidente ? ++fermo > 300 : pilota.si_arrende()) { r->rimetti(); pilota.ripresa(); fermo = 0; }
      r->passo(mani(sbaglia));
    }
  }
};
double secondi(std::chrono::steady_clock::time_point da) { return std::chrono::duration<double>(std::chrono::steady_clock::now() - da).count(); }
}  // namespace

TEST_CASE("replay: una corsa ricominciata è identica a una appena partita" VUOLE_IL_1990) {
  for (const bool in_due : {false, true}) {
    CAPTURE(in_due);
    Corsa a("DEFAULT", "COUN", in_due ? "SV" : ""), b("DEFAULT", "COUN", in_due ? "SV" : "", 99);
    b.corri(480 * 50, true);                       // freni roventi, lamiere storte, gomme calde
    if (!in_due) CHECK_FALSE(b.g().auto_.danni.intatta());
    if (in_due) b.due->ricomincia(5); else b.sola->ricomincia();
    b.g().auto_.aiuti = {}; b.g().severita(Severita::reali); if (in_due) b.due->lui.severita(Severita::reali);
    b.r->da_capo();
    b.pilota = Pilota(b.m.via, auto_("COUN")); b.caso.seed(7); b.storto = 0; b.per = b.i = 0;
    a.corri(480 * 30, true); b.corri(480 * 30, true);
    CHECK(a.c.impronta() == b.c.impronta());
    CHECK(a.r->nastro().byte() == b.r->nastro().byte());
  }
}

TEST_CASE("replay: avanti e indietro si ritrova la stessa corsa, bit per bit, e poi il presente" VUOLE_IL_1990) {
  for (const bool in_due : {false, true}) {
    CAPTURE(in_due);
    Corsa q("DEFAULT", "COUN", in_due ? "SV" : "");
    std::map<std::uint32_t, unsigned long long> vera;
    for (int k = 0; k < 90; ++k) { q.corri(333, true); vera[q.r->passi()] = q.c.impronta(); }
    q.corri(77, true);
    const auto adesso = q.c.impronta();
    const double tempo = q.g().tempo;
    CHECK(q.g().rimesse > 0);
    CHECK(q.r->nastro().eventi.size() >= 6);
    q.r->apri();
    CHECK(q.r->ora() == 0);
    CHECK(q.g().fase == Fase::semaforo);
    std::vector<std::uint32_t> dove;
    for (const auto& [p, h] : vera) dove.push_back(p);
    std::shuffle(dove.begin(), dove.end(), std::mt19937(3));
    int storte = 0;
    for (const auto p : dove) { q.r->vai(p); storte += q.c.impronta() != vera[p]; }
    CHECK(storte == 0);
    q.r->vai(0);                                   // e a passi ineguali, come a velocità cambiata
    std::uint32_t k = 0;
    while (q.r->avanza(1 + k++ % 37)) if (const auto i = vera.find(q.r->ora()); i != vera.end()) storte += q.c.impronta() != i->second;
    CHECK(storte == 0);
    CHECK(q.c.impronta() == adesso);
    q.r->vai(1000);
    q.r->chiudi();
    CHECK(q.c.impronta() == adesso);
    CHECK(q.g().tempo == tempo);
    q.corri(500, false);                           // e la corsa va avanti come se niente fosse
    q.r->apri(); q.r->vai(q.r->passi()); const auto h = q.c.impronta(); q.r->chiudi();
    CHECK(q.c.impronta() == h);
  }
}

TEST_CASE("replay: un file si rilegge, si rifà tutta la corsa e torna identica" VUOLE_IL_1990) {
  for (const bool in_due : {false, true}) {
    CAPTURE(in_due);
    Corsa q("DEFAULT", "COUN", in_due ? "BR" : "", 1234);
    int giri = 0;
    while (q.r->gira() && giri++ < 400) q.corri(480, giri < 60);
    CHECK(q.g().fase == Fase::arrivo);
    CHECK_FALSE(q.r->gira());                      // dopo l'arrivo il nastro si ferma da solo
    Replay f;
    f.carta.pista = "DEFAULT"; f.carta.titolo = "Accentàta: ìè, con spazi"; f.carta.auto_ = f.carta.nome_auto = f.carta.chiave_auto = "COUN"; f.carta.assetto = "Suzuka, ritoccato";
    if (in_due) { f.carta.pilota = "BR"; f.carta.sua = "COUN"; f.carta.seme = 1234; }
    f.carta.tempo = q.g().tempo_finale; f.carta.impronta = q.r->impronta(); f.carta.rimesse = q.g().rimesse;
    f.nastro = q.r->nastro(); f.mia = q.r->mia(); f.sua = q.r->sua();
    const std::string byte = f.file();
    MESSAGE(std::string(in_due ? "in due: " : "da soli: ") << static_cast<int>(byte.size() / 1024) << " kB per " << q.r->passi() / 480 << " s, comandi " << f.nastro.byte().size() / 1024 << " kB, traccia " << f.mia.byte().size() / 1024 << " kB");
    CHECK(byte.size() < 400000);
    const Replay g = Replay::leggi(byte);
    CHECK(g.file() == byte);
    CHECK(g.carta.titolo == f.carta.titolo); CHECK(g.carta.assetto == f.carta.assetto); CHECK(g.carta.seme == f.carta.seme); CHECK(g.carta.impronta == f.carta.impronta);
    CHECK(g.carta.tempo == doctest::Approx(f.carta.tempo).epsilon(1e-5));
    Corsa n("DEFAULT", "COUN", in_due ? "BR" : "", 1234);
    const auto da = std::chrono::steady_clock::now();
    CHECK(n.r->ripercorri(g.nastro, g.mia, g.sua, g.carta.impronta, q.g().tempo_finale));
    MESSAGE("rifatta in " << secondi(da) << " s");
    CHECK(n.r->scarto() < 0.001);
    CHECK(n.r->fatti().size() == q.r->fatti().size());
    for (size_t i = 0; i < std::min(n.r->fatti().size(), q.r->fatti().size()); ++i) { const auto &a = n.r->fatti()[i], &b = q.r->fatti()[i]; CHECK(a.passo == b.passo); CHECK(a.che == b.che); CHECK(a.testo == b.testo); }
    n.r->vai(n.r->passi());
    CHECK(n.c.impronta() == q.r->impronta());
    CHECK(n.g().tempo_finale == q.g().tempo_finale);
    // con un'altra auto non può tornare: si vede la traccia, e lo si dice
    const Mondo& m = q.m;
    if (!in_due) {
      Scheda altra = auto_("COUN"); altra.mot.limitatore *= 0.97; for (auto& c : altra.mot.coppia) c.second *= 1.02;
      Gara h(m.pista, m.via, altra); Campo c; c.sola = &h;
      Ripresa r(c);
      CHECK_FALSE(r.ripercorri(g.nastro, g.mia, g.sua, g.carta.impronta, q.g().tempo_finale));
      CHECK_FALSE(r.esatta());
      double peggio = 0;
      q.r->apri();
      for (std::uint32_t p = 0; p < q.r->passi(); p += 1200) { r.vai(p); q.r->vai(p); peggio = std::max(peggio, norma(h.auto_.pos - q.g().auto_.pos)); }
      CHECK(peggio < 0.01);
      r.vai(r.passi()); CHECK(h.fase == Fase::arrivo); CHECK(h.tempo_finale == q.g().tempo_finale);
      CHECK_FALSE(r.continua());                   // da una traccia non si guida
    }
  }
}

TEST_CASE("replay: da metà si riprende a guidare, e il nastro resta coerente" VUOLE_IL_1990) {
  Corsa q("DEFAULT", "COUN", "SV");
  q.corri(480 * 30, true);
  const auto fine = q.c.impronta();
  const Nastro tutto = q.r->nastro();
  q.r->apri();
  q.r->vai(480 * 12 + 17);
  const size_t fatti = q.r->fatti().size();
  CHECK(q.r->continua());
  CHECK(q.r->passi() == 480 * 12 + 17);
  CHECK(q.r->fatti().size() <= fatti);
  // rifacendo a mano gli stessi comandi si arriva nello stesso punto
  size_t e = 0;
  while (e < tutto.eventi.size() && tutto.eventi[e].passo < q.r->passi()) ++e;
  while (q.r->passi() < tutto.passi) {
    for (; e < tutto.eventi.size() && tutto.eventi[e].passo == q.r->passi(); ++e) {
      const auto& v = tutto.eventi[e];
      if (v.che == Nastro::Che::rimessa) q.r->rimetti(); else if (v.che == Nastro::Che::aiuti) q.g().auto_.aiuti = Nastro::da_byte(v.valore); else { q.g().severita(static_cast<Severita>(v.valore)); q.due->lui.severita(static_cast<Severita>(v.valore)); }
    }
    q.r->passo(Nastro::comandi(tutto.tratti[tutto.tratto(q.r->passi())]));
  }
  CHECK(q.c.impronta() == fine);
  CHECK(q.r->nastro().byte() == tutto.byte());
  // e con comandi diversi si va altrove, ma quello che si rivede è quello che si è fatto
  q.r->apri(); q.r->vai(480 * 8); CHECK(q.r->continua());
  q.caso.seed(1234); q.corri(480 * 15, true);
  const auto nuova = q.c.impronta();
  CHECK(nuova != fine);
  q.r->apri(); q.r->vai(100); q.r->vai(q.r->passi());
  CHECK(q.c.impronta() == nuova);
}

TEST_CASE("replay: un file rovinato si rifiuta, non fa danni" VUOLE_IL_1990) {
  Corsa q("DEFAULT", "COUN");
  q.corri(480 * 12, true);
  const std::string n = q.r->nastro().byte(), t = q.r->mia().byte();
  std::mt19937 caso(11);
  int rifiutati = 0, letti = 0;
  for (int k = 0; k < 6000; ++k) {
    std::string s = k % 2 ? n : t;
    if (k % 5 == 0) s.resize(caso() % s.size());
    else for (unsigned j = 0; j <= caso() % 4; ++j) s[caso() % (k % 3 ? s.size() : std::min<size_t>(s.size(), 40))] = static_cast<char>(caso());
    try {
      if (k % 2) { const Nastro x = Nastro::leggi(s); for (std::uint32_t p = 0; p < x.passi; p += 1 + x.passi / 50) if (!x.tratti.empty()) { const Comandi c = Nastro::comandi(x.tratti[x.tratto(p)]); CHECK(std::fabs(c.sterzo) <= 1); CHECK(c.gas >= 0); CHECK(c.gas <= 1); } }
      else { const Traccia x = Traccia::leggi(s); for (double p = 0; p < 7000; p += 311) (void)x.a_passo(p); for (double p = -1; p < 14; p += 0.7) (void)x.a_orologio(p); (void)x.passaggi(); }
      ++letti;
    } catch (const std::runtime_error&) { ++rifiutati; }
  }
  CHECK(rifiutati > 500); CHECK(letti > 100);      // certi errori danno numeri possibili: li scopre il confronto con la corsa rifatta
  for (const char* s : {"", "PK", "formato 1\n", "PK\x03\x04 niente"}) CHECK_THROWS_AS(Replay::leggi(s), std::runtime_error);
  CHECK_THROWS_WITH(CartaReplay::leggi("formato 99\npista X\nauto Y\n"), "questo replay è di una versione più nuova del gioco");
  CHECK_THROWS_AS(CartaReplay::leggi("formato 1\npista X\nauto Y\ntempo nan\n"), std::runtime_error);
  CHECK_THROWS_AS(CartaReplay::leggi("formato 1\npista X\n"), std::runtime_error);
}

TEST_CASE("fantasma: contro sé stessi il distacco è zero, e dopo un guaio l'orologio torna in pari" VUOLE_IL_1990) {
  Corsa q("DEFAULT", "COUN");
  int giri = 0;
  while (q.r->gira() && giri++ < 400) q.corri(480, giri < 40);
  CHECK(q.g().fase == Fase::arrivo);
  const Fantasma f(q.r->mia());
  double peggio = 0, lontano = 0;
  q.r->apri();
  double avanti = 0;
  for (std::uint32_t p = 0; p < q.r->passi(); p += 97) {
    q.r->vai(p);
    if (q.g().fase == Fase::semaforo || q.g().fase == Fase::arrivo) continue;
    if (q.g().fase == Fase::corsa) lontano = std::max(lontano, norma(f.dove(q.g().orologio()).pos - q.g().auto_.pos));
    if (q.g().metri() <= avanti + 0.5) continue;   // dove si era già passati conta la prima volta
    avanti = q.g().metri();
    const double t = f.tempo_a(avanti);
    if (t >= 0) peggio = std::max(peggio, std::fabs(q.g().tempo - t));
  }
  CHECK(peggio < 0.06);
  CHECK(lontano < 0.1);
  CHECK(f.tempo_a(-50) == -1); CHECK(f.tempo_a(1e6) == -1);
  CHECK(f.arrivato(1e6)); CHECK_FALSE(f.arrivato(1));
}

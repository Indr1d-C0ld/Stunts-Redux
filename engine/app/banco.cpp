// Banco di prova a riga di comando.
// STUNTS_STRATI=cartella[:cartella...] mette una o più mod sopra i dati del gioco; una pista può essere anche il percorso di un TRK.
// STUNTS_ASSETTO="Suzuka", oppure "barra_ant=20 finale=-4", regola l'auto di chi corre (non quelle degli avversari).
//   banco prestazioni [CODICE]        accelerazione, velocità massima, frenata e tenuta laterale a confronto con le attese
//   banco telaio [CODICE]             come si muovono le parti: rollio, affondo, sottosterzo, ruote sul mosso, caduta da un metro
//   banco voci CODICE                 ogni voce dell'assetto, portata al minimo e al massimo: che cosa cambia davvero
//   banco assetto CODICE [pronti | voce=valore ...]   un assetto a confronto con la serie; con "pronti" quelli scritti nella scheda
//   banco danni [CODICE]              ogni auto contro un muro: davanti, d'angolo, di fianco, da dietro e sul tetto, con ciò che si rompe
//   banco piste                       quali TRK si chiudono
//   banco tutte CODICE [margine] [km] il pilota automatico su tutte le piste (o fino a quei km), in parallelo: tempo e rimesse
//   banco nastri CODICE [PILOTA]     su ogni pista registra una corsa con qualche errore, la salva, la rifà dal file e ci salta avanti e indietro: deve tornare identica
//   banco cronaca CODICE [PILOTA]    una corsa per pista con qualche errore, e che cosa ne dice il cronista: ogni misura dal minimo al massimo, e gli obiettivi che ne vengono
//   banco spettacolo [CODICE [matto]] i punti di spettacolo del pilota automatico su ogni pista, contro le soglie delle medaglie, e quali figure li fanno;
//                                     matto: a ogni occasione tira il freno a mano e butta l'auto di traverso
//   banco scuola [LEZIONE]            ogni lezione corsa dal maestro, e da maestri più o meno prudenti: misura, medaglia, che cosa manca
//   banco scuola LEZIONE cerca [QUANTI] [GESTI] [SECONDI] [piede|traverso|bilico|piroetta]   prova gesti a caso e dice i migliori, pronti da copiare nella lezione;
//                                     piede: solo gas e freno, il volante resta al pilota
//   banco replay FILE                 rifà la corsa di un file .replay e dice se torna
//   banco giro PISTA CODICE [margine] il pilota automatico fa un giro
//   banco note PISTA CODICE           le note del navigatore
//   banco rivali CODICE [PISTA,...] [seme]            i sei avversari da soli, tutti con quell'auto: tempi e rimesse
//   banco duello PISTA CODICE PILOTA [seme] [CODICE2] [MANO]   il pilota automatico contro un avversario: contatti, sorpassi, distacco
//   banco campionati [CHIAVE] [seme]                 ogni campionato corso dai sei avversari: arrivi, distacchi, classifica
//   banco tempi [PISTA]                              i tempi dei sei con ogni auto: è data/tempi/rivali.txt
//   banco torneo [seme] [CODICE,...]                 tutti e sei contro il pilota di base, su molte auto e piste: il riepilogo
//   banco duelli CODICE [seme]        lo stesso contro tutti e sei, su sei piste diverse
//   banco traccia PISTA CODICE [margine] [da] [a]   stato ogni decimo di secondo
#include <array>
#include <random>
#include <map>
#include <cstdio>
#include <deque>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <algorithm>
#include <atomic>
#include <thread>

#include "dita.hpp"
#include "nucleo/campionato.hpp"
#include "nucleo/assetto.hpp"
#include "nucleo/cronista.hpp"
#include "nucleo/duello.hpp"
#include "nucleo/gara.hpp"
#include "nucleo/misure.hpp"
#include "nucleo/obiettivi.hpp"
#include "nucleo/replay.hpp"
#include "nucleo/scuola.hpp"
#include "nucleo/spettacolo.hpp"
#include "nucleo/strati.hpp"

using namespace nucleo;

static const Strati& dati() { static const Strati q = Strati::con_ambiente(STUNTS_DATI); return q; }
static Scheda serie_di(const std::string& id) { return leggi_scheda(dati().file("auto/" + id + ".toml")); }
static Scheda auto_di(const std::string& id) {
  const Scheda s = serie_di(id);
  const char* e = std::getenv("STUNTS_ASSETTO");
  return e ? regola(s, a_parole(s, e)) : s;
}
static std::vector<Stile> piloti() { return leggi_piloti(dati()); }
static Pista pista_di(const std::string& n) { return Pista::leggi(n.find('/') == std::string::npos ? Pista::trova(STUNTS_PISTE, n) : n); }

// Al più otto lavori insieme: le prove finiscono presto e la macchina resta usabile.
template <class F> static void in_parallelo(size_t n, F f) {
  std::atomic<size_t> prossimo{0};
  std::vector<std::thread> t;
  for (unsigned k = 0; k < std::min(8u, std::max(1u, std::thread::hardware_concurrency())); ++k)
    t.emplace_back([&] { for (size_t i; (i = prossimo++) < n;) f(i); });
  for (auto& x : t) x.join();
}

int main(int argc, char** argv) try {
  const std::string cosa = argc > 1 ? argv[1] : "";
  Regole cielo;                                     // STUNTS_CIELO=pioggia: con quel tempo
  if (const char* c = std::getenv("STUNTS_CIELO"); c && !leggi(c, cielo.meteo.che)) throw std::runtime_error(std::string("che tempo e' ") + c);
  if (cosa == "prestazioni") {
    std::printf("auto   CV    0-100 (att.)   400 m (att.)   Vmax (att.)     100-0 (att.)   g lat (att.)\n");
    const auto garage = leggi_garage(dati());
    std::vector<Misure> mis(garage.size());
    in_parallelo(garage.size(), [&](size_t i) { if (argc <= 2 || garage[i].id == argv[2]) mis[i] = misura(garage[i]); });
    for (size_t i = 0; i < garage.size(); ++i) {
      const Scheda& s = garage[i];
      const Misure& m = mis[i];
      if (argc > 2 && s.id != argv[2]) continue;
      std::printf("%-5s %4.0f  %5.2f (%5.2f)  %5.2f (%5.2f)  %6.1f (%5.1f)  %5.1f (%5.1f)  %4.2f (%4.2f)\n", s.id.c_str(), s.potenza_massima() / 735.5,
                  m.zero_cento, s.attese.zero_cento, m.quattrocento, s.attese.quattrocento, m.velocita_massima, s.attese.velocita_massima,
                  m.frenata_100, s.attese.frenata_100, m.laterale, s.attese.laterale);
    }
    return 0;
  }
  if ((cosa == "voci" || cosa == "assetto") && argc > 2) {
    const Scheda s = auto_di(argv[2]);
    const auto tutte = voci(s);
    struct Riga { std::string nome; Assetto a; ProvaAssetto p; };
    std::vector<Riga> r{{"di serie", {}, {}}};
    if (cosa == "voci") for (const auto& v : tutte) for (int n : {v.da, v.a}) { if (!v.posizioni.empty() && n == 0) continue; Riga q; q.nome = v.id + " " + valore(s, v, n); q.a.metti(v.id, n); if (n) r.push_back(std::move(q)); }
    if (cosa == "assetto" && argc > 3 && std::string(argv[3]) == "pronti") for (const auto& p : s.officina.pronti) r.push_back({p.nome, da_misure(s, {p.voci.begin(), p.voci.end()}), {}});
    else if (cosa == "assetto" && argc > 3) {
      std::map<std::string, double> m;
      for (int i = 3; i < argc; ++i) if (const char* u = std::strchr(argv[i], '=')) m[std::string(argv[i], static_cast<size_t>(u - argv[i]))] = std::atof(u + 1);
      std::vector<std::string> avvisi;
      r.push_back({"così", da_misure(s, m, &avvisi), {}});
      for (const auto& q : avvisi) std::printf("%s\n", q.c_str());
    }
    in_parallelo(r.size() * 3, [&](size_t i) { prova_assetto(regola(s, r[i / 3].a), r[i / 3].p, static_cast<int>(i % 3)); });
    std::printf("%-34s  0-100   400 m    Vmax  100-0 | destra coda  sinist.  veloce coda   terra  0-60t  0-60n | rollio affondo sottost. freno | ballo asf. terra | tocca  ferma  trav.\n", s.breve.c_str());
    for (const auto& q : r) {
      const auto& p = q.p; const auto& z = r[0].p;
      if (&q == &r[0]) std::printf("%-34s  %5.2f   %5.2f   %5.1f  %5.1f |  %5.3f %+5.1f  %5.3f   %5.3f %+5.1f   %5.3f  %5.2f  %5.2f |  %5.2f  %5.2f   %+5.2f %+5.1f | %5.1f  %5.1f | %5.2f  %5.2f  %5.1f\n", q.nome.c_str(), p.m.zero_cento, p.m.quattrocento, p.m.velocita_massima, p.m.frenata_100, p.destra.g, p.destra.coda, p.sinistra.g, p.veloce.g, p.veloce.coda, p.terra.g, p.spunto_terra, p.spunto_neve, p.t.rollio, p.t.affondo, p.t.sottosterzo, p.freno, p.t.ballo[0], p.t.ballo[1], p.tocca, p.t.assesta, p.traverso);
      else std::printf("%-34s  %+5.2f   %+5.2f   %+5.1f  %+5.1f |  %+5.3f %+5.1f  %+5.3f   %+5.3f %+5.1f   %+5.3f  %+5.2f  %+5.2f |  %+5.2f  %+5.2f   %+5.2f %+5.1f | %+5.1f  %+5.1f | %+5.2f  %+5.2f  %+5.1f\n", q.nome.c_str(), p.m.zero_cento - z.m.zero_cento, p.m.quattrocento - z.m.quattrocento, p.m.velocita_massima - z.m.velocita_massima, p.m.frenata_100 - z.m.frenata_100, p.destra.g - z.destra.g, p.destra.coda - z.destra.coda, p.sinistra.g - z.sinistra.g, p.veloce.g - z.veloce.g, p.veloce.coda - z.veloce.coda, p.terra.g - z.terra.g, p.spunto_terra - z.spunto_terra, p.spunto_neve - z.spunto_neve, p.t.rollio - z.t.rollio, p.t.affondo - z.t.affondo, p.t.sottosterzo - z.t.sottosterzo, p.freno - z.freno, p.t.ballo[0] - z.t.ballo[0], p.t.ballo[1] - z.t.ballo[1], p.tocca - z.tocca, p.t.assesta - z.t.assesta, p.traverso - z.traverso);
    }
    return 0;
  }
  if (cosa == "danni") {
    struct Prova { const char* nome; double x, y, z; Vec3 verso; };      // punto in frazioni di larghezza, altezza e lunghezza
    const Prova prove[] = {{"muro davanti", 0, 0.45, 0, {0, 0, 1}}, {"angolo ant. destro", 0.34, 0.45, 0, {0, 0, 1}}, {"fianco sinistro", -0.5, 0.45, 0.45, {1, 0, 0}}, {"fianco dietro", 0.5, 0.45, 0.7, {-1, 0, 0}}, {"tamponata", 0, 0.45, 1, {0, 0, -1}}, {"sul tetto", 0, 1, 0.5, {0, -1, 0}}};
    for (const auto& s : leggi_garage(dati())) {
      if (argc > 2 && s.id != argv[2]) continue;
      std::printf("%s  %s\n", s.id.c_str(), s.rob.telaio.c_str());
      for (const auto& q : prove) for (const double kmh : {15.0, 30.0, 45.0}) {
        Danni d(s);
        const double v = kmh / 3.6;
        d.urto({q.x * s.dim.larghezza, q.y * s.dim.altezza, q.z * s.dim.lunghezza}, q.verso, 0.5 * s.massa.totale * v * v, v, 0);
        d.passo({}, PASSO);
        double c = 0;
        for (size_t z = 0; z < ZONE; ++z) c = std::max(c, d.schiaccia(static_cast<Zona>(z)));
        std::printf("  %-19s %2.0f km/h  %3.0f cm  carrozzeria %3.0f%%  meccanica %3.0f%% %s|", q.nome, kmh, c * 100, d.carrozzeria() * 100, d.meccanica() * 100, d.fatale() ? d.fatale() : "");
        for (size_t i = 0; i < PEZZI; ++i) if (const Pezzo k = static_cast<Pezzo>(i); d.presente(k) && d.salute(k) < 0.8 && (i >= CARROZZERIA || argc > 2)) std::printf(" %s%s %.0f", d.staccato(k) ? "VIA " : "", nome(k), d.salute(k) * 100);
        std::puts("");
      }
    }
    return 0;
  }
  if (cosa == "piste") {
    const auto f = Pista::elenco(STUNTS_PISTE);
    std::vector<std::string> righe(f.size());
    std::atomic<int> ok{0};
    in_parallelo(f.size(), [&](size_t i) {
      const Pista p = Pista::leggi(f[i]);
      const Percorso v = Percorso::traccia(p);
      ok += v.chiuso;
      char r[240];
      int k = std::snprintf(r, sizeof r, "%-10s scenario %d  elementi %3zu  triangoli %6zu  ", p.nome.c_str(), p.scenario, p.elementi.size(), p.maglia.triangoli.size());
      if (v.chiuso) std::snprintf(r + k, sizeof r - static_cast<size_t>(k), "chiusa  %6.0f m, %zu salti", v.lunghezza, v.salti.size());
      else std::snprintf(r + k, sizeof r - static_cast<size_t>(k), "APERTA  %s", v.difetto.c_str());
      righe[i] = r;
    });
    for (const auto& r : righe) std::puts(r.c_str());
    std::printf("%d piste chiuse su %zu\n", ok.load(), f.size());
    return 0;
  }
  if (cosa == "telaio") {
    const auto garage = leggi_garage(dati());
    std::vector<Telaio> mis(garage.size());
    in_parallelo(garage.size(), [&](size_t i) { if (argc <= 2 || garage[i].id == argv[2]) mis[i] = misura_telaio(garage[i]); });
    std::puts("auto  rollio affondo siede  sottost. mani   ruote Hz    asfalto: carico staccata scocca   terra: carico staccata scocca    erba: carico staccata scocca   caduta: corsa ferma dopo");
    for (size_t i = 0; i < garage.size(); ++i) {
      if (argc > 2 && garage[i].id != argv[2]) continue;
      const Telaio& t = mis[i];
      std::printf("%-5s %5.2f  %5.2f  %5.2f   %+5.2f  %5.1f  %4.1f %4.1f", garage[i].id.c_str(), t.rollio, t.affondo, t.siede, t.sottosterzo, t.fatica, t.salto_ruota[0], t.salto_ruota[1]);
      for (int f = 0; f < 3; ++f) std::printf("           %5.1f%%  %5.1f%%  %.3f g", t.ballo[f], t.volo[f], t.scossa[f]);
      std::printf("         %3.0f%%   %.2f s\n", t.corsa_caduta * 100, t.assesta);
    }
    return 0;
  }

  if (cosa == "tutte" && argc > 2) {
    const auto f = Pista::elenco(STUNTS_PISTE);
    const Scheda s = auto_di(argv[2]);
    const double m = argc > 3 ? std::atof(argv[3]) : 0.82;
    const double limite = (argc > 4 ? std::atof(argv[4]) : 99) * 1000;
    std::atomic<int> pulite{0}, arrivate{0}, provate{0};
    in_parallelo(f.size(), [&](size_t i) {
      const Pista p = Pista::leggi(f[i]);
      const Percorso v = Percorso::traccia(p);
      if (!v.chiuso || v.lunghezza > limite) return;
      ++provate;
      Gara g(p, v, s, cielo);
      Pilota pil(v, g.auto_.scheda(), m, cielo.meteo);
      double meglio = 0, da = 0;
      std::string guai;
      while (g.fase != Fase::arrivo && g.rimesse < 15 && g.tempo < 1800) {
        g.passo(pil.guida(g.auto_, g.indice));
        if (std::fabs(g.percorsi - meglio) > 15) { meglio = g.percorsi; da = g.tempo; }
        const bool ferma = g.fase == Fase::corsa && (g.tempo - da > 20 || pil.si_arrende());
        if (g.fase == Fase::incidente || ferma) {
          if (guai.size() < 260) guai += std::string(" ") + nome(v.via[g.indice].tipo) + "@" + std::to_string(static_cast<int>(g.percorsi)) + (ferma ? "(ferma)" : "");
          g.rimetti();
          pil.ripresa();
          da = g.tempo;
        }
      }
      arrivate += g.fase == Fase::arrivo;
      pulite += g.fase == Fase::arrivo && g.rimesse == 0;
      char r[500];
      std::snprintf(r, sizeof r, "%-9s %6.0f m  %s %7.1f s  %2d rimesse %s", p.nome.c_str(), v.lunghezza, g.fase == Fase::arrivo ? "arrivo" : "FERMA ", g.tempo, g.rimesse, guai.c_str());
      std::puts(r);                                // via via: chi interrompe la prova vede comunque quello che c'è
      std::fflush(stdout);
    });
    std::printf("%s: %d arrivi su %d, %d senza rimesse\n", s.breve.c_str(), arrivate.load(), provate.load(), pulite.load());
    return 0;
  }
  if (cosa == "nastri" && argc > 2) {
    const auto f = Pista::elenco(STUNTS_PISTE);
    const Scheda s = auto_di(argv[2]);
    std::vector<Stile> st;
    if (argc > 3) for (const auto& x : piloti()) if (x.id == argv[3]) st.push_back(x);
    std::atomic<int> uguali{0}, provate{0};
    in_parallelo(f.size(), [&](size_t i) {
      using Ora = std::chrono::steady_clock;
      const Pista p = Pista::leggi(f[i]);
      const Percorso v = Percorso::traccia(p);
      if (!v.chiuso) return;
      ++provate;
      std::unique_ptr<Gara> g[2]; std::unique_ptr<Duello> d[2]; Campo c[2];
      for (int k = 0; k < 2; ++k) if (st.empty()) { g[k] = std::make_unique<Gara>(p, v, s); c[k].sola = g[k].get(); } else { d[k] = std::make_unique<Duello>(p, v, s, s, st[0], 77u); c[k].due = d[k].get(); }
      Pilota pil(v, s);
      Ripresa r(c[0]);
      std::mt19937 caso(static_cast<unsigned>(i) + 1);
      std::vector<std::pair<std::uint32_t, unsigned long long>> segni;
      Gara& io = c[0].io();
      int per = 0, fermo = 0; double storto = 0;
      const auto t0 = Ora::now();
      while (r.gira() && io.tempo < 1500) {
        if (io.fase == Fase::incidente ? ++fermo > 200 : pil.si_arrende()) { r.rimetti(); pil.ripresa(); fermo = 0; }
        Comandi q = d[0] ? pil.guida(io.auto_, io.indice, d[0]->visto_da(d[0]->io, d[0]->lui)) : pil.guida(io.auto_, io.indice);
        if (per <= 0 && caso() % 9600 == 0) { per = 260; storto = caso() % 2 ? 0.7 : -0.7; }
        if (per > 0) { --per; q.sterzo += storto; q.gas = 1; q.freno = 0; }
        r.passo(q);
        if (caso() % 4000 == 0) segni.emplace_back(r.passi(), c[0].impronta());
      }
      const double corsa = std::chrono::duration<double>(Ora::now() - t0).count();
      Replay file;
      file.carta.pista = p.nome; file.carta.auto_ = s.id; file.carta.impronta = r.impronta(); file.carta.tempo = io.tempo_finale;
      if (d[0]) { file.carta.pilota = st[0].id; file.carta.sua = s.id; file.carta.seme = 77; }
      file.nastro = r.nastro(); file.mia = r.mia(); file.sua = r.sua();
      const std::string byte = file.file();
      const Replay letto = Replay::leggi(byte);
      Ripresa r2(c[1]);
      const auto t1 = Ora::now();
      bool bene = r2.ripercorri(letto.nastro, letto.mia, letto.sua, letto.carta.impronta, io.tempo_finale) && r2.impronta() == r.impronta();
      const double rifatta = std::chrono::duration<double>(Ora::now() - t1).count();
      std::shuffle(segni.begin(), segni.end(), caso);
      double salto = 0;
      for (const auto& [q, h] : segni) { const auto t2 = Ora::now(); r2.vai(q); salto = std::max(salto, std::chrono::duration<double>(Ora::now() - t2).count()); bene = bene && c[1].impronta() == h; }
      uguali += bene;
      std::printf("%-9s %s  %6.1f s, %d rimesse, %3zu fatti, %4zu kB; corsa %.2f s, rifatta %.2f s, %2zu salti (il più lento %.0f ms)\n", p.nome.c_str(), bene ? "identica" : "DIVERSA ", r.passi() * PASSO, io.rimesse, r.fatti().size(), byte.size() / 1024, corsa, rifatta, segni.size(), salto * 1000);
      std::fflush(stdout);
    });
    std::printf("%s: %d corse identiche su %d\n", s.breve.c_str(), uguali.load(), provate.load());
    return uguali == provate ? 0 : 1;
  }
  if (cosa == "cronaca" && argc > 2) {
    const auto f = Pista::elenco(STUNTS_PISTE);
    const Scheda s = auto_di(argv[2]);
    std::vector<Stile> st;
    if (argc > 3) for (const auto& x : piloti()) if (x.id == argv[3]) st.push_back(x);
    std::vector<Referto> tutti(f.size());
    std::atomic<long long> passi{0}, spesi{0};
    in_parallelo(f.size(), [&](size_t i) {
      using Ora = std::chrono::steady_clock;
      const Pista p = Pista::leggi(f[i]);
      const Percorso v = Percorso::traccia(p);
      if (!v.chiuso) return;
      std::unique_ptr<Gara> g; std::unique_ptr<Duello> d; Campo c;
      if (st.empty()) { g = std::make_unique<Gara>(p, v, s); c.sola = g.get(); } else { d = std::make_unique<Duello>(p, v, s, s, st[0], 77u); c.due = d.get(); }
      Pilota pil(v, s);
      Cronista cr;
      std::mt19937 caso(static_cast<unsigned>(i) + 1);
      Gara& io = c.io();
      int per = 0, fermo = 0; double storto = 0; long long ns = 0, n = 0;
      while ((io.fase != Fase::arrivo || (d && d->lui.fase != Fase::arrivo)) && io.tempo < 1500) {
        if (io.fase == Fase::incidente ? ++fermo > 200 : pil.si_arrende()) { c.rimetti(); cr.rimessa(); pil.ripresa(); fermo = 0; }
        Comandi q = d ? pil.guida(io.auto_, io.indice, d->visto_da(d->io, d->lui)) : pil.guida(io.auto_, io.indice);
        if (per <= 0 && caso() % 9600 == 0) { per = 260; storto = caso() % 2 ? 0.7 : -0.7; }
        if (per > 0) { --per; q.sterzo += storto; q.gas = 1; q.freno = 0; }
        c.passo(q);
        const auto t0 = Ora::now();
        cr.passo(c, q);
        ns += std::chrono::duration_cast<std::chrono::nanoseconds>(Ora::now() - t0).count(); ++n;
      }
      Referto r = cr.referto(c);
      r.t["pista"] = p.nome; r.t["auto"] = s.id; r.t["quando"] = "2026-12-24 12:00:00";
      if (d) { r.t["pilota"] = st[0].id; r.t["auto_sua"] = s.id; }
      if (!(Referto::leggi(r.riga()).riga() == r.riga()) || Telemetria::leggi(cr.telemetria().csv()).csv() != cr.telemetria().csv()) std::printf("%s: il referto non torna uguale dal file\n", p.nome.c_str());
      tutti[i] = std::move(r); passi += n; spesi += ns;
    });
    std::map<std::string, std::vector<std::pair<double, std::string>>> m;
    Contatori c;
    for (const auto& r : tutti) { if (r.n.empty()) continue; for (const auto& [k, v] : r.n) m[k].emplace_back(v, r.testo("pista")); somma(c, contatori(r)); }
    for (auto& [k, v] : m) { std::sort(v.begin(), v.end()); std::printf("%-22s in %2zu corse: %9.2f  %9.2f  %9.2f (%s)\n", k.c_str(), v.size(), v.front().first, v[v.size() / 2].first, v.back().first, v.back().second.c_str()); }
    std::printf("%.0f ns per passo di gara\n", static_cast<double>(spesi) / static_cast<double>(std::max(1ll, passi.load())));
    std::map<std::string, int> presi;
    const Obiettivi o(dati());
    for (const auto& r : tutti) if (!r.n.empty()) o.valuta(c, &r, [&](const Obiettivo& x, size_t i) { ++presi[x.id(i)]; });
    std::printf("%zu obiettivi su %zu:", presi.size(), o.traguardi());
    for (const auto& [k, n] : presi) std::printf(" %s", k.c_str());
    std::printf("\n");
    return 0;
  }
  if (cosa == "spettacolo") {
    const Listino l = Listino::leggi(dati().file("spettacolo/listino.txt"));
    const auto f = Pista::elenco(std::string(STUNTS_DATI) + "/piste");
    std::vector<Scheda> a;
    const bool matto = argc > 3 && !std::strcmp(argv[3], "matto");
    for (const auto& s : leggi_garage(dati())) if (argc < 3 || !std::strcmp(argv[2], "tutte") || s.id == argv[2]) a.push_back(auto_di(s.id));
    std::vector<Referto> tutti(f.size() * a.size());
    std::vector<std::array<double, 4>> soglie(f.size());
    in_parallelo(tutti.size(), [&](size_t k) {
      const Pista p = Pista::leggi(f[k / a.size()]);
      const Percorso v = Percorso::traccia(p);
      const Scheda& s = a[k % a.size()];
      if (k % a.size() == 0) soglie[k / a.size()] = soglie_spettacolo(v, l);
      Gara g(p, v, s, cielo);
      Campo c; c.sola = &g;
      Pilota pil(v, s);
      Giuria gi(l);
      int fermo = 0;
      double frusta = 0, da_poco = 3, verso = 1;
      std::mt19937 caso(static_cast<unsigned>(k) + 1);
      while (g.fase != Fase::arrivo && g.tempo < 1500) {
        if (g.fase == Fase::incidente ? ++fermo > 200 : pil.si_arrende()) { g.rimetti(); gi.rimessa(); pil.ripresa(); fermo = 0; }
        Comandi q = pil.guida(g.auto_, g.indice);
        if (matto) {                               // ogni quattro secondi, dove la strada è piana: una frustata di freno a mano, più o meno lunga
          const auto& w = v.via[g.indice];
          const bool piana = w.a.y > 0.98 && std::fabs(w.v.y) < 0.03 && !w.volo && g.auto_.appoggi() == 4;
          if (frusta <= 0 && da_poco <= 0 && piana && g.auto_.velocita() > 14) { frusta = 0.25 + 0.05 * static_cast<double>(caso() % 9); da_poco = 4; verso = caso() % 2 ? 1 : -1; }
          if (frusta > 0) { frusta -= PASSO; q.freno_mano = true; q.sterzo = verso; q.gas = 0; }
          da_poco -= PASSO;
        }
        c.passo(q); gi.passo(c);
      }
      gi.referto(tutti[k]); tutti[k].t["pista"] = p.nome;
    });
    std::map<std::string, int> fig;
    for (size_t i = 0; i < f.size(); ++i) {
      std::vector<double> v; int med[5]{};
      for (size_t j = 0; j < a.size(); ++j) { const auto& r = tutti[i * a.size() + j]; v.push_back(r.num("spettacolo")); ++med[medaglia(soglie[i], v.back()) + 1]; for (const auto& [n, x] : r.n) if (n.rfind("figura:", 0) == 0) fig[n.substr(7)] += static_cast<int>(x); }
      std::sort(v.begin(), v.end());
      std::printf("%-16s punti %6.0f %6.0f %6.0f   soglie %6.0f %6.0f %6.0f %6.0f   medaglie: niente %d bronzo %d argento %d oro %d platino %d\n", tutti[i * a.size()].testo("pista").c_str(), v.front(), v[v.size() / 2], v.back(), soglie[i][0], soglie[i][1], soglie[i][2], soglie[i][3], med[0], med[1], med[2], med[3], med[4]);
    }
    for (const auto& [n, x] : fig) std::printf("%s %d   ", n.c_str(), x);
    std::printf("\n");
    return 0;
  }
  if (cosa == "scuola") {
    const Listino li = Listino::leggi(dati().file("spettacolo/listino.txt"));
    const Scuola sc(dati());
    std::vector<Lezione> l;
    for (const auto& q : sc.lezioni()) if (argc < 3 || q.chiave == argv[2]) l.push_back(q);
    if (l.empty()) { std::printf("nessuna lezione\n"); return 1; }
    const auto manca = [](const Lezione& q, const Referto& r) { std::string s; if (!r.arrivata()) s = "arrivo; "; for (const auto& x : q.serve) for (const auto& c : x.se) if (!c.vale(&r, {})) { s += x.testo + "; "; break; } return s; };
    const auto scritto = [](double v) { char b[32]; std::snprintf(b, sizeof b, "%.5g", v); return std::string(b); };
    if (argc > 3 && !std::strcmp(argv[3], "cerca")) {
      const size_t quanti = argc > 4 ? static_cast<size_t>(std::atoi(argv[4])) : 400;
      const int gesti = argc > 5 ? std::atoi(argv[5]) : 3;
      const double lunghi = argc > 6 ? std::atof(argv[6]) : 1.2;
      const std::string come = argc > 7 ? argv[7] : "";
      const bool piede = come == "piede";
      const Palco s = allestisci(l[0], dati());
      struct Prova { Lezione l; Referto r; int m = -1; double v = 0, quasi = 0; };
      const auto prima = [&](const Prova& a, const Prova& b) { return a.v > 0 || b.v > 0 ? a.v > 0 && l[0].meglio(a.v, b.v) && a.v != b.v : a.quasi > b.quasi; };
      const auto piega = [&](double m) {           // rad: quanto gira la strada nei quaranta metri da lì, positivo a destra
        const auto& w = s.via.via;
        const size_t i = std::min(w.size() - 1, static_cast<size_t>(m / PASSO_VIA));
        const size_t j = std::min(w.size() - 1, i + 20);
        return std::asin(std::clamp(dot(w[j].v, w[i].d), -1.0, 1.0));
      };
      std::vector<Prova> v(quanti), migliori;
      for (size_t giro = 0; giro < 4; ++giro) {    // il primo quarto a caso, poi si ritoccano i migliori
      in_parallelo(quanti / 4, [&](size_t h_) {
        const size_t i = giro * (quanti / 4) + h_;
        std::mt19937 dado(static_cast<unsigned>(i) * 7919 + 13);
        const auto u = [&](double a, double b) { return a + (b - a) * (dado() / 4294967296.0); };
        Prova p; p.l = l[0];
        if (giro && h_ % 4) {
          p.l = migliori[dado() % migliori.size()].l;
          if (dado() % 2) p.l.margine = std::clamp(std::round((p.l.margine + u(-0.05, 0.05)) * 100) / 100, 0.55, 0.99);
          for (auto& g : p.l.gesti) if (g.metri >= 60 && dado() % 2) {
            g.metri = std::max(60.0, std::round(g.metri + u(-25, 25)));
            g.secondi = std::max(0.2, std::round((g.secondi + u(-0.5, 0.5)) * 10) / 10);
            if (g.gas >= 0) g.gas = std::clamp(std::round((g.gas + u(-0.3, 0.3)) * 10) / 10, 0.0, 1.0);
            if (g.traverso != 0) g.traverso = std::copysign(std::clamp(std::round(std::fabs(g.traverso) + u(-8, 8)), 12.0, 50.0), g.traverso);
            if (g.sterzo <= 1) g.sterzo = std::clamp(std::round((g.sterzo + u(-0.3, 0.3)) * 10) / 10, -1.0, 1.0);
          }
          std::stable_sort(p.l.gesti.begin(), p.l.gesti.end(), [](const Gesto& a, const Gesto& b) { return a.metri < b.metri; });
        } else if (i) {
          std::erase_if(p.l.gesti, [](const Gesto& g) { return g.metri >= 60; });      // la partenza resta com'è scritta
          p.l.margine = std::round(u(0.6, 0.98) * 100) / 100;
          std::vector<double> dove;
          for (int k = 0; k < gesti; ++k) { double m = 0; for (int j = 0; j < 60; ++j) { m = std::round(u(60, s.via.lunghezza - 60)); if (come != "traverso" || std::fabs(piega(m)) > 0.35) break; } dove.push_back(m); }
          std::sort(dove.begin(), dove.end());
          for (const double d : dove) {
            Gesto g; g.metri = d; g.secondi = std::round(u(0.2, lunghi) * 100) / 100; g.sterzo = std::round(u(-1, 1) * 10) / 10;
            if (piede) { g.sterzo = 9; g.gas = dado() % 2 ? 1 : 0; if (g.gas < 0.5) g.freno = std::round(u(0, 1) * 10) / 10; else if (dado() % 3 == 0) g.gas = std::round(u(0.2, 1) * 10) / 10; p.l.gesti.push_back(g); continue; }
            if (!come.empty()) {                   // gesti che rispondono all'auto: si cerca solo dove, quanto e da che parte
              const double lato = dado() % 2 ? 1 : -1;
              g.sterzo = 9; g.gas = std::round(u(0.2, 1) * 10) / 10;
              if (come == "traverso") g.traverso = std::copysign(std::round(u(14, 40)), piega(d)); else if (come == "bilico") g.bilico = lato * std::round(u(12, 50)); else g.piroetta = static_cast<int>(lato);
              if (come != "piroetta") g.secondi = std::round(u(1, lunghi) * 10) / 10; else g.secondi = 4;
              p.l.gesti.push_back(g); continue;
            }
            if (dado() % 3) { g.mano = true; g.gas = 0; } else g.gas = 1;
            p.l.gesti.push_back(g);
            if (dado() % 2) { Gesto h; h.metri = d; h.secondi = std::round(u(0.2, lunghi * 1.5) * 100) / 100; h.sterzo = std::round(u(-1, 1) * 10) / 10; h.gas = std::round(u(0.3, 1) * 10) / 10; p.l.gesti.push_back(h); }
          }
        }
        p.r = esegue(p.l, s, li);
        p.v = p.l.passata(p.r) ? p.r.num(p.l.misura) : 0;
        p.quasi = p.r.arrivata() ? 1 - 0.3 * p.r.num("rimesse") : -9;
        for (const auto& x : p.l.serve) { bool si = true; for (const auto& q : x.se) si &= q.vale(&p.r, {}); p.quasi += si; }
        p.quasi += 0.2 * std::min(3.0, p.r.num("deriva_tot")) + 0.3 * (p.r.num("figura:deriva") + p.r.num("figura:piroetta"));
        v[i] = std::move(p);
      });
      std::vector<Prova> w(v.begin(), v.begin() + static_cast<std::ptrdiff_t>((giro + 1) * (quanti / 4)));
      std::stable_sort(w.begin(), w.end(), prima);
      w.resize(std::min<size_t>(w.size(), 8)); migliori = std::move(w);
      }
      std::stable_sort(v.begin(), v.end(), prima);
      size_t bene = 0; for (const auto& p : v) bene += p.v > 0;
      std::printf("%zu su %zu la superano; dalla migliore alla peggiore:", bene, quanti);
      for (int k = 0; k <= 10; ++k) if (bene) std::printf(" %s", scritto(v[(bene - 1) * static_cast<size_t>(k) / 10].v).c_str());
      std::printf("\n");
      for (size_t i = 0; i < std::min<size_t>(3, bene); ++i) {
        std::printf("# %s\nmaestro %s\n", v[i].l.numero(v[i].v).c_str(), scritto(v[i].l.margine).c_str());
        for (const auto& g : v[i].l.gesti) { std::printf("gesto %s %s", scritto(g.metri).c_str(), scritto(g.secondi).c_str()); if (g.mano) std::printf(" mano"); if (g.traverso != 0) std::printf(" traverso=%s", scritto(g.traverso).c_str()); if (g.bilico != 0) std::printf(" bilico=%s", scritto(g.bilico).c_str()); if (g.piroetta) std::printf(" piroetta=%s", g.piroetta > 0 ? "destra" : "sinistra"); if (g.gas >= 0) std::printf(" gas=%s", scritto(g.gas).c_str()); if (g.freno >= 0) std::printf(" freno=%s", scritto(g.freno).c_str()); if (g.sterzo <= 1) std::printf(" sterzo=%s", scritto(g.sterzo).c_str()); std::printf("\n"); }
      }
      return 0;
    }
    constexpr double M[] = {0, 0.70, 0.76, 0.82, 0.88, 0.94, 1.0};      // 0: com'è scritta
    constexpr size_t Q = std::size(M);
    std::vector<Referto> r(l.size() * Q);
    in_parallelo(r.size(), [&](size_t k) { Lezione q = l[k / Q]; if (M[k % Q] > 0) q.margine = M[k % Q]; r[k] = esegue(q, allestisci(q, dati()), li); });
    int senza = 0;
    for (size_t i = 0; i < l.size(); ++i) {
      std::printf("%-15s %-4s %-12s", l[i].chiave.c_str(), l[i].auto_.c_str(), l[i].pista.c_str());
      for (size_t k = 0; k < Q; ++k) { const Referto& q = r[i * Q + k]; const int m = l[i].medaglia(q); std::printf(" %9s%c", scritto(q.num(l[i].misura)).c_str(), l[i].passata(q) ? ".BAOP"[m + 1] : '-'); if (!k) { senza += m < 0; std::printf(" |"); } }
      std::printf("  medaglie"); for (const double g : l[i].gradi) std::printf(" %s", scritto(g).c_str());
      const std::string q = manca(l[i], r[i * Q]);
      std::printf("%s%s\n", q.empty() ? "" : "  MANCA: ", q.c_str());
    }
    std::printf("%zu lezioni, %d senza medaglia del maestro\n", l.size(), senza);
    return senza ? 1 : 0;
  }
  if (cosa == "replay" && argc > 2) {
    std::ifstream f(argv[2], std::ios::binary);
    const Replay r = Replay::leggi({std::istreambuf_iterator<char>(f), {}});
    std::printf("%s", r.carta.testo().c_str());
    const Pista p = r.trk.empty() ? pista_di(r.carta.pista) : Pista::costruisci(r.trk, r.carta.titolo);
    const Percorso v = Percorso::traccia(p);
    const Scheda s0 = serie_di(r.carta.auto_), s = r.assetto.empty() ? s0 : regola(s0, leggi_assetto(r.assetto, s0).a);
    std::unique_ptr<Gara> g; std::unique_ptr<Duello> d; Campo c;
    if (r.carta.pilota.empty()) { g = std::make_unique<Gara>(p, v, s); c.sola = g.get(); }
    else for (const auto& x : piloti()) if (x.id == r.carta.pilota) { d = std::make_unique<Duello>(p, v, s, serie_di(r.carta.sua), x, r.carta.seme); c.due = d.get(); }
    if (!c.sola && !c.due) { std::printf("manca l'avversario %s\n", r.carta.pilota.c_str()); return 1; }
    Ripresa q(c);
    const bool bene = q.ripercorri(r.nastro, r.mia, r.sua, r.carta.impronta, r.carta.tempo);
    for (const auto& x : q.fatti()) std::printf("%7.2f s  %-20s %6.2f %s\n", x.passo * PASSO, nome(x.che), x.valore, x.testo.c_str());
    std::printf("%s; scarto massimo %.4f m\n", q.impronta() == r.carta.impronta ? "identica" : bene ? "la stessa corsa, a meno dell'ultima cifra" : "DIVERSA: si vedrebbe la traccia", q.scarto());
    return bene ? 0 : 1;
  }
  if (cosa == "rivali" && argc > 2) {
    const Scheda s = auto_di(argv[2]);
    std::vector<std::string> nomi;
    std::string lista = argc > 3 ? argv[3] : "DEFAULT,EXERCISE,CTRACK11,CTRACK02,CTRACK06,MONSTER";
    if (lista == "tutte") { for (const auto& f : Pista::elenco(STUNTS_PISTE)) nomi.push_back(std::filesystem::path(f).stem().string()); lista.clear(); }
    for (size_t i = 0, j; i < lista.size(); i = j + 1) { j = std::min(lista.find(',', i), lista.size()); nomi.push_back(lista.substr(i, j - i)); }
    const unsigned seme = argc > 4 ? static_cast<unsigned>(std::atoi(argv[4])) : 1;
    const auto sei = piloti();
    std::vector<Pista> piste(nomi.size());
    std::vector<Percorso> vie(nomi.size());
    in_parallelo(nomi.size(), [&](size_t i) { piste[i] = pista_di(nomi[i]); vie[i] = Percorso::traccia(piste[i]); });
    std::vector<std::string> cella(sei.size() * nomi.size());
    std::vector<double> tempi(cella.size());
    std::vector<int> cadute(cella.size());
    in_parallelo(cella.size(), [&](size_t k) {
      const size_t q = k / nomi.size(), i = k % nomi.size();
      Gara g(piste[i], vie[i], s, cielo);
      Pilota pil(vie[i], g.auto_.scheda(), sei[q], seme, cielo.meteo);
      double meglio = 0, da = 0;
      std::string guai;
      while (g.fase != Fase::arrivo && g.rimesse < 15 && g.tempo < std::max(1200.0, vie[i].lunghezza / 12)) {
        g.passo(pil.guida(g.auto_, g.indice));
        if (std::fabs(g.percorsi - meglio) > 15) { meglio = g.percorsi; da = g.tempo; }
        if (g.fase == Fase::incidente || (g.fase == Fase::corsa && (g.tempo - da > 14 || pil.si_arrende()))) {
          guai += std::string(" ") + nome(vie[i].via[g.indice].tipo) + "@" + std::to_string(static_cast<int>(g.percorsi));
          g.rimetti(); pil.ripresa(); da = g.tempo;
        }
      }
      char r[300];
      std::snprintf(r, sizeof r, "%s%6.1f s, massima %3.0f, %d rimesse%s", g.fase == Fase::arrivo ? "" : "NON ARRIVA ", g.tempo, g.velocita_massima, g.rimesse, guai.c_str());
      cella[k] = r; tempi[k] = g.fase == Fase::arrivo ? g.tempo : 0; cadute[k] = g.rimesse;
    });
    if (nomi.size() > 12) {                        // tutte le piste: solo il riepilogo, e dove si è caduti
      for (size_t q = 0; q < sei.size(); ++q) {
        double rapporto = 0; int buone = 0, giu = 0, arrivi = 0, pulite = 0;
        std::string dove;
        for (size_t i = 0; i < nomi.size(); ++i) {
          const size_t k = q * nomi.size() + i, m = (sei.size() - 1) * nomi.size() + i;
          giu += cadute[k]; arrivi += tempi[k] > 0; pulite += tempi[k] > 0 && cadute[k] == 0;
          if (tempi[k] > 0 && tempi[m] > 0) { rapporto += (tempi[k] - 5 * cadute[k]) / (tempi[m] - 5 * cadute[m]); ++buone; }
          if (cadute[k] && dove.size() < 400) dove += " " + nomi[i] + ":" + cella[k].substr(cella[k].find("rimesse") + 7);
        }
        std::printf("%-15s arrivi %d, senza errori %d, rimesse %d, tempo medio rispetto a %s %.3f %s\n", sei[q].nome.c_str(), arrivi, pulite, giu, sei.back().nome.c_str(), rapporto / std::max(1, buone), dove.c_str());
      }
      return 0;
    }
    for (size_t i = 0; i < nomi.size(); ++i) { std::printf("%s, %.0f m\n", nomi[i].c_str(), vie[i].lunghezza); for (size_t q = 0; q < sei.size(); ++q) std::printf("   %-15s %s\n", sei[q].nome.c_str(), cella[q * nomi.size() + i].c_str()); }
    return 0;
  }
  if (cosa == "campionati") {                      // ogni campionato corso dagli avversari soltanto: arrivano tutti? chi vincerebbe?
    const auto sei = piloti();
    const auto tutti = leggi_campionati(nucleo::Strati(STUNTS_DATI));
    for (const auto& c : tutti) {
      if (argc > 2 && c.chiave != argv[2]) continue;
      Stagione s;
      s.c = c; s.seme = argc > 3 ? static_cast<unsigned>(std::atoi(argv[3])) : 1;
      s.auto_ = c.auto_.empty() ? "COUN" : c.auto_.front();
      for (const auto& p : sei) s.piloti.push_back(p.id);
      std::vector<Pista> piste(c.tappe.size()); std::vector<Percorso> vie(c.tappe.size()); std::vector<Solitaria> e(c.tappe.size() * sei.size());
      in_parallelo(c.tappe.size(), [&](size_t i) { piste[i] = pista_di(c.tappe[i].pista); vie[i] = Percorso::traccia(piste[i]); });
      in_parallelo(e.size(), [&](size_t k) { const size_t i = k / sei.size(), q = k % sei.size(); Regole r = cielo; r.meteo = c.tappe[i].meteo; e[k] = corre(piste[i], vie[i], auto_di(s.sua_auto(i, sei[q].id)), sei[q], s.seme_di(i, sei[q].id), r); });
      std::printf("%s (%s, livello %d)\n", c.titolo.c_str(), c.chiave.c_str(), c.livello);
      for (size_t i = 0; i < c.tappe.size(); ++i) {
        std::vector<Risultato> r;
        for (size_t q = 0; q < sei.size(); ++q) r.push_back({sei[q].id, s.sua_auto(i, sei[q].id), e[i * sei.size() + q].arrivata ? e[i * sei.size() + q].tempo : 0, e[i * sei.size() + q].rimesse});
        std::printf("  %-9s %-10s %-8s %5.1f km%s ", c.tappe[i].pista.c_str(), chiave(c.tappe[i].meteo.che), chiave(c.tappe[i].meteo.ora), vie[i].lunghezza / 1000, c.tappe[i].meteo.possibile(piste[i].scenario) ? "" : " TEMPO IMPOSSIBILE QUI");
        s.chiudi(r);
        for (const auto& x : s.fatte.back()) { if (x.tempo > 0) std::printf(" %s %s %.1f%s", x.pilota.c_str(), x.auto_.c_str(), x.tempo, x.rimesse ? ("(" + std::to_string(x.rimesse) + ")").c_str() : ""); else std::printf(" %s RITIRATO", x.pilota.c_str()); }
        std::puts("");
      }
      std::printf("  classifica:");
      for (const auto& p : s.classifica()) if (!p.pilota.empty()) std::printf(" %s %d", p.pilota.c_str(), p.punti);
      std::puts("");
    }
    return 0;
  }
  if (cosa == "tempi") {                           // tempi/rivali.txt: ogni avversario, ogni auto, ogni pista
    const auto sei = piloti();
    const auto g = leggi_garage(nucleo::Strati(STUNTS_DATI));
    std::vector<std::string> nomi;
    for (const auto& f : Pista::elenco(STUNTS_PISTE)) nomi.push_back(std::filesystem::path(f).stem().string());
    if (argc > 2) nomi = {argv[2]};
    std::puts("# I tempi dei sei avversari, ognuno da solo, con ogni auto di serie, sull'asciutto. Li ha corsi il banco: \"banco tempi > data/tempi/rivali.txt\".\n# PISTA AUTO PILOTA=secondi/rimesse; un trattino vuol dire che non è arrivato.");
    for (const auto& n : nomi) {
      const Pista p = pista_di(n); const Percorso v = Percorso::traccia(p);
      std::vector<Solitaria> e(g.size() * sei.size());
      in_parallelo(e.size(), [&](size_t k) { e[k] = corre(p, v, g[k / sei.size()], sei[k % sei.size()], 1, {}); });
      for (size_t a = 0; a < g.size(); ++a) {
        std::printf("%s %s", n.c_str(), g[a].id.c_str());
        for (size_t q = 0; q < sei.size(); ++q) { const auto& x = e[a * sei.size() + q]; if (!x.arrivata) std::printf(" %s=-", sei[q].id.c_str()); else { std::printf(" %s=%.3f", sei[q].id.c_str(), x.tempo); if (x.rimesse) std::printf("/%d", x.rimesse); } }
        std::puts("");
      }
      std::fflush(stdout);
    }
    return 0;
  }
  if (cosa == "torneo") {
    const auto sei = piloti();
    const unsigned seme = argc > 2 ? static_cast<unsigned>(std::atoi(argv[2])) : 1;
    std::vector<Scheda> garage = leggi_garage(dati());
    if (argc > 3) std::erase_if(garage, [&](const Scheda& s) { return std::string(argv[3]).find(s.id) == std::string::npos; });
    const std::vector<std::string> dove{"DEFAULT", "EXERCISE", "CTRACK11", "CTRACK02", "CTRACK04"};
    std::vector<Pista> piste(dove.size());
    std::vector<Percorso> vie(dove.size());
    for (size_t i = 0; i < dove.size(); ++i) { piste[i] = pista_di(dove[i]); vie[i] = Percorso::traccia(piste[i]); }
    struct R { bool arrivo = false, vinta = false; int rimesse = 0, contatti = 0, sorpassi = 0, colpe = 0; double forte = 0, colpo = 0; std::string dove; };
    std::vector<R> esiti(sei.size() * garage.size() * dove.size());
    in_parallelo(esiti.size(), [&](size_t k) {
      const size_t q = k % sei.size(), g = k / sei.size() % garage.size(), i = k / sei.size() / garage.size();
      // il giocatore va piano o forte a turno, così si vedono sorpassi in tutti e due i versi; l'altra auto è quella dopo nel garage una volta su due
      Duello d(piste[i], vie[i], garage[g], garage[(g + (i % 2)) % garage.size()], sei[q], seme + static_cast<unsigned>(k), cielo);
      Pilota pil(vie[i], d.io.auto_.scheda(), (g + i) % 3 == 0 ? 0.62 : (g + i) % 3 == 1 ? 0.74 : 0.84, cielo.meteo);
      double meglio = 0, da = 0, ferma = 0;
      int visti = 0;
      R& r = esiti[k];
      while ((d.io.fase != Fase::arrivo || d.lui.fase != Fase::arrivo) && d.ora < 700) {
        d.passo(pil.guida(d.io.auto_, d.io.indice));
        r.forte = std::max(r.forte, d.urto.forza);
        if (d.contatti != visti) {                 // colpa sua: stava dietro e andava più forte
          visti = d.contatti;
          if (const Vicino v = d.visto_da(d.lui, d.io); v.avanti > 1.5 && dot(d.lui.auto_.vel, d.lui.auto_.avanti()) > dot(d.io.auto_.vel, d.lui.auto_.avanti()) - 0.5) { ++r.colpe; if (d.urto.forza > r.colpo) { r.colpo = d.urto.forza; r.dove = nome(vie[i].via[d.lui.indice].tipo) + std::string("@") + std::to_string(d.lui.indice * 2); } }
        }
        if (std::fabs(d.io.percorsi - meglio) > 15) { meglio = d.io.percorsi; da = d.ora; }
        ferma = d.io.fase == Fase::incidente ? ferma + PASSO : 0;
        if (ferma > 1.6 || (d.io.fase == Fase::corsa && (d.ora - da > 14 || pil.si_arrende()))) { d.rimetti(); pil.ripresa(); da = d.ora; }
      }
      r.arrivo = d.lui.fase == Fase::arrivo; r.vinta = d.esito() == Esito::persa; r.rimesse = d.lui.rimesse; r.contatti = d.contatti; r.sorpassi = d.sorpassi_miei + d.sorpassi_suoi;
    });
    for (size_t q = 0; q < sei.size(); ++q) {
      int n = 0, arrivi = 0, vinte = 0, rimesse = 0, contatti = 0, sorpassi = 0, colpe = 0; double forte = 0; std::string guai;
      for (size_t k = q; k < esiti.size(); k += sei.size()) {
        const R& r = esiti[k];
        ++n; arrivi += r.arrivo; vinte += r.vinta; rimesse += r.rimesse; contatti += r.contatti; sorpassi += r.sorpassi; forte = std::max(forte, r.forte);
        colpe += r.colpe; if (r.colpo > 2) guai += " " + dove[k / sei.size() / garage.size()] + ":" + r.dove + ":" + std::to_string(r.colpo).substr(0, 3);
        if (r.rimesse > 2 || !r.arrivo) guai += " " + dove[k / sei.size() / garage.size()] + "/" + garage[(k / sei.size() % garage.size() + k / sei.size() / garage.size() % 2) % garage.size()].id + ":" + std::to_string(r.rimesse);
      }
      std::printf("%-15s sfide %d, arrivi %d, vinte %d, rimesse %d, contatti %d (il più forte %.1f m/s), da dietro lui %d, sorpassi %d%s\n", sei[q].nome.c_str(), n, arrivi, vinte, rimesse, contatti, forte, colpe, sorpassi, guai.c_str());
    }
    return 0;
  }
  if ((cosa == "duello" && argc > 4) || (cosa == "duelli" && argc > 2)) {
    const bool uno = cosa == "duello";
    const auto sei = piloti();
    const char* dove[] = {"DEFAULT", "EXERCISE", "CTRACK11", "CTRACK02", "CTRACK06", "CTRACK04"};
    const Scheda mia = auto_di(argv[uno ? 3 : 2]), sua = serie_di(uno && argc > 6 ? argv[6] : argv[uno ? 3 : 2]);
    const unsigned seme = static_cast<unsigned>(std::atoi(uno ? (argc > 5 ? argv[5] : "1") : (argc > 3 ? argv[3] : "1")));
    std::vector<std::string> righe(uno ? 1 : 6);
    in_parallelo(righe.size(), [&](size_t k) {
      const Stile* st = &sei[k];
      if (uno) for (const auto& x : sei) if (x.id == argv[4]) st = &x;
      const Pista p = pista_di(uno ? argv[2] : dove[k]);
      const Percorso v = Percorso::traccia(p);
      Duello d(p, v, mia, sua, *st, seme, cielo);
      // al posto del giocatore: il pilota di base col margine dato, oppure un altro dei sei
      const std::string mano = uno && argc > 7 ? argv[7] : "0.84";
      const auto io_sono = std::find_if(sei.begin(), sei.end(), [&](const Stile& x) { return x.id == mano; });
      Pilota pil = io_sono != sei.end() ? Pilota(v, mia, *io_sono, seme + 7) : Pilota(v, mia, std::atof(mano.c_str()));
      const bool vede = io_sono != sei.end();
      std::string diario;
      double meglio = 0, da = 0, ferma = 0, forte = 0;
      int visti = 0, rl = 0, sorp = 0;
      while ((d.io.fase != Fase::arrivo || d.lui.fase != Fase::arrivo) && d.io.tempo < 900 && d.lui.tempo < 900) {
        d.passo(vede ? pil.guida(d.io.auto_, d.io.indice, d.visto_da(d.io, d.lui)) : pil.guida(d.io.auto_, d.io.indice));
        const auto nota = [&](const std::string& x) { char b[160]; std::snprintf(b, sizeof b, "   %6.1f s  %5.0f / %5.0f m  %+5.1f s  %s\n", d.io.orologio(), d.io.percorsi, d.lui.percorsi, d.distacco(), x.c_str()); diario += b; };
        forte = std::max(forte, d.urto.forza);
        if (d.contatti != visti) { visti = d.contatti; nota("contatto " + std::to_string(d.urto.forza).substr(0, 4) + " m/s, " + nome(v.via[d.io.indice].tipo)); }
        if (d.sorpassi_miei + d.sorpassi_suoi != sorp) { sorp = d.sorpassi_miei + d.sorpassi_suoi; nota(std::string(d.detto == Momento::superato ? "lo supero" : "mi supera") + " (" + nome(v.via[d.io.indice].tipo) + ")"); }
        if (d.lui.rimesse != rl) { rl = d.lui.rimesse; nota("rimesso lui"); }
        if (std::fabs(d.io.percorsi - meglio) > 15) { meglio = d.io.percorsi; da = d.io.tempo; }
        ferma = d.io.fase == Fase::incidente ? ferma + PASSO : 0;
        if (ferma > 1.6 || (d.io.fase == Fase::corsa && (d.io.tempo - da > 14 || pil.si_arrende()))) { nota("rimesso io, " + (d.io.causa.empty() ? std::string("ferma") : d.io.causa)); d.rimetti(); pil.ripresa(); da = d.io.tempo; }
      }
      char r[400];
      const char* E[] = {"in corso", "vinta", "persa", "pari"};
      std::snprintf(r, sizeof r, "%-9s contro %-15s %-8s io %6.1f s (%d rimesse)  lui %6.1f s (%d)  contatti %d, il più forte %.1f m/s, sorpassi %d-%d  impronta %016llX\n", p.nome.c_str(), st->nome.c_str(), E[static_cast<int>(d.esito())],
                    d.io.fase == Fase::arrivo ? d.io.tempo_finale : -1, d.io.rimesse, d.lui.fase == Fase::arrivo ? d.lui.tempo_finale : -1, d.lui.rimesse, d.contatti, forte, d.sorpassi_miei, d.sorpassi_suoi, d.impronta());
      righe[k] = r + (uno ? diario : "");
    });
    for (const auto& r : righe) std::fputs(r.c_str(), stdout);
    return 0;
  }
  if (cosa == "tastiera") {
    // Si guida davvero coi tasti? Il pilota decide sessanta volte al secondo con 100 ms di ritardo, ma può solo premere o lasciare le frecce.
    const std::string dove = argc > 2 ? argv[2] : "DEFAULT";
    const double margine = argc > 3 ? std::atof(argv[3]) : 0.75;
    const Pista p = pista_di(dove);
    const Percorso v = Percorso::traccia(p);
    const auto garage = leggi_garage(dati());
    std::vector<std::string> righe(garage.size());
    in_parallelo(garage.size(), [&](size_t i) {
      std::string guai[2];
      double tempi[2] = {0, 0}; int rimesse[2] = {0, 0}; bool arriva[2] = {false, false};
      for (int tasti = 0; tasti < 2; ++tasti) {
        Gara g(p, v, garage[i], cielo);
        Pilota pil(v, g.auto_.scheda(), margine, cielo.meteo);
        Dita d;
        std::deque<Comandi> attesa(6);
        double meglio = 0, da = 0;
        while (g.fase != Fase::arrivo && g.tempo < 600 && g.rimesse < 6) {
          Comandi c;
          if (tasti) {
            attesa.push_back(pil.guida(g.auto_, g.indice));
            const Comandi w = attesa.front(); attesa.pop_front();
            d.premi(w.sterzo < d.sterzo - 0.06, w.sterzo > d.sterzo + 0.06, w.gas > d.gas + 0.05 || w.gas > 0.95, w.freno > d.freno + 0.05 || w.freno > 0.95, 1.0 / 60);
            c.gas = d.gas; c.freno = d.freno; c.cambio = w.cambio;
          }
          for (int k = 0; k < 8; ++k) { if (!tasti) c = pil.guida(g.auto_, g.indice); else c.sterzo = accompagna(v, g.auto_, g.indice, d.sterzo); g.passo(c); c.cambio = 0; }
          if (std::fabs(g.percorsi - meglio) > 15) { meglio = g.percorsi; da = g.tempo; }
          if (g.fase == Fase::incidente || (g.fase == Fase::corsa && (g.tempo - da > 20 || pil.si_arrende()))) {
            guai[tasti] += std::string(" ") + nome(v.via[g.indice].tipo) + "@" + std::to_string(static_cast<int>(g.percorsi)) + (g.fase == Fase::incidente ? "" : "(ferma)");
            g.rimetti(); pil.ripresa(); d = {}; da = g.tempo;
          }
        }
        tempi[tasti] = g.tempo; rimesse[tasti] = g.rimesse; arriva[tasti] = g.fase == Fase::arrivo;
      }
      char r[200];
      std::snprintf(r, sizeof r, "%-5s analogico %s %6.1f s (%d rimesse)   tasti %s %6.1f s (%d rimesse)", garage[i].id.c_str(), arriva[0] ? "arrivo" : "FERMA ", tempi[0], rimesse[0], arriva[1] ? "arrivo" : "FERMA ", tempi[1], rimesse[1]);
      righe[i] = r;
      for (int k = 0; k < 2; ++k) if (!guai[k].empty()) righe[i] += std::string("\n        ") + (k ? "tasti:" : "analogico:") + guai[k];
    });
    for (const auto& r : righe) std::puts(r.c_str());
    return 0;
  }
  if (cosa == "maldestri") {
    // Che cosa si rompe a chi guida male? Il pilota spinge troppo e ogni tanto sbaglia: sterza da una parte, stacca tardi, schiaccia il gas in curva.
    // maldestri [AUTO|tutte] [ogni quante piste] [secondi fra un errore e l'altro] [danni: 0 spenti, 1 solo a vista, 2 ridotti, 3 reali]
    std::vector<Scheda> garage;
    if (argc > 2 && std::string(argv[2]) != "tutte") garage.push_back(auto_di(argv[2])); else garage = leggi_garage(dati());
    const auto file = Pista::elenco(STUNTS_PISTE);
    const size_t ogni = argc > 3 ? static_cast<size_t>(std::max(1, std::atoi(argv[3]))) : 6;
    const double pausa = argc > 4 ? std::atof(argv[4]) : 7;
    Regole regole = cielo;
    if (argc > 5) regole.severita = static_cast<Severita>(std::clamp(std::atoi(argv[5]), 0, 3));
    std::vector<std::string> piste;
    for (size_t i = 0; i < file.size(); i += ogni) piste.push_back(file[i]);
    struct Conto { double km = 0, ore = 0, officina = 0, carrozzeria = 0, meccanica = 0, peggio = 0; int gare = 0, arrivi = 0, rimesse = 0, intere = 0; std::array<int, PEZZI> rotti{}; std::map<std::string, int> cause; };
    std::vector<Conto> conti(garage.size() * piste.size());
    in_parallelo(conti.size(), [&](size_t i) {
      const Scheda& s = garage[i / piste.size()];
      const Pista p = Pista::leggi(piste[i % piste.size()]);
      const Percorso v = Percorso::traccia(p);
      Conto& c = conti[i];
      if (!v.chiuso) return;
      Gara g(p, v, s, regole);
      Pilota pil(v, g.auto_.scheda(), 0.90, regole.meteo);
      std::mt19937 caso(static_cast<unsigned>(977 * (i % piste.size()) + 13));
      const auto dado = [&] { return static_cast<double>(caso() >> 8) / 16777216.0; };
      double meglio = 0, da = 0, prossimo = 4 + pausa * dado(), fine = 0, sterzo = 0;
      int errore = 0;
      size_t viste = 0;
      while (g.fase != Fase::arrivo && g.tempo < 600 && g.rimesse < 25) {
        Comandi k = pil.guida(g.auto_, g.indice);
        if (g.tempo > prossimo) { errore = 1 + static_cast<int>(dado() * 3); fine = g.tempo + 0.35 + 0.75 * dado(); sterzo = (dado() < 0.5 ? -1 : 1) * (0.25 + 0.5 * dado()); prossimo = fine + pausa * (0.4 + 1.2 * dado()); }
        if (g.tempo > fine) errore = 0;
        if (errore == 1) k.sterzo = sterzo; else if (errore == 2) { k.freno = 0; k.gas = 0.6; } else if (errore == 3) { k.gas = 1; k.freno = 0; }
        g.passo(k);
        const auto& d = g.auto_.danni;
        for (; viste < d.dette(); ++viste) { const size_t dietro = d.dette() - viste; if (dietro <= d.notizie().size()) if (const auto& q = d.notizie()[d.notizie().size() - dietro]; q.grado == 3) ++c.rotti[n_di(q.chi)]; }
        if (std::fabs(g.percorsi - meglio) > 15) { meglio = g.percorsi; da = g.tempo; }
        const bool incidente = g.fase == Fase::incidente;
        if (incidente || (g.fase == Fase::corsa && (g.tempo - da > 12 || pil.si_arrende()))) { ++c.cause[incidente ? g.causa : "bloccata"]; g.rimetti(); pil.ripresa(); da = g.tempo; c.peggio = std::max(c.peggio, g.riparazione); }
      }
      c.gare = 1; c.arrivi = g.fase == Fase::arrivo; c.rimesse = g.rimesse; c.intere = g.auto_.danni.meccanica() > 0.98; c.officina = g.officina; c.km = g.percorsi / 1000; c.ore = g.tempo / 3600;
      c.carrozzeria = g.auto_.danni.carrozzeria(); c.meccanica = g.auto_.danni.meccanica();
    });
    for (size_t a = 0; a < garage.size(); ++a) {
      Conto t;
      for (size_t j = 0; j < piste.size(); ++j) { const Conto& c = conti[a * piste.size() + j]; t.km += c.km; t.ore += c.ore; t.officina += c.officina; t.carrozzeria += c.carrozzeria; t.meccanica += c.meccanica; t.peggio = std::max(t.peggio, c.peggio); t.gare += c.gare; t.arrivi += c.arrivi; t.rimesse += c.rimesse; t.intere += c.intere; for (size_t i = 0; i < PEZZI; ++i) t.rotti[i] += c.rotti[i]; for (const auto& [n, q] : c.cause) t.cause[n] += q; }
      const double g = std::max(1, t.gare);
      std::printf("%-4s arrivi %d/%d  %.0f km  rimesse %.1f per gara  officina %.1f s per gara (al massimo %.1f)  all'arrivo carrozzeria %.0f%% meccanica %.0f%%\n     cause:", garage[a].id.c_str(), t.arrivi, t.gare, t.km, t.rimesse / g, t.officina / g, t.peggio, 100 * t.carrozzeria / g, 100 * t.meccanica / g);
      for (const auto& [n, q] : t.cause) std::printf(" %s %d,", n.c_str(), q);
      std::printf("\n     fuori uso:");
      for (size_t i = 0; i < PEZZI; ++i) if (t.rotti[i]) std::printf(" %s %d,", nome(static_cast<Pezzo>(i)), t.rotti[i]);
      std::puts("");
    }
    return 0;
  }
  if (argc < 4) { std::puts("uso: banco prestazioni|telaio|voci|assetto|piste|tutte|danni|maldestri|tastiera|rivali|campionati|tempi|duello|duelli|giro|note|traccia ..."); return 2; }
  const Pista p = pista_di(argv[2]);
  const Scheda s = auto_di(argv[3]);
  const Percorso v = Percorso::traccia(p);
  if (!v.chiuso) { std::printf("%s: %s\n", argv[2], v.difetto.c_str()); return 1; }
  const double margine = argc > 4 ? std::atof(argv[4]) : 0.82;
  if (cosa == "note") {
    for (const auto& n : note_navigatore(v, calcola_andatura(v, s, 1.0)))
      std::printf("%6.0f m  %-28s %4.0f - %4.0f km/h\n", static_cast<double>(n.indice) * PASSO_VIA, n.testo.c_str(), n.minima, n.massima);
    return 0;
  }
  const auto chi = [&]() -> Pilota {                // al posto del margine si può dare la sigla di un avversario
    if (argc > 4) for (const auto& x : piloti()) if (x.id == argv[4]) return Pilota(v, monta(s, cielo.meteo), x, 1, cielo.meteo);
    return Pilota(v, monta(s, cielo.meteo), margine, cielo.meteo);
  };
  Pilota pil = chi();
  Gara g(p, v, s, cielo);
  const bool traccia = cosa == "traccia";
  const double da = argc > 5 ? std::atof(argv[5]) : 0, a = argc > 6 ? std::atof(argv[6]) : 1e9;
  long k = 0;
  const bool con_tasti = std::getenv("STUNTS_TASTI") != nullptr;
  Dita d;
  std::deque<Comandi> attesa(6);
  Fase prima = g.fase;
  double meglio = 0, da_quando = 0;                // chi non avanza da venti secondi è bloccato: si rimette anche lui
  while (g.tempo < 900 && g.fase != Fase::arrivo) {
    if (con_tasti) {                               // STUNTS_TASTI=1: come nella prova "tastiera"
      if (k % 8 == 0) {
        attesa.push_back(pil.guida(g.auto_, g.indice));
        const Comandi w = attesa.front(); attesa.pop_front();
        d.premi(w.sterzo < d.sterzo - 0.06, w.sterzo > d.sterzo + 0.06, w.gas > d.gas + 0.05 || w.gas > 0.95, w.freno > d.freno + 0.05 || w.freno > 0.95, 1.0 / 60);
      }
      g.passo({d.gas, d.freno, accompagna(v, g.auto_, g.indice, d.sterzo), false, 0});
    } else g.passo(pil.guida(g.auto_, g.indice));
    if (g.fase == Fase::incidente && prima != Fase::incidente) {
      const auto& q = v.via[g.indice];
      std::printf("  %7.2f s, %5.0f m: %s, %s a %.0f km/h\n", g.tempo, g.percorsi, g.causa.c_str(), nome(q.tipo), g.auto_.kmh());
      if (g.rimesse >= 4) break;
      g.rimetti();
    }
    if (std::fabs(g.percorsi - meglio) > 15) { meglio = g.percorsi; da_quando = g.tempo; }
    if (g.fase == Fase::corsa && (g.tempo - da_quando > 20 || pil.si_arrende())) {
      std::printf("  %7.2f s, %5.0f m: bloccata, %s a %.0f km/h, quota %.1f\n", g.tempo, g.percorsi, nome(v.via[g.indice].tipo), g.auto_.kmh(), g.auto_.pos.y);
      if (g.rimesse >= 4) break;
      g.rimetti();
      pil.ripresa();
      da_quando = g.tempo;
    }
    prima = g.fase;
    if (traccia && k % 48 == 0 && g.tempo >= da && g.tempo <= a) {
      const auto& q = v.via[g.indice];
      const Vec3 e = g.auto_.pos - q.linea;
      std::printf("%7.2f %5.0f m %-20s v %5.1f (%5.1f-%5.1f) m%d %5.0f giri  lat %+5.2f alt %+5.2f  app %d  g %+5.2f %+5.2f %+5.2f  rho %.2f %.2f %.2f %.2f  st %+.2f  muso %+5.1f\n", g.tempo, g.percorsi, nome(q.tipo),
                  g.auto_.kmh(), pil.andatura().minima[g.indice] * 3.6, pil.andatura().massima[g.indice] * 3.6, g.auto_.marcia, g.auto_.giri(), dot(e, q.d), dot(e, q.a),
                  g.auto_.appoggi(), g.auto_.g_auto().x, g.auto_.g_auto().y, g.auto_.g_auto().z, g.auto_.ruote[0].rho, g.auto_.ruote[1].rho, g.auto_.ruote[2].rho, g.auto_.ruote[3].rho, g.auto_.ruote[0].sterzata, std::asin(std::clamp(g.auto_.avanti().y, -1.0, 1.0)) * 57.2958);
    }
    ++k;
  }
  std::printf("%s con %s: %s in %.2f s (%d rimesse, %d voli, Vmax %.0f km/h, g max %.1f) lunghezza %.0f m  impronta %016llX\n", argv[2], s.breve.c_str(),
              g.fase == Fase::arrivo ? "arrivo" : "NON ARRIVA", g.tempo, g.rimesse, g.salti, g.velocita_massima, g.g_massimo, v.lunghezza, g.impronta());
  return g.fase == Fase::arrivo ? 0 : 1;
} catch (const std::exception& e) {
  std::fprintf(stderr, "errore: %s\n", e.what());
  return 2;
}

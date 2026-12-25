// Prove di ciò che si vede, si sente e si preme: continuità delle strade, acrobazie possibili, colori, quadri ripetibili, suono, tasti.
#include "doctest.h"
#include "originali.hpp"

#include <atomic>
#include <cmath>
#include <set>
#include <thread>

#include "dita.hpp"
#include "grafica/regia.hpp"
#include "nucleo/gara.hpp"
#include "piattaforma/sintesi.hpp"

using namespace nucleo;

static const std::string DATI = STUNTS_DATI;
template <class F> static void in_parallelo(size_t n, F f) {
  std::atomic<size_t> k{0};
  std::vector<std::thread> t;
  for (int i = 0; i < 6; ++i) t.emplace_back([&] { for (size_t j; (j = k++) < n;) f(j); });
  for (auto& x : t) x.join();
}

TEST_CASE("le strade sono continue: nessun gradino fuori dai salti") {
  const auto f = Pista::elenco(STUNTS_PISTE);
  std::vector<std::string> gradini(f.size());
  in_parallelo(f.size(), [&](size_t i) {
    const Pista p = Pista::leggi(f[i]);
    const Percorso v = Percorso::traccia(p);
    for (size_t k = 0; k < v.via.size(); ++k) {
      const auto &a = v.via[k], &b = v.via[(k + 1) % v.via.size()];
      if (a.volo || b.volo) continue;
      const Vec3 d = b.c - a.c;
      const double salto = std::fabs(dot(d, a.a));             // quanto il punto dopo esce dal piano della strada
      if (salto > 0.45 || norma(d) > 3.5) gradini[i] += p.nome + " " + nome(a.tipo) + "@" + std::to_string(k * 2) + " " + std::to_string(salto) + "; ";
    }
  });
  for (const auto& g : gradini) CHECK(g == "");
}

TEST_CASE("dove la strada si torce la superficie è quella disegnata, senza onde") {
  const auto f = Pista::elenco(STUNTS_PISTE);
  std::vector<std::string> onde(f.size());
  in_parallelo(f.size(), [&](size_t i) {
    const Pista p = Pista::leggi(f[i]);
    const Percorso v = Percorso::traccia(p);
    for (size_t k = 0; k < v.via.size(); ++k) {
      const auto& q = v.via[k];
      if (q.tipo != Tipo::raccordo_sopraelevato && q.tipo != Tipo::sopraelevata && q.tipo != Tipo::curva_sopraelevata && q.tipo != Tipo::chiocciola) continue;
      for (int l = -2; l <= 2; ++l) {
        Colpo c;
        if (!p.maglia.raggio(q.c + q.d * (l * 0.45 * q.m) + q.a * 0.6, q.a * -1.0, 1.4, c)) continue;
        if (std::fabs(0.6 - c.t) > 0.035) onde[i] += p.nome + " " + nome(q.tipo) + "@" + std::to_string(k * 2) + " " + std::to_string(0.6 - c.t) + "; ";     // erano 12 cm ogni 2,4 m
      }
    }
  });
  for (const auto& o : onde) CHECK(o == "");
}

TEST_CASE("dove due salti si incrociano le strade d'atterraggio sono alla pari, su tutta la larghezza" VUOLE_IL_1990) {
  // le due prolunghe hanno un angolo in comune: scendendo subito, ognuna dalla sua parte, l'una faceva all'altra un gradino di 44 cm
  const auto f = Pista::elenco(STUNTS_PISTE);
  std::vector<std::string> gradini(f.size());
  std::atomic<int> guardati{0};
  in_parallelo(f.size(), [&](size_t i) {
    const Pista p = Pista::leggi(f[i]);
    const Percorso v = Percorso::traccia(p);
    for (size_t k = 0; k < v.via.size(); ++k) {
      const auto& q = v.via[k];
      if (q.volo || (q.tipo != Tipo::viadotto && q.tipo != Tipo::rampa)) continue;
      ++guardati;
      for (int l = -6; l <= 6; ++l) {
        Colpo c;
        if (!p.maglia.raggio(q.c + q.d * (l * 0.15 * q.m) + q.a * 2.0, q.a * -1.0, 3.2, c)) continue;
        if (std::fabs(2.0 - c.t) > 0.05) gradini[i] += p.nome + " " + nome(q.tipo) + "@" + std::to_string(k * 2) + " " + std::to_string(2.0 - c.t) + "; ";
      }
    }
  });
  for (const auto& g : gradini) CHECK(g == "");
  CHECK(guardati.load() > 10000);
}

TEST_CASE("dopo un salto la linea riparte con una curva dolce, non con uno spigolo") {
  const auto f = Pista::elenco(STUNTS_PISTE);
  std::vector<double> peggio(f.size(), 0);
  in_parallelo(f.size(), [&](size_t i) {
    const Percorso v = Percorso::traccia(Pista::leggi(f[i]));
    const size_t n = v.via.size();
    for (const Salto& z : v.salti)
      for (size_t k = 2; k < 40; ++k) {
        const auto &a = v.via[(z.arrivo + k) % n], &b = v.via[(z.arrivo + k + 1) % n];
        if (a.volo || b.volo) break;
        peggio[i] = std::max(peggio[i], std::fabs(a.kl - b.kl));
      }
  });
  for (double x : peggio) CHECK(x < 0.0065);
}

TEST_CASE("prima di una discesa ripida si frena in piano, non in cima dove le ruote sono leggere" VUOLE_IL_1990) {
  // CTRACK11: galleria su un viadotto, rampa che scende, curva stretta. Il profilo contava la frenata piena anche sul dosso.
  const Percorso v = Percorso::traccia(Pista::leggi(Pista::trova(STUNTS_PISTE, "CTRACK11")));
  const Andatura a = calcola_andatura(v, leggi_scheda(DATI + "/auto/LM02.toml"), 0.88);
  int dossi = 0;
  for (size_t i = 1; i < v.via.size(); ++i) {
    const auto &q = v.via[i - 1], &w = v.via[i];
    if (q.volo || w.volo || q.kn > -0.010 || a.massima[i - 1] <= a.massima[i]) continue;
    ++dossi;
    const double tolta = (a.massima[i - 1] * a.massima[i - 1] - a.massima[i] * a.massima[i]) / (2 * PASSO_VIA) + GRAVITA * (q.linea.y - w.linea.y) / PASSO_VIA;     // frenata chiesta, m/s2, pendenza compresa
    const double carico = std::max(0.05, 1 + a.massima[i] * a.massima[i] * q.kn / GRAVITA);
    INFO("a " << i * 2 << " m");
    CHECK(tolta < 0.80 * GRAVITA * carico + 0.5);
  }
  CHECK(dossi > 5);
}

TEST_CASE("in sopraelevata nessuno è costretto a passo d'uomo, nemmeno chi guida con prudenza" VUOLE_IL_1990) {
  for (const char* id : {"LM02", "LANC", "PMIN"}) {
    const Scheda s = leggi_scheda(DATI + "/auto/" + id + ".toml");
    for (const char* pista : {"JUMP", "FAST", "HEIZ!"}) {
      const Percorso v = Percorso::traccia(Pista::leggi(Pista::trova(STUNTS_PISTE, pista)));
      for (double margine : {0.66, 0.72, 0.82}) {
        const Andatura a = calcola_andatura(v, s, margine);
        double piano = 99;
        for (size_t i = 0; i < v.via.size(); ++i) if (v.via[i].tipo == Tipo::sopraelevata || v.via[i].tipo == Tipo::curva_sopraelevata) piano = std::min(piano, a.massima[i]);
        INFO(std::string(id) << " su " << std::string(pista) << " a " << margine);
        CHECK(piano * 3.6 > 36);                   // il calcolo si arrendeva e proponeva 29 km/h
      }
    }
  }
}

TEST_CASE("la LM002, alta e pesante, passa pulita dove si ribaltava" VUOLE_IL_1990) {
  // tubo ostruito, curve sul viadotto dopo un salto, raccordi sopraelevati, salti in uscita da una chicane
  const std::vector<std::string> piste{"JUMP", "HEIZ!", "EVRYJUMP", "CTRACK10", "TRICKY", "CTRACK03"};
  const Scheda s = leggi_scheda(DATI + "/auto/LM02.toml");
  std::vector<std::string> cadute(piste.size());
  in_parallelo(piste.size(), [&](size_t i) {
    const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, piste[i]));
    const Percorso v = Percorso::traccia(p);
    Pilota pil(v, s, 0.82);
    Gara g(p, v, s, {true, 5.0, 0.0});
    while (g.fase != Fase::arrivo && g.fase != Fase::incidente && g.tempo < 1500) g.passo(g.fase == Fase::semaforo ? Comandi{} : pil.guida(g.auto_, g.indice));
    if (g.fase != Fase::arrivo) cadute[i] = piste[i] + " " + nome(v.via[g.indice].tipo) + "@" + std::to_string(g.indice * 2);
  });
  for (const auto& c : cadute) CHECK(c == "");
}

TEST_CASE("la carreggiata è libera: né piloni né sponde di altre strade sulla linea di guida") {
  const auto f = Pista::elenco(STUNTS_PISTE);
  std::vector<std::string> muri(f.size());
  in_parallelo(f.size(), [&](size_t i) {
    const Pista p = Pista::leggi(f[i]);
    const Percorso v = Percorso::traccia(p);
    for (size_t k = 0; k < v.via.size(); ++k) {
      const auto &a = v.via[k], &b = v.via[(k + 1) % v.via.size()];
      if (a.volo || b.volo || a.tipo == Tipo::slalom || a.tipo == Tipo::tubo_ostruito) continue;       // lì gli ostacoli ci vogliono
      bool chiusa = false;
      for (double h : {0.3, 0.6, 1.1})
        for (double x : {-1.0, 0.0, 1.0}) {
          const Vec3 da = a.linea + a.a * h + a.d * x, verso = b.linea + b.a * h + b.d * x - da;
          Colpo c;
          chiusa |= p.maglia.raggio(da, normale(verso), norma(verso), c) && std::fabs(dot(c.n, a.v)) > 0.3;
        }
      if (chiusa) muri[i] += p.nome + " " + nome(a.tipo) + "@" + std::to_string(k * 2) + "; ";
    }
  });
  for (const auto& m : muri) CHECK(m == "");
}

TEST_CASE("giri della morte e avvitamenti: per ogni auto c'è una velocità che va bene, con margine" VUOLE_IL_1990) {
  const auto garage = leggi_garage(DATI + "/auto");
  const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, "CTRACK11"));
  const Percorso v = Percorso::traccia(p);
  for (const auto& s : garage) {
    const Andatura a = calcola_andatura(v, s, 0.82);
    double minima = 0, massima = 1e9;
    for (size_t k = 0; k < v.via.size(); ++k)
      if (v.via[k].tipo == Tipo::giro_della_morte && v.via[k].c.y < 1.0) { minima = std::max(minima, a.minima[k]); massima = std::min(massima, a.massima[k]); }
    CAPTURE(s.id);
    CHECK(minima > 15);
    CHECK(massima > minima * 1.02);
  }
}

TEST_CASE("coi soli tasti, e cento millisecondi di riflessi, si finisce la pista d'esempio" VUOLE_IL_1990) {
  const auto garage = leggi_garage(DATI + "/auto");
  const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, "DEFAULT"));
  const Percorso v = Percorso::traccia(p);
  std::vector<int> rimesse(garage.size(), 99);
  in_parallelo(garage.size(), [&](size_t i) {
    Pilota pil(v, garage[i], 0.75);
    Gara g(p, v, garage[i]);
    Dita d;
    std::deque<Comandi> attesa(6);
    double meglio = 0, da = 0;
    while (g.fase != Fase::arrivo && g.tempo < 400 && g.rimesse < 6) {
      attesa.push_back(pil.guida(g.auto_, g.indice));
      const Comandi w = attesa.front();
      attesa.pop_front();
      d.premi(w.sterzo < d.sterzo - 0.06, w.sterzo > d.sterzo + 0.06, w.gas > d.gas + 0.05 || w.gas > 0.95, w.freno > d.freno + 0.05 || w.freno > 0.95, 1.0 / 60);
      for (int k = 0; k < 8; ++k) g.passo({d.gas, d.freno, accompagna(v, g.auto_, g.indice, d.sterzo), false, 0});
      if (std::fabs(g.percorsi - meglio) > 15) { meglio = g.percorsi; da = g.tempo; }
      if (g.fase == Fase::incidente || (g.fase == Fase::corsa && (g.tempo - da > 20 || pil.si_arrende()))) { g.rimetti(); pil.ripresa(); d = {}; da = g.tempo; }
    }
    if (g.fase == Fase::arrivo) rimesse[i] = g.rimesse;
  });
  int pulite = 0;
  for (size_t i = 0; i < garage.size(); ++i) { CAPTURE(garage[i].id); CHECK(rimesse[i] < 6); pulite += rimesse[i] == 0; }
  CHECK(pulite >= 5);
}

// ---- avvitamenti: devono restare tali, e deve poterli passare chiunque ----------------------------------------------------
static size_t primo_avvitamento(const Percorso& v) {
  size_t i = 0;
  while (i < v.via.size() && v.via[i].tipo != Tipo::avvitamento) ++i;
  return i;
}

TEST_CASE("l'avvitamento gira tutto intero, parte piano e si prende senza spigoli" VUOLE_IL_1990) {
  for (const char* nome_ : {"DEFAULT", "CTRACK01", "KING"}) {
    CAPTURE(nome_);
    const Percorso v = Percorso::traccia(Pista::leggi(Pista::trova(STUNTS_PISTE, nome_)));
    const size_t i = primo_avvitamento(v);
    REQUIRE(i > 30);
    REQUIRE(i < v.via.size());
    double sotto = 1, giro = 0, alto = 0;
    size_t k = i;
    for (; v.via[k].tipo == Tipo::avvitamento; ++k) {
      const auto &q = v.via[k], &w = v.via[k + 1];         // il giro visto da chi guarda da davanti
      double passo = std::atan2(dot(w.a, v.via[i].d), w.a.y) - std::atan2(dot(q.a, v.via[i].d), q.a.y);
      if (passo > PI) passo -= 2 * PI;
      if (passo < -PI) passo += 2 * PI;
      giro += passo;
      sotto = std::min(sotto, q.a.y); alto = std::max(alto, q.c.y);
    }
    CHECK(sotto < -0.95);                                  // a testa in giù davvero
    CHECK(std::fabs(giro) == doctest::Approx(2 * PI).epsilon(0.02));                     // e un giro solo, completo
    CHECK(alto > 12);
    for (size_t j = i; j < i + 5; ++j) CHECK(v.via[j].c.y - v.via[i].c.y < 0.10);        // la rincorsa di chi esce da un tornante
    double stretta = 0;
    for (size_t j = i - 12; j < i + 12; ++j) stretta = std::max(stretta, std::fabs(v.via[j].kl));
    CHECK(stretta < 0.060);                                // la linea ideale non fa uno spigolo per rimettersi al centro
  }
}

TEST_CASE("chi esce piano da un tornante passa lo stesso l'avvitamento" VUOLE_IL_1990) {
  const auto garage = leggi_garage(DATI + "/auto");
  for (const char* nome_ : {"CTRACK01", "KING"}) {
    const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, nome_));
    const Percorso v = Percorso::traccia(p);
    const size_t i0 = primo_avvitamento(v), n = v.via.size(), da = i0 - 40;
    std::vector<int> esito(garage.size(), 0);
    std::vector<double> ingresso(garage.size(), 0);
    in_parallelo(garage.size(), [&](size_t c) {
      Pilota pil(v, garage[c]);
      Gara g(p, v, garage[c], {true, 5.0, 0.0});
      while (g.fase == Fase::semaforo) g.passo({});
      const auto& w = v.via[da];
      g.auto_.posa(w.linea + w.a * 0.3, Quat::guarda(w.v, w.a)); g.auto_.lancia(std::min(pil.andatura().massima[da], 30.0)); g.indice = da;
      const double t0 = g.tempo;
      while (g.fase == Fase::corsa && g.tempo < t0 + 30) {
        g.passo(pil.guida(g.auto_, g.indice));
        const size_t d = (g.indice + n - i0) % n;
        if (d < 3) ingresso[c] = g.auto_.kmh();
        if (d > 66 && d < 90) { esito[c] = 1; break; }
      }
    });
    int passate = 0;
    for (size_t c = 0; c < garage.size(); ++c) { CAPTURE(nome_); CAPTURE(garage[c].id); CHECK(ingresso[c] < 75); if (garage[c].id != "LM02") CHECK(esito[c] == 1); passate += esito[c]; }
    CHECK(passate >= 10);
  }
}

TEST_CASE("coi tasti l'avvitamento si passa tenendo giù il gas, a qualunque velocità sensata" VUOLE_IL_1990) {
  const auto garage = leggi_garage(DATI + "/auto");
  const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, "DEFAULT"));
  const Percorso v = Percorso::traccia(p);
  const size_t i0 = primo_avvitamento(v), da = i0 - 15;
  std::atomic<int> passate{0}, libere{0}, tutte{0};
  in_parallelo(garage.size() * 2, [&](size_t j) {
    const bool aiuto = j % 2 == 0;
    for (double kmh : {45.0, 60.0, 75.0, 90.0, 105.0}) for (double lato : {-1.0, 1.0}) {
      Gara g(p, v, garage[j / 2], {true, 5.0, 0.0});
      while (g.fase == Fase::semaforo) g.passo({});
      g.auto_.aiuti.sterzo_assistito = aiuto;
      const auto& w = v.via[da];
      g.auto_.posa(w.c + w.d * lato + w.a * 0.02, Quat::guarda(w.v, w.a)); g.auto_.lancia(kmh / 3.6); g.indice = da;
      const double t0 = g.tempo;
      bool bene = false;
      while (!bene && g.fase == Fase::corsa && g.tempo < t0 + 18) {
        g.passo({1, 0, accompagna(v, g.auto_, g.indice, 0), false, 0});           // solo la freccia in su
        bene = g.indice > i0 + 64 && g.indice < i0 + 90;
      }
      if (aiuto) { ++tutte; passate += bene; } else libere += bene;
    }
  });
  MESSAGE("con l'aiuto " << passate.load() << " su " << tutte.load() << ", senza " << libere.load());
  CHECK(passate.load() >= tutte.load() * 97 / 100);
  CHECK(libere.load() < tutte.load() / 2);                             // l'aiuto serve davvero: la strada non guida da sola
}

TEST_CASE("l'aiuto dello sterzo agisce solo nell'avvitamento e solo se è acceso" VUOLE_IL_1990) {
  const Scheda s = leggi_scheda(DATI + "/auto/COUN.toml");
  const Percorso v = Percorso::traccia(Pista::leggi(Pista::trova(STUNTS_PISTE, "DEFAULT")));
  Veicolo a(s);
  int fuori = 0, dentro = 0;
  const auto metti = [&](size_t i, double lato) { const auto& w = v.via[i]; a.posa(w.c + w.d * lato, Quat::guarda(w.v, w.a)); a.lancia(22); };
  for (size_t i = 0; i < v.via.size(); i += 7) {
    metti(i, 1.0);
    const bool qui = v.via[i].tipo == Tipo::avvitamento || v.via[(i + 3) % v.via.size()].tipo == Tipo::avvitamento;
    if (!qui) { ++fuori; CHECK(accompagna(v, a, i, 0.37) == 0.37); } else { ++dentro; CHECK(accompagna(v, a, i, 0.0) != 0.0); }
  }
  CHECK(fuori > 100);
  CHECK(dentro > 5);
  const size_t i = primo_avvitamento(v) + 1;
  metti(i, 0);
  CHECK(accompagna(v, a, i, 1.0) > accompagna(v, a, i, 0.0) + 0.02);                       // il giocatore sceglie ancora da che parte stare
  CHECK(accompagna(v, a, i, -1.0) < accompagna(v, a, i, 0.0) - 0.02);
  a.aiuti.sterzo_assistito = false;
  CHECK(accompagna(v, a, i, 0.37) == 0.37);
}

TEST_CASE("tavolozze: 256 colori, sedici rampe che salgono di luce") {
  for (int s = 0; s < 5; ++s) {
    const auto t = grafica::Tavolozza::crea(s, "rosso");
    std::set<std::uint32_t> diversi(t.rgb.begin(), t.rgb.end());
    CAPTURE(s);
    CHECK(t.rgb.size() == 256);
    CHECK(diversi.size() > 200);
    const auto luce = [&](int i) { const auto c = t.rgb[static_cast<size_t>(i)]; return 0.3 * ((c >> 16) & 255) + 0.59 * ((c >> 8) & 255) + 0.11 * (c & 255); };
    for (int r = 0; r < 16; ++r) for (int l = 1; l < 16; ++l) { CAPTURE(r); CAPTURE(l); CHECK(luce(r * 16 + l) >= luce(r * 16 + l - 1) - 1.5); }
  }
}

TEST_CASE("ogni auto ha carrozzeria e abitacolo suoi, e lo stesso istante dà lo stesso quadro" VUOLE_IL_1990) {
  const auto garage = leggi_garage(DATI + "/auto");
  const auto f = grafica::Caratteri::carica(DATI + "/caratteri");
  for (const auto& s : garage) {
    CAPTURE(s.id);
    CHECK_NOTHROW(grafica::Carrozzeria(s, DATI + "/forme/" + s.id + ".txt"));
    CHECK_NOTHROW(grafica::Abitacolo(s, DATI + "/cruscotti/" + s.id + ".txt", f));
  }
  const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, "DEFAULT"));
  const Percorso v = Percorso::traccia(p);
  std::uint64_t impronta[2] = {0, 0};
  int colori = 0;
  for (auto& h : impronta) {
    Gara g(p, v, garage[2]);
    Pilota pil(v, garage[2]);
    grafica::Regia r(p, v, g, grafica::Cartella{DATI}, f);
    grafica::Tela t;
    Comandi c;
    for (int q = 0; q < 420; ++q) { for (int k = 0; k < 8; ++k) { c = pil.guida(g.auto_, g.indice); g.passo(c); } r.avanza(1.0 / 60, c); }
    h = 1469598103934665603ull;
    std::set<int> usati;
    for (const auto vista : {grafica::Vista::abitacolo, grafica::Vista::inseguimento}) {
      r.vista = vista;
      r.disegna(t);
      for (int i = 0; i < grafica::LARGO * grafica::ALTO; ++i) { h = (h ^ t.dati()[i]) * 1099511628211ull; usati.insert(t.dati()[i]); }
    }
    colori = static_cast<int>(usati.size());
  }
  CHECK(impronta[0] == impronta[1]);
  CHECK(colori > 130);
}

TEST_CASE("il motore suona alla frequenza dei suoi scoppi") {
  const auto garage = leggi_garage(DATI + "/auto");
  const auto forza = [](const std::vector<float>& b, double hz) {
    double re = 0, im = 0;
    for (size_t i = 0; i < b.size(); ++i) { const double a = 6.283185307 * hz * static_cast<double>(i) / Sintesi::FREQUENZA; re += b[i] * std::cos(a); im += b[i] * std::sin(a); }
    return re * re + im * im;
  };
  for (const auto& s : garage) {
    const int cil = s.motore.find("V12") != std::string::npos ? 12 : s.motore.find("V8") != std::string::npos ? 8 : s.motore.find("5 cil") != std::string::npos ? 5 : s.motore.find("4 cil") != std::string::npos ? 4 : 6;
    Sintesi q(s);
    Suoni m;
    m.giri = 4500; m.gas = 1; m.turbo = 0.5f; m.dentro = false;
    std::vector<float> b(Sintesi::FREQUENZA / 2);
    q.riempi(b.data(), static_cast<int>(b.size()), m);
    q.riempi(b.data(), static_cast<int>(b.size()), m);
    double e = 0;
    for (float x : b) { REQUIRE(std::isfinite(x)); REQUIRE(std::fabs(x) <= 1); e += x * x; }
    CAPTURE(s.id);
    CHECK(std::sqrt(e / static_cast<double>(b.size())) > 0.05);
    if (s.id == "VETT" || s.id == "AUDI") continue;            // albero a croce e cinque cilindri: dominano gli ordini intermedi, è il loro timbro
    const double nota = 4500 / 120.0 * cil, sua = forza(b, nota);
    for (int k = 1; k * 37.5 < 700; ++k) if (std::fabs(k * 37.5 - nota) > 1) { CAPTURE(k * 37.5); CHECK(sua > forza(b, k * 37.5)); }
  }
}

TEST_CASE("il profilo di velocità non chiede mai meno di quanto serve a passare un salto" VUOLE_IL_1990) {
  const auto garage = leggi_garage(DATI + "/auto");
  const auto f = Pista::elenco(STUNTS_PISTE);
  std::vector<std::string> lenti(f.size());
  std::atomic<int> salti{0};
  in_parallelo(f.size(), [&](size_t i) {
    const Pista p = Pista::leggi(f[i]);
    const Percorso v = Percorso::traccia(p);
    for (const auto& s : garage) {
      const Andatura a = calcola_andatura(v, s, 0.8);
      for (size_t j = 0; j < v.salti.size(); ++j, ++salti)
        if (a.massima[v.salti[j].stacco] < a.finestre[j].first) lenti[i] += s.id + " " + p.nome + "@" + std::to_string(v.salti[j].stacco * 2) + "; ";
    }
  });
  CHECK(salti > 4000);
  for (const auto& l : lenti) CHECK(l == "");
}

TEST_CASE("la finestra di velocità che il navigatore dichiara per i salti è vera" VUOLE_IL_1990) {
  const Pista p = Pista::leggi(Pista::trova(STUNTS_PISTE, "EVRYJUMP"));
  const Percorso v = Percorso::traccia(p);
  const size_t n = v.via.size();
  REQUIRE(v.salti.size() >= 4);
  for (const char* id : {"COUN", "PMIN", "LM02", "LANC"}) {
    const Scheda s = leggi_scheda(DATI + "/auto/" + id + ".toml");
    const Andatura a = calcola_andatura(v, s, 1.0);
    REQUIRE(a.finestre.size() == v.salti.size());
    for (size_t w = 0; w < 4; ++w)
      for (const double f : {0.05, 0.3, 0.5}) {
        const Salto& z = v.salti[w];
        const double voluta = a.finestre[w].first + (a.finestre[w].second - a.finestre[w].first) * f;
        const size_t i = (z.stacco + n - 14) % n;
        Gara g(p, v, s, {true, false, 0});
        g.auto_.posa(v.via[i].c, Quat::guarda(v.via[i].v, v.via[i].a));
        g.auto_.vel = v.via[i].v * voluta;
        for (auto& r : g.auto_.ruote) r.omega = voluta / 0.32;
        g.indice = i;
        Pilota pil(v, s);
        bool volato = false;
        for (int k = 0; k < 480 * 4 && g.fase != Fase::incidente; ++k) {
          Comandi c = pil.guida(g.auto_, g.indice);
          const bool aria = g.auto_.appoggi() == 0;
          volato |= aria;
          if (g.indice < z.arrivo) { c.gas = aria ? 0.2 : satura((voluta - g.auto_.velocita()) * 0.8 + 0.2); c.freno = 0; }
          g.passo(c);
        }
        CAPTURE(std::string(id)); CAPTURE(w); CAPTURE(voluta * 3.6);
        CHECK(volato);
        CHECK(g.fase != Fase::incidente);
        CHECK(g.auto_.alto().y > 0.5);
      }
  }
}

TEST_CASE("girando la testa si vede la portiera di quell'auto, ad ogni angolo") {
  const auto garage = leggi_garage(DATI + "/auto");
  const auto f = grafica::Caratteri::carica(DATI + "/caratteri");
  std::set<std::vector<std::uint8_t>> diverse;
  for (const auto& s : garage) {
    const grafica::Abitacolo a(s, DATI + "/cruscotti/" + s.id + ".txt", f);
    for (const double g : {-1.75, -1.4, -0.5, 0.5, 1.4, 1.75}) {
      grafica::Tela t;
      t.pulisci(0xE0);
      a.fianco().disegna(t, {s.id == "PMIN" ? 0.0 : -0.36, 1, 0}, g);
      int coperti = 0, centro = 0;
      for (int y = 0; y < 540; ++y) for (int x = 0; x < 960; ++x) if (t.leggi(x, y) != 0xE0) { ++coperti; centro += y > 170 && y < 230 && x > 300 && x < 600; }
      CHECK_MESSAGE(coperti > 960 * 540 / 12, s.id << " a " << g); CHECK_MESSAGE(coperti < 960 * 540 * 9 / 10, s.id << " a " << g);       // c'è, e lascia vedere fuori
      if (std::fabs(g) == 1.4) CHECK_MESSAGE(centro < 300 * 59 / 2, s.id << " a " << g);
      if (g == 1.4) diverse.insert(std::vector<std::uint8_t>(t.dati(), t.dati() + 960 * 540));
    }
  }
  CHECK(diverse.size() == garage.size());
}

#pragma once
// Prove strumentali su un piazzale piano, come quelle delle riviste: servono a confrontare il simulatore coi dati pubblicati.
#include "nucleo/veicolo.hpp"

namespace nucleo {

struct Misure { double zero_cento = 0, quattrocento = 0, velocita_massima = 0, frenata_100 = 0, laterale = 0; };

inline Maglia piazzale(double lato = 60000, Mat fondo = Mat::asfalto) {
  Maglia m;
  const Vec3 n{0, 1, 0};
  const auto a = m.vertice({0, 0, 0}, n, 0, 0), b = m.vertice({lato, 0, 0}, n, 0, 0), c = m.vertice({lato, 0, lato}, n, 0, 0), d = m.vertice({0, 0, lato}, n, 0, 0);
  m.triangolo(a, b, c, fondo);
  m.triangolo(a, c, d, fondo);
  m.indicizza(lato);
  return m;
}

inline Misure misura(const Scheda& s) {
  static const Maglia mondo = piazzale();
  Misure r;
  const auto assesta = [&](Veicolo& v) { for (int i = 0; i < 960; ++i) v.passo({0, 0, 0, true, 0}, mondo); };
  {
    Veicolo v(s);
    v.posa({30000, 0, 1000}, Quat{});
    assesta(v);
    const Vec3 via = v.pos;
    double t = 0, prima = 0, conta = 0;
    while (t < 240) {
      v.passo({1, 0, 0, false, 0}, mondo);
      t += PASSO;
      if (r.zero_cento == 0 && v.kmh() >= 100) r.zero_cento = t;
      if (r.quattrocento == 0 && v.pos.z - via.z >= 402.3) r.quattrocento = t;
      r.velocita_massima = std::max(r.velocita_massima, v.kmh());
      if (conta++ > 480 * 10) { if (v.kmh() - prima < 0.05 && t > 30) break; prima = v.kmh(); conta = 0; }
    }
  }
  {
    Veicolo v(s);
    v.posa({30000, 0, 1000}, Quat{});
    assesta(v);
    double t = 0;
    while (v.kmh() < 104 && t < 60) { v.passo({1, 0, 0, false, 0}, mondo); t += PASSO; }
    while (v.kmh() > 100) v.passo({0, 0, 0, false, 0}, mondo);
    const Vec3 a = v.pos;
    while (v.kmh() > 0.8 && t < 90) { v.passo({0, 1, 0, false, 0}, mondo); t += PASSO; }
    r.frenata_100 = norma(v.pos - a);
  }
  {
    // cerchio di 60 m: si sale piano di velocità e si tiene la più alta che resta sul raggio
    Veicolo v(s);
    const double R = 60;
    const Vec3 centro{30000 + R, 0, 30000};
    v.posa({30000, 0, 30000}, Quat{});
    assesta(v);
    double obiettivo = 8, t = 0, st = 0, media = 0;
    while (t < 90) {
      const Vec3 d = v.pos - centro;
      const double raggio = std::sqrt(d.x * d.x + d.z * d.z);
      const Vec3 av = v.avanti(), fuori{d.x / raggio, 0, d.z / raggio};
      const double err = (raggio - R) * 0.05 + dot(av, fuori) * 1.1;
      st += limita(limita((s.dim.passo / R + err) / s.angolo_sterzo, -1, 1) - st, -0.01, 0.01);
      const double e = obiettivo - v.velocita();
      v.passo({satura(e * 0.8 + 0.15), 0, st, false, 0}, mondo);
      obiettivo += 0.32 * PASSO * (raggio < R + 2.0 ? 1.0 : 0.0);
      t += PASSO;
      const Vec3 g = v.q.ruota(v.g_auto());                        // accelerazione vera verso il centro, mediata su un secondo
      media += (-dot(g, fuori) - media) * PASSO;
      if (raggio < R + 2.5 && t > 6) r.laterale = std::max(r.laterale, media);
      if (raggio > R + 6) break;
    }
  }
  return r;
}

// Come si muovono le parti: quanto si corica, quanto affonda, quanto sterzo chiede in più, quanto balla sul mosso, come cade.
struct Telaio {
  double rollio = 0, affondo = 0, siede = 0;                       // gradi per g: di fianco, in frenata, in accelerazione
  double sottosterzo = 0, fatica = 0;                              // gradi alla ruota per g; Nm alle mani a mezzo g
  double ballo[3]{}, volo[3]{}, scossa[3]{};                       // asfalto, terra, erba a 90 km/h: % del carico, % del tempo con una ruota staccata, g alla scocca
  double salto_ruota[2]{};                                         // Hz, la ruota da sola fra le sue due molle
  double corsa_caduta = 0, assesta = 0;                            // caduta da un metro: quota di corsa usata, s per fermarsi
};

inline Telaio misura_telaio(const Scheda& s) {
  static const Maglia fondi[3] = {piazzale(), piazzale(60000, Mat::terra), piazzale(60000, Mat::erba)};
  constexpr double GRADI = 180 / PI;
  Telaio t;
  const auto pronta = [&](Veicolo& v, double kmh, const Maglia& m) {
    v.posa({30000, 0, 20000}, Quat{});
    for (int i = 0; i < 480; ++i) v.passo({0, 0, 0, true, 0}, m);
    if (kmh > 0) v.lancia(kmh / 3.6);
  };
  const auto muso = [&](const Veicolo& v) { return std::asin(limita(v.avanti().y, -1, 1)) * GRADI; };
  for (int i = 0; i < 2; ++i) {
    const double mw = s.massa.totale * (i ? 1 - s.massa.anteriore : s.massa.anteriore) / 2 - s.geo.non_sospesa[i], w = 2 * PI * (i ? s.sos.frequenza_post : s.sos.frequenza_ant);
    t.salto_ruota[i] = std::sqrt((mw * w * w + s.geo.gomma[i]) / s.geo.non_sospesa[i]) / (2 * PI);
  }
  {  // cerchio da 80 m a 0,2 e 0,5 g
    double sterzo[2]{}, piega[2]{};
    for (int k = 0; k < 2; ++k) {
      Veicolo v(s);
      const double R = 80, g = k ? 0.5 : 0.2, vel = std::sqrt(g * GRAVITA * R);
      pronta(v, 0, fondi[0]);
      const Vec3 centro = v.pos + Vec3{R, 0, 0};
      v.lancia(vel);
      double st = 0; int n = 0;
      for (int i = 0; i < 480 * 14; ++i) {
        const Vec3 d = v.pos - centro;
        const double raggio = std::sqrt(d.x * d.x + d.z * d.z), err = (raggio - R) * 0.05 + dot(v.avanti(), Vec3{d.x / raggio, 0, d.z / raggio}) * 1.1;
        st += limita(limita((s.dim.passo / R + err) / s.angolo_sterzo, -1, 1) - st, -0.01, 0.01);
        v.passo({satura((vel - v.velocita()) * 0.8 + 0.12), 0, st, false, 0}, fondi[0]);
        if (i >= 480 * 9) { ++n; sterzo[k] += (v.ruote[0].sterzata + v.ruote[1].sterzata) / 2 * GRADI; piega[k] += std::asin(limita(v.destra().y, -1, 1)) * GRADI; if (k) t.fatica += std::fabs(v.fatica()); }
      }
      sterzo[k] /= n; piega[k] /= n; if (k) t.fatica /= n;
    }
    t.sottosterzo = (sterzo[1] - sterzo[0]) / 0.3;
    t.rollio = (piega[1] - piega[0]) / 0.3;
  }
  for (int k = 0; k < 2; ++k) {  // un colpo di freno, uno di gas
    Veicolo v(s);
    pronta(v, k ? 40 : 100, fondi[0]);
    for (int i = 0; i < 240; ++i) v.passo({0.1, 0, 0, false, 0}, fondi[0]);
    const double prima = muso(v);
    double g = 0, a = 0;
    for (int i = 0; i < 480; ++i) {
      v.passo({k ? 1.0 : 0.0, k ? 0.0 : 0.55, 0, false, 0}, fondi[0]);
      if (i >= 240) { g += v.g_auto().z / 240; a += muso(v) / 240; }
    }
    (k ? t.siede : t.affondo) = std::fabs(g) > 0.05 ? (a - prima) / g : 0;
  }
  for (int f = 0; f < 3; ++f) {
    Veicolo v(s);
    pronta(v, 90, fondi[f]);
    double q = 0, b = 0; int via = 0, n = 0;
    for (int i = 0; i < 480 * 8; ++i) {
      v.passo({satura((25 - v.velocita()) * 0.5 + 0.1), 0, 0, false, 0}, fondi[f]);
      if (i < 480 * 2) continue;
      ++n;
      bool stacca = false;
      for (size_t k = 0; k < 4; ++k) { const double e = v.ruote[k].carico / v.carico_fermo(static_cast<int>(k)) - 1; q += e * e / 4; stacca = stacca || v.ruote[k].carico <= 0; }
      via += stacca;
      b += (v.g_auto().y - 1) * (v.g_auto().y - 1);
    }
    t.ballo[f] = std::sqrt(q / n) * 100; t.volo[f] = 100.0 * via / n; t.scossa[f] = std::sqrt(b / n);
  }
  {
    Veicolo v(s);
    pronta(v, 0, fondi[0]);
    const double casa = v.pos.y;
    v.pos.y += 1;
    double ultimo = 0;
    for (int i = 0; i < 480 * 6; ++i) {
      v.passo({0, 0, 0, true, 0}, fondi[0]);
      for (size_t k = 0; k < 4; ++k) t.corsa_caduta = std::max(t.corsa_caduta, v.ruote[k].corsa / v.corsa_piena(static_cast<int>(k)));
      if (std::fabs(v.pos.y - casa) > 0.01) ultimo = i * PASSO;
    }
    t.assesta = ultimo;
  }
  return t;
}

// Quanto tiene su un cerchio di raggio R: si sale piano di velocità finché allarga. verso: +1 a destra, -1 a sinistra.
// coda: quanto il retro sta scivolando in quel momento, in gradi più dell'avantreno; negativa se è il muso ad allargare.
struct Cerchio { double g = 0, coda = 0; };
inline Cerchio misura_cerchio(const Scheda& s, const Maglia& mondo, double R, int verso, double presa = 1) {
  Veicolo v(s);
  const Vec3 centro{30000 + verso * R, 0, 30000};
  v.posa({30000, 0, 30000}, Quat{});
  for (int i = 0; i < 480; ++i) v.passo({0, 0, 0, true, 0}, mondo);
  Cerchio c;
  const double svelto = std::sqrt(GRAVITA * R * s.gom.mu * presa) * 0.75;      // fin qui tiene di sicuro: ci si arriva in fretta
  double obiettivo = 6, st = 0, media = 0, coda = 0, tenuta = 0;
  for (double t = 0; t < 90; t += PASSO) {
    const Vec3 d = v.pos - centro;
    const double raggio = std::sqrt(d.x * d.x + d.z * d.z), vel = v.velocita();
    const Vec3 fuori{d.x / raggio, 0, d.z / raggio};
    const double err = (raggio - R) * 0.05 + dot(v.avanti(), fuori) * 1.1;
    st += limita(limita(verso * (s.dim.passo / R + err) / s.angolo_sterzo, -1, 1) - st, -0.01, 0.01);
    v.passo({satura((obiettivo - vel) * 0.8 + 0.15), 0, st, false, 0}, mondo);
    obiettivo += (obiettivo < svelto ? 2.2 : R > 80 ? 0.5 : 0.3) * PASSO * (raggio < R + 1.5 && obiettivo < vel + 2 ? 1.0 : 0.0);
    media += (vel * vel / raggio / GRAVITA - media) * PASSO;
    const auto deriva = [&](size_t a) { const auto& w = v.ruote[a]; const Vec3 p = v.velocita_di(w.punto - v.pos); return std::fabs(std::atan2(dot(p, v.destra()), std::fabs(dot(p, v.avanti())) + 0.1) - (w.punta + v.ruote[a + 1].punta) / 2) * 180 / PI; };
    coda += (deriva(2) - deriva(0) - coda) * PASSO;
    if (raggio < R + 1.5 && t > 6) { if (media > c.g + 0.0005) { c = {media, coda}; tenuta = t; } else if (vel > svelto * 1.05 && t - tenuta > 8) break; }
    if (raggio > R + 6) break;
  }
  return c;
}

// Di quanti punti la frenata è più avanti del giusto a 100 all'ora: sopra zero si fermano prima le ruote davanti, sotto quelle dietro.
inline double freno_avanti(const Scheda& s) {
  const double q = 0.5 * 1.20 * std::pow(100 / 3.6, 2) * s.aero.area, davanti = s.massa.totale * GRAVITA * s.massa.anteriore - s.aero.cz_ant * q, dietro = s.massa.totale * GRAVITA * (1 - s.massa.anteriore) - s.aero.cz_post * q;
  const double sposta = s.gom.mu * (davanti + dietro) * s.altezza_baricentro() / s.dim.passo;
  return 100 * (s.fre.ripartizione - (davanti + sposta) / (davanti + dietro));
}

// Secondi da fermo a 60 all'ora su un fondo qualsiasi; 60 se non ci arriva.
inline double misura_spunto(const Scheda& s, const Maglia& mondo) {
  Veicolo v(s);
  v.posa({30000, 0, 1000}, Quat{});
  for (int i = 0; i < 960; ++i) v.passo({0, 0, 0, true, 0}, mondo);
  double t = 0, slitta = 0;
  while (v.kmh() < 60 && t < 60) {                 // il piede cerca il gas che le ruote reggono
    slitta = 0;
    for (const auto& r : v.ruote) slitta = std::max(slitta, r.rho);
    v.passo({limita(1 - (slitta - 1.6) * 0.5, 0.25, 1), 0, 0, false, 0}, mondo);
    t += PASSO;
  }
  return t;
}

// Ciò che si guarda nel garage quando si cambia l'assetto.
struct ProvaAssetto {
  Misure m; Telaio t;
  Cerchio destra, sinistra, veloce, terra;         // 60 m nei due versi, 200 m, e 60 m sulla terra
  double spunto_terra = 0, spunto_neve = 0;        // s, da fermo a 60 all'ora
  double freno = 0;                                // punti di freno davanti in più o in meno del giusto
  double tocca = 0;                                // m: da che altezza deve cadere perché la scocca tocchi terra
  double traverso = 0;                             // gradi: quanto si mette di traverso dando tutto il gas in uscita di curva
};
// Uscita di curva: 50 m a tre quarti di ciò che tiene di serie, volante fermo, e in un quarto di secondo tutto il gas, senza aiuti.
inline double misura_uscita(const Scheda& s) {
  static const Maglia mondo = piazzale();
  Veicolo v(s);
  v.aiuti.antislittamento = false;
  constexpr double R = 50, GAS = 480 * 6.5;
  const double vel = std::sqrt(0.72 * s.attese.laterale * GRAVITA * R);
  v.posa({30000, 0, 30000}, Quat{});
  for (int i = 0; i < 480; ++i) v.passo({0, 0, 0, true, 0}, mondo);
  const Vec3 c = v.pos + Vec3{R, 0, 0};
  v.lancia(vel);
  double st = 0, massimo = 0;
  for (int i = 0; i < 480 * 8; ++i) {
    const Vec3 d = v.pos - c;
    const double r = std::sqrt(d.x * d.x + d.z * d.z), err = (r - R) * 0.05 + dot(v.avanti(), Vec3{d.x / r, 0, d.z / r}) * 1.1;
    if (i < GAS) { st += limita(limita((s.dim.passo / R + err) / s.angolo_sterzo, -1, 1) - st, -0.01, 0.01); v.passo({satura((vel - v.velocita()) * 0.8 + 0.12), 0, st, false, 0}, mondo); continue; }
    v.passo({satura((i - GAS) / 120), 0, st, false, 0}, mondo);
    massimo = std::max(massimo, std::fabs(std::atan2(dot(v.vel, v.destra()), dot(v.vel, v.avanti()))) * 180 / PI);
  }
  return massimo;
}
inline double misura_tocca(const Scheda& s) {
  static const Maglia mondo = piazzale();
  double si = 4, no = 0;
  for (int k = 0; k < 9; ++k) {
    const double h = (si + no) / 2;
    Veicolo v(s);
    v.posa({30000, 0, 30000}, Quat{});
    for (int i = 0; i < 480; ++i) v.passo({0, 0, 0, true, 0}, mondo);
    v.pos.y += h;
    bool toccato = false;
    for (int i = 0; i < 480 * 2 && !toccato; ++i) { v.passo({0, 0, 0, true, 0}, mondo); toccato = v.urto() > 0.01; }
    (toccato ? si : no) = h;
  }
  return no;
}
// parte: 0 le prestazioni, 1 il telaio, 2 i cerchi: chi ha più processori le fa insieme
inline void prova_assetto(const Scheda& s, ProvaAssetto& p, int parte) {
  static const Maglia asfalto = piazzale(), terra = piazzale(60000, Mat::terra), neve = piazzale(60000, Mat::neve);
  if (parte == 0) { p.m = misura(s); p.traverso = misura_uscita(s); }
  if (parte == 1) { p.t = misura_telaio(s); p.tocca = misura_tocca(s); }
  if (parte == 2) { p.destra = misura_cerchio(s, asfalto, 60, 1); p.sinistra = misura_cerchio(s, asfalto, 60, -1); p.veloce = misura_cerchio(s, asfalto, 200, 1); p.terra = misura_cerchio(s, terra, 60, 1, 0.45); p.freno = freno_avanti(s); p.spunto_terra = misura_spunto(s, terra); p.spunto_neve = misura_spunto(s, neve); }
}

}  // namespace nucleo

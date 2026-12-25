#include "nucleo/percorso.hpp"

#include <cmath>
#include <limits>

namespace nucleo {
namespace {

struct Capo { Vec3 p, v; };
struct Passo { int tratto; bool dritto; double vuoto; };   // vuoto: metri d'aria prima di questo tratto

Capo inizio(const Tratto& t, bool dritto) {
  const auto& s = t.sez;
  const size_t n = s.size();
  if (dritto) return {s[0].c, normale(cross(s[0].d, s[0].a))};
  return {s[n - 1].c, -normale(cross(s[n - 1].d, s[n - 1].a))};
}
Capo fine(const Tratto& t, bool dritto) {
  const Capo c = inizio(t, !dritto);
  return {c.p, -c.v};
}

// Ricerca in profondità fino a ritornare sul traguardo.
class Tracciatore {
 public:
  explicit Tracciatore(const Pista& p) : p_(p), visto_(p.tratti.size() * 2, false) {}
  bool cerca(int primo) {
    partenza_ = primo;
    via.push_back({primo, true, 0});
    visto_[static_cast<size_t>(primo) * 2] = true;
    return avanti();
  }
  std::vector<Passo> via;
  size_t piu_lungo = 0;
  Vec3 fermo;

 private:
  bool avanti() {
    if (++chiamate_ > 200000) return false;
    const Passo ora = via.back();
    const Capo e = fine(p_.tratti[static_cast<size_t>(ora.tratto)], ora.dritto);
    std::vector<Passo> scelte;
    const auto prova = [&](double dmin, double dmax) {
      for (size_t i = 0; i < p_.tratti.size(); ++i)
        for (int d = 1; d >= 0; --d) {
          if (static_cast<int>(i) == ora.tratto) continue;
          const Capo c = inizio(p_.tratti[i], d);
          const Vec3 r = c.p - e.p;
          const double lungo = dot(r, e.v), largo = norma(r - e.v * lungo);
          const Vec3 piatto{r.x, 0, r.z}, dir = normale({e.v.x, 0, e.v.z});
          const double l2 = dot(piatto, dir), lato = norma(piatto - dir * l2);
          if (dot(normale({c.v.x, 0, c.v.z}), dir) < 0.95) continue;
          if (dmax < 1) { if (norma(r) > 1.2 || largo > 1.2) continue; }
          else if (l2 < dmin || l2 > dmax || lato > 1.5 || r.y > 1.5 || r.y < -4.5) continue;
          scelte.push_back({static_cast<int>(i), d == 1, dmax < 1 ? 0.0 : l2});
        }
    };
    prova(0, 0.5);
    if (scelte.empty() && p_.tratti[static_cast<size_t>(ora.tratto)].alto) {
      prova(3, 3.1 * CELLA);                       // strada finita in quota: si vola fino al prossimo capo allineato
      if (scelte.size() > 1) {
        size_t m = 0;
        for (size_t i = 1; i < scelte.size(); ++i) if (scelte[i].vuoto < scelte[m].vuoto) m = i;
        scelte = {scelte[m]};
      }
    }
    for (const Passo& s : scelte) {
      if (s.tratto == partenza_ && s.dritto) { chiusura_ = s.vuoto; return true; }
      const size_t k = static_cast<size_t>(s.tratto) * 2 + (s.dritto ? 0 : 1);
      if (visto_[k]) continue;
      visto_[k] = true;
      via.push_back(s);
      if (via.size() > piu_lungo) { piu_lungo = via.size(); fermo = fine(p_.tratti[static_cast<size_t>(s.tratto)], s.dritto).p; }
      if (avanti()) return true;
      via.pop_back();
    }
    return false;
  }
  const Pista& p_;
  std::vector<bool> visto_;
  int partenza_ = 0, chiamate_ = 0;
  double chiusura_ = 0;
};

void curvature(std::vector<PuntoVia>& v) {
  const size_t n = v.size();
  for (size_t i = 0; i < n; ++i) v[i].linea = v[i].c + v[i].d * v[i].n;
  constexpr size_t K = 3;                          // corda di sei metri: abbastanza corta per i raccordi, senza rumore
  for (size_t i = 0; i < n; ++i) {
    const Vec3 a = v[(i + n - K) % n].linea, b = v[i].linea, c = v[(i + K) % n].linea;
    const double l1 = norma(b - a), l2 = norma(c - b);
    const Vec3 k = ((c - b) / l2 - (b - a) / l1) / ((l1 + l2) / 2);
    v[i].kl = dot(k, v[i].d);
    v[i].kn = dot(k, v[i].a);
  }
  // La corda non deve scavalcare il bordo di un salto: pescherebbe punti in volo e vedrebbe un dosso che non c'è, facendo rallentare
  // proprio allo stacco. Vicino al bordo vale la curvatura dell'ultimo punto tutto sulla strada.
  const auto misto = [&](size_t i) {
    for (size_t j = 0; j <= 2 * K; ++j) if (v[(i + n - K + j) % n].volo != v[i].volo) return true;
    return false;
  };
  const std::vector<PuntoVia> prima = v;
  for (size_t i = 0; i < n; ++i) {
    if (v[i].volo || !misto(i)) continue;
    for (size_t j = 1; j <= 2 * K; ++j) {
      const size_t dietro = (i + n - j) % n, davanti = (i + j) % n;
      if (!prima[dietro].volo && !misto(dietro)) { v[i].kn = prima[dietro].kn; break; }
      if (!prima[davanti].volo && !misto(davanti)) { v[i].kn = prima[davanti].kn; break; }
    }
  }
}

constexpr double IMBUTO = 0.0045;                  // 1/m: quanto si apre il corridoio lontano dai passaggi obbligati; aggiunge al massimo 0,009 di curvatura

// Linea ideale: rilassamento che riduce la curvatura restando nella carreggiata, dal passo largo a quello fine.
void linea_ideale(std::vector<PuntoVia>& v, const std::vector<Ostacolo>& ostacoli, const std::vector<Salto>& salti) {
  const long n = static_cast<long>(v.size());
  std::vector<double> da(v.size()), a_(v.size()), mezzo_corridoio(v.size());
  for (size_t i = 0; i < v.size(); ++i) {
    double l = std::max(0.0, v[i].m - 1.9);
    switch (v[i].tipo) {
      case Tipo::giro_della_morte: case Tipo::avvitamento: case Tipo::tubo_ostruito: l = 0; break;      // nel tubo ostruito, tagliando si prende il blocco
      case Tipo::tubo: case Tipo::imbocco_tubo: l = std::min(l, 0.6); break;
      case Tipo::volo: l = 0.8; break;
      case Tipo::viadotto: case Tipo::rampa: case Tipo::chiocciola: case Tipo::curva_viadotto: l = std::min(l, 4.0); break;
      default: break;
    }
    da[i] = -l; a_[i] = mezzo_corridoio[i] = l;
    for (const auto& o : ostacoli) {               // gli sbarramenti chiudono un lato della strada
      const Vec3 r = o.centro - v[i].c;
      const double lato = dot(r, v[i].d);
      if (std::fabs(dot(r, v[i].v)) > 6.5 || std::fabs(lato) > v[i].m || std::fabs(dot(r, v[i].a)) > 2) continue;
      if (lato < 0) da[i] = std::min(std::max(da[i], lato + o.mezza + 1.6), l); else a_[i] = std::max(std::min(a_[i], lato - o.mezza - 1.6), -l);
    }
  }
  for (size_t i = 0; i < v.size(); ++i) { v[i].sx = v[i].volo ? -3.5 : da[i]; v[i].dx = v[i].volo ? 3.5 : a_[i]; }
  // un salto si prende dritto: in volo non si sterza, e chi atterra ha bisogno di qualche metro per posarsi prima di cambiare linea
  for (const Salto& z : salti) {
    const size_t N = v.size(), lungo = (z.arrivo + N - z.stacco) % N;
    const size_t dritti = lungo + 6 + 8;           // da 12 m prima dello stacco a 16 m dopo l'atterraggio
    for (size_t k = 0; k < dritti + 22; ++k) {
      const size_t i = (z.stacco + N - 6 + k) % N;
      if (v[i].volo && k >= dritti) break;
      // poi il corridoio si apre ad arco: con uno spigolo si inchiodava appena atterrati, e un'auto alta ci si ribalta
      const double q = k < dritti ? 0 : PASSO_VIA * static_cast<double>(k - dritti + 1), largo = 0.003 * q * q;
      if (da[i] <= 0 && a_[i] >= 0) { da[i] = std::max(da[i], -largo); a_[i] = std::min(a_[i], largo); }
    }
  }
  // Dove il corridoio si stringe (giro della morte, avvitamento, tubo, ma anche una rampa) ci si arriva in tangente: si chiude a parabola.
  // Senza, la linea taglia la curva prima fino al cordolo e rientra con uno spigolo, che fa frenare proprio dove serve slancio.
  for (long i = 0; i < n; ++i)
    for (const long verso : {-1L, 1L}) {
      const double l = mezzo_corridoio[static_cast<size_t>(i)];
      for (long k = 1; k <= 22; ++k) {
        const size_t j = static_cast<size_t>((i + verso * k + n) % n);
        if (v[static_cast<size_t>(i)].volo || v[j].volo || mezzo_corridoio[j] <= l) break;
        const double q = static_cast<double>(k) * PASSO_VIA, largo = l + IMBUTO * q * q;
        if (da[j] <= 0 && a_[j] >= 0) { da[j] = std::max(da[j], -largo); a_[j] = std::min(a_[j], largo); }
      }
    }
  for (long passo : {24L, 12L, 6L, 3L, 1L})
    for (int giro = 0; giro < 90; ++giro)
      for (long i = 0; i < n; ++i) {
        auto& p = v[static_cast<size_t>(i)];
        const auto& a = v[static_cast<size_t>((i + n - passo) % n)];
        const auto& b = v[static_cast<size_t>((i + passo) % n)];
        const Vec3 mezzo = ((a.c + a.d * a.n) + (b.c + b.d * b.n)) * 0.5;
        const double voluto = dot(mezzo - p.c, p.d);
        p.n = limita(p.n + (voluto - p.n) * 0.6, da[static_cast<size_t>(i)], a_[static_cast<size_t>(i)]);
      }
}

}  // namespace

Percorso Percorso::traccia(const Pista& p) {
  Percorso r;
  int primo = -1;
  for (size_t i = 0; i < p.tratti.size(); ++i)
    if (p.tratti[i].tipo == Tipo::traguardo && norma(p.tratti[i].sez[0].c + (p.tratti[i].sez.back().c - p.tratti[i].sez[0].c) * 0.5 - p.traguardo.centro) < 2)
      primo = static_cast<int>(i);
  if (primo < 0) { r.difetto = "manca il traguardo"; return r; }
  Tracciatore t(p);
  r.chiuso = t.cerca(primo);
  if (!r.chiuso) {
    r.fermo = t.piu_lungo ? t.fermo : p.traguardo.centro;
    r.difetto = "la strada si interrompe a colonna " + std::to_string(static_cast<int>(t.fermo.x / CELLA)) + ", riga " + std::to_string(static_cast<int>(t.fermo.z / CELLA));
    return r;
  }
  // poligonale di sezioni lungo tutto il giro, voli compresi
  struct Grezzo { Sezione s; Tipo tipo; Mat fondo; bool volo; };
  std::vector<Grezzo> g;
  struct Volo { size_t da; double vuoto; };
  std::vector<Volo> voli;
  for (const Passo& q : t.via) {
    const Tratto& tr = p.tratti[static_cast<size_t>(q.tratto)];
    if (q.vuoto > 0 && !g.empty()) {
      voli.push_back({g.size() - 1, q.vuoto});
      const Sezione a = g.back().s, b = q.dritto ? tr.sez.front() : tr.sez.back();
      const Vec3 av = normale(b.c - a.c);
      const double salto = q.vuoto * 0.07;         // un arco appena accennato: serve solo a misurare la distanza
      for (int i = 1; i < 12; ++i) {
        const double f = i / 12.0;
        g.push_back({{mescola(a.c, b.c, f) + Vec3{0, 4 * salto * f * (1 - f), 0}, normale(cross({0, 1, 0}, av)), {0, 1, 0}, MEZZA_STRADA}, Tipo::volo, Mat::asfalto, true});
      }
    }
    const size_t n = tr.sez.size();
    for (size_t i = 0; i < n; ++i) {
      Sezione s = tr.sez[q.dritto ? i : n - 1 - i];
      if (!q.dritto) s.d = -s.d;
      if (!g.empty() && norma(g.back().s.c - s.c) < 0.05) { g.back().tipo = tr.tipo; g.back().fondo = tr.fondo; continue; }   // il tipo vale da qui in avanti
      g.push_back({s, tr.tipo, tr.fondo, false});
    }
  }
  // ricampionamento a passo costante
  double tot = 0;
  std::vector<double> s(g.size() + 1, 0);
  for (size_t i = 0; i < g.size(); ++i) { tot += norma(g[(i + 1) % g.size()].s.c - g[i].s.c); s[i + 1] = tot; }
  const size_t n = static_cast<size_t>(tot / PASSO_VIA);
  r.lunghezza = tot;
  size_t j = 0;
  std::vector<size_t> origine;
  for (size_t i = 0; i < n; ++i) {
    const double x = tot * static_cast<double>(i) / static_cast<double>(n);
    while (s[j + 1] < x && j + 1 < g.size()) ++j;
    const Grezzo &a = g[j], &b = g[(j + 1) % g.size()];
    const double f = satura((x - s[j]) / std::max(1e-9, s[j + 1] - s[j]));
    PuntoVia q;
    q.c = mescola(a.s.c, b.s.c, f);
    q.a = normale(mescola(a.s.a, b.s.a, f), a.s.a);
    q.d = normale(mescola(a.s.d, b.s.d, f), a.s.d);
    q.m = mescola(a.s.m, b.s.m, f);
    q.tipo = a.tipo;
    q.volo = a.volo || b.volo;
    if (q.volo) q.tipo = Tipo::volo;
    q.fondo = a.fondo;
    r.via.push_back(q);
    origine.push_back(j);
  }
  for (size_t i = 0; i < n; ++i) {
    auto& q = r.via[i];
    q.v = normale(r.via[(i + 1) % n].c - r.via[(i + n - 1) % n].c, {0, 0, 1});
    q.d = normale(q.d - q.v * dot(q.d, q.v), q.d);
    const Vec3 a = cross(q.v, q.d);
    q.a = dot(a, q.a) < 0 ? -a : a;
  }
  // salti: dal primo punto in volo all'ultimo
  for (size_t i = 0; i < n; ++i)
    if (r.via[i].volo && !r.via[(i + n - 1) % n].volo) {
      size_t k = i;
      while (r.via[k % n].volo && k < i + n) ++k;
      Salto z;
      z.stacco = (i + n - 1) % n;
      z.arrivo = k % n;
      z.vuoto = static_cast<double>(k - i + 1) * PASSO_VIA;
      z.pend_stacco = r.via[(z.stacco + n - 2) % n].v.y;
      z.pend_arrivo = r.via[(z.arrivo + 3) % n].v.y;
      z.dislivello = r.via[z.arrivo].c.y - r.via[z.stacco].c.y;
      // dove la strada manca ma il terreno è alla stessa quota non si salta: si passa sull'erba
      const Vec3 mezzo = (r.via[z.stacco].c + r.via[z.arrivo].c) * 0.5;
      Colpo sotto;
      if (std::fabs(z.pend_stacco) < 0.03 && std::fabs(z.dislivello) < 0.5 && p.maglia.raggio(mezzo + Vec3{0, 1.5, 0}, {0, -1, 0}, 2.2, sotto)) continue;
      r.salti.push_back(z);
    }
  linea_ideale(r.via, p.ostacoli, r.salti);
  curvature(r.via);
  return r;
}

size_t Percorso::vicino(const Vec3& pos, size_t intorno, size_t finestra) const {
  const size_t n = via.size();
  size_t meglio = intorno % n;
  double dm = std::numeric_limits<double>::max();
  for (size_t k = 0; k <= finestra * 2; ++k) {
    const size_t i = (intorno + n * 2 - finestra + k) % n;
    const Vec3 r = via[i].c - pos;
    const double d = dot(r, r);
    if (d < dm) { dm = d; meglio = i; }
  }
  return meglio;
}
size_t Percorso::vicino(const Vec3& pos) const { return vicino(pos, via.size() / 2, via.size() / 2); }

Andatura calcola_andatura(const Percorso& p, const Scheda& s, double margine, const Stile* stile, unsigned seme, const Meteo& meteo) {
  const size_t n = p.via.size();
  if (n == 0) return {};                           // pista aperta: nessun giro, nessuna andatura
  // il margine punto per punto: con uno stile dipende dall'elemento e da quanto il pilota lo ha stimato bene
  std::vector<double> mg(n, margine);
  if (stile) {
    unsigned elemento = 0;
    for (size_t i = 0; i < n; ++i) {
      const PuntoVia& q = p.via[i];
      if (i && (q.tipo != p.via[i - 1].tipo || q.fondo != p.via[i - 1].fondo)) ++elemento;
      mg[i] = margine * stile->impegno(q.tipo, q.fondo) * (1 + (1 - stile->costanza) * 0.16 * sorte(seme, elemento, 1));
    }
    // dove la strada si torce, o si passa fra gli sbarramenti, il carico sulle ruote va e viene: nemmeno il più bravo ci arriva al limite
    for (size_t i = 0; i < n; ++i)
      if (const Tipo t = p.via[i].tipo; t == Tipo::raccordo_sopraelevato || t == Tipo::sopraelevata || t == Tipo::curva_sopraelevata || t == Tipo::slalom) mg[i] = std::min(mg[i], 0.84);
    // chi ha davanti un salto o un'acrobazia sa che gli serve slancio: lì smette di risparmiarsi
    std::vector<char> slancio(n, 0);
    const auto prima_di = [&](size_t i) { for (size_t k = 0; k <= 50; ++k) slancio[(i + n - k) % n] = 1; };
    for (const Salto& z : p.salti) prima_di(z.stacco);
    for (size_t i = 0; i < n; ++i) if (p.via[i].tipo != p.via[(i + n - 1) % n].tipo && (p.via[i].tipo == Tipo::avvitamento || p.via[i].tipo == Tipo::giro_della_morte)) prima_di(i);
    for (size_t i = 0; i < n; ++i) if (slancio[i]) mg[i] = std::max(mg[i], std::min(margine, 0.88));
    // chi teme una curva comincia a temerla prima: la prudenza si allarga ai 16 m intorno
    const std::vector<double> prima = mg;
    for (size_t i = 0; i < n; ++i) for (size_t k = 1; k <= 8; ++k) if (!slancio[i]) mg[i] = std::min({mg[i], prima[(i + k) % n], prima[(i + n - k) % n]});
  }
  // Nel tubo ostruito o si va, o si cade dalla parete: a ritmo da passeggio la salita chiede di rallentare e la cima di correre.
  for (size_t i = 0; i < n; ++i) if (p.via[i].tipo == Tipo::tubo_ostruito) mg[i] = std::max(mg[i], 0.84);
  // Un'auto alta si corica sulle molle, e una buca o un cordolo la ribaltano prima che le gomme scivolino: le serve più margine.
  const double snella = std::min(s.dim.carreggiata_ant, s.dim.carreggiata_post) / 2 / s.altezza_baricentro(), prudenza = limita(0.88 + (snella - 1) * 0.5, 0.88, 1.0);
  const auto inclinata = [](Tipo t) { return t == Tipo::raccordo_sopraelevato || t == Tipo::sopraelevata || t == Tipo::curva_sopraelevata; };
  if (prudenza < 1)                                // e dove la strada si torce le ruote si alleggeriscono a turno: lì il suo limite non dipende dal coraggio
    for (size_t i = 0; i < n; ++i) if (inclinata(p.via[i].tipo)) mg[i] = std::min(mg[i], 1 - 2.3 * (1 - prudenza));
  // Nell'avvitamento e nei quaranta metri dopo esce ancora ballando, su due ruote: anche lì il coraggio non conta, e spesso c'è subito un ostacolo
  if (prudenza < 1)
    for (size_t i = 0; i < n; ++i) if (p.via[i].tipo == Tipo::avvitamento) for (size_t k = 0; k <= 20; ++k) mg[(i + k) % n] = std::min(mg[(i + k) % n], 0.84);
  Andatura a;
  a.massima.assign(n, 120.0);
  a.minima.assign(n, 0.0);
  a.spinta = 0.55 * 100 / 3.6 / s.attese.zero_cento;
  const double portanza = 0.5 * 1.2 * s.aero.area * -(s.aero.cz_ant + s.aero.cz_post) / s.massa.totale;   // m/s2 per (m/s)2
  const Clima clima = meteo.peggio();
  // con la strada bagnata: quant'acqua c'è dove passeranno le ruote, pozze comprese. Chi guida le vede arrivare
  std::vector<double> mm(n, 0.0);
  if (clima.film > 0)
    for (size_t i = 0; i < n; ++i) {
      const PuntoVia& q = p.via[i];
      if (!q.volo) for (const double l : {-0.75, 0.75}) mm[i] = std::max(mm[i], acqua_in(q.linea + q.d * l, q.a.y, q.fondo, clima));
    }
  const auto aderenza = [&](size_t i, double v) {
    const Mat m = p.via[i].fondo;
    double mu = s.gom.mu;
    const Fondo f = clima.attivo ? fondo_in(m, p.via[i].a.y, clima) : fondo_di(m);
    switch (f) {
      case Fondo::terra: mu = s.gom.mu * s.gom.sterrato; break;
      case Fondo::ghiaccio: mu = s.gom.mu * (0.16 + s.gom.ghiaccio); break;
      case Fondo::neve: mu = s.gom.mu * (0.34 + s.gom.ghiaccio); break;
      default: break;
    }
    if (!clima.attivo) return mu;
    if (mm[i] > 0) mu *= presa_bagnata(f, s, mm[i], v, s.gom.bar[0]);
    if (f == Fondo::neve && fondo_di(m) == Fondo::asfalto) mu *= SPAZZATA;
    if (clima.sabbia > 0 && fondo_di(m) == Fondo::asfalto) mu *= SABBIA_PRESA;
    return mu;
  };
  for (size_t i = 0; i < n; ++i) {
    const PuntoVia& q = p.via[i];
    if (q.volo) continue;
    const auto presa_a = [&](double v_) {
    double mu = aderenza(i, v_) * 0.93 * mg[i] * (q.a.y > 0.8 ? prudenza : 1.0);
    // su un piano inclinato parte dell'aderenza serve solo a non scivolare giù, a qualunque velocità: il margine non può intaccare quella
    if (inclinata(q.tipo)) mu = std::max(mu, std::min(aderenza(i, v_) * 0.93, 1.03 * std::fabs(q.d.y) / q.a.y));
    return mu;
    };
    const double fissa = mm[i] > 0 ? 0 : presa_a(0);
    const double ribalta = std::min(s.dim.carreggiata_ant, s.dim.carreggiata_post) / 2 / s.altezza_baricentro() * 0.85 * mg[i];
    const double gn = GRAVITA * q.a.y, gl = GRAVITA * q.d.y;       // peso verso la strada; di traverso (verso sinistra se d sale)
    // la velocità più alta per cui |v² kl + gl| <= mu (gn + v² (kn + portanza)), con carico fra 0,22 g e 5,4 g
    const auto lecita = [&](double v) {
      const double carico = gn + v * v * (q.kn + portanza), lato = v * v * q.kl + gl;
      if (carico < 0.22 * GRAVITA || carico > 5.4 * GRAVITA) return false;
      // la gomma molto caricata rende meno, e un'auto alta si ribalta prima di scivolare
      const double presa = (mm[i] > 0 ? presa_a(v) : fissa) * std::max(0.55, 1 - s.gom.sensibilita * (carico / GRAVITA - 1));
      return std::fabs(lato) <= std::min(presa, ribalta) * carico;
    };
    double v = 110;
    while (v > 2 && !lecita(v)) v -= 0.5;
    a.massima[i] = v <= 2 ? 8.0 : v;
    if (q.tipo == Tipo::avvitamento) a.massima[i] = std::min(a.massima[i], 26.0);   // oltre, la torsione stacca le ruote
    if (gn < (q.tipo == Tipo::tubo_ostruito ? 0.8 : 0.35) * GRAVITA) {             // pareti e soffitti: serve velocità per restare attaccati
      double w = 2;
      while (w < v && !lecita(w)) w += 0.25;
      a.minima[i] = std::min(w, v);
    }
  }
  // salti: la finestra che fa atterrare sulla rampa opposta
  std::vector<double> almeno(n, 0.0);              // in volo: chi trova una curva subito dopo l'atterraggio prima passa il vuoto, poi frena forte
  for (const Salto& z : p.salti) {
    const double th = std::asin(limita(z.pend_stacco, 0.0, 0.9)), t = std::tan(th), c2 = std::cos(th) * std::cos(th);
    const double md = -std::tan(std::asin(limita(z.pend_arrivo, -0.9, 0.0)));
    const auto v_per = [&](double x) {
      const double den = 2 * c2 * (x * t - z.dislivello + md * (x - z.vuoto)) - portanza * (1 - s.effetto_suolo()) * x * x;      // in volo le ali spingono ancora giù
      return den > 1e-3 ? std::sqrt(GRAVITA * x * x / den) : 200.0;
    };
    const double lo = v_per(z.vuoto + 3), hi = v_per(z.vuoto + (md > 0.05 ? 30 : 22)), bersaglio = v_per(z.vuoto + 11);
    a.finestre.push_back({lo, hi});
    for (size_t i = (z.stacco + 1) % n; i != z.arrivo; i = (i + 1) % n) almeno[i] = lo * 1.03;
    for (size_t k = 0; k < 4; ++k) {
      const size_t i = (z.stacco + n - k) % n;
      a.massima[i] = std::min(a.massima[i], mescola(bersaglio, hi, satura((margine - 0.8) / 0.2) * 0.3));
      a.minima[i] = std::max(a.minima[i], lo);
    }
  }
  if (stile)                                       // sul dritto ognuno ha la sua velocità; dove serve slancio nessuno può risparmiarlo
    for (size_t i = 0; i < n; ++i) {
      if (p.via[i].volo) continue;
      double serve = 0;
      for (size_t k = 0; k <= 75; ++k) if (const size_t j = (i + k) % n; !p.via[j].volo) serve = std::max(serve, a.minima[j] * 1.12);
      a.massima[i] = std::min(a.massima[i], std::max(stile->tetto(p.via[i].fondo, s.attese.velocita_massima), serve));
    }
  // all'indietro: frenata per le massime, quota da guadagnare per le minime
  const double freno = std::min(s.fre.coppia_massima / s.gom.raggio_ant / s.massa.totale, 40.0) * 0.8;
  // quanto si può contare sui freni, punto per punto. Dopo un dosso preso forte l'auto vola oltre la strada disegnata, ricade e per un po'
  // balla sulle molle: la prima passata dice a che velocità ci arriverebbe, la parabola dove tocca terra, la seconda rallenta prima
  std::vector<double> tiene(n, 1.0);
  const auto indietro = [&] {
    for (size_t giro = 0; giro < 2 * n; ++giro) {
      const size_t i = (2 * n - 1 - giro) % n, j = (i + 1) % n;
      if (p.via[i].volo) { a.massima[i] = std::max(a.massima[j], almeno[i]); continue; }
      const double ds = norma(p.via[j].linea - p.via[i].linea), dy = p.via[j].linea.y - p.via[i].linea.y;
      const double mu = aderenza(i, a.massima[j]) * 0.80 * mg[i];
      // in cima a un dosso le ruote sono leggere, o non toccano proprio: lì si frena poco, e quel che resta va tolto prima
      const double v = a.massima[j], disp = mu * GRAVITA * limita(1 + v * v * p.via[i].kn / GRAVITA, 0.05, 1.0);
      const double lato = std::max(std::fabs(v * v * p.via[i].kl + GRAVITA * p.via[i].d.y), std::fabs(GRAVITA * p.via[i].d.y) * 0.5);     // in sopraelevata anche il peso tira di traverso
      const double dec = std::min(freno, std::sqrt(std::max(0.04 * disp * disp, disp * disp - lato * lato))) * tiene[i];
      a.massima[i] = std::min(a.massima[i], std::sqrt(std::max(4.0, v * v + 2 * dec * ds + 2 * GRAVITA * dy)));
      if (p.via[j].volo) continue;
      const double m2 = a.minima[j] * a.minima[j] + 2 * GRAVITA * dy;
      if (a.minima[j] > 0 && dy > 0) a.minima[i] = std::max(a.minima[i], std::sqrt(std::max(0.0, m2)));
    }
  };
  indietro();
  {
    bool in_aria = false;
    std::vector<double> curva(n, 1.0);
    for (size_t i = 0; i < n; ++i) {
      const PuntoVia& q = p.via[i];
      const double v = a.massima[i];
      const bool stacca = q.volo || (q.a.y > 0.5 && GRAVITA * q.a.y + v * v * q.kn < 0);
      if (!stacca || in_aria) { in_aria = stacca; continue; }
      in_aria = true;
      const PuntoVia& da = p.via[(i + n - 1) % n];
      const double piano = std::sqrt(std::max(0.05, 1 - da.v.y * da.v.y)), vx = v * piano;
      size_t k = 1;
      for (double d = 0; k < 60; ++k) {
        const PuntoVia& z = p.via[(i + k) % n];
        const Vec3 passo = z.linea - p.via[(i + k - 1) % n].linea;
        d += std::sqrt(passo.x * passo.x + passo.z * passo.z);
        if (z.a.y < 0.5) { k = 0; break; }           // un'acrobazia: ha le sue regole
        if (!z.volo && q.linea.y + da.v.y / piano * d - GRAVITA * d * d / (2 * vx * vx) <= z.linea.y) break;
      }
      if (k < 4) continue;                           // uno stacco di un attimo non conta
      const size_t fine = k + static_cast<size_t>(v * 0.7 / PASSO_VIA);
      for (size_t w = 0; w <= fine; ++w) tiene[(i + w) % n] = std::min(tiene[(i + w) % n], w < k ? 0.05 : 0.2);
      bool stretto = false;                        // subito dopo l'atterraggio c'è una curva
      for (size_t w = k; w <= k + static_cast<size_t>(v * 1.6 / PASSO_VIA); ++w)
        if (const size_t z = (i + w) % n; !p.via[z].volo && std::fabs(p.via[z].kl) > 0.004 && a.minima[z] < 1) curva[z] = 0.93, stretto = true;
      // allora si stacca alla velocità giusta, non un filo sopra: la frenata finisce venti metri prima del labbro
      if (stretto) for (size_t w = 1; w <= 10; ++w) { const size_t z = (i + n - w) % n; a.massima[z] = std::min(a.massima[z], std::max(v, a.minima[z] * 1.01)); }
    }
    for (size_t i = 0; i < n; ++i) a.massima[i] *= curva[i];
    indietro();
  }
  for (size_t i = 0; i < n; ++i) {
    a.minima[i] = std::min(a.minima[i], a.massima[i] * 0.98);
    a.giro_stimato += norma(p.via[(i + 1) % n].linea - p.via[i].linea) / a.massima[i];
  }
  return a;
}

std::vector<Nota> note_navigatore(const Percorso& p, const Andatura& a) {
  std::vector<Nota> note;
  const size_t n = p.via.size();
  const auto interessa = [](Tipo t) {
    return t != Tipo::rettilineo && t != Tipo::traguardo && t != Tipo::viadotto && t != Tipo::incrocio && t != Tipo::raccordo_sopraelevato &&
           t != Tipo::sopraelevata && t != Tipo::autostrada && t != Tipo::volo;
  };
  for (size_t i = 0; i < n;) {
    const Tipo t = p.via[i].tipo;
    size_t k = i;
    double vmin = 0, vmax = 1e9, giro = 0;
    while (k < n && p.via[k].tipo == t) {
      vmax = std::min(vmax, a.massima[k]);
      giro += p.via[k].v.x * p.via[(k + 1) % n].v.z - p.via[k].v.z * p.via[(k + 1) % n].v.x;
      ++k;
    }
    if (interessa(t) && k - i >= 6) {
      Nota o{i, {}, 0, 0};
      const std::string lato = giro < 0 ? "destra" : "sinistra";
      switch (t) {
        case Tipo::curva_stretta: o.testo = "stretta a " + lato; break;
        case Tipo::curva_larga: case Tipo::curva_viadotto: o.testo = "larga a " + lato; break;
        case Tipo::curva_sopraelevata: o.testo = "parabolica a " + lato; break;
        case Tipo::rampa: {
          const bool su = p.via[k - 1].c.y > p.via[i].c.y;
          bool salta = false;
          for (const auto& z : p.salti) salta |= z.stacco + 3 >= k - 1 && z.stacco <= k + 1;
          if (!su) { i = k; continue; }
          o.testo = salta ? "SALTO" : "rampa, dosso in cima";
          if (salta) for (size_t w = 0; w < p.salti.size(); ++w) {
            const Salto& z = p.salti[w];
            if (z.stacco + 3 < k - 1 || z.stacco > k + 1) continue;
            o.testo += " " + std::to_string(static_cast<int>(z.vuoto + 0.5)) + " metri";
            vmin = a.finestre[w].first; vmax = std::min(a.finestre[w].second, 85.0);
          }
          break;
        }
        case Tipo::giro_della_morte: vmin = a.minima[i]; for (size_t q = i; q < i + (k - i) / 3; ++q) vmin = std::max(vmin, a.minima[q]); vmax = a.massima[i + (k - i) / 6]; o.testo = "GIRO DELLA MORTE"; break;
        case Tipo::avvitamento: {                  // quanto serve all'imbocco per arrivare in cima con la velocità che tiene attaccati, motore compreso
          size_t cima = i;
          for (size_t q = i; q < k; ++q) if (p.via[q].c.y > p.via[cima].c.y) cima = q;
          const double v2 = a.minima[cima] * a.minima[cima] + 2 * GRAVITA * (p.via[cima].c.y - p.via[i].c.y) - 2 * a.spinta * static_cast<double>(cima - i) * PASSO_VIA;
          vmin = std::sqrt(std::max(0.0, v2)); o.testo = "AVVITAMENTO"; break;
        }
        default: o.testo = nome(t); break;
      }
      o.minima = vmin * 3.6;
      o.massima = vmax > 88 ? 0 : vmax * 3.6;
      note.push_back(o);
    }
    i = k;
  }
  return note;
}

}  // namespace nucleo

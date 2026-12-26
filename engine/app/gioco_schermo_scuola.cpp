#include "gioco_schermo_scuola.hpp"

#include <algorithm>
#include <cmath>

#include "cornici.hpp"
#include "gioco_schermo_campionato.hpp"
#include "grafica/regia.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;
using comandi::Fonte;

namespace {
constexpr int CX = 24, CY = 66, CW = 186, CA = 58;            // i capitoli
constexpr int LX = 220, LW = 236, LA = 37, RIGHE = 11;        // le lezioni
constexpr int DX = 466, DW = 470, ALTA = 414;                 // quella scelta
bool sopra(const Puntatore& m, int x, int y, int w, int h) { return m.x >= x && m.x < x + w && m.y >= y && m.y < y + h; }
}  // namespace

void disegna_medaglia(Tela& t, int x, int y, int m, int r) {   // un disco col suo nastro; vuoto se non c'è
  if (m < 0) { t.disco(x, y, r, tinta(GRIGIO, 2)); t.anello(x, y, r - 1, r, tinta(GRIGIO, 6)); return; }
  if (r > 6) { const auto n = [&](int q) { return tinta(m == 3 ? VETRO : ROSSO, q); }; t.poligono({{x - r * 0.75, y - r * 1.55}, {x - r * 0.05, y - r * 1.55}, {x + r * 0.35, y - r * 0.6}, {x - r * 0.35, y - r * 0.6}}, n(7)); t.poligono({{x + r * 0.05, y - r * 1.55}, {x + r * 0.75, y - r * 1.55}, {x + r * 0.35, y - r * 0.6}, {x - r * 0.35, y - r * 0.6}}, n(10)); }
  const std::uint8_t c = tinta_medaglia(m);
  t.disco(x, y, r + 1, tinta(GRIGIO, 0)); t.disco(x, y, r, static_cast<std::uint8_t>(c - 3)); t.disco(x - r * 0.12, y - r * 0.12, r * 0.86, c);
  if (r > 6) { t.anello(x, y, r * 0.55, r * 0.68, static_cast<std::uint8_t>(c - 4)); t.disco(x - r * 0.35, y - r * 0.4, r * 0.16, tinta(GRIGIO, 15)); }
}

size_t SchermoScuola::primo(const std::string& c) const { const auto& l = m_.scuola->lezioni(); for (size_t i = 0; i < l.size(); ++i) if (l[i].capitolo == c) return i; return 0; }
void SchermoScuola::stelle(int& prese, int& tutte, const std::string& c) const {
  prese = tutte = 0;
  for (const auto& l : m_.scuola->lezioni()) if (c.empty() ? l.origine.empty() : l.capitolo == c) { prese += m_.voto(l).medaglia + 1; tutte += 4; }
}
void SchermoScuola::apri(const std::string& k) {
  if (const int i = m_.scuola->trova(k); i >= 0) scelta_ = static_cast<size_t>(i);
  if (scelta_ >= m_.scuola->lezioni().size()) scelta_ = 0;
}

SchermoScuola::Esito SchermoScuola::passo(const Tasti& t, double dt) {
  tempo_ += dt; detto_t_ = std::max(0.0, detto_t_ - dt);
  const auto& l = m_.scuola->lezioni();
  const auto& c = m_.scuola->capitoli();
  if (t.indietro) return Esito::esci;
  if (l.empty()) return Esito::resta;
  const size_t n = l.size();
  if (t.su) scelta_ = (scelta_ + n - 1) % n;
  if (t.giu) scelta_ = (scelta_ + 1) % n;
  if (t.sinistra || t.destra) {
    size_t q = 0;
    for (size_t i = 0; i < c.size(); ++i) if (c[i].chiave == l[scelta_].capitolo) q = i;
    for (size_t k = 0; k < c.size(); ++k) {        // un capitolo senza lezioni si salta
      q = (q + (t.destra ? 1 : c.size() - 1)) % c.size();
      const size_t p = primo(c[q].chiave);
      if (l[p].capitolo == c[q].chiave) { scelta_ = p; break; }
    }
  }
  bool corri = t.conferma;
  if (t.mouse.premuto) {
    for (size_t i = 0; i < c.size(); ++i) if (sopra(t.mouse, CX, CY + static_cast<int>(i) * CA, CW, CA)) scelta_ = primo(c[i].chiave);
    const size_t p = primo(l[scelta_].capitolo);
    size_t quante = 0; for (const auto& q : l) quante += q.capitolo == l[scelta_].capitolo;
    const int da = std::clamp(static_cast<int>(scelta_ - p) - RIGHE / 2, 0, std::max(0, static_cast<int>(quante) - RIGHE));
    for (int i = 0; i < RIGHE && static_cast<size_t>(da + i) < quante; ++i) if (sopra(t.mouse, LX, CY + i * LA, LW, LA)) { const size_t q = p + static_cast<size_t>(da + i); corri |= q == scelta_; scelta_ = q; }
  }
  if (t.mouse.rotella) scelta_ = (scelta_ + (t.mouse.rotella > 0 ? n - 1 : 1)) % n;
  const bool guarda = t.battuto("M") || t.colpo(Fonte::nord);
  if (corri || guarda) {
    if (const std::string d = m_.difetto(l[scelta_]); !d.empty()) { di(d); return Esito::resta; }
    return guarda ? Esito::guarda : Esito::corri;
  }
  return Esito::resta;
}

void SchermoScuola::disegna(Tela& t, const Scritte& sc) {
  t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.6, 0.8);
  f_.titolo.disegna(t, 32, 20, "LA SCUOLA", ORO, Allinea::sinistra, NERO);
  int prese, tutte;
  stelle(prese, tutte);
  const auto& p = patenti();
  const size_t grado = patente(prese, tutte);
  f_.grande.disegna(t, LARGO - 24, 14, p[grado].nome, BIANCO, Allinea::destra, NERO);
  t.rettangolo(LARGO - 264, 38, 240, 9, NERO);
  if (tutte) { for (int i = 0; i < 238 * prese / tutte; ++i) t.rettangolo(LARGO - 263 + i, 39, 1, 7, tinta(ARANCIO, 6 + i * 7 / 238)); for (size_t i = 1; i < p.size(); ++i) t.rettangolo(LARGO - 263 + static_cast<int>(237 * p[i].quota), 38, 1, 9, tinta(GRIGIO, i <= grado ? 15 : 7)); }
  f_.piccolo.disegna(t, LARGO - 272, 39, std::to_string(prese) + " stelle su " + std::to_string(tutte), CHIARO, Allinea::destra, NERO);
  const auto& l = m_.scuola->lezioni();
  const auto& cap = m_.scuola->capitoli();
  if (l.empty()) { f_.grande.disegna(t, LARGO / 2, 240, "non c'è nessuna lezione", CHIARO, Allinea::centro); return; }
  const Lezione& q = l[scelta_];

  // i capitoli
  lastra(t, CX, CY - 4, CW, static_cast<int>(cap.size()) * CA + 8);
  for (size_t i = 0; i < cap.size(); ++i) {
    const int y = CY + static_cast<int>(i) * CA;
    const bool mio = cap[i].chiave == q.capitolo;
    if (y + CA > 500) break;
    if (mio) t.rettangolo(CX + 6, y, CW - 10, CA - 2, tinta(ARANCIO, 5));
    f_.medio.disegna(t, CX + 14, y + 8, cap[i].titolo, mio ? BIANCO : cap[i].origine.empty() ? CHIARO : tinta(ARANCIO, 12), Allinea::sinistra, NERO);
    int s, su; stelle(s, su, cap[i].chiave);
    int k = 0;
    for (const auto& x : l) if (x.capitolo == cap[i].chiave && k < 14) { disegna_medaglia(t, CX + 19 + k * 11, y + 34, m_.voto(x).medaglia, 4); ++k; }
    f_.piccolo.disegna(t, CX + CW - 10, y + 44, std::to_string(s) + "/" + std::to_string(su), mio ? BIANCO : SPENTO, Allinea::destra);
  }

  // le lezioni del capitolo
  const size_t primo_ = primo(q.capitolo);
  int quante = 0; for (const auto& x : l) quante += x.capitolo == q.capitolo;
  const int qui = static_cast<int>(scelta_ - primo_), da = std::clamp(qui - RIGHE / 2, 0, std::max(0, quante - RIGHE));
  lastra(t, LX, CY - 4, LW, ALTA);
  for (int i = 0; i < RIGHE && da + i < quante; ++i) {
    const Lezione& x = l[primo_ + static_cast<size_t>(da + i)];
    const auto v = m_.voto(x);
    const int y = CY + i * LA;
    const bool scelta = da + i == qui;
    if (scelta) t.rettangolo(LX + 6, y, LW - 10, LA - 2, tinta(ARANCIO, 5));
    disegna_medaglia(t, LX + 22, y + 21, v.medaglia, 8);
    f_.medio.disegna(t, LX + 40, y + 5, x.titolo, scelta ? BIANCO : x.origine.empty() ? CHIARO : tinta(ARANCIO, 12), Allinea::sinistra, NERO);
    std::string breve = x.auto_;
    for (const auto& a : *m_.garage) if (a.id == x.auto_) breve = a.breve;
    f_.piccolo.disegna(t, LX + 40, y + 21, breve, scelta ? CHIARO : SPENTO);
    if (v.misura > 0) f_.piccolo.disegna(t, LX + LW - 10, y + 21, x.numero(v.misura), scelta ? BIANCO : CHIARO, Allinea::destra);
  }
  if (da > 0) t.poligono({{LX + LW / 2 - 5.0, CY - 6.0}, {LX + LW / 2 + 5.0, CY - 6.0}, {LX + LW / 2 + 0.0, CY - 11.0}}, ORO);
  if (da + RIGHE < quante) t.poligono({{LX + LW / 2 - 5.0, CY + ALTA - 3.0}, {LX + LW / 2 + 5.0, CY + ALTA - 3.0}, {LX + LW / 2 + 0.0, CY + ALTA + 2.0}}, ORO);

  // quella scelta
  lastra(t, DX, CY - 4, DW, ALTA);
  const int x0 = DX + 14, x1 = DX + DW - 12;
  size_t mia = m_.garage->size();
  for (size_t i = 0; i < m_.garage->size(); ++i) if ((*m_.garage)[i].id == q.auto_) mia = i;
  if (mia < m_.garage->size()) m_.mostra(t, mia, x0, CY + 4, 296, 118);
  t.cornice(x0 - 1, CY + 3, 298, 120, tinta(GRIGIO, 5));
  const std::string guaio = m_.difetto(q);
  if (guaio.empty()) disegna_pianta(t, m_.pianta(q.pista), x1 - 132, CY + 4, 118, tempo_);
  int y = CY + 130;
  f_.grande.disegna(t, x0, y, q.titolo, ORO, Allinea::sinistra, NERO);
  std::string dove;
  if (!q.meteo.solito()) dove = (q.meteo.che == Meteo::Che::sereno ? std::string() : std::string(nome(q.meteo.che))) + (q.meteo.che != Meteo::Che::sereno && q.meteo.ora != Meteo::Ora::solita ? ", " : "") + (q.meteo.ora == Meteo::Ora::solita ? "" : nome(q.meteo.ora));
  for (const auto& r : *m_.piloti) if (r.id == q.rivale) dove += (dove.empty() ? "contro " : ", contro ") + r.nome;
  if (!dove.empty()) f_.piccolo.disegna(t, x1, y + 6, dove, tinta(VETRO, 13), Allinea::destra);
  y = a_capo(t, f_.medio, x0, y + 26, q.testo, x1 - x0, CHIARO, 16) + 5;
  for (const auto& c : q.consigli) { t.disco(x0 + 3, y + 5, 2, ORO); y = a_capo(t, f_.piccolo, x0 + 12, y, c, x1 - x0 - 12, tinta(GRIGIO, 10), 13) + 2; }
  std::string spenti;
  for (const auto& [si, n] : {std::pair{q.senza_cambio, "cambio automatico"}, {q.senza_abs, "antibloccaggio"}, {q.senza_trazione, "controllo della trazione"}, {q.senza_sterzo, "sterzo assistito"}}) if (si) spenti += (spenti.empty() ? "" : ", ") + Testi::di(n);

  // che cosa serve, e le quattro medaglie
  const int m0 = CY + ALTA - 74;
  int s0 = m0 - 8 - 15 * static_cast<int>(q.serve.size() + !spenti.empty());
  t.rettangolo(x0, s0 - 5, x1 - x0, 1, tinta(GRIGIO, 5));
  if (!spenti.empty()) { f_.piccolo.disegna(t, x0, s0, Testi::di("Senza:") + " " + spenti, tinta(ROSSO, 12)); s0 += 15; }
  for (const auto& r : q.serve) { t.cornice(x0, s0 + 1, 8, 8, tinta(GRIGIO, 8)); f_.piccolo.disegna(t, x0 + 14, s0, r.testo, BIANCO); s0 += 15; }
  const auto v = m_.voto(q);
  t.rettangolo(x0, m0 - 4, x1 - x0, 1, tinta(GRIGIO, 5));
  f_.piccolo.disegna(t, x0, m0 + 2, q.dice, CHIARO);
  if (v.misura > 0) f_.piccolo.disegna(t, x1, m0 + 2, Testi::di("il tuo migliore:") + " " + q.numero(v.misura), tinta(VERDE, 12), Allinea::destra);
  for (int i = 0; i < 4; ++i) {
    const int mx = x0 + i * 112;
    disegna_medaglia(t, mx + 12, m0 + 42, v.medaglia >= i ? i : -1, 11);
    f_.piccolo.disegna(t, mx + 30, m0 + 28, nome_medaglia(i), tinta_medaglia(i), Allinea::sinistra, NERO);
    f_.medio.disegna(t, mx + 30, m0 + 41, q.numero(q.gradi[static_cast<size_t>(i)]), v.medaglia >= i ? BIANCO : CHIARO, Allinea::sinistra, NERO);
  }
  for (const auto& c : cap) if (c.chiave == q.capitolo) f_.piccolo.disegna(t, LARGO / 2, 494, c.motto, tinta(GRIGIO, 10), Allinea::centro);
  f_.piccolo.disegna(t, LARGO / 2, 516, Testi::di(sc.conferma) + ": " + Testi::di("tocca a te") + "     " + (sc.pad ? sc.rivedi : "M") + ": " + Testi::di("guarda il maestro") + "     " + Testi::di(sc.frecce) + ": " + Testi::di("scegli") + "     " + sc.indietro + ": " + Testi::di("menu"), CHIARO, Allinea::centro);
  const std::string& d = !guaio.empty() ? guaio : detto_;
  if (!guaio.empty() || (detto_t_ > 0 && !detto_.empty())) { const int w = f_.medio.misura(d) + 32; lastra(t, LARGO / 2 - w / 2, 484, w, 26); f_.medio.disegna(t, LARGO / 2, 492, d, ORO, Allinea::centro, NERO); }
}

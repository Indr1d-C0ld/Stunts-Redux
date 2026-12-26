// Lo spettacolo sullo schermo: a sinistra, sotto il cronometro e la radio, dove non copre la strada.
#include <algorithm>
#include <cmath>

#include "grafica/regia.hpp"

using namespace nucleo;

namespace grafica {
namespace {
void vetro(Tela& t, int x, int y, int w, int h) {      // un riquadro che scurisce ciò che ha dietro
  for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i) {
    if ((j == y || j == y + h - 1) && (i == x || i == x + w - 1)) continue;
    auto& c = t.riga(j)[i];
    c = j == y ? tinta(GRIGIO, 6) : tono(GRIGIO, 0.9f + static_cast<float>(c & 15) * 0.13f, i, j);
  }
}
}  // namespace

std::string punti_testo(double p) {
  std::string s = std::to_string(std::llround(p));
  for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<size_t>(i), ".");
  return s;
}
std::uint8_t tinta_medaglia(int m) { return m < 0 ? tinta(GRIGIO, 5) : m == 0 ? tinta(ARANCIO, 9) : m == 1 ? tinta(GRIGIO, 13) : m == 2 ? tinta(ARANCIO, 13) : tinta(VETRO, 14); }
const char* nome_medaglia(int m) { return m < 0 ? "nessuna medaglia" : m == 0 ? "bronzo" : m == 1 ? "argento" : m == 2 ? "oro" : "platino"; }

void Regia::spettacolo(Tela& t) const {
  if (!giuria || replay || segue_lui || gara_->fase == Fase::arrivo) return;
  const Giuria& g = *giuria;
  const std::uint8_t bianco = tinta(GRIGIO, 15), nero = tinta(GRIGIO, 0), grigio = tinta(GRIGIO, 10);
  constexpr int X = 12, W = 176;
  const int y = lezione.attiva ? 196 + lezione_alta() : 190;      // la radio finisce a 184, e sotto c'è la lezione
  const double da = g.ora() - g.finita();
  const int m = medaglia(soglie, g.totale());
  const auto somma = [&](int yy) {                 // i punti incassati e la medaglia a cui bastano
    f_->piccolo.disegna(t, X + 12, yy, "spettacolo", grigio, Allinea::sinistra, nero);
    f_->medio.disegna(t, X + W - 22, yy - 2, punti_testo(g.totale()), bianco, Allinea::destra, nero);
    t.disco(X + W - 12, yy + 3, 5, nero); t.disco(X + W - 12, yy + 3, 4, tinta_medaglia(m));
  };
  if (g.aperta() > 0) {                            // la serie aperta
    const auto& u = g.ultimo();
    vetro(t, X, y, W, 74);
    const bool nuova = g.ora() - u.quando < 0.18;
    f_->medio.disegna(t, X + 12, y + 7, g.nome(u), nuova ? bianco : tinta(ARANCIO, u.firma ? 13 : 12), Allinea::sinistra, nero);
    const auto& v = g.listino().voci[static_cast<size_t>(u.f)];
    std::string misura;
    if (!v.unita.empty()) { misura = u.misura < 10 ? std::to_string(static_cast<int>(u.misura)) + "," + std::to_string(static_cast<int>(u.misura * 10) % 10) : std::to_string(static_cast<int>(u.misura + 0.5)); misura += " " + v.unita; }
    f_->piccolo.disegna(t, X + 12, y + 23, misura, grigio);
    if (u.pulito) f_->piccolo.disegna(t, X + 92, y + 23, "pulito", tinta(VERDE, 12), Allinea::centro);
    f_->piccolo.disegna(t, X + W - 10, y + 23, "+" + punti_testo(u.punti), bianco, Allinea::destra);
    f_->grande.disegna(t, X + 12, y + 36, punti_testo(g.aperta()), bianco, Allinea::sinistra, nero);
    if (g.volte() > 1.01) { const int d = static_cast<int>(std::lround(g.volte() * 10)); f_->grande.disegna(t, X + W - 10, y + 36, "×" + std::to_string(d / 10) + (d % 10 ? "," + std::to_string(d % 10) : ""), tinta(ARANCIO, 13), Allinea::destra, nero); }
    const int pieno = static_cast<int>((W - 22) * satura(g.resta()));      // quanto manca prima che si incassi
    t.rettangolo(X + 11, y + 54, W - 22, 2, tinta(GRIGIO, 2)); t.rettangolo(X + 11, y + 54, pieno, 2, tinta(g.resta() < 0.3 ? ROSSO : VERDE, 12));
    somma(y + 61);
    return;
  }
  if (g.figure() == 0) return;                     // finché non succede niente non c'è niente da dire
  const bool detto = g.come() != Giuria::Fine::niente && da < 2.6;
  vetro(t, X, y, W, detto ? 38 : 21);
  somma(y + (detto ? 25 : 7));
  if (!detto) return;
  if (g.come() == Giuria::Fine::persa) { f_->medio.disegna(t, X + 12, y + 7, "serie persa", tinta(ROSSO, 12), Allinea::sinistra, nero); f_->medio.disegna(t, X + W - 10, y + 7, "−" + punti_testo(g.valeva()), tinta(ROSSO, 12), Allinea::destra, nero); }
  else { const bool b = g.come() == Giuria::Fine::botta; f_->medio.disegna(t, X + 12, y + 7, b ? "serie spezzata" : "serie incassata", tinta(b ? ARANCIO : VERDE, 12), Allinea::sinistra, nero); f_->medio.disegna(t, X + W - 10, y + 7, "+" + punti_testo(g.valeva()), tinta(b ? ARANCIO : VERDE, 12), Allinea::destra, nero); }
}

void Regia::giudizio(Tela& t) const {
  if (!giuria || replay || gara_->fase != Fase::arrivo || lezione.attiva) return;
  const Giuria& g = *giuria;
  const std::uint8_t bianco = tinta(GRIGIO, 15), nero = tinta(GRIGIO, 0), grigio = tinta(GRIGIO, 11);
  const int cx = LARGO / 2, w = duello_ ? 540 : 420, x = cx - w / 2, y = duello_ ? 368 : 334, m = medaglia(soglie, g.totale());
  vetro(t, x, y, w, 46);
  t.disco(x + 26, y + 22, 13, nero); t.disco(x + 26, y + 22, 11, tinta_medaglia(m)); t.anello(x + 26, y + 22, 7, 8, nero);
  f_->medio.disegna(t, x + 50, y + 9, "SPETTACOLO", tinta(ARANCIO, 12), Allinea::sinistra, nero);
  f_->grande.disegna(t, x + 150, y + 6, punti_testo(g.totale()), bianco, Allinea::sinistra, nero);
  f_->medio.disegna(t, x + w - 14, y + 9, spettacolo_primato ? "primato di spettacolo" : spettacolo_migliore > 0 ? "migliore " + punti_testo(spettacolo_migliore) : "", tinta(spettacolo_primato ? VERDE : GRIGIO, 12), Allinea::destra, nero);
  const std::string poi = m < 3 ? std::string(nome_medaglia(m + 1)) + " a " + punti_testo(soglie[static_cast<size_t>(m + 1)]) : "";
  f_->piccolo.disegna(t, x + 50, y + 29, nome_medaglia(m), m < 0 ? grigio : tinta_medaglia(m), Allinea::sinistra, nero);
  if (g.migliore() > 0) f_->piccolo.disegna(t, x + 150, y + 29, "serie migliore " + punti_testo(g.migliore()), grigio);
  f_->piccolo.disegna(t, x + w - 14, y + 29, poi, grigio, Allinea::destra);
}

}  // namespace grafica

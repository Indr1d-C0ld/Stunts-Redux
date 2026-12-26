// La lezione sullo schermo: mentre si guida un riquadro a sinistra con la misura e ciò che serve, all'arrivo il voto.
#include <algorithm>
#include <cmath>

#include "grafica/regia.hpp"
#include "grafica/testi.hpp"

using namespace nucleo;

namespace grafica {
namespace {
void vetro(Tela& t, int x, int y, int w, int h, float quanto = 0.13f) {
  for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i) {
    if ((j == y || j == y + h - 1) && (i == x || i == x + w - 1)) continue;
    auto& c = t.riga(j)[i];
    c = j == y ? tinta(GRIGIO, 6) : tono(GRIGIO, 0.9f + static_cast<float>(c & 15) * quanto, i, j);
  }
}
void spunta_(Tela& t, int x, int y, int come) {      // 0 da fare, 1 fatto, 2 perso
  if (come == 0) { t.cornice(x, y, 9, 9, tinta(GRIGIO, 9)); return; }
  const std::uint8_t c = tinta(come == 1 ? VERDE : ROSSO, 12);
  if (come == 1) { for (int k = 0; k < 3; ++k) t.rettangolo(x + k, y + 4 + k, 2, 2, c); for (int k = 0; k < 6; ++k) t.rettangolo(x + 3 + k, y + 6 - k, 2, 2, c); }
  else for (int k = 0; k < 8; ++k) { t.rettangolo(x + k, y + k, 2, 2, c); t.rettangolo(x + 7 - k, y + k, 2, 2, c); }
}
}  // namespace

int Regia::lezione_alta() const { return 48 + 13 * static_cast<int>(lezione.serve.size()); }

void Regia::in_lezione(Tela& t, int y) const {
  const auto& l = lezione;
  const std::uint8_t bianco = tinta(GRIGIO, 15), nero = tinta(GRIGIO, 0), grigio = tinta(GRIGIO, 10);
  constexpr int X = 12, W = 216;
  vetro(t, X, y, W, lezione_alta());
  f_->piccolo.disegna(t, X + 10, y + 5, l.ripresa ? "allenamento: qui non si danno voti" : l.titolo, tinta(ARANCIO, 12), Allinea::sinistra, nero);
  f_->piccolo.disegna(t, X + 10, y + 20, l.dice, grigio);
  f_->medio.disegna(t, X + W - 10, y + 17, l.misura, bianco, Allinea::destra, nero);
  if (l.prossima >= 0) {                           // "oro a 38 m", "oro fino a 1:02.00"
    t.disco(X + 14, y + 37, 4, tinta_medaglia(l.prossima));
    f_->piccolo.disegna(t, X + 24, y + 33, nome_medaglia(l.prossima), tinta_medaglia(l.prossima));
    f_->piccolo.disegna(t, X + W - 10, y + 33, l.gradi[static_cast<size_t>(l.prossima)], tinta_medaglia(l.prossima), Allinea::destra);
  } else f_->piccolo.disegna(t, X + 10, y + 33, l.medaglia >= 3 ? "platino: adesso portala a casa" : "la medaglia non si prende più", l.medaglia >= 3 ? tinta_medaglia(3) : grigio);
  int q = y + 47;
  for (const auto& [che, come] : l.serve) { spunta_(t, X + 10, q, come); f_->piccolo.disegna(t, X + 24, q, che, come == 2 ? tinta(ROSSO, 12) : come == 1 ? tinta(VERDE, 12) : bianco); q += 13; }
}

void Regia::voto(Tela& t) const {
  const auto& l = lezione;
  const std::uint8_t bianco = tinta(GRIGIO, 15), nero = tinta(GRIGIO, 0), grigio = tinta(GRIGIO, 11);
  const int cx = LARGO / 2, h = 252 + 15 * static_cast<int>(l.serve.size()), x = cx - 230, y = 104;
  vetro(t, x, y, 460, h, 0.10f);
  f_->medio.disegna(t, cx, y + 10, l.titolo, tinta(ARANCIO, 12), Allinea::centro, nero);
  if (!l.finita) { f_->grande.disegna(t, cx, y + h / 2 - 10, l.ripresa ? "allenamento finito" : "si aspetta l'altro", bianco, Allinea::centro, nero); return; }
  // la medaglia grande, che gira appena arriva
  const int m = l.medaglia;
  const double r = 34, giro = std::fabs(std::cos(std::max(0.0, 1.0 - dal_voto_) * 9));
  const int my = y + 78;
  if (m >= 0) {
    const std::uint8_t c = tinta_medaglia(m);
    const Rampa nastro = m == 3 ? VETRO : ROSSO;
    t.poligono({{cx - 26.0, my - 52.0}, {cx - 4.0, my - 52.0}, {cx + 12.0, my - 20.0}, {cx - 12.0, my - 20.0}}, tinta(nastro, 7));
    t.poligono({{cx + 4.0, my - 52.0}, {cx + 26.0, my - 52.0}, {cx + 12.0, my - 20.0}, {cx - 12.0, my - 20.0}}, tinta(nastro, 10));
    for (int j = -36; j <= 36; ++j) for (int i = -36; i <= 36; ++i) {
      const double a = i / std::max(0.08, giro), d = std::sqrt(a * a + j * j);
      if (d > r + 1.5) continue;
      double luce = -2.2 * (a + j) / r - (d > r * 0.80 ? (a + j > 0 ? 1.5 : -1.2) : 0) - (std::fabs(d - r * 0.80) < 1.2 ? 3 : 0);
      const double v = std::atan2(j, a) + PI / 2, punta = std::fabs(std::fmod(v + 4 * PI, 2 * PI / 5) - PI / 5) / (PI / 5);      // una stella a cinque punte in rilievo
      if (d < r * (0.26 + 0.40 * punta)) luce += 2.4 - 1.6 * (1 - punta);
      t.pixel(cx + i, my + j, d > r ? nero : tono(static_cast<Rampa>(c >> 4), static_cast<float>(std::clamp((c & 15) - 1.5 + luce, 1.0, 15.0)), cx + i, my + j));
    }
  } else { t.anello(cx, my, 30, 33, tinta(GRIGIO, 6)); spunta_(t, cx - 4, my - 4, 2); }
  f_->titolo.disegna(t, cx, my + 42, m >= 0 ? nome_medaglia(m) : l.passata ? "superata, senza medaglia" : "non ancora", m >= 0 ? tinta_medaglia(m) : grigio, Allinea::centro, nero);
  int q = my + 74;
  f_->medio.disegna(t, x + 24, q, l.dice, grigio);
  f_->grande.disegna(t, x + 436, q - 4, l.misura, bianco, Allinea::destra, nero);
  q += 20;
  for (const auto& [che, come] : l.serve) { spunta_(t, x + 24, q + 1, come); f_->piccolo.disegna(t, x + 40, q + 1, che, come == 2 ? tinta(ROSSO, 12) : tinta(VERDE, 12)); q += 15; }
  q += 6;
  for (int i = 0; i < 4; ++i) {
    const int mx = x + 24 + i * 108;
    t.disco(mx + 6, q + 11, 7, nero); t.disco(mx + 6, q + 11, 6, m >= i ? tinta_medaglia(i) : tinta(GRIGIO, 3));
    f_->piccolo.disegna(t, mx + 20, q, nome_medaglia(i), tinta_medaglia(i));
    f_->piccolo.disegna(t, mx + 20, q + 12, l.gradi[static_cast<size_t>(i)], m >= i ? bianco : grigio);
  }
  q += 30;
  std::string nota;
  std::uint8_t col = grigio;
  if (l.maestro) nota = "così la fa il maestro";
  else if (l.lenta) { nota = "al rallentatore si impara, ma il voto si prende a velocità piena"; col = tinta(ARANCIO, 12); }
  else if (l.primato) { nota = m > l.aveva ? "medaglia nuova" : "la tua migliore"; col = tinta(VERDE, 12); }
  else if (!l.migliore.empty()) nota = Testi::di("il tuo migliore:") + " " + l.migliore;
  f_->medio.disegna(t, cx, q, nota, col, Allinea::centro);
  f_->medio.disegna(t, cx, y + h - 20, Testi::di(scritte.conferma) + ": " + Testi::di(l.maestro ? "tocca a te" : "ancora") + "     " + (l.dopo ? Testi::di("destra") + ": " + Testi::di("la prossima") + "     " : "") + (rivedibile ? scritte.rivedi + ": " + Testi::di("rivedi") + "     " : "") + scritte.indietro + ": " + Testi::di("scuola"), grigio, Allinea::centro);
}

}  // namespace grafica

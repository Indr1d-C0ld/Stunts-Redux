// La telemetria del telaio, dal vivo: quanto lavora ogni ruota, come si piega l'auto, che cosa sentono le mani. Si guida con lei accesa.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "grafica/regia.hpp"

namespace grafica {

using namespace nucleo;

namespace {
constexpr size_t RICORDI = 360;                    // sei secondi
std::string cifre(double v, int n, bool segno = false) {
  char b[32];
  std::snprintf(b, sizeof b, segno ? "%+.*f" : "%.*f", n, std::fabs(v) < 0.5 * std::pow(10.0, -n) ? 0.0 : v);
  std::string s = b;
  for (auto& c : s) if (c == '.') c = ',';
  return s;
}
// blu fredda, verde pronta, arancio calda, rossa cotta
std::uint8_t calore(double t, double pronta, double cotta) {
  if (t < pronta * 0.75) return tinta(BLU, 11);
  if (t < pronta + (cotta - pronta) * 0.45) return tinta(VERDE, 10);
  return t < cotta ? tinta(ARANCIO, 11) : tinta(ROSSO, 10);
}
}  // namespace

void Regia::ricorda(double dt) {
  da_memoria_ += dt;
  if (da_memoria_ < 1.0 / 62) return;
  da_memoria_ = 0;
  const Veicolo& v = chi().auto_;
  Istante i{};
  for (size_t k = 0; k < 4; ++k) {
    i.corsa[k] = static_cast<float>(v.ruote[k].corsa / std::max(0.02, v.corsa_piena(static_cast<int>(k))));
    i.carico[k] = static_cast<float>(v.ruote[k].carico / std::max(1.0, v.carico_fermo(static_cast<int>(k))));
  }
  const Vec3 g = v.g_auto();
  i.lato = static_cast<float>(g.x); i.lungo = static_cast<float>(g.z);
  memoria_.push_back(i);
  if (memoria_.size() > RICORDI) memoria_.pop_front();
}

void Regia::scheda_telaio(Tela& t) const {
  const Veicolo& v = chi().auto_;
  const Scheda& s = v.scheda();
  constexpr int X = 12, Y = 52, W = 316, H = 414, CX = X + W / 2;
  const std::uint8_t bianco = tinta(GRIGIO, 15), chiaro = tinta(GRIGIO, 12), grigio = tinta(GRIGIO, 9), nero = tinta(GRIGIO, 0), oro = tinta(ARANCIO, 12), filo = tinta(GRIGIO, 5);
  for (int j = Y; j < Y + H; ++j) for (int i = X; i < X + W; ++i) { auto& c = t.riga(j)[i]; c = tono(GRIGIO, 0.5f + static_cast<float>(c & 15) * 0.12f, i, j); }
  t.cornice(X, Y, W, H, tinta(GRIGIO, 6));
  f_->medio.disegna(t, X + 10, Y + 8, "TELAIO", oro, Allinea::sinistra, nero);
  f_->piccolo.disegna(t, X + W - 10, Y + 10, assetto.empty() ? s.nome : s.breve + ": " + assetto, chiaro, Allinea::destra, nero);

  // l'auto dall'alto: le ruote girate come sono davvero, grandi quanto il peso che portano, con la spinta della gomma
  const double k = 132 / s.dim.lunghezza, muso = Y + 34, asse[2] = {muso + s.rob.muso * k, muso + (s.rob.muso + s.dim.passo) * k};
  const auto& bordo = la_sua().contorno();
  for (size_t i = 0; i + 1 < bordo.size(); ++i)
    for (const int l : {-1, 1}) t.linea(CX + l * bordo[i].second * k, muso + bordo[i].first * k, CX + l * bordo[i + 1].second * k, muso + bordo[i + 1].first * k, filo);
  for (int i = 0; i < 4; ++i) {
    const auto n = static_cast<size_t>(i);
    const Ruota& r = v.ruote[n];
    const int l = i % 2 ? 1 : -1, a = i / 2;
    const double cx = CX + l * (a ? s.dim.carreggiata_post : s.dim.carreggiata_ant) / 2 * k, cy = asse[a], pieno = v.carico_fermo(i), peso = r.carico / pieno;
    const double gira = r.punta, ca = std::cos(gira), sa = std::sin(gira), mezza = (a ? s.gom.raggio_post : s.gom.raggio_ant) * k;
    const double largo = 2.2 + 2.6 * std::min(2.2, peso);
    const std::uint8_t tinta_gomma = r.contatto ? calore(r.gomma, 70, 125) : tinta(GRIGIO, 4);
    for (double q = -largo / 2; q <= largo / 2; q += 0.5) t.linea(cx + q * ca - mezza * -sa, cy + q * sa - mezza * ca, cx + q * ca + mezza * -sa, cy + q * sa + mezza * ca, tinta_gomma);
    if (r.contatto) t.linea(cx, cy, cx + r.laterale / pieno * 26, cy - r.tiro / pieno * 26, bianco);
    // di lato alla ruota: la corsa, dal tutto esteso al tampone, con la tacca del riposo
    const int bx = CX + l * 62 - (l < 0 ? 7 : 0), by = static_cast<int>(cy) - 25, bh = 50;
    t.rettangolo(bx, by, 7, bh, tinta(GRIGIO, 2));
    const double piena = std::max(0.02, v.corsa_piena(i)), u = limita(r.corsa / piena, 0, 1.12);
    const int sale = static_cast<int>(std::min(1.0, u) * bh);
    t.rettangolo(bx, by + bh - sale, 7, sale, u > 0.97 ? tinta(ROSSO, 10) : u > 0.6 ? tinta(ARANCIO, 11) : tinta(CIELO, 11));
    const int fermo = by + bh - static_cast<int>(v.riposo(i) / piena * bh);
    t.rettangolo(bx - 2, fermo, 11, 1, bianco);
    // e i numeri
    const Allinea al = l < 0 ? Allinea::destra : Allinea::sinistra;
    const int tx = CX + l * 74;
    int ty = by - 8;
    const auto dice = [&](const std::string& q, std::uint8_t c) { f_->piccolo.disegna(t, tx, ty, q, c, al, nero); ty += 13; };
    dice(std::to_string(static_cast<int>(r.carico / GRAVITA + 0.5)) + " kg", bianco);
    dice(cifre((r.corsa - v.riposo(i)) * 1000, 0, true) + " mm", u > 0.97 ? tinta(ROSSO, 12) : chiaro);
    dice(cifre(l * -r.inclina * -180 / PI, 1, true) + "°", chiaro);
    dice(std::to_string(static_cast<int>(r.gomma)) + "° " + cifre(v.bar(i), 2) + " bar", calore(r.gomma, 70, 125));      // calda si gonfia
    dice("freno " + std::to_string(static_cast<int>(r.temperatura_freno)) + " °C", calore(r.temperatura_freno, 220, 650));
  }

  // la scocca sulle sue molle: rollio verso destra e muso in su sono positivi
  const auto& w = v.ruote;
  const double rollio = ((w[1].corsa - w[0].corsa) / s.dim.carreggiata_ant + (w[3].corsa - w[2].corsa) / s.dim.carreggiata_post) / 2 * 180 / PI;
  const double muso_su = ((w[2].corsa - v.riposo(2) + w[3].corsa - v.riposo(3)) - (w[0].corsa - v.riposo(0) + w[1].corsa - v.riposo(1))) / 2 / s.dim.passo * 180 / PI;
  int y = Y + 192;
  t.rettangolo(X + 10, y - 7, W - 20, 1, filo);
  const auto voce = [&](int x, const char* n, const std::string& q) { f_->piccolo.disegna(t, x, y, n, grigio); f_->medio.disegna(t, x, y + 12, q, bianco, Allinea::sinistra, nero); };
  voce(X + 10, "rollio", cifre(rollio, 1, true) + "°");
  voce(X + 66, "beccheggio", cifre(muso_su, 1, true) + "°");
  voce(X + 142, "torsione", cifre(v.torsione * 180 / PI, 2, true) + "°");
  voce(X + 208, "sterzo", cifre((v.cremagliera - v.danni.effetti().storto) * s.rapporto_sterzo * 180 / PI, 0, true) + "°");
  voce(X + 254, "alle mani", cifre(v.fatica(), 1, true) + " Nm");

  // quanto hanno lavorato le molle negli ultimi sei secondi
  y += 38;
  const std::uint8_t di[4] = {tinta(CIELO, 13), tinta(ARANCIO, 13), tinta(VERDE, 12), tinta(ROSSO, 12)};
  static const char* CHI[] = {"ant. sin.", "ant. des.", "post. sin.", "post. des."};
  f_->piccolo.disegna(t, X + 10, y, "molle", grigio);
  for (int i = 0; i < 4; ++i) f_->piccolo.disegna(t, X + 62 + i * 60, y, CHI[i], di[i]);
  y += 14;
  const int gw = W - 20, gh = 62;
  const auto cornice = [&](int x, int yy, int ww, int hh) { t.rettangolo(x, yy, ww, hh, tinta(GRIGIO, 1)); t.cornice(x, yy, ww, hh, filo); };
  cornice(X + 10, y, gw, gh);
  for (size_t q = 0; q < 4; ++q)
    for (size_t i = 1; i < memoria_.size(); ++i) {
      const double x0 = X + 11 + static_cast<double>(RICORDI - memoria_.size() + i - 1) * (gw - 3) / RICORDI, x1 = X + 11 + static_cast<double>(RICORDI - memoria_.size() + i) * (gw - 3) / RICORDI;
      const auto alto = [&](float c) { return y + gh - 2 - limita(static_cast<double>(c), 0, 1.1) / 1.1 * (gh - 4); };
      t.linea(x0, alto(memoria_[i - 1].corsa[q]), x1, alto(memoria_[i].corsa[q]), di[q]);
    }

  // il cerchio delle accelerazioni, con la scia; e la fatica alle mani
  y += gh + 10;
  constexpr int R = 40;
  const int ox = X + 10 + R, oy = y + R;
  const double fondo_scala = std::max(1.0, std::ceil(s.attese.laterale * 2) / 2 + 0.25);
  t.disco(ox, oy, R, tinta(GRIGIO, 1));
  for (int i = 0; i < 72; ++i) for (const double q : {1.0, 0.5}) t.pixel(static_cast<int>(ox + std::cos(i * PI / 36) * R * q), static_cast<int>(oy + std::sin(i * PI / 36) * R * q), filo);
  t.linea(ox - R, oy, ox + R, oy, tinta(GRIGIO, 3)); t.linea(ox, oy - R, ox, oy + R, tinta(GRIGIO, 3));
  const auto punto = [&](const Istante& i) { double a = i.lato / fondo_scala, b = -i.lungo / fondo_scala; const double n = std::hypot(a, b); if (n > 1) { a /= n; b /= n; } return std::pair{ox + a * (R - 2), oy + b * (R - 2)}; };
  for (size_t i = memoria_.size() > 150 ? memoria_.size() - 150 : 0; i < memoria_.size(); ++i) { const auto [a, b] = punto(memoria_[i]); t.pixel(static_cast<int>(a), static_cast<int>(b), tinta(ARANCIO, 6 + static_cast<int>(6 * (i + 150 - std::min<size_t>(150, memoria_.size())) / 150) % 8)); }
  if (!memoria_.empty()) { const auto [a, b] = punto(memoria_.back()); t.disco(a, b, 2.4, bianco); }
  const Vec3 g = v.g_auto();
  const int zx = X + 10 + 2 * R + 14;
  f_->piccolo.disegna(t, zx, y, "di lato", grigio); f_->medio.disegna(t, zx + 62, y - 2, cifre(g.x, 2, true) + " g", bianco, Allinea::sinistra, nero);
  f_->piccolo.disegna(t, zx, y + 16, "in avanti", grigio); f_->medio.disegna(t, zx + 62, y + 14, cifre(g.z, 2, true) + " g", bianco, Allinea::sinistra, nero);
  f_->piccolo.disegna(t, zx, y + 32, "sul sedile", grigio); f_->medio.disegna(t, zx + 62, y + 30, cifre(g.y, 2, true) + " g", bianco, Allinea::sinistra, nero);
  // peso davanti e di fianco: come si sposta
  double tutto = 0, davanti = 0, destra = 0;
  for (size_t i = 0; i < 4; ++i) { tutto += w[i].carico; davanti += i < 2 ? w[i].carico : 0; destra += i % 2 ? w[i].carico : 0; }
  const auto bilancia = [&](int yy, const char* n, double q) {
    f_->piccolo.disegna(t, zx, yy, n, grigio);
    t.rettangolo(zx + 62, yy + 1, 80, 6, tinta(GRIGIO, 3)); t.rettangolo(zx + 62, yy + 1, static_cast<int>(80 * q), 6, tinta(CIELO, 10)); t.rettangolo(zx + 102, yy - 1, 1, 10, bianco);
    f_->piccolo.disegna(t, zx + 188, yy, std::to_string(static_cast<int>(q * 100 + 0.5)) + "%", chiaro, Allinea::destra);
  };
  bilancia(y + 50, "davanti", tutto > 0 ? davanti / tutto : 0.5);
  bilancia(y + 66, "a destra", tutto > 0 ? destra / tutto : 0.5);
  f_->piccolo.disegna(t, X + W - 10, Y + H - 14, scritte.danni + ": chiudi", oro, Allinea::destra, nero);
}

}  // namespace grafica

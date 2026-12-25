#include "grafica/abitacolo.hpp"
#include "grafica/corredo.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>

#include "grafica/squadra.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/trame.hpp"

namespace grafica {

using namespace nucleo;

Caratteri Caratteri::carica(const std::string& d) {
  return {Carattere::carica(d + "/" + FILE[0]), Carattere::carica(d + "/" + FILE[1]), Carattere::carica(d + "/" + FILE[2]), Carattere::carica(d + "/" + FILE[3]), Carattere::carica(d + "/" + FILE[4])};
}
Caratteri Caratteri::carica(const nucleo::Strati& d) {
  const auto c = [&](int i) { return Carattere::carica(d.file(std::string("caratteri/") + FILE[i])); };
  return {c(0), c(1), c(2), c(3), c(4)};
}

void Letture::aggiorna(const Veicolo& v, double dt) {
  const auto& s = v.scheda();
  const auto verso = [dt](double& x, double a, double tau) { x += (a - x) * std::min(1.0, dt / tau); };
  const double carico = v.gas_effettivo * v.giri() / s.mot.limitatore;
  verso(giri, v.giri(), 0.035);
  kmh = std::fabs(v.kmh());
  verso(turbo, v.pressione, 0.05);
  // gli strumenti leggono i sensori veri: chi perde acqua lo vede qui prima di restare a piedi
  const Danni& d = v.danni;
  verso(acqua, d.acqua(), 1.2);
  verso(olio_t, d.olio(), 1.5);
  verso(testa, d.acqua() + 70 + 85 * carico, 20);
  verso(olio_p, v.giri() > 300 ? d.pressione_olio() : 0, 0.25);
  verso(volt, (v.giri() > 1200 ? 13.9 : 12.8) * (0.55 + 0.45 * std::min(1.0, d.salute(Pezzo::impianto) * 1.1)), 0.6);
  benzina = d.benzina() / std::max(1.0, d.robustezza().litri_benzina);
  verso(gas, v.gas_effettivo, 0.05);
  // la mano parte appena si cambia, accompagna il pomo e torna sul volante
  if (v.marcia != marcia) { marcia_prima = marcia; innesto = 0; }
  marcia = v.marcia; marce = static_cast<int>(s.tra.marce.size());
  const double durata = std::max(0.16, s.tra.cambiata);
  innesto = std::min(1.0, innesto + dt / durata);
  mano = std::clamp(mano + (innesto < 1 ? dt / 0.10 : -dt / 0.17), 0.0, 1.0);
  slitta = false;
  for (const auto& r : v.ruote) slitta = slitta || (r.contatto && r.rho > 1.15);
  acceso = v.giri() > 200;
}

namespace {
const std::map<std::string, Rampa> RAMPE = {{"GRIGIO", GRIGIO}, {"CIELO", CIELO}, {"SUOLO", SUOLO}, {"ROCCIA", ROCCIA}, {"ROSSO", ROSSO}, {"ARANCIO", ARANCIO}, {"BLU", BLU}, {"VERDE", VERDE},
                                            {"LEGNO", LEGNO}, {"CEMENTO", CEMENTO}, {"VETRO", VETRO}, {"ROSA", ROSA}, {"VERNICE", VERNICE}};
Rampa rampa_di(const std::string& s) {
  const auto i = RAMPE.find(s);
  if (i == RAMPE.end()) throw std::runtime_error("rampa sconosciuta nel cruscotto: " + s);
  return i->second;
}
struct P { double x, y; };
std::pair<double, double> su_cerchio(double cx, double cy, double r, double gradi) { const double a = gradi * PI / 180; return {cx + std::sin(a) * r, cy - std::cos(a) * r}; }
void lancetta(Tela& t, double cx, double cy, double r, double gradi, std::uint8_t c, std::uint8_t ombra) {
  const double a = gradi * PI / 180, sx = std::sin(a), sy = -std::cos(a), w = r > 60 ? 2.6 : r > 38 ? 1.9 : 1.2;
  const auto ago = [&](double dx, double dy, std::uint8_t col) {
    t.poligono({{cx + dx - sx * r * 0.2 - sy * w, cy + dy - sy * r * 0.2 + sx * w}, {cx + dx + sx * r * 0.80, cy + dy + sy * r * 0.80}, {cx + dx - sx * r * 0.2 + sy * w, cy + dy - sy * r * 0.2 - sx * w}}, col);
    t.linea(cx + dx, cy + dy, cx + dx + sx * r * 0.80, cy + dy + sy * r * 0.80, col);
  };
  ago(2, 2, ombra);
  ago(0, 0, c);
}
}  // namespace

Abitacolo::Abitacolo(const Scheda& s, const std::string& file, const Caratteri& c) : c_(&c), maschera_(static_cast<size_t>(LARGO) * ALTO, 0), limitatore_(s.mot.limitatore) {
  fianco_.larghezza = s.dim.larghezza;
  std::ifstream f(file);
  if (!f) throw std::runtime_error("cruscotto mancante: " + file);
  constexpr std::uint8_t CHIAVE = 0xE0;            // un colore che nella plancia non si usa: segna il trasparente
  fisso_.pulisci(CHIAVE);
  Tela& t = fisso_;
  Plancia banco(fisso_, CHIAVE);
  double curve = 0;
  std::string ghiera = "nera";
  const auto pannello = [&](Rampa r, double l0, double l1, double grana, const std::vector<std::pair<double, double>>& p) {
    double y0 = 1e9, y1 = -1e9, x0 = 1e9, x1 = -1e9;
    for (const auto& q : p) { y0 = std::min(y0, q.second); y1 = std::max(y1, q.second); x0 = std::min(x0, q.first); x1 = std::max(x1, q.first); }
    static Tela stampo;
    stampo.pulisci(0);
    stampo.poligono(p, 1);
    for (int y = std::max(0, static_cast<int>(y0)); y < std::min(ALTO, static_cast<int>(y1) + 1); ++y)
      for (int x = std::max(0, static_cast<int>(x0)); x < std::min(LARGO, static_cast<int>(x1) + 1); ++x)
        if (stampo.riga(y)[x]) {
          const double l = l0 + (l1 - l0) * (y - y0) / std::max(1.0, y1 - y0) + grana * ((a_caso(x, y, 3) - 0.5) * 0.8 + (rumore(static_cast<float>(x) / 5, static_cast<float>(y) / 4, 999, 4) - 0.5f) * 1.6);
          t.riga(y)[x] = tono(r, static_cast<float>(l), x, y);
        }
  };
  // la plancia, il volante e i guanti che ha scelto chi guida
  const ColoreFisso *plancia = colore_fisso(s.veste.di("interno")), *corona = colore_fisso(s.veste.di("volante")), *guanti = colore_fisso(s.veste.di("guanti")), *tuta = colore_fisso(s.veste.di("tuta"));
  std::string riga;
  int n = 0;
  try {
    while (std::getline(f, riga)) {
      ++n;
      if (const auto q = riga.find('#'); q != std::string::npos) riga.resize(q);
      std::istringstream i(riga);
      std::string k, r;
      if (!(i >> k)) continue;
      if (riga.size() > 4000 || n > 4000) throw std::runtime_error("troppo lungo per essere un cruscotto");
      if (k != "scritta") {                        // ogni numero dev'essere un numero, e stare vicino allo schermo
        std::istringstream w(riga);
        int parole = 0;                            // dopo la diciassettesima, in un quadrante, c'è l'etichetta
        for (std::string q; w >> q && (k != "quadrante" || ++parole <= 17);) if (const char c0 = q[0]; (c0 >= '0' && c0 <= '9') || c0 == '-' || c0 == '+' || c0 == '.') {
          char* fine = nullptr;
          const double v = std::strtod(q.c_str(), &fine);
          if (*fine || !std::isfinite(v)) throw std::runtime_error("non è un numero: " + q.substr(0, 24));
          if (std::fabs(v) > 30000) throw std::runtime_error("fuori misura: " + q.substr(0, 24));
        }
      }
      const auto intero = [&] { if (!i) throw std::runtime_error(k + ": incompleto"); };
      const auto misura = [&](double v, double da, double a, const char* che) { if (!(v >= da && v <= a)) throw std::runtime_error(k + ": " + che + " fuori misura"); };
      bool specchia = false;
      const auto materia = [&](const std::string& w) { const int m = materia_di(w); if (m < 0) throw std::runtime_error(k + ": materiale non conosciuto: " + w.substr(0, 20)); return static_cast<Materia>(m); };
      const auto livello = [&](double v) { misura(v, 0, 15, "il tono"); return v; };
      const auto punti = [&] { std::vector<std::pair<double, double>> p; double a, b; while (i >> a >> b) { misura(a, -3000, 3000, "un punto"); misura(b, -3000, 3000, "un punto"); p.push_back({a, b}); } if (p.size() < 2 || p.size() > 200) throw std::runtime_error(k + ": servono almeno due punti"); return p; };
      if (k == "curve") { i >> curve; intero(); misura(curve, 0, 1, "la curva"); fianco_.morbido = banco.dolce = curve; continue; }      // quanto sono dolci le linee da qui in poi
      if (k == "gemello") {                        // lo stesso pezzo anche dall'altra parte
        if (!(i >> k) || (k != "solido" && k != "incavo" && k != "cucitura" && k != "filo" && k != "tubo")) throw std::runtime_error("gemello: vale per solido, incavo, cucitura, filo e tubo");
        specchia = true;
      }
      const bool chiuso = k == "solido" || k == "incavo" || (k == "gemello" && [&] { std::istringstream w(i.str()); std::string a, b; w >> a >> b; return b == "solido" || b == "incavo"; }());
      const auto pezzo = [&](auto fai) { auto p = Plancia::curva(punti(), curve, chiuso); fai(p); if (specchia) { for (auto& q : p) q.first = LARGO - q.first; fai(p); } };
      if (k == "solido" || k == "incavo") {        // solido MATERIALE RAMPA tono smusso tondo x y ...
        std::string m; double l, sm, to; i >> m >> r >> l >> sm >> to; intero(); livello(l); misura(sm, 0, 80, "lo smusso"); misura(to, 0, 400, "il tondo");
        const Materia mm = materia(m);
        Rampa q = rampa_di(r);
        const bool cavo = k == "incavo";
        pezzo([&](const auto& p) {
          double tono_ = l;
          if (plancia && !cavo && l >= 2.2 && p.front().second > 100 && (mm == Materia::pelle || mm == Materia::plastica || mm == Materia::camoscio || mm == Materia::tessuto || mm == Materia::crespo)) { q = plancia->tono.rampa; tono_ = std::clamp(plancia->tono.chiaro * 0.72 + (l - 4) * 0.35, 1.6, 11.0); }
          banco.solido(mm, q, tono_, sm, to, p, cavo);
        });
      }
      else if (k == "cucitura") { double l; i >> r >> l; intero(); livello(l); pezzo([&](const auto& p) { banco.cucitura(rampa_di(r), l, p); }); }
      else if (k == "filo") { double l, w; i >> r >> l >> w; intero(); livello(l); misura(w, 1, 12, "lo spessore"); pezzo([&](const auto& p) { banco.filo(rampa_di(r), l, w, p); }); }
      else if (k == "tubo") { std::string m; double l, w; i >> m >> r >> l >> w; intero(); livello(l); misura(w, 1, 60, "il raggio"); const Materia mm = materia(m); pezzo([&](const auto& p) { banco.tubo(mm, rampa_di(r), l, w, p); }); }
      else if (k == "bocchetta") { double l; int x, y, w, h, n_ = 1; i >> r >> l >> x >> y >> w >> h; intero(); i >> n_; livello(l); misura(x, 0, LARGO, "il posto"); misura(y, 0, ALTO, "il posto"); misura(w, 12, 400, "la larghezza"); misura(h, 9, 200, "l'altezza"); banco.bocchetta(rampa_di(r), l, x, y, w, h, n_); }
      else if (k == "bocca") { double l, x, y, w; i >> r >> l >> x >> y >> w; intero(); livello(l); misura(x, 0, LARGO, "il posto"); misura(y, 0, ALTO, "il posto"); misura(w, 6, 120, "il raggio"); banco.bocca(rampa_di(r), l, x, y, w); }
      else if (k == "strumenti") { i >> ghiera; intero(); if (ghiera != "nera" && ghiera != "cromata" && ghiera != "incassata" && ghiera != "avvitata" && ghiera != "nuda") throw std::runtime_error("strumenti: nera, cromata, incassata, avvitata o nuda, non " + ghiera.substr(0, 20)); }
      else if (k == "manopola") { double l, x, y, w, g; i >> r >> l >> x >> y >> w >> g; intero(); livello(l); misura(x, 0, LARGO, "il posto"); misura(y, 0, ALTO, "il posto"); misura(w, 3, 60, "il raggio"); banco.manopola(rampa_di(r), l, x, y, w, g); }
      else if (k == "levetta") { int x, y, su; i >> x >> y >> su; intero(); misura(x, 0, LARGO, "il posto"); misura(y, 0, ALTO, "il posto"); banco.levetta(x, y, su != 0); }
      else if (k == "interruttori") { int x, y, n_, passo; i >> x >> y >> n_ >> passo; intero(); misura(x, 0, LARGO, "il posto"); misura(y, 0, ALTO, "il posto"); misura(n_, 1, 20, "quanti"); misura(passo, 4, 100, "il passo"); for (int j = 0; j < n_; ++j) banco.interruttore(x + j * passo, y, j); }
      else if (k == "nastro" || k == "targhetta") {
        double l; int x, y, w = 0, h = 0; i >> r >> l >> x >> y; if (k == "targhetta") i >> w >> h; intero(); livello(l); misura(x, 0, LARGO, "il posto"); misura(y, 0, ALTO, "il posto"); misura(w, 0, 400, "la larghezza"); misura(h, 0, 200, "l'altezza");
        std::string testo; std::getline(i >> std::ws, testo); testo.resize(std::min<size_t>(testo.size(), 40));
        if (k == "nastro") banco.nastro(rampa_di(r), l, x, y, testo, c.cifre); else banco.targhetta(rampa_di(r), l, x, y, w, h, testo, c.cifre);
      }
      else if (k == "autoradio" || k == "clima") { std::string tipo; int x, y; i >> tipo >> x >> y; intero(); misura(x, 0, LARGO, "il posto"); misura(y, 0, ALTO, "il posto"); const bool ra = k == "autoradio"; if (ra ? tipo != "cassetta" && tipo != "cifre" : tipo != "cursori" && tipo != "cifre" && tipo != "manopole") throw std::runtime_error(k + ": tipo non conosciuto: " + tipo.substr(0, 20)); if (ra) banco.autoradio(tipo, x, y, c.cifre); else banco.clima(tipo, x, y, c.cifre); }
      else if (k == "serratura") { int x, y; i >> x >> y; intero(); misura(x, 0, LARGO, "il posto"); misura(y, 0, ALTO, "il posto"); banco.serratura(x, y); }
      else if (k == "spia") {
        Spia q; i >> q.che >> q.x >> q.y >> r; intero(); misura(q.x, 0, LARGO, "il posto"); misura(q.y, 0, ALTO, "il posto"); q.r = rampa_di(r);
        static constexpr const char* CHE[] = {"olio", "acqua", "batteria", "freno", "abs", "slitta", "riserva", "turbo", "cambiata", "fari"};
        if (std::none_of(std::begin(CHE), std::end(CHE), [&](const char* w) { return q.che == w; })) throw std::runtime_error("spia: \"" + q.che.substr(0, 20) + "\" non c'è; può essere olio, acqua, batteria, freno, abs, slitta, riserva, turbo, cambiata, fari");
        t.rettangolo(q.x - 7, q.y - 4, 14, 9, tinta(GRIGIO, 0)); t.rettangolo(q.x - 6, q.y - 3, 12, 7, tinta(q.r, 2)); t.rettangolo(q.x - 6, q.y - 3, 12, 1, tinta(q.r, 4));
        spie_.push_back(q);
      }
      else if (k == "orologio") {
        Orologio q; std::string tipo; i >> tipo >> q.x >> q.y >> q.r; intero(); misura(q.x, 0, LARGO, "il posto"); misura(q.y, 0, ALTO, "il posto"); misura(q.r, 8, 100, "il raggio"); if (tipo != "cifre" && tipo != "lancette") throw std::runtime_error("orologio: cifre o lancette"); q.cifre = tipo == "cifre";
        if (q.cifre) { t.rettangolo(static_cast<int>(q.x) - 24, static_cast<int>(q.y) - 9, 48, 18, tinta(GRIGIO, 5)); t.rettangolo(static_cast<int>(q.x) - 22, static_cast<int>(q.y) - 7, 44, 14, tinta(GRIGIO, 0)); }
        else { banco.ghiera(ghiera, q.x, q.y, q.r); t.disco(q.x, q.y, q.r, tinta(GRIGIO, 1)); for (int j = 0; j < 12; ++j) { const auto a = su_cerchio(q.x, q.y, q.r * 0.92, j * 30), b = su_cerchio(q.x, q.y, q.r * (j % 3 ? 0.8 : 0.64), j * 30); t.linea(a.first, a.second, b.first, b.second, tinta(GRIGIO, 13)); } }
        orologi_.push_back(q);
      }
      else if (k == "cambio") { std::string tipo; i >> tipo >> r >> cambio_.tono; intero(); livello(cambio_.tono); if (tipo != "cuffia" && tipo != "griglia") throw std::runtime_error("cambio: cuffia o griglia"); cambio_.cuffia = tipo == "cuffia"; cambio_.r = rampa_di(r); }
      else if (k == "mozzo") { i >> mozzo_.tipo >> mozzo_.raggio >> r >> mozzo_.tono; intero(); livello(mozzo_.tono); misura(mozzo_.raggio, 12, 120, "il raggio"); mozzo_.r = rampa_di(r); if (mozzo_.tipo != "pulsante" && mozzo_.tipo != "airbag" && mozzo_.tipo != "imbottito" && mozzo_.tipo != "nudo") throw std::runtime_error("mozzo: pulsante, airbag, imbottito o nudo"); }
      else if (k == "razze") { i >> mozzo_.razza >> mozzo_.larga; intero(); misura(mozzo_.larga, 4, 60, "la larghezza"); if (mozzo_.razza != "forate" && mozzo_.razza != "metallo" && mozzo_.razza != "nere" && mozzo_.razza != "pelle") throw std::runtime_error("razze: forate, metallo, nere o pelle"); mozzo_.gradi.clear(); for (double g; i >> g;) { misura(g, -360, 360, "un angolo"); mozzo_.gradi.push_back(g); } if (mozzo_.gradi.empty() || mozzo_.gradi.size() > 6) throw std::runtime_error("razze: servono da uno a sei angoli"); }
      else if (k == "pannello") {
        double a, b, g; i >> r >> a >> b >> g; intero();
        const auto p = punti();
        Rampa q = rampa_di(r);
        if (plancia && a >= 2.2 && p.front().second > 100) { const double mezza = (a - b) / 2, l = std::clamp(plancia->tono.chiaro * 0.72, 1.6, 10.5); q = plancia->tono.rampa; a = l + mezza; b = l - mezza; }      // gli incavi neri degli strumenti restano neri
        pannello(q, a, b, g, p);
      }
      else if (k == "specchiato") {                // pannello e il suo gemello dall'altra parte
        double a, b, g; i >> r >> a >> b >> g; intero();
        auto p = punti(); pannello(rampa_di(r), a, b, g, p);
        for (auto& q : p) q.first = LARGO - q.first;
        pannello(rampa_di(r), a, b, g, p);
      } else if (k == "orlo") {
        double l; int w; i >> r >> l >> w; intero(); misura(w, 1, 40, "lo spessore");
        const auto p = punti();
        for (size_t j = 0; j + 1 < p.size(); ++j) t.linea(p[j].first, p[j].second, p[j + 1].first, p[j + 1].second, tinta(rampa_di(r), static_cast<int>(l)), w);
      } else if (k == "vite") { double x, y; while (i >> x >> y) { misura(x, -100, LARGO + 100, "il posto"); misura(y, -100, ALTO + 100, "il posto"); t.disco(x, y, 3.4, tinta(GRIGIO, 7)); t.disco(x - 0.5, y - 0.5, 2, tinta(GRIGIO, 10)); t.linea(x - 2, y, x + 1, y, tinta(GRIGIO, 3)); } }
      else if (k == "bottone") {                   // interruttori e pulsanti
        int x, y, w, h; double l; i >> r >> l >> x >> y >> w >> h; intero(); misura(w, 1, LARGO, "la larghezza"); misura(h, 1, ALTO, "l'altezza");
        t.rettangolo(x - 1, y - 1, w + 2, h + 2, tinta(GRIGIO, 0)); t.sfuma(x, y, w, h, rampa_di(r), l + 2, l - 1.5); t.rettangolo(x, y, w, 1, tinta(rampa_di(r), static_cast<int>(l) + 4));
      } else if (k == "griglia") {                 // bocchetta
        int x, y, w, h; i >> x >> y >> w >> h; intero(); misura(w, 1, LARGO, "la larghezza"); misura(h, 1, ALTO, "l'altezza");
        t.rettangolo(x, y, w, h, tinta(GRIGIO, 0));
        for (int j = 3; j < h - 1; j += 5) { t.rettangolo(x + 2, y + j, w - 4, 2, tinta(GRIGIO, 4)); t.rettangolo(x + 2, y + j, w - 4, 1, tinta(GRIGIO, 6)); }
        t.cornice(x - 1, y - 1, w + 2, h + 2, tinta(GRIGIO, 5));
      } else if (k == "radio") {
        int x, y; i >> x >> y; intero();
        t.rettangolo(x, y, 150, 38, tinta(GRIGIO, 1)); t.cornice(x, y, 150, 38, tinta(GRIGIO, 5)); t.rettangolo(x + 38, y + 6, 74, 14, tinta(VERDE, 2));
        c.cifre.disegna(t, x + 48, y + 10, "FM 90.4", tinta(VERDE, 11));
        for (int j = 0; j < 6; ++j) t.rettangolo(x + 38 + j * 12.6, y + 26, 10, 6, tinta(GRIGIO, 5));
        for (const int q : {18, 131}) { t.disco(x + q, y + 19, 11, tinta(GRIGIO, 4)); t.disco(x + q, y + 19, 8, tinta(GRIGIO, 7)); t.linea(x + q, y + 19, x + q + 4, y + 12, tinta(GRIGIO, 13)); }
      } else if (k == "scritta") {
        int x, y; double l; std::string corpo; i >> x >> y >> corpo >> r >> l; intero(); misura(x, -100, LARGO + 100, "il posto"); misura(y, -100, ALTO + 100, "il posto");
        std::string testo; std::getline(i >> std::ws, testo);
        (corpo == "piccolo" ? c.piccolo : corpo == "medio" ? c.medio : corpo == "grande" ? c.grande : c.cifre).disegna(t, x, y, testo, tinta(rampa_di(r), static_cast<int>(l)), Allinea::centro);
      } else if (k == "quadrante") {
        // quadrante TIPO x y r min max passo rosso da a FONDO livello TACCHE livello LANCETTA livello [etichetta]
        Quadrante q; std::string rf, rt, rl; double lf, lt, ll;
        i >> q.tipo >> q.x >> q.y >> q.r >> q.minimo >> q.massimo >> q.passo >> q.rosso >> q.da >> q.a >> rf >> lf >> rt >> lt >> rl >> ll;
        intero();
        static constexpr const char* TIPI[] = {"giri", "kmh", "turbo", "acqua", "olio_t", "olio_p", "benzina", "volt", "testa"};
        if (std::none_of(std::begin(TIPI), std::end(TIPI), [&](const char* w) { return q.tipo == w; })) throw std::runtime_error("quadrante: \"" + q.tipo.substr(0, 20) + "\" non è una misura; può essere giri, kmh, turbo, acqua, olio_t, olio_p, benzina, volt, testa");
        misura(q.x, -200, LARGO + 200, "il posto"); misura(q.y, -200, ALTO + 200, "il posto"); misura(q.r, 6, 300, "il raggio"); misura(q.da, -360, 360, "un angolo"); misura(q.a, -360, 360, "un angolo");
        if (!(q.massimo > q.minimo) || !(q.passo > 0) || (q.massimo - q.minimo) / q.passo > 60) throw std::runtime_error("quadrante: il massimo sta sopra il minimo, e fra i due ci vanno al più sessanta passi");
        std::string et; std::getline(i >> std::ws, et);
        q.lancetta = tinta(rampa_di(rl), static_cast<int>(ll));
        if (ghiera != "nuda") banco.ghiera(ghiera, q.x, q.y, q.r);
        for (int y = static_cast<int>(q.y - q.r); y <= static_cast<int>(q.y + q.r); ++y)
          for (int x = static_cast<int>(q.x - q.r); x <= static_cast<int>(q.x + q.r); ++x) {
            const double d = std::hypot(x + 0.5 - q.x, y + 0.5 - q.y) / q.r;
            if (d < 1) t.pixel(x, y, tono(rampa_di(rf), static_cast<float>(lf + (y - q.y) / q.r * 0.8 + (x - q.x) / q.r * 0.4 - (d > 0.90 ? (d - 0.90) * 9 : 0)), x, y));
          }
        const std::vector<std::uint8_t> spento(t.dati(), t.dati() + static_cast<size_t>(LARGO) * ALTO);
        const auto ang = [&](double v) { return q.da + (q.a - q.da) * (v - q.minimo) / (q.massimo - q.minimo); };
        if (q.rosso < q.massimo) t.anello(q.x, q.y, q.r * 0.84, q.r * 0.93, tinta(ROSSO, 9), (ang(q.rosso) + (ang(q.rosso) < 0 ? 360 : 0)) * PI / 180, (ang(q.massimo) + (ang(q.rosso) < 0 ? 360 : 0)) * PI / 180);
        const int tacche = static_cast<int>(std::lround((q.massimo - q.minimo) / q.passo)), sotto = q.r > 36 ? (tacche * 5 * 2.6 < q.r * std::fabs(q.a - q.da) * PI / 180 ? 5 : 2) : 1;
        const std::uint8_t ct = tinta(rampa_di(rt), static_cast<int>(lt));
        for (int j = 0; j <= tacche * sotto; ++j) {
          const double g = q.da + (q.a - q.da) * j / (tacche * sotto);
          const bool lunga = j % sotto == 0;
          const auto a = su_cerchio(q.x, q.y, q.r * 0.93, g), b = su_cerchio(q.x, q.y, q.r * (lunga ? 0.78 : 0.86), g);
          t.linea(a.first, a.second, b.first, b.second, ct, lunga && q.r > 36 ? 2 : 1);
          if (lunga && q.r > 36 && (tacche <= 10 || j / sotto % 2 == 0)) {      // troppi numeri si pestano: uno sì e uno no
            const double v = q.minimo + q.passo * (j / sotto);
            const auto m = su_cerchio(q.x, q.y, q.r * (q.r > 60 ? 0.62 : 0.58), g);
            const int num = static_cast<int>(std::lround(q.tipo == "giri" ? v / 1000 : v));
            (q.r > 60 ? c.medio : c.piccolo).disegna(t, static_cast<int>(m.first), static_cast<int>(m.second) - (q.r > 60 ? 5 : 3), std::to_string(num), ct, Allinea::centro);
          }
        }
        if (!et.empty()) (q.r > 36 ? c.piccolo : c.cifre).disegna(t, static_cast<int>(q.x), static_cast<int>(q.y + q.r * (q.r > 36 ? 0.34 : 0.42)), et, tinta(rampa_di(rt), static_cast<int>(lt) - 3), Allinea::centro);
        for (size_t j = 0; j < spento.size(); ++j) if (t.dati()[j] != spento[j]) maschera_[j] = 2;
        quadranti_.push_back(q);
      } else if (k == "digitale") {
        Digitale d; double l; i >> d.tipo >> d.x >> d.y >> r >> l; intero(); misura(d.x, 0, LARGO, "il posto"); misura(d.y, 0, ALTO, "il posto");
        d.colore = tinta(rampa_di(r), static_cast<int>(l));
        digitali_.push_back(d);
      } else if (k == "barra") { Barra b; i >> b.tipo >> b.x >> b.y >> b.n; intero(); misura(b.x, 0, LARGO, "il posto"); misura(b.y, 0, ALTO, "il posto"); misura(b.n, 1, 60, "il numero di tacche"); barre_.push_back(b); }
      else if (k == "specchio") { i >> sp_[0] >> sp_[1] >> sp_[2] >> sp_[3]; intero(); misura(sp_[2], 8, LARGO, "la larghezza"); misura(sp_[3], 8, 200, "l'altezza"); misura(sp_[0], 0, LARGO - sp_[2], "il posto"); misura(sp_[1], 0, ALTO - sp_[3], "il posto"); }
      else if (k == "leva") { std::string p; i >> leva_.x >> leva_.y >> leva_.tipo >> p >> r; intero(); misura(leva_.x, 0, LARGO, "il posto"); misura(leva_.y, 0, ALTO, "il posto"); leva_.pomo = tinta(rampa_di(p), 5); const int lx = leva_.x, ly = leva_.y;
        if (cambio_.cuffia) {                      // la base della cuffia; il cono si disegna con la leva, che lo tira
          banco.solido(Materia::plastica, rampa_di(r), 3, 5, 12, {{lx - 46.0, ly - 30.0}, {lx + 46.0, ly - 30.0}, {lx + 52.0, ly + 60.0}, {lx - 52.0, ly + 60.0}});
          banco.solido(Materia::plastica, GRIGIO, 1, 3, 10, {{lx - 37.0, ly - 21.0}, {lx + 37.0, ly - 21.0}, {lx + 42.0, ly + 60.0}, {lx - 42.0, ly + 60.0}}, true);
        } else {                                   // la griglia di metallo, coi suoi solchi e le viti
          banco.solido(Materia::alluminio, rampa_di(r), cambio_.r == GRIGIO && cambio_.tono > 3 ? cambio_.tono : 8, 4, 8, {{lx - 46.0, ly - 42.0}, {lx + 46.0, ly - 42.0}, {lx + 50.0, ly + 46.0}, {lx - 50.0, ly + 46.0}});
          const auto solco = [&](int x, int y, int w, int h) { t.rettangolo(x - 1, y - 1, w + 2, h + 2, tinta(rampa_di(r), 4)); t.rettangolo(x + 1, y + h, w, 2, tinta(rampa_di(r), 14)); t.rettangolo(x, y, w, h, tinta(GRIGIO, 0)); };
          for (int j = 0; j < 3; ++j) solco(lx - 29 + j * 26, ly - 26, 7, 54);
          solco(lx - 29, ly - 2, 59, 7);
          for (int j = 0; j < 3; ++j) t.rettangolo(lx - 29 + j * 26, ly - 26, 7, 54, tinta(GRIGIO, 0));
          for (const auto& [vx, vy] : {std::pair{-39, -35}, {39, -35}, {-42, 38}, {42, 38}}) banco.vite(lx + vx, ly + vy);
        }
      } else if (k == "volante") {
        double m; std::string rm; i >> vol_.x >> vol_.y >> vol_.r >> vol_.sp >> vol_.razze >> r >> vol_.livello >> vol_.tipo >> rm >> m; intero(); misura(vol_.x, 0, LARGO, "il posto"); misura(vol_.y, 0, 1200, "il posto"); misura(vol_.r, 60, 400, "il raggio"); misura(vol_.sp, 3, 60, "lo spessore"); misura(vol_.razze, 2, 4, "il numero di razze");
        vol_.rampa = rampa_di(r); vol_.mozzo = tinta(rampa_di(rm), static_cast<int>(m));
      } else if (k == "luce") { i >> r >> accesi_l_; intero(); accesi_ = rampa_di(r); misura(accesi_l_, 0, 15, "il livello");
      } else if (k == "tergi") { i >> tergi_; intero(); misura(tergi_, 0, 2, "il numero di spazzole");
      } else if (k == "bordo") { i >> bordo_; intero(); misura(bordo_, 100, ALTO, "la quota"); }
      else if (k == "interno") {                   // di che cosa sono portiera, inserto e tetto, colore del tetto, delle cuciture, e il disegno del sedile
        std::string a, b, pa, r1, r2, sed; i >> a >> b >> pa >> r1 >> fianco_.chiaro_cielo >> r2 >> fianco_.chiaro_filo >> sed;
        if (!i) throw std::runtime_error("interno incompleto");
        fianco_.pelle = materia(a); fianco_.pelle_inserto = materia(b); fianco_.panno = materia(pa); fianco_.cielo = rampa_di(r1); fianco_.filo = rampa_di(r2);
        misura(fianco_.chiaro_cielo, 0, 15, "il tono del tetto"); misura(fianco_.chiaro_filo, 0, 15, "il tono delle cuciture");
        using S = Fianco::Sedile;
        if (sed == "costine") fianco_.sedile = S::costine; else if (sed == "quadri") fianco_.sedile = S::quadri; else if (sed == "liscio") fianco_.sedile = S::liscio; else if (sed == "corsa") fianco_.sedile = S::corsa;
        else throw std::runtime_error("sedile sconosciuto: " + sed);
      } else if (k == "portiera") {
        std::string q;
        while (i >> q) {
          bool* dove = q == "radica" ? &fianco_.radica : q == "manovella" ? &fianco_.manovella : q == "alzavetri" ? &fianco_.alzavetri : q == "altoparlante" ? &fianco_.altoparlante : q == "tasca" ? &fianco_.tasca : q == "cinghia" ? &fianco_.cinghia : q == "maniglione" ? &fianco_.maniglione : nullptr;
          if (!dove) throw std::runtime_error("sulla portiera non c'è: " + q);
          *dove = true;
        }
      }
      else if (k == "fianco") {                    // stradale|corsa|aperto, rampa e livello del pannello e dell'inserto, davanzale, padiglione, montanti, secondo finestrino
        std::string tipo, a, b; int due; i >> tipo >> a >> fianco_.chiaro >> b >> fianco_.chiaro_inserto >> fianco_.soglia >> fianco_.tetto >> fianco_.avanti >> fianco_.dietro >> due;
        if (!i || (tipo != "stradale" && tipo != "corsa" && tipo != "aperto")) throw std::runtime_error("fianco incompleto");
        misura(fianco_.soglia, -2, 2, "la soglia"); misura(fianco_.tetto, -2, 2, "il tetto"); misura(fianco_.avanti, -3, 3, "il montante"); misura(fianco_.dietro, -3, 3, "il montante");
        fianco_.tipo = tipo == "corsa" ? Fianco::Tipo::corsa : tipo == "aperto" ? Fianco::Tipo::aperto : Fianco::Tipo::stradale;
        fianco_.materia = rampa_di(a); fianco_.inserto = rampa_di(b); fianco_.posteriore = due != 0;
      } else if (k == "pilota") {                    // corsa|pelle, poi rampa e livello di guanto, dettaglio, manica, fascia
        std::string tipo, a, b, m, q; i >> tipo >> a >> abito_.chiaro_guanto >> b >> abito_.chiaro_dettaglio >> m >> abito_.chiaro_manica >> q >> abito_.chiaro_fascia;
        if (!i || (tipo != "corsa" && tipo != "pelle")) throw std::runtime_error("abito incompleto");
        abito_.corsa = tipo == "corsa"; abito_.guanto = rampa_di(a); abito_.dettaglio = rampa_di(b); abito_.manica = rampa_di(m); abito_.fascia = rampa_di(q);
      }
      else throw std::runtime_error("parola non capita: " + k);
    }
  } catch (const std::exception& e) { throw std::runtime_error(file + ":" + std::to_string(n) + ": " + e.what()); }
  if (corona) { vol_.rampa = corona->tono.rampa; vol_.livello = std::clamp(corona->tono.chiaro * 0.85, 1.4, 11.0); }
  if (guanti) { abito_.guanto = guanti->tono.rampa; abito_.chiaro_guanto = std::clamp<double>(guanti->tono.chiaro, 2.6, 11.5); }
  if (tuta) { abito_.manica = tuta->tono.rampa; abito_.chiaro_manica = std::clamp<double>(tuta->tono.chiaro, 2.6, 11.0); }
  if (const ColoreFisso* sedili = colore_fisso(s.veste.di("sedili"))) { fianco_.inserto = sedili->tono.rampa; fianco_.chiaro_inserto = std::clamp(sedili->tono.chiaro * 0.78, 1.6, 10.5); }      // sedile accanto e inserto della portiera
  if (plancia) { fianco_.materia = plancia->tono.rampa; fianco_.chiaro = std::clamp(plancia->tono.chiaro * 0.72, 1.6, 10.5); }
  for (size_t j = 0; j < maschera_.size(); ++j) maschera_[j] = fisso_.dati()[j] == CHIAVE ? 0 : maschera_[j] == 2 ? 2 : 1;
}

bool Abitacolo::accesa(const std::string& c, const Letture& l) const {
  if (c == "olio") return l.olio_p < 1.0;
  if (c == "acqua") return l.acqua > 112;
  if (c == "batteria") return l.volt < 12.4 || !l.acceso;
  if (c == "freno") return l.freno_mano;
  if (c == "abs") return l.abs;
  if (c == "slitta") return l.slitta;
  if (c == "riserva") return l.benzina < 0.12;
  if (c == "turbo") return l.turbo > 0.25;
  if (c == "cambiata") return l.giri > limitatore_ * 0.94;
  return false;
}

double Abitacolo::valore(const std::string& t, const Letture& l) const {
  if (t == "giri") return l.giri;
  if (t == "kmh") return l.kmh;
  if (t == "turbo") return l.turbo;
  if (t == "acqua") return l.acqua;
  if (t == "olio_t") return l.olio_t;
  if (t == "olio_p") return l.olio_p;
  if (t == "benzina") return l.benzina;
  if (t == "volt") return l.volt;
  if (t == "testa") return l.testa;
  return 0;
}

void Abitacolo::volante(Tela& t, double angolo) const {
  // corona a sezione tonda: il tono viene dalla normale del toro, con la luce dall'alto
  const double cx = vol_.x, cy = vol_.y, R = vol_.r, w = vol_.sp, ca = std::cos(angolo), sa = std::sin(angolo);
  const int y0 = std::max(0, static_cast<int>(cy - R - w)), x0 = std::max(0, static_cast<int>(cx - R - w)), x1 = std::min(LARGO - 1, static_cast<int>(cx + R + w));
  std::vector<std::pair<double, double>> razze;    // direzione (gradi) e mezza larghezza al mozzo
  const bool nuovo = !mozzo_.tipo.empty();
  if (nuovo) { for (const double g : mozzo_.gradi) razze.push_back({g, mozzo_.larga}); }
  else if (vol_.razze == 2) razze = {{98, 26}, {-98, 26}};
  else if (vol_.razze == 4) razze = {{78, 13}, {-78, 13}, {126, 13}, {-126, 13}};
  else razze = {{90, 17}, {-90, 17}, {180, 19}};
  std::vector<std::pair<double, double>> versi;    // seno e coseno di ogni razza
  for (const auto& z : razze) versi.push_back({std::sin(z.first * PI / 180), std::cos(z.first * PI / 180)});
  const bool monoposto = vol_.tipo == "corsa";
  constexpr int FASCE = 8;
  squadra_disegno().esegui(FASCE, [&](int fascia) {
  for (int y = y0 + (ALTO - y0) * fascia / FASCE; y < y0 + (ALTO - y0) * (fascia + 1) / FASCE; ++y)
    for (int x = x0; x <= x1; ++x) {
      const double dx = x + 0.5 - cx, dy = y + 0.5 - cy;
      const double px = dx * ca + dy * sa, py = -dx * sa + dy * ca;          // nel riferimento del volante
      double r = std::hypot(px, py);
      if (monoposto && py < -R * 0.72) r = std::hypot(px * 0.98, R * 0.72 + (-py - R * 0.72) * 1.9) + (std::fabs(px) < R * 0.6 ? 0 : 0);     // corona schiacciata in alto
      const double k = (r - R) / w;
      if (std::fabs(k) <= 1) {
        const double nz = std::sqrt(1 - k * k), nr = k, luce = (-dy / std::max(1.0, std::hypot(dx, dy))) * nr * 0.8 + nz * 0.5;
        const double a = std::atan2(px, -py) * 180 / PI;
        const bool cucitura = std::fabs(k + 0.55) < 0.12 && static_cast<int>(std::floor(a * 1.4)) % 2 == 0;
        double l = vol_.livello + luce * 3.6 + (a_caso(static_cast<int>(px + 400), static_cast<int>(py + 400), 9) - 0.5) * 0.8;
        if (vol_.tipo == "forato" && static_cast<int>(a * 2.4 + 1000) % 3 == 0 && std::fabs(std::fmod(k * 2 + 4, 0.5) - 0.25) < 0.12) l -= 2;
        if (cucitura) l += 3;
        if (vol_.tipo == "corsa" && std::fabs(a) < 2.2) { t.riga(y)[x] = tono(ARANCIO, static_cast<float>(10 + luce * 3), x, y); braccia_.dietro(x, y, static_cast<float>(nz * w / Braccia::scala)); continue; }        // il segno del centro
        if (vol_.tipo == "legno") l += static_cast<double>(Plancia::letta(Materia::radica, static_cast<int>(a * 2.6 + 700), static_cast<int>(k * 5 + 20))) * 0.55 + (nz * 0.7 + luce > 1.0 ? 2.2 : 0) - (cucitura ? 3 : 0);
        if (vol_.tipo == "camoscio") l += static_cast<double>(Plancia::letta(Materia::camoscio, static_cast<int>(px + 500), static_cast<int>(py + 500))) * 0.7;
        t.riga(y)[x] = tono(vol_.rampa, static_cast<float>(l), x, y);
        braccia_.dietro(x, y, static_cast<float>(nz * w / Braccia::scala));
        continue;
      }
      if (r > R) { if (r < R + w + 5 && dy < 0 && ((x + y) & 1) && t.riga(y)[x] % 16 > 1) t.riga(y)[x] = static_cast<std::uint8_t>(t.riga(y)[x] - 1); continue; }
      if (nuovo) {
        const double m = mozzo_.raggio;
        // il cuscino: quanto si è dentro (0 al bordo, 1 al centro)
        double q = -1;
        if (mozzo_.tipo == "airbag") { const double u = std::max(0.0, std::fabs(px) - m * 0.95) / (m * 0.55), z = std::max(0.0, std::fabs(py - m * 0.08) - m * 0.50) / (m * 0.45); q = 1 - std::hypot(u, z); }
        else if (mozzo_.tipo == "imbottito") { const double larga = m * (1.25 + 0.25 * py / m); q = std::min({(larga - std::fabs(px)) / 16, (m * 0.8 - std::fabs(py)) / 16, 1.0}); }
        else q = (m - r) / (m * 0.35);
        if (q >= 0) {
          const double bordo = std::clamp(1 - q * (mozzo_.tipo == "airbag" ? 2.6 : 1.6), 0.0, 1.0), dir = -dy / std::max(1.0, std::hypot(dx, dy));
          double l = mozzo_.tono + dir * bordo * 3.2 - dy / m * 0.5;
          Rampa c = mozzo_.r;
          if (mozzo_.tipo == "pulsante" || mozzo_.tipo == "nudo") {
            const bool corona = std::fabs(r - m * 0.80) < 3.2; const double g = corona ? std::atan2(px, -py) * 6 / (2 * PI) : 0, f = std::fabs(g - std::round(g)) * 2 * PI / 6 * r;
            if (corona && std::hypot(f, r - m * 0.80) < 3.2) { l = 12 + dir * 2 - (std::fabs(f) < 0.8 ? 7 : 0); c = GRIGIO; }      // le sei viti
            if (const double d = r / (m * 0.56); d < 1) {   // il pulsante dell'avvisatore, con lo scudetto
              if (d > 0.90) { l = 10 + dir * 4; c = GRIGIO; }
              else if (mozzo_.tipo == "nudo") { l = 4 + dir * 2.5 * d; c = GRIGIO; }
              else {                              // scudo scuro con la banda chiara
                const double s = m * 0.30, ay = (py + m * 0.04) / s, ax = std::fabs(px) / s, largo = ay < 0 ? 0.86 : 0.86 * std::sqrt(std::max(0.0, 1 - ay * ay));
                l = ay > -0.95 && ax < largo ? (ay < -0.62 ? 14 : std::fabs(px + py * 0.8) < s * 0.2 ? 14 : 2) : (vol_.mozzo & 15) + dir * 2 * d;
                c = static_cast<Rampa>(vol_.mozzo >> 4);
              }
            }
          } else {
            l += static_cast<double>(Plancia::letta(Materia::pelle, static_cast<int>(px + 500), static_cast<int>(py + 500))) * 0.7;
            if (q > 0.24 && q < 0.30 && static_cast<int>(px + py + 1000) % 6 < 4) l += 2.6;       // la cucitura del cuscino
            if (std::fabs(px) < 13 && std::fabs(py) < 5) { l = std::fabs(px) > 11 || std::fabs(py) > 3 ? 11 : (vol_.mozzo & 15); c = std::fabs(px) > 11 || std::fabs(py) > 3 ? GRIGIO : static_cast<Rampa>(vol_.mozzo >> 4); }
          }
          t.riga(y)[x] = tono(c, static_cast<float>(std::clamp(l, 0.0, 15.0)), x, y);
          braccia_.dietro(x, y, 0.4f);
          continue;
        }
        bool preso = false;
        for (size_t n = 0; n < razze.size(); ++n) {
          const double larga0 = razze[n].second, sr = versi[n].first, cr = versi[n].second, u = px * sr - py * cr, v = px * cr + py * sr, larga = larga0 * (1 - 0.30 * (u / R)) + (u > R * 0.86 ? (u - R * 0.86) * 0.35 : 0);
          if (u <= 0 || std::fabs(v) >= larga) continue;
          const double k2 = v / larga, su = -(k2 * (cr * sa + sr * ca));      // quale spigolo guarda in alto
          if (mozzo_.razza == "forate") { const double passo = (R - m) / 3.2, z = std::fmod(u - m + passo * 8, passo) - passo / 2; const double d = std::hypot(z, v) / (larga * 0.52); if (d < 0.86) { preso = true; break; } if (d < 1.05) { t.riga(y)[x] = tono(GRIGIO, static_cast<float>(4.5 - (v * su > 0 ? 2 : 0)), x, y); preso = true; break; } }
          const double orlo = std::fabs(k2) > 0.80 ? (k2 * su > 0 ? 2.6 : -2.2) : 0;
          if (mozzo_.razza == "pelle") t.riga(y)[x] = tono(vol_.rampa, static_cast<float>(std::clamp(vol_.livello + 0.6 + su * 1.6 + orlo * 0.6 + static_cast<double>(Plancia::letta(Materia::pelle, static_cast<int>(px + 500), static_cast<int>(py + 500))) * 0.6, 0.0, 15.0)), x, y);
          else t.riga(y)[x] = tono(GRIGIO, static_cast<float>(std::clamp((mozzo_.razza == "nere" ? 3.0 : 9.0) + orlo + su * 0.8 + (a_caso(static_cast<int>(v + 100), 5, 77) - 0.5) * 0.9, 0.0, 15.0)), x, y);
          braccia_.dietro(x, y, -0.5f);
          preso = true;
          break;
        }
        if (!preso && dy < 0 && r > R - w - 5.5) for (int j = 1; j <= 5 && !preso; ++j) if (const double e = std::hypot(dx, dy - j); e > R - w && e < R) { std::uint8_t& o = t.riga(y)[x]; if (o & 15) o = tono(static_cast<std::uint8_t>(o >> 4), static_cast<float>(o & 15) * 0.62f, x, y); preso = true; }      // l'ombra della corona sugli strumenti
        continue;
      }
      const double rm = vol_.razze == 2 ? 58 : 44;
      if (r < rm) {
        const double q = r / rm, luce = -dy / rm;
        braccia_.dietro(x, y, 0.4f);
        if (r < 17) t.riga(y)[x] = r > 14.5 ? tinta(GRIGIO, 11) : std::fabs(px) < 5 - std::fabs(py) * 0.25 || std::fabs(py + 5) < 2.5 ? tinta(static_cast<Rampa>(vol_.mozzo >> 4), 14) : vol_.mozzo;
        else t.riga(y)[x] = tono(vol_.rampa, static_cast<float>(vol_.livello + 0.6 + luce * 2 - (q > 0.94 ? 2 : 0)), x, y);
        continue;
      }
      for (const auto& [g, m] : razze) {
        const double a = g * PI / 180, u = px * std::sin(a) - py * std::cos(a), v = px * std::cos(a) + py * std::sin(a);
        const double larga = m * (1 - 0.35 * (u / R)) + (u > R * 0.86 ? 4 : 0);
        if (u > 0 && std::fabs(v) < larga) {
          const bool metallo = vol_.razze == 3 && vol_.tipo != "corsa";
          const bool foro = metallo && std::fabs(v) < larga * 0.42 && u > R * 0.38 && u < R * 0.86 && std::hypot(std::fmod(u, 26.0) - 13, v) < 7;
          if (foro) break;
          braccia_.dietro(x, y, -0.5f);
          t.riga(y)[x] = metallo ? tono(GRIGIO, static_cast<float>(vol_.livello + 3.2 - v / larga * 1.6), x, y) : tono(vol_.rampa, static_cast<float>(vol_.livello + 1 - v / larga * 1.4), x, y);
          break;
        }
      }
    }
  });
}

// il pomo segue l'innesto: dalla marcia vecchia alla folle, di lato, e dentro la nuova
std::pair<double, double> Abitacolo::pomo(const Letture& l) const {
  if (!leva_.x) return {vol_.x + vol_.r + 95, ALTO + 62.0};       // le auto da corsa l'hanno accanto al sedile, fuori dal quadro
  // prima in basso a sinistra (dogleg) o in alto; la colonna segue il numero
  const auto posto = [&](int m) {
    if (m == 0) return std::pair{1, 0};
    if (leva_.tipo == 1) { static const std::pair<int, int> D[] = {{0, 1}, {1, -1}, {1, 1}, {2, -1}, {2, 1}, {2, 1}}; return m < 0 ? std::pair{0, -1} : D[std::min(m, 6) - 1]; }
    if (m < 0) return std::pair{2, 1};
    return std::pair{(std::min(m, 6) - 1) / 2, (m & 1) ? -1 : 1};
  };
  const auto [c0, s0] = posto(l.marcia_prima);
  const auto [c1, s1] = posto(l.marcia);
  const double u = std::clamp(l.innesto, 0.0, 1.0) * 3;
  const double col = c0 + (c1 - c0) * std::clamp(u - 1, 0.0, 1.0), su = u < 1 ? s0 * (1 - u) : u > 2 ? s1 * (u - 2) : 0;
  // il motore si inclina sui supporti quando tira, e si porta dietro la leva
  return {leva_.x - 25.5 + col * 26 + std::clamp(l.motore * 70, -4.0, 4.0), leva_.y + 1 + su * 23 + std::clamp(std::fabs(l.motore) * 20, 0.0, 2.0)};
}

void Abitacolo::oscura(Tela& t, const std::vector<std::uint8_t>& prima, float luce) {
  for (int y = 0; y < ALTO; ++y) {
    std::uint8_t* o = t.riga(y);
    const std::uint8_t* p = prima.data() + static_cast<size_t>(y) * LARGO;
    for (int x = 0; x < LARGO; ++x) if (o[x] != p[x]) o[x] = tono(o[x] >> 4, static_cast<float>(o[x] & 15) * luce, x, y);
  }
}

void Abitacolo::disegna(Tela& t, const Letture& l, float luce) const {
  braccia_.sgombra();
  for (int y = 0; y < ALTO; ++y) {
    std::uint8_t* o = t.riga(y);
    const std::uint8_t *f = fisso_.riga(y), *m = maschera_.data() + static_cast<size_t>(y) * LARGO;
    if (luce >= 1) { for (int x = 0; x < LARGO; ++x) if (m[x]) o[x] = f[x]; }
    else for (int x = 0; x < LARGO; ++x) if (m[x]) o[x] = m[x] == 2 ? tinta(accesi_, static_cast<int>(accesi_l_)) : tono(f[x] >> 4, static_cast<float>(f[x] & 15) * luce, x, y);
  }
  for (const auto& q : quadranti_) {
    const double v = std::clamp((valore(q.tipo, l) - q.minimo) / (q.massimo - q.minimo), -0.02, 1.04);
    lancetta(t, q.x, q.y, q.r, q.da + (q.a - q.da) * v, q.lancetta, tinta(GRIGIO, 0));
    t.disco(q.x, q.y, std::max(2.5, q.r * 0.11), tinta(GRIGIO, 3)); t.disco(q.x - 0.6, q.y - 0.6, std::max(1.4, q.r * 0.06), tinta(GRIGIO, 7));
    if (q.r > 36) for (int i = 0; i < 22; ++i) {   // il vetro: una virgola di luce
      const auto p = su_cerchio(q.x, q.y, q.r * 0.90, -62 + i * 1.8); if ((i + static_cast<int>(p.first)) & 1) t.pixel(static_cast<int>(p.first), static_cast<int>(p.second), tinta(GRIGIO, 12));
    }
  }
  static constexpr std::uint8_t SEG[10] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};
  const auto cifra = [&](int x, int y, int d, std::uint8_t c, int w, int h, int s) {                          // sette segmenti
    const std::uint8_t spento = static_cast<std::uint8_t>((c & 0xf0) | 2);
    const auto seg = [&](int b, int xx, int yy, int ww, int hh) { t.rettangolo(x + xx, y + yy, ww, hh, d >= 0 && (SEG[d] >> b & 1) ? c : spento); };
    seg(0, s, 0, w - 2 * s, s); seg(1, w - s, s, s, h / 2 - s); seg(2, w - s, h / 2 + 1, s, h / 2 - s); seg(3, s, h - s, w - 2 * s, s); seg(4, 0, h / 2 + 1, s, h / 2 - s); seg(5, 0, s, s, h / 2 - s); seg(6, s, h / 2 - s / 2, w - 2 * s, s);
  };
  for (const auto& d : digitali_) {
    if (d.tipo == "marcia") {
      const std::string g = l.marcia < 0 ? "R" : l.marcia == 0 ? "N" : std::to_string(l.marcia);
      c_->grande.disegna(t, d.x, d.y, g, d.colore, Allinea::centro);
    } else {
      int v = static_cast<int>(std::lround(valore(d.tipo, l)));
      const bool grandi = d.tipo == "kmh";
      const int w = grandi ? 22 : 10, h = grandi ? 40 : 18, s = grandi ? 5 : 2, n = grandi ? 3 : 4;
      for (int i = n - 1; i >= 0; --i) { cifra(d.x + i * (w + (grandi ? 7 : 4)), d.y, v > 0 || i == n - 1 ? v % 10 : -1, d.colore, w, h, s); v /= 10; }
    }
  }
  for (const auto& q : spie_) if (accesa(q.che, l) || (q.che == "fari" && luce < 1)) {
    t.rettangolo(q.x - 6, q.y - 3, 12, 7, tinta(q.r, 11)); t.rettangolo(q.x - 4, q.y - 2, 8, 4, tinta(q.r, 14));
    for (int x = -9; x <= 9; ++x) for (const int y : {-6, 6}) if ((x + y) & 1) { const std::uint8_t o = t.leggi(q.x + x, q.y + y); if ((o & 15) < 12) t.pixel(q.x + x, q.y + y, tinta(q.r, 5)); }      // l'alone
  }
  for (const auto& q : orologi_) {
    const int minuti = static_cast<int>(l.ora * 60) % 1440;
    if (q.cifre) { char s[8]; std::snprintf(s, sizeof s, "%02d:%02d", minuti / 60 % 24, minuti % 60); c_->cifre.disegna(t, static_cast<int>(q.x), static_cast<int>(q.y) - 3, s, tinta(accesi_, 12), Allinea::centro); }
    else { lancetta(t, q.x, q.y, q.r * 0.78, minuti * 0.5, tinta(GRIGIO, 14), tinta(GRIGIO, 0)); lancetta(t, q.x, q.y, q.r * 1.1, minuti % 60 * 6, tinta(GRIGIO, 14), tinta(GRIGIO, 0)); t.disco(q.x, q.y, 2, tinta(GRIGIO, 5)); }
  }
  for (const auto& b : barre_) {
    if (b.tipo == "led") {
      const double q = l.giri / limitatore_;
      for (int i = 0; i < b.n; ++i) {
        const double s = 0.70 + 0.28 * i / (b.n - 1);
        const Rampa r = i < b.n / 2 ? VERDE : i < b.n * 3 / 4 ? ARANCIO : ROSSO;
        t.disco(b.x + i * 15, b.y, 4.6, tinta(GRIGIO, 1)); t.disco(b.x + i * 15, b.y, 3.4, tinta(r, q > s ? 13 : 3));
      }
    } else {                                       // arco di segmenti: contagiri a quarto di cerchio
      for (int i = 0; i < b.n; ++i) {
        const double q = (i + 0.5) / b.n, a = (-88 + 86 * q) * PI / 180, r0 = 90, r1 = 114;
        const bool acceso = l.giri / 8000 > q, rosso = q * 8000 > 7200;
        const std::uint8_t c = tinta(rosso ? ROSSO : q > 0.75 ? ARANCIO : VERDE, acceso ? 12 : 2);
        const double m = 0.019;
        t.poligono({{b.x + r0 * std::sin(a - m) , b.y - r0 * std::cos(a - m)}, {b.x + r1 * std::sin(a - m), b.y - r1 * std::cos(a - m)}, {b.x + r1 * std::sin(a + m), b.y - r1 * std::cos(a + m)}, {b.x + r0 * std::sin(a + m), b.y - r0 * std::cos(a + m)}}, c);
      }
    }
  }
  std::vector<std::uint8_t> prima;
  if (luce < 1) prima.assign(t.dati(), t.dati() + static_cast<size_t>(LARGO) * ALTO);
  if (leva_.x) {
    const auto [kx, ky] = pomo(l);
    if (cambio_.cuffia) {                          // la cuffia di pelle segue la leva, a pieghe
      for (int y = std::max(0, static_cast<int>(ky) + 8); y < std::min(ALTO, leva_.y + 58); ++y) {
        const double f = std::clamp((y - ky - 8) / std::max(8.0, leva_.y + 50 - ky), 0.0, 1.0), cx = kx + (leva_.x - kx) * f, larga = 7 + 31 * std::pow(f, 0.8);
        const double piega = std::sin(f * 17) * 1.5;
        for (int x = std::max(0, static_cast<int>(cx - larga)); x < std::min(LARGO, static_cast<int>(cx + larga)); ++x) {
          const double u = (x + 0.5 - cx) / larga;
          t.riga(y)[x] = tono(cambio_.r, static_cast<float>(std::clamp(cambio_.tono + 1.2 - u * 1.5 - u * u * 2.2 + piega * (1 - u * u) + static_cast<double>(Plancia::letta(Materia::pelle, x - static_cast<int>(kx) + 200, y - static_cast<int>(ky) + 200)) * 0.6, 0.0, 15.0)), x, y);
        }
      }
    } else { t.linea(leva_.x + 3, leva_.y + 16, kx + 3, ky + 3, tinta(GRIGIO, 1), 5); }
    if (!cambio_.cuffia) t.linea(leva_.x + 0.5, leva_.y + 14, kx, ky, tinta(GRIGIO, 9), 5);
    if (!cambio_.cuffia) t.linea(leva_.x - 0.5, leva_.y + 14, kx - 1, ky, tinta(GRIGIO, 13), 1);
    t.disco(kx + 2, ky + 3, 12, tinta(GRIGIO, 0));
    t.disco(kx, ky, 11.5, leva_.pomo); t.disco(kx - 2.5, ky - 3, 6.5, static_cast<std::uint8_t>(leva_.pomo + 2)); t.disco(kx - 4, ky - 5, 2.4, static_cast<std::uint8_t>(leva_.pomo + 7));
    for (int y = static_cast<int>(ky) - 12; y <= static_cast<int>(ky) + 12; ++y)
      for (int x = static_cast<int>(kx) - 12; x <= static_cast<int>(kx) + 12; ++x)
        if (const double q = 11.5 * 11.5 - (x + 0.5 - kx) * (x + 0.5 - kx) - (y + 0.5 - ky) * (y + 0.5 - ky); q > 0 && y >= 0 && y < ALTO && x >= 0 && x < LARGO) braccia_.dietro(x, y, static_cast<float>(std::sqrt(q) / Braccia::scala));
  }
  volante(t, l.volante);
  const auto [px, py] = pomo(l);
  Presa p;
  p.cx = vol_.x; p.cy = vol_.y; p.r = vol_.r; p.corona = vol_.sp; p.angolo = l.volante;
  p.leva_x = px; p.leva_y = py; p.alla_leva = l.mano; p.scossa_x = l.scossa_x; p.scossa_y = l.scossa_y;
  braccia_.disegna(t, p, abito_, maschera_.data());
  if (luce < 1) oscura(t, prima, luce);
}

}  // namespace grafica

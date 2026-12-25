#include "nucleo/assetto.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include <stdexcept>

#include "nucleo/mate.hpp"
#include "toml.hpp"

namespace nucleo {
namespace {

constexpr double GRADI = 180 / PI;
constexpr double BENZINA = 0.745, METANOLO = 0.79;      // kg per litro

// Il catalogo. I campi soliti sono per tipo d'auto: strada (e rally), fuoristrada, corsa. Zero e zero: di norma non c'è.
struct Base { const char *id, *nome; Reparto reparto; double passo, strada[2], fuori[2], corsa[2]; const char *piu, *meno; };
constexpr Base CATALOGO[] = {
    {"pressione_ant", "pressione davanti", Reparto::gomme, 0.05, {-0.6, 0.8}, {-1.6, 0.8}, {-0.4, 0.5}, "Più gonfia: la gomma risponde prima, rotola meglio e scalda meno, ma sul mosso rimbalza e sulla terra affonda poco.", "Più sgonfia: morde terra, neve ed erba, assorbe i colpi e scalda di più; sull'asfalto risponde tardi, e nei salti picchia il cerchio."},
    {"pressione_post", "pressione dietro", Reparto::gomme, 0.05, {-0.6, 0.8}, {-1.6, 0.8}, {-0.4, 0.5}, "Più gonfia: la gomma risponde prima, rotola meglio e scalda meno, ma sul mosso rimbalza e sulla terra affonda poco.", "Più sgonfia: morde terra, neve ed erba, assorbe i colpi e scalda di più; sull'asfalto risponde tardi, e nei salti picchia il cerchio."},
    {"campanatura_ant", "campanatura davanti", Reparto::gomme, 0.25, {-3, 1}, {-1.5, 1}, {-2, 2}, "Ruota più dritta: frena meglio, ma in curva poggia sul bordo esterno.", "Ruota più inclinata verso l'interno: in curva poggia piena e tiene di più, in frenata poggia su mezzo battistrada."},
    {"campanatura_post", "campanatura dietro", Reparto::gomme, 0.25, {-3, 1}, {-1.5, 1}, {-2, 2}, "Ruota più dritta: spinge meglio in uscita, ma in curva il retro tiene meno.", "Ruota più inclinata verso l'interno: il retro tiene di più in curva e di meno sotto trazione."},
    {"convergenza_ant", "convergenza davanti", Reparto::gomme, 0.05, {-0.5, 0.5}, {-0.5, 0.5}, {-0.4, 0.4}, "Punte chiuse: più ferma sul dritto, e in appoggio la ruota esterna morde prima. Le gomme strisciano un poco.", "Punte aperte: in appoggio il volante va girato di più, e sul dritto l'auto cerca la strada. Le gomme strisciano un poco."},
    {"convergenza_post", "convergenza dietro", Reparto::gomme, 0.05, {-0.5, 0.5}, {-0.5, 0.5}, {-0.4, 0.4}, "Punte chiuse: il retro sta al suo posto, anche col gas a fondo in curva.", "Punte aperte: il retro gira più volentieri, fin troppo. Da usare con le molle."},
    {"incidenza", "incidenza dello sterzo", Reparto::gomme, 0.5, {-2, 3}, {-1, 2}, {-3, 3}, "Il volante torna da solo e pesa di più; sterzando, la ruota esterna si inclina dalla parte giusta.", "Volante leggero, che dice meno e torna meno."},

    {"altezza_ant", "altezza davanti", Reparto::molle, 5, {-30, 40}, {-60, 60}, {-30, 40}, "Più alta: più corsa per buche e atterraggi, meno rischio di toccare. Il peso si sposta di più.", "Più bassa: si corica meno, e a chi ha l'effetto suolo dà più carico; ma la corsa finisce prima e il fondo tocca."},
    {"altezza_post", "altezza dietro", Reparto::molle, 5, {-30, 40}, {-60, 60}, {-30, 40}, "Più alta: più corsa per buche e atterraggi. Più alta dietro che davanti, entra in curva più volentieri.", "Più bassa: si siede meno; ma la corsa finisce prima e la coda tocca sulle rampe."},
    {"molle_ant", "molle davanti", Reparto::molle, 5, {-30, 80}, {-30, 60}, {-40, 60}, "Più dure: meno beccheggio e rollio, risposte pronte; davanti tiene un po' meno e sul mosso saltella.", "Più morbide: il muso affonda e si corica, ma la ruota segue la strada e davanti tiene di più."},
    {"molle_post", "molle dietro", Reparto::molle, 5, {-30, 80}, {-30, 60}, {-40, 60}, "Più dure: si siede meno in accelerazione; il retro tiene un po' meno e l'auto gira più volentieri.", "Più morbide: il retro si appoggia e spinge meglio, soprattutto sul mosso."},
    {"barra_ant", "barra davanti", Reparto::molle, 10, {-100, 150}, {-100, 100}, {-100, 200}, "Più dura: si corica meno, e il peso in curva va sulla ruota esterna davanti: allarga di più.", "Più morbida: davanti tiene di più in curva, ma si corica."},
    {"barra_post", "barra dietro", Reparto::molle, 10, {-100, 150}, {-100, 100}, {-100, 200}, "Più dura: si corica meno, e in curva il retro si alleggerisce: allarga di meno, fino a girarsi.", "Più morbida: il retro sta più piantato, e davanti allarga."},
    {"incrocio", "peso incrociato", Reparto::molle, 0.5, {0, 0}, {0, 0}, {-3, 3}, "Più peso su anteriore sinistra e posteriore destra: tiene meglio a sinistra e peggio a destra.", "Più peso su anteriore destra e posteriore sinistra: tiene meglio a destra e peggio a sinistra."},

    {"compressione_ant", "compressione davanti", Reparto::ammortizzatori, 10, {-40, 80}, {-40, 60}, {-40, 80}, "Il muso affonda più piano in frenata e regge gli atterraggi; sulle buche la ruota picchia.", "La ruota sale svelta sulle buche, il muso affonda di colpo."},
    {"compressione_post", "compressione dietro", Reparto::ammortizzatori, 10, {-40, 80}, {-40, 60}, {-40, 80}, "Si siede più piano e regge gli atterraggi; sul mosso perde trazione.", "Trazione sul mosso; negli atterraggi arriva prima a fondo corsa."},
    {"estensione_ant", "estensione davanti", Reparto::ammortizzatori, 10, {-40, 80}, {-40, 60}, {-40, 80}, "Dopo un salto o un dosso il muso non rimbalza; se è troppa la ruota resta su e non tocca terra.", "La ruota torna giù in fretta, ma l'auto dondola dopo ogni dosso."},
    {"estensione_post", "estensione dietro", Reparto::ammortizzatori, 10, {-40, 80}, {-40, 60}, {-40, 80}, "Dopo un salto la coda non rilancia; se è troppa la ruota resta su e non spinge.", "La ruota torna giù in fretta, ma la coda dondola e negli atterraggi rilancia."},

    {"ripartizione", "frenata davanti", Reparto::trasmissione, 1, {-12, 10}, {-12, 10}, {-12, 10}, "Più freno davanti: in staccata sta dritta, ma le anteriori si fermano prima e scaldano.", "Più freno dietro: si ferma in meno spazio finché il retro non parte."},
    {"freni", "forza dei freni", Reparto::trasmissione, 5, {-20, 25}, {-20, 25}, {-20, 25}, "Pedale più pronto: le ruote arrivano prima al limite, e senza antibloccaggio si bloccano.", "Pedale più dolce, più facile da dosare."},
    {"finale", "rapporto finale", Reparto::trasmissione, 2, {-12, 18}, {-12, 18}, {-16, 16}, "Più corto: riprende e arrampica meglio, e finisce i giri prima.", "Più lungo: più velocità sul dritto, se il motore ce la fa a spingerla."},
    {"marcia", "marcia", Reparto::trasmissione, 2, {0, 0}, {0, 0}, {-12, 12}, "Più corta: più spinta in questa marcia.", "Più lunga: più velocità in questa marcia."},
    {"blocco_ant", "blocco davanti", Reparto::trasmissione, 5, {-100, 60}, {-100, 75}, {0, 0}, "Le due ruote davanti tirano insieme: trazione sul molle, e in curva l'auto va dritta.", "Libero: gira meglio, ma se una ruota si alza slitta quella."},
    {"blocco_centro", "blocco centrale", Reparto::trasmissione, 5, {-100, 100}, {-100, 100}, {0, 0}, "Davanti e dietro girano insieme: trazione sul molle e più peso nel girare sull'asfalto.", "Più libero: gira meglio, e la spinta scappa verso l'asse che slitta."},
    {"blocco_post", "blocco dietro", Reparto::trasmissione, 5, {-100, 100}, {-100, 100}, {-100, 100}, "Le due ruote dietro spingono insieme: trazione in uscita, più difficile da fermare se scivola.", "Più libero: entra in curva meglio, e la ruota interna slitta."},

    {"ala_ant", "ala davanti", Reparto::aria, 1, {0, 0}, {0, 0}, {0, 0}, "Più carico davanti, che cresce con la velocità: entra di più nelle curve veloci.", "Meno carico davanti: nelle curve veloci allarga, ma il retro è più fermo."},
    {"ala_post", "ala dietro", Reparto::aria, 1, {0, 0}, {0, 0}, {0, 0}, "Più carico dietro nelle curve veloci e in staccata; sul dritto frena.", "Più velocità sul dritto, e un retro più leggero quando si va forte."},
    {"turbo", "pressione del turbo", Reparto::aria, 0.05, {-0.3, 0.3}, {-0.3, 0.3}, {-0.4, 0.4}, "Più cavalli, che arrivano un poco più tardi; radiatori e olio sono quelli di prima, e in una gara lunga scalda.", "Meno cavalli, più pronti e più freschi."},
    {"benzina", "benzina alla partenza", Reparto::aria, 5, {0, 0}, {0, 0}, {0, 0}, "Più strada senza fermarsi, e più peso dove sta il serbatoio.", "Auto più leggera: ma se finisce, è finita."},
};
constexpr const char* NOMI[REPARTI] = {"Gomme e angoli", "Altezza e molle", "Ammortizzatori", "Freni e cambio", "Aria e motore", "Solo sua"};

bool e_marcia(const std::string& id) { return id.rfind("marcia_", 0) == 0; }
size_t numero_marcia(const std::string& id) { return static_cast<size_t>(std::atoi(id.c_str() + 7)); }

std::string cifre(double v, int n, bool segno = false) {
  char b[40];
  if (std::fabs(v) < 0.5 * std::pow(10.0, -n)) v = 0;
  std::snprintf(b, sizeof b, segno && v != 0 ? "%+.*f" : "%.*f", n, v);
  std::string s = b;
  for (auto& c : s) if (c == '.') c = ',';
  return s;
}
double sopra(const Scheda& s, size_t e) { return s.massa.totale * (e ? 1 - s.massa.anteriore : s.massa.anteriore) / 2 - s.geo.non_sospesa[e]; }      // kg che una molla regge
double pulsa(const Scheda& s, size_t e) { return 2 * PI * (e ? s.sos.frequenza_post : s.sos.frequenza_ant); }
double molla(const Scheda& s, size_t e) { const double w = pulsa(s, e); return sopra(s, e) * w * w; }      // N/m alla ruota
double barra(const Scheda& s, size_t e) { return molla(s, e) * s.sos.antirollio * (e ? 1 - s.sos.antirollio_ant : s.sos.antirollio_ant) * 2; }
double frena(const Scheda& s, size_t e) { return 2 * s.sos.smorzamento * sopra(s, e) * pulsa(s, e); }      // Ns/m, media fra salita e discesa
double chilo_per_litro(const Scheda& s) { return s.motore.find("metanolo") != std::string::npos ? METANOLO : BENZINA; }

// aggiunge peso in un punto dell'auto: totale, ripartizione e altezza del baricentro
void carica(Scheda& s, double kg, double dal_muso, double alto) {
  const double m = s.massa.totale + kg, dietro = (dal_muso - s.rob.muso) / s.dim.passo;
  s.massa.anteriore = limita((s.massa.totale * s.massa.anteriore + kg * (1 - dietro)) / m, 0.2, 0.8);
  s.massa.baricentro = (s.massa.totale * s.massa.baricentro + kg * alto) / m;
  s.massa.totale = m;
}
Vec3 serbatoio(const Scheda& s) {
  const auto& d = s.rob.parti[n_di(Pezzo::serbatoio)].dove;
  Vec3 c;
  for (const auto& p : d) c += p * (1.0 / static_cast<double>(d.size()));
  return d.empty() ? Vec3{0, 0.35, s.rob.muso + s.dim.passo * 0.6} : c;
}
// un'ala spinge dove sta, oltre l'asse: carica il suo e alleggerisce l'altro
void ala(Scheda& s, size_t e, double cz) {
  const double sbalzo = e ? std::max(0.0, s.dim.lunghezza - s.rob.muso - s.dim.passo) * 0.85 : s.rob.muso * 0.8, leva = sbalzo / s.dim.passo;
  (e ? s.aero.cz_post : s.aero.cz_ant) += cz * (1 + leva);
  (e ? s.aero.cz_ant : s.aero.cz_post) -= cz * leva;
}
}  // namespace

const char* nome(Reparto g) { return NOMI[static_cast<size_t>(g) % REPARTI]; }
bool voce_nota(const std::string& id) { return std::any_of(std::begin(CATALOGO), std::end(CATALOGO), [&](const Base& b) { return id == b.id; }); }
const Voce* trova(const std::vector<Voce>& v, const std::string& id) { for (const auto& q : v) if (q.id == id) return &q; return nullptr; }

std::vector<Voce> voci(const Scheda& s) {
  std::vector<Voce> v;
  const bool corsa = s.categoria == "endurance" || s.categoria == "monoposto", fuori = s.categoria == "fuoristrada";
  for (const Base& b : CATALOGO) {
    const std::string id = b.id;
    const double* c = corsa ? b.corsa : fuori ? b.fuori : b.strada;
    double da = c[0], a = c[1], passo = b.passo;
    if (corsa && b.reparto == Reparto::molle && passo == 5 && id.rfind("altezza", 0) == 0) passo = 2;      // le auto da corsa si regolano al millimetro
    const bool dietro = id.size() > 5 && id.rfind("_post") == id.size() - 5;
    for (const auto& q : s.officina.campi) if (q.id == id) { da = q.da; a = q.a; }
    if (id == "altezza_ant" || id == "altezza_post") {      // la corsa e il fondo mettono il loro limite
      da = std::max(da, -1000 * std::min(s.sos.corsa / 2 - 0.03, s.dim.luce - 0.04));
      a = std::min(a, 1000 * (s.sos.corsa / 2 - 0.02));
    } else if (id == "pressione_ant" || id == "pressione_post") da = std::max(da, -(s.gom.bar[dietro] - 0.4));
    else if (id == "ripartizione") { da = std::max(da, 5 - 100 * s.fre.ripartizione); a = std::min(a, 95 - 100 * s.fre.ripartizione); }
    else if (id.rfind("blocco_", 0) == 0) {
      const double ora = 100 * (id == "blocco_ant" ? s.tra.blocco_ant : id == "blocco_centro" ? s.tra.blocco_centro : s.tra.blocco_post);
      if (id != "blocco_post" && !s.tra.integrale) continue;
      if (id == "blocco_ant" && ora <= 0 && std::none_of(s.officina.campi.begin(), s.officina.campi.end(), [&](const auto& q) { return q.id == id; })) continue;      // chi davanti non ce l'ha, non ce l'ha
      da = std::max(da, -ora); a = std::min(a, 100 - ora);
    } else if (id == "turbo") { if (!s.mot.turbo) continue; da = std::max(da, 0.1 - s.mot.pressione); }
    else if (id == "benzina") {
      const double mezzo = s.rob.litri_benzina / 2;
      if (std::none_of(s.officina.campi.begin(), s.officina.campi.end(), [&](const auto& q) { return q.id == id; })) { da = -1000; a = 1000; }
      da = std::max(da, 5 - mezzo); a = std::min(a, mezzo);
    }
    if (id == "marcia") {
      bool detto = false;
      for (const auto& q : s.officina.campi) detto |= q.id == id;
      if (!corsa && !detto) continue;
      for (size_t i = 0; i < s.tra.marce.size(); ++i) {
        Voce w{"marcia_" + std::to_string(i + 1), std::to_string(i + 1) + "ª marcia", b.reparto, passo, static_cast<int>(std::ceil(da / passo - 1e-9)), static_cast<int>(std::floor(a / passo + 1e-9)), {}, b.piu, b.meno};
        if (w.da < w.a) v.push_back(std::move(w));
      }
      continue;
    }
    Voce w{id, b.nome, b.reparto, passo, static_cast<int>(std::ceil(da / passo - 1e-9)), static_cast<int>(std::floor(a / passo + 1e-9)), {}, b.piu, b.meno};
    if (w.da > 0) w.da = 0;
    if (w.a < 0) w.a = 0;
    if (w.da < w.a) v.push_back(std::move(w));
  }
  for (const auto& c : s.officina.scelte) v.push_back({c.id, c.nome, Reparto::sua, 1, 0, static_cast<int>(c.posizioni.size()) - 1, c.posizioni, c.nota, ""});
  return v;
}

Assetto entro(const Scheda& s, const Assetto& a, std::vector<std::string>* avvisi) {
  const auto tutte = voci(s);
  Assetto r;
  for (const auto& [id, n] : a.v) {
    const Voce* v = trova(tutte, id);
    if (!v) { if (avvisi) avvisi->push_back(id + ": su quest'auto non si regola"); continue; }
    const int q = std::clamp(n, v->da, v->a);
    if (q != n && avvisi) avvisi->push_back(v->nome + ": fuori campo, riportata al limite");
    r.metti(id, q);
  }
  return r;
}

Assetto da_misure(const Scheda& s, const std::map<std::string, double>& m, std::vector<std::string>* avvisi) {
  const auto tutte = voci(s);
  Assetto a;
  const auto una = [&](const std::string& id, double x) {
    const Voce* v = trova(tutte, id);
    if (!v) { if (avvisi) avvisi->push_back(id + ": su quest'auto non si regola"); return; }
    if (!std::isfinite(x)) return;
    const double scatti = std::clamp(x / v->passo, -1e6, 1e6);
    const int n = static_cast<int>(std::lround(scatti)), q = std::clamp(n, v->da, v->a);
    if (q != n && avvisi) avvisi->push_back(id + " = " + cifre(x, 2) + ": fuori campo, che va da " + cifre(v->da * v->passo, 2) + " a " + cifre(v->a * v->passo, 2));
    a.metti(id, q);
  };
  // prima quelle doppie, "molle" per davanti e dietro: poi chi dice "_ant" o "_post" vince
  for (const auto& [id, x] : m) if (!trova(tutte, id) && voce_nota(id + "_ant")) { una(id + "_ant", x); una(id + "_post", x); }
  for (const auto& [id, x] : m) if (trova(tutte, id) || !voce_nota(id + "_ant")) una(id, x);
  return a;
}

Scheda regola(const Scheda& s0, const Assetto& grezzo) {
  const Assetto a = grezzo.di_serie() ? grezzo : entro(s0, grezzo);
  if (a.di_serie()) return s0;
  Scheda s = s0;
  const auto tutte = voci(s0);
  const auto q = [&](const char* id) { const int n = a.di(id); if (!n) return 0.0; const Voce* v = trova(tutte, id); return v ? n * v->passo : 0.0; };
  const double k0[2] = {molla(s0, 0), molla(s0, 1)}, b0[2] = {barra(s0, 0), barra(s0, 1)}, c0[2] = {frena(s0, 0), frena(s0, 1)}, peso0[2] = {sopra(s0, 0), sopra(s0, 1)};
  double smorza = 1;

  // ciò che ha solo quest'auto
  for (const auto& c : s0.officina.scelte) {
    const int n = a.di(c.id);
    if (n <= 0 || static_cast<size_t>(n) >= c.effetti.size()) continue;
    s.reg.montate.emplace_back(c.id, n);
    for (const auto& [che, x] : c.effetti[static_cast<size_t>(n)]) {
      if (che == "coppia") { for (auto& p : s.mot.coppia) p.second *= x; }
      else if (che == "coppia_alta") {              // solo da metà giri in su
        std::vector<std::pair<double, double>> curva;
        for (double g = s.mot.coppia.front().first; g < s.mot.coppia.back().first; g += 250) curva.emplace_back(g, s.coppia_a(g));
        curva.push_back(s.mot.coppia.back());
        for (auto& p : curva) p.second *= mescola(1.0, x, satura((p.first / s.mot.limitatore - 0.45) / 0.3));
        s.mot.coppia = std::move(curva);
      }
      else if (che == "cx") s.aero.cx = std::max(0.05, s.aero.cx + x);
      else if (che == "cz_ant") s.aero.cz_ant += x;
      else if (che == "cz_post") s.aero.cz_post += x;
      else if (che == "massa") carica(s, x, s.rob.muso + s.dim.passo * 0.5, s.massa.baricentro);
      else if (che == "finale") s.tra.finale *= x;
      else if (che == "ammortizzatori") smorza *= x;
      else if (che == "blocco_ant") s.tra.blocco_ant = x;
      else if (che == "blocco_centro") s.tra.blocco_centro = x;
      else if (che == "blocco_post") s.tra.blocco_post = x;
      else if (che == "ritardo") s.mot.ritardo *= x;
      else if (che == "limitatore") s.mot.limitatore = std::max(s.mot.minimo + 500, s.mot.limitatore * x);
      else if (che == "cambiata") s.tra.cambiata *= x;
      else if (che == "abs") s.fre.abs = x > 0.5;
      else if (che == "presa") s.gom.mu *= x;
      else if (che == "terra") s.gom.sterrato *= x;
      else if (che == "neve") s.gom.ghiaccio *= x;
      else if (che == "erba") s.gom.erba *= x;
      else if (che == "usura") s.rob.usura_gomma *= x;
      else if (che == "bagnato") s.gom.bagnato = std::min(1.0, s.gom.bagnato * x);
      else if (che == "drena") s.gom.drena = std::max(0.0, s.gom.drena + x);
      else if (che == "raffredda") s.rob.margine_termico *= x;
      else if (che == "fondo") { s.rob.fondo.a *= x; s.rob.fondo.b *= x; }
      else if (che == "fino_a") { s.reg.fino_a = x / 3.6; s.reg.oltre[0] = s0.tra.blocco_ant; s.reg.oltre[1] = s0.tra.blocco_centro; s.reg.oltre[2] = s0.tra.blocco_post; }
    }
  }
  // la benzina, dove sta il serbatoio
  if (const double l = q("benzina"); l != 0) {
    const Vec3 dove = serbatoio(s0);
    carica(s, l * chilo_per_litro(s0), dove.z, dove.y);
    s.rob.partenza = limita(0.5 + l / s0.rob.litri_benzina, 0, 1);
  }

  // molle, barre, ammortizzatori. La scheda li tiene come frequenze e frazioni: qui contano in N/m, così cambiando il peso o la molla il resto sta fermo
  const char *M[] = {"molle_ant", "molle_post"}, *B[] = {"barra_ant", "barra_post"}, *C[] = {"compressione_ant", "compressione_post"}, *E[] = {"estensione_ant", "estensione_post"}, *H[] = {"altezza_ant", "altezza_post"};
  double k1[2], b1[2];
  bool barre = false;
  for (size_t e = 0; e < 2; ++e) {
    const double dm = q(M[e]), peso = sopra(s, e);
    const bool cambia = dm != 0 || s.massa.totale != s0.massa.totale;
    k1[e] = k0[e] * (1 + dm / 100);
    b1[e] = b0[e] * std::max(0.0, 1 + q(B[e]) / 100);
    barre |= cambia || b1[e] != b0[e];
    if (cambia) (e ? s.sos.frequenza_post : s.sos.frequenza_ant) = std::sqrt(k1[e] / peso) / (2 * PI);
    const double stesso = cambia ? c0[e] / frena(s, e) : 1;
    s.reg.comprime[e] = stesso * smorza * (1 + q(C[e]) / 100);
    s.reg.estende[e] = stesso * smorza * (1 + q(E[e]) / 100);
    const double mm = q(H[e]);
    s.reg.alza[e] = mm / 1000 - (peso != peso0[e] ? (peso - peso0[e]) * GRAVITA / k1[e] : 0);
    s.reg.alza[e] = limita(s.reg.alza[e], -(s0.sos.corsa / 2 - 0.02), s0.sos.corsa / 2 - 0.012);
    // abbassandosi, il centro attorno a cui il treno si corica scende con l'auto; coi McPherson scende di più [S]
    if (s.reg.alza[e] != 0) s.geo.centro_rollio[e] = limita(s.geo.centro_rollio[e] + s.reg.alza[e] * (s0.geo.schema[e] == "mcpherson" ? 1.7 : s0.geo.schema[e] == "ponte_rigido" ? 0.4 : 1.0), -0.3, 0.8);
  }
  if (barre) {
    const double u = b1[0] / k1[0] / 2, v = b1[1] / k1[1] / 2;
    s.sos.antirollio = u + v;
    s.sos.antirollio_ant = u + v > 0 ? u / (u + v) : 0.5;
  }
  s.reg.incrocio = q("incrocio") / 100;

  // gomme e angoli
  const char *P[] = {"pressione_ant", "pressione_post"}, *K[] = {"campanatura_ant", "campanatura_post"}, *T[] = {"convergenza_ant", "convergenza_post"};
  for (size_t e = 0; e < 2; ++e) {
    if (const double x = q(P[e]); x != 0) {
      s.reg.gonfia[e] = std::max(0.15, 1 + x / s0.gom.bar[e]);
      s.geo.gomma[e] *= 0.2 + 0.8 * s.reg.gonfia[e];       // la carcassa regge un quinto del peso, l'aria il resto
    }
    if (const double x = q(K[e]); x != 0) { s.reg.campanatura[e] = x / GRADI; s.geo.campanatura[e] += x / GRADI; }
    if (const double x = q(T[e]); x != 0) s.geo.convergenza[e] += x / GRADI;
  }
  if (const double x = q("incidenza"); x != 0) s.geo.incidenza += x / GRADI;

  // freni e trasmissione
  if (const double x = q("ripartizione"); x != 0) s.fre.ripartizione = limita(s.fre.ripartizione + x / 100, 0.02, 0.98);
  if (const double x = q("freni"); x != 0) s.fre.coppia_massima *= 1 + x / 100;
  if (const double x = q("finale"); x != 0) s.tra.finale *= 1 + x / 100;
  for (size_t i = 0; i < s.tra.marce.size(); ++i) {
    if (const double x = q(("marcia_" + std::to_string(i + 1)).c_str()); x != 0) s.tra.marce[i] *= 1 + x / 100;
    if (i) s.tra.marce[i] = std::min(s.tra.marce[i], s.tra.marce[i - 1] * 0.97);        // una marcia dopo l'altra, sempre
  }
  for (const auto& [id, b] : {std::pair<const char*, double*>{"blocco_ant", &s.tra.blocco_ant}, {"blocco_centro", &s.tra.blocco_centro}, {"blocco_post", &s.tra.blocco_post}})
    if (const double x = q(id); x != 0 && *b <= 1) *b = satura(*b + x / 100);      // un innesto a denti non si regola

  // ali
  for (size_t e = 0; e < 2; ++e)
    if (const double g = q(e ? "ala_post" : "ala_ant"); g != 0) {
      ala(s, e, s0.officina.ala_cz[e] * g);
      s.aero.cx = std::max(0.05, s.aero.cx + s0.officina.ala_cx[e] * g);
      s.reg.ala[e] = g / GRADI;
    }
  // turbo: la coppia va con la pressione assoluta, ma solo dove la turbina gira; ciò che il motore dà senza turbo resta com'era
  if (const double x = q("turbo"); x != 0) {
    const double m = (1 + s0.mot.pressione + x) / (1 + s0.mot.pressione);
    std::vector<std::pair<double, double>> curva;
    for (double g = s.mot.coppia.front().first; g < s.mot.coppia.back().first; g += 200) curva.emplace_back(g, s.coppia_a(g));
    curva.push_back(s.mot.coppia.back());
    for (auto& p : curva) p.second *= mescola(1.0, m, satura((p.first - s.mot.soglia * 0.7) / (s.mot.piena - s.mot.soglia * 0.7)));
    s.mot.coppia = std::move(curva);
    s.mot.pressione += x;
    s.mot.base = limita(s.mot.base / m, 0.05, 1);
    s.mot.ritardo *= std::pow(m, 1.5);
  }
  if (s.potenza_massima() != s0.potenza_massima()) s.rob.potenza_serie = s0.potenza_massima();      // i radiatori sono quelli di prima
  return s;
}

double misura_di(const Scheda& s, const Voce& v, int n) {
  const std::string& id = v.id;
  const double x = n * v.passo;
  const size_t e = id.size() > 5 && id.rfind("_post") == id.size() - 5;
  if (v.reparto == Reparto::sua) return n;
  if (id.rfind("pressione_", 0) == 0) return s.gom.bar[e] + x;
  if (id.rfind("campanatura_", 0) == 0) return s.geo.campanatura[e] * GRADI + x;
  if (id.rfind("convergenza_", 0) == 0) return s.geo.convergenza[e] * GRADI + x;
  if (id == "incidenza") return s.geo.incidenza * GRADI + x;
  if (id.rfind("altezza_", 0) == 0) return s.dim.luce * 1000 + x;
  if (id.rfind("molle_", 0) == 0) return molla(s, e) * (1 + x / 100) / 1000;
  if (id.rfind("barra_", 0) == 0) return barra(s, e) * (1 + x / 100) / 1000;
  if (id.rfind("compressione_", 0) == 0) return frena(s, e) * 2 / (1 + s.sos.ritorno) * (1 + x / 100) / 1000;
  if (id.rfind("estensione_", 0) == 0) return frena(s, e) * 2 * s.sos.ritorno / (1 + s.sos.ritorno) * (1 + x / 100) / 1000;
  if (id == "incrocio") return 50 + x;
  if (id == "ripartizione") return s.fre.ripartizione * 100 + x;
  if (id == "freni") return s.fre.coppia_massima * (1 + x / 100);
  if (id == "finale") return s.tra.finale * (1 + x / 100);
  if (e_marcia(id)) { const size_t i = numero_marcia(id); return i >= 1 && i <= s.tra.marce.size() ? s.tra.marce[i - 1] * (1 + x / 100) : 0; }
  if (id.rfind("blocco_", 0) == 0) return 100 * (id == "blocco_ant" ? s.tra.blocco_ant : id == "blocco_centro" ? s.tra.blocco_centro : s.tra.blocco_post) + x;
  if (id == "turbo") return s.mot.pressione + x;
  if (id == "benzina") return s.rob.litri_benzina / 2 + x;
  return x;                                        // le ali: gradi dalla posizione di serie
}

std::string valore(const Scheda& s, const Voce& v, int n) {
  const double x = misura_di(s, v, n);
  const std::string& id = v.id;
  if (!v.posizioni.empty()) return v.posizioni[static_cast<size_t>(std::clamp(n, 0, static_cast<int>(v.posizioni.size()) - 1))];
  if (id.rfind("pressione_", 0) == 0 || id == "turbo") return cifre(x, 2) + " bar";
  if (id.rfind("campanatura_", 0) == 0 || id.rfind("convergenza_", 0) == 0) return cifre(x, 2, true) + "°";
  if (id == "incidenza") return cifre(x, 1) + "°";
  if (id.rfind("ala_", 0) == 0) return cifre(x, 0, true) + "°";
  if (id.rfind("altezza_", 0) == 0) return cifre(x, 0) + " mm";
  if (id.rfind("molle_", 0) == 0 || id.rfind("barra_", 0) == 0) return x < 0.05 ? "staccata" : cifre(x, x < 100 ? 1 : 0) + " N/mm";
  if (id.rfind("compressione_", 0) == 0 || id.rfind("estensione_", 0) == 0) return cifre(x, 2) + " kNs/m";
  if (id == "incrocio") return cifre(x, 1) + "%";
  if (id == "ripartizione" || id.rfind("blocco_", 0) == 0) return cifre(x, 0) + "%";
  if (id == "freni") return cifre(x, 0) + " Nm";
  if (id == "finale" || e_marcia(id)) return cifre(x, 2) + " : 1";
  if (id == "benzina") return cifre(x, 0) + " l";
  return cifre(x, 1);
}

std::vector<std::string> effetti_di(const Scheda& s, const std::string& scelta, int posizione) {
  std::vector<std::string> r;
  for (const auto& c : s.officina.scelte) {
    if (c.id != scelta || posizione < 0 || static_cast<size_t>(posizione) >= c.effetti.size()) continue;
    for (const auto& [k, x] : c.effetti[static_cast<size_t>(posizione)]) {
      const auto per = [&](const char* n) { r.push_back(std::string(n) + " " + cifre((x - 1) * 100, 0, true) + "%"); };
      const auto blocco = [&](const char* n) { r.push_back(std::string(n) + (x > 0.95 ? " bloccato" : " al " + cifre(x * 100, 0) + "%")); };
      if (k == "coppia") per("coppia"); else if (k == "coppia_alta") per("coppia agli alti giri");
      else if (k == "cx") r.push_back("resistenza dell'aria " + cifre(100 * x / s.aero.cx, 0, true) + "%");
      else if (k == "cz_ant" || k == "cz_post") r.push_back(std::string(k == "cz_ant" ? "carico davanti" : "carico dietro") + " a 200 km/h " + cifre(-x * 0.5 * 1.2 * s.aero.area * 3086.4 / GRAVITA, 0, true) + " kg");
      else if (k == "massa") r.push_back("peso " + cifre(x, 0, true) + " kg");
      else if (k == "finale") r.push_back(x > 1 ? "rapporti più corti del " + cifre((x - 1) * 100, 0) + "%" : "rapporti più lunghi del " + cifre((1 - x) * 100, 0) + "%");
      else if (k == "ammortizzatori") per("ammortizzatori"); else if (k == "ritardo") per("ritardo del turbo"); else if (k == "limitatore") per("giri massimi"); else if (k == "cambiata") per("tempo di cambiata");
      else if (k == "blocco_ant") blocco("differenziale davanti"); else if (k == "blocco_centro") blocco("differenziale centrale"); else if (k == "blocco_post") blocco("differenziale dietro");
      else if (k == "fino_a") r.push_back("solo fino a " + cifre(x, 0) + " km/h");
      else if (k == "abs") r.push_back(x > 0.5 ? "con ABS" : "senza ABS");
      else if (k == "presa") per("presa"); else if (k == "terra") per("sulla terra"); else if (k == "neve") per("sul ghiaccio"); else if (k == "erba") per("sull'erba"); else if (k == "usura") per("durata delle gomme"); else if (k == "bagnato") per("sul bagnato"); else if (k == "drena") r.push_back("manda via " + cifre(x, 1, true) + " mm d'acqua"); else if (k == "raffredda") per("raffreddamento"); else if (k == "fondo") per("robustezza del fondo");
    }
  }
  return r;
}

double forza_ammortizzatore(const Scheda& s, size_t asse, double v) {
  const double av = std::fabs(v), piega = av < GINOCCHIO ? av : GINOCCHIO + (av - GINOCCHIO) * s.sos.digressivo;
  return frena(s, asse) * (v > 0 ? 2 * s.reg.comprime[asse] : 2 * s.sos.ritorno * s.reg.estende[asse]) / (1 + s.sos.ritorno) * segno(v) * piega;
}

double autonomia(const Scheda& s) {
  const double litri = s.rob.litri_benzina * s.rob.partenza, a_pieno = s.potenza_massima() * 0.62 * 1e-7 + 0.0004;      // in gara il gas è giù per quasi due terzi del tempo
  return litri / a_pieno * s.attese.velocita_massima / 3.6 * 0.55 / 1000;
}

// ---- il file -------------------------------------------------------------------------------------------------------
Assetto a_parole(const Scheda& s, const std::string& come) {
  for (const auto& p : s.officina.pronti) if (p.nome == come) return da_misure(s, {p.voci.begin(), p.voci.end()});
  std::map<std::string, double> m;
  std::istringstream i(come);
  std::string w;
  while (i >> w) { const size_t u = w.find('='); if (u == std::string::npos) throw std::runtime_error(come + ": non è un assetto pronto di " + s.id + ", né un elenco di voce=valore"); m[w.substr(0, u)] = std::atof(w.c_str() + u + 1); }
  return da_misure(s, m);
}

std::string scrivi_assetto(const Scheda& s, const AssettoSalvato& q) {
  const auto pulito = [](std::string t) { for (auto& c : t) if (c == '"' || c == '\\' || static_cast<unsigned char>(c) < 32) c = '\''; return t; };
  const auto tutte = voci(s);
  std::string t = "# Assetto per Stunts: " + s.nome + "\n# Ogni riga dice quanto si cambia rispetto alla serie; accanto, come viene.\nauto = \"" + s.id + "\"\nnome = \"" + pulito(q.nome) + "\"\n";
  if (!q.nota.empty()) t += "nota = \"" + pulito(q.nota) + "\"\n";
  t += "\n[voci]\n";
  for (const auto& v : tutte)
    if (const int n = q.a.di(v.id)) {
      char b[200];
      std::snprintf(b, sizeof b, "%-18s = %+g", v.id.c_str(), n * v.passo);
      t += std::string(b) + "    # " + v.nome + ": " + valore(s, v, n) + "\n";
    }
  return t;
}

AssettoSalvato leggi_assetto(const std::string& testo, const Scheda& s, const std::string& da) {
  if (testo.size() > 20000) throw std::runtime_error(da + ": troppo lungo per essere un assetto");
  toml::table t;
  try { t = toml::parse(testo); }
  catch (const toml::parse_error& e) { throw std::runtime_error(da + ":" + std::to_string(e.source().begin.line) + ": " + std::string(e.description())); }
  AssettoSalvato r;
  r.auto_ = t["auto"].value_or(std::string());
  const auto* v = t["voci"].as_table();
  if (r.auto_.empty() || !v) throw std::runtime_error(da + ": non è un assetto");
  if (r.auto_ != s.id) throw std::runtime_error(da + ": è per " + r.auto_.substr(0, 8) + ", non per " + s.id);
  const auto parola = [&](const char* k, size_t massimo) { std::string q = t[k].value_or(std::string()); std::erase_if(q, [](char c) { return static_cast<unsigned char>(c) < 32; }); if (q.size() > massimo) q.resize(massimo); while (!q.empty() && (static_cast<unsigned char>(q.back()) & 0xC0) == 0x80) q.pop_back(); if (!q.empty() && static_cast<unsigned char>(q.back()) >= 0xC0) q.pop_back(); return q; };
  r.nome = parola("nome", 24); r.nota = parola("nota", 240);
  std::map<std::string, double> m;
  for (const auto& [k, x] : *v) { const auto n = x.value<double>(); if (!n) { r.avvisi.push_back(std::string(k.str()) + ": serve un numero"); continue; } m[std::string(k.str())] = *n; }
  r.a = da_misure(s, m, &r.avvisi);
  return r;
}

// ---- il capomeccanico ----------------------------------------------------------------------------------------------
const std::vector<Consiglio>& consigli() {
  static const std::vector<Consiglio> C = {
      {"In curva allarga", "Il muso scivola prima del retro: gli do più presa davanti e un po' meno dietro.", {{"barra_ant", -20}, {"barra_post", 20}, {"campanatura_ant", -0.5}, {"ala_ant", 1}}},
      {"In curva si gira", "Il retro scivola prima del muso: lo pianto a terra, e carico di più davanti.", {{"barra_post", -20}, {"barra_ant", 20}, {"convergenza_post", 0.05}, {"campanatura_post", -0.25}, {"ala_post", 1}}},
      {"Si corica troppo", "Barre e molle più dure: meno rollio, risposte più svelte.", {{"barra_ant", 30}, {"barra_post", 30}, {"molle_ant", 10}, {"molle_post", 10}}},
      {"Dopo i salti rimbalza", "Più freno in estensione, così le molle non la rilanciano, e un po' di corsa in più.", {{"estensione_ant", 20}, {"estensione_post", 20}, {"altezza_ant", 5}, {"altezza_post", 5}}},
      {"Atterrando tocca il fondo", "Più alta, più dura e più frenata in compressione: la corsa basta per la botta.", {{"altezza_ant", 10}, {"altezza_post", 10}, {"molle_ant", 10}, {"molle_post", 10}, {"compressione_ant", 20}, {"compressione_post", 20}}},
      {"Su terra e neve non morde", "Gomme più sgonfie, molle e barre più morbide: le ruote seguono il fondo.", {{"pressione_ant", -0.2}, {"pressione_post", -0.2}, {"molle_ant", -10}, {"molle_post", -10}, {"barra_ant", -20}, {"barra_post", -20}, {"altezza_ant", 5}, {"altezza_post", 5}}},
      {"In frenata il retro scappa", "Sposto un po' di freno davanti e chiudo le punte dietro.", {{"ripartizione", 3}, {"convergenza_post", 0.05}, {"compressione_ant", 10}}},
      {"Slitta in uscita di curva", "Il retro si appoggia meglio: molle e barra più morbide dietro, e più bloccaggio.", {{"molle_post", -10}, {"barra_post", -20}, {"blocco_post", 10}, {"campanatura_post", 0.25}}},
      {"Manca velocità sul dritto", "Rapporto più lungo, gomme più dure e meno ala: resta da vedere se il motore ce la fa.", {{"finale", -4}, {"pressione_ant", 0.1}, {"pressione_post", 0.1}, {"ala_ant", -1}, {"ala_post", -2}}},
      {"Manca spunto", "Rapporto più corto e meno benzina: riparte prima, e finisce i giri prima.", {{"finale", 6}, {"benzina", -15}, {"turbo", 0.05}}},
  };
  return C;
}

namespace {
// da zero a cento, a mente: un punto con la sua coppia, i suoi rapporti, l'aderenza di chi spinge e il tempo delle cambiate
double stima_cento(const Scheda& s) {
  const auto su = s.giri_di_cambiata();
  const double m = s.massa.totale, r = s.gom.raggio_post, L = s.dim.passo, h = s.altezza_baricentro();
  double v = 0, t = 0, folle = 0;
  size_t g = 0;
  constexpr double DT = 0.01;
  while (v < 100 / 3.6 && t < 40) {
    const double k = s.tra.marce[g] * s.tra.finale, giri = v / r * k * 30 / PI;
    if (folle <= 0 && giri > su[g] && g + 1 < s.tra.marce.size()) { ++g; folle = s.tra.cambiata; }
    double f = 0;
    if (folle > 0) folle -= DT;
    else {
      const double spinta = s.coppia_a(std::max(giri, s.giri_potenza() * 0.55)) * k * s.tra.rendimento / r;      // in partenza la frizione tiene su i giri
      const double presa = s.tra.integrale ? s.gom.mu * m * GRAVITA : s.gom.mu * m * GRAVITA * (1 - s.massa.anteriore) / std::max(0.3, 1 - s.gom.mu * h / L);
      f = std::min(spinta, presa * (spinta > presa ? 0.92 : 1.0));
    }
    v = std::max(0.0, v + (f - 0.6 * s.aero.area * s.aero.cx * v * v - m * GRAVITA * 0.013) / m * DT);
    t += DT;
  }
  return t;
}
}  // namespace

Assetto ascolta(const Scheda& s, const Assetto& a, const Consiglio& c, std::vector<std::string>* fatto) {
  const auto tutte = voci(s);
  Assetto r = a;
  for (const auto& [id, x] : c.tocca) {
    const Voce* v = trova(tutte, id);
    if (!v) continue;
    const int prima = a.di(id);
    int n = std::clamp(prima + static_cast<int>(std::lround(x / v->passo)), v->da, v->a);
    if (id == "finale" && x > 0) {                 // si accorcia fin dove serve davvero: non se poi si pattina, o se cade una cambiata in più
      double meglio = 1e9;
      int scelto = prima;
      for (int q = prima; q <= n; ++q) { Assetto y = r; y.metti(id, q); if (const double e = stima_cento(regola(s, y)); e < meglio - 0.02) { meglio = e; scelto = q; } }
      n = scelto;
    }
    if (n == prima) continue;
    r.metti(id, n);
    if (fatto) fatto->push_back(v->nome + " " + valore(s, *v, n));
  }
  return r;
}

}  // namespace nucleo

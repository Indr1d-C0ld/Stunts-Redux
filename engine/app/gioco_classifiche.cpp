#include "gioco_classifiche.hpp"

#include <algorithm>
#include <cmath>

#include "cornici.hpp"
#include "gioco_schermo_campionato.hpp"
#include "grafica/regia.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;
using comandi::Fonte;

std::vector<Classifiche::Riga> Classifiche::di(const std::string& p, const std::string& a) const {
  std::map<std::string, Riga> m;
  const auto metti = [&](const Riga& r) { auto [i, nuovo] = m.try_emplace(r.pilota, r); if (!nuovo && r.tempo < i->second.tempo) i->second = r; };
  if (const auto i = rivali.per_pista.find(p); i != rivali.per_pista.end())
    for (const auto& q : i->second) if (q.tempo > 0 && (a.empty() || q.auto_ == a)) metti({q.pilota, q.auto_, q.tempo, q.rimesse, 0});
  for (auto i = miei.lower_bound(p + " "); i != miei.end() && i->first.rfind(p + " ", 0) == 0; ++i) {
    const std::string s = i->first.substr(p.size() + 1);
    if (i->second > 0 && s.find_first_of("~*") == std::string::npos && (a.empty() || s == a)) metti({"", s, i->second, 0, 0});
  }
  std::vector<Riga> v;
  for (auto& [k, r] : m) v.push_back(r);
  std::stable_sort(v.begin(), v.end(), [](const Riga& x, const Riga& y) { return x.tempo < y.tempo; });
  for (size_t i = 0; i < v.size(); ++i) v[i].posto = static_cast<int>(i) + 1;
  return v;
}
std::vector<Classifiche::Totale> Classifiche::generale(const std::vector<std::string>& piste, const std::string& a) const {
  static constexpr int PUNTI[] = {10, 7, 5, 4, 3, 2, 1};
  std::map<std::string, Totale> m;
  m[""];                                           // chi gioca c'è sempre, anche senza tempi
  for (const auto& p : piste) for (const auto& r : di(p, a)) {
    auto& t = m[r.pilota];
    t.punti += r.posto <= 7 ? PUNTI[r.posto - 1] : 0; t.prime += r.posto == 1; t.podi += r.posto <= 3; ++t.piste;
  }
  std::vector<Totale> v;
  for (auto& [k, t] : m) { t.pilota = k; v.push_back(t); }
  std::stable_sort(v.begin(), v.end(), [](const Totale& x, const Totale& y) { return x.punti != y.punti ? x.punti > y.punti : x.prime > y.prime; });
  for (size_t i = 0; i < v.size(); ++i) v[i].posto = static_cast<int>(i) + 1;
  return v;
}

namespace {
std::uint8_t metallo(int p) { return p == 1 ? tinta(ARANCIO, 13) : p == 2 ? tinta(GRIGIO, 13) : p == 3 ? tinta(ARANCIO, 9) : SPENTO; }
std::string secondi(double d) { return (d < 0 ? "−" : "+") + (std::fabs(d) >= 60 ? tempo_testo(std::fabs(d)) : virgola(std::fabs(d), 2) + " s"); }
const Classifiche::Riga* mia(const std::vector<Classifiche::Riga>& v) { for (const auto& r : v) if (r.pilota.empty()) return &r; return nullptr; }
}  // namespace

std::string SchermoClassifiche::breve(const std::string& id) const { for (const auto& s : *m_.garage) if (s.id == id) return s.breve; return id; }
std::string SchermoClassifiche::nome(const std::string& p) const { if (p.empty()) return "Tu"; for (const auto& s : *m_.piloti) if (s.id == p) return s.nome; return p; }

void SchermoClassifiche::apri(Classifiche c, size_t pista, const std::string& a) {
  c_ = std::move(c);
  quali_.clear();
  for (size_t i = 0; i < m_.piste->size(); ++i) if (c_.rivali.per_pista.contains((*m_.piste)[i].chiave)) quali_.push_back(i);
  scelta_ = 0;
  for (size_t i = 0; i < quali_.size(); ++i) if (quali_[i] == pista) scelta_ = i;
  filtro_ = -1;
  if (!a.empty()) for (size_t i = 0; i < m_.garage->size(); ++i) if ((*m_.garage)[i].id == a) filtro_ = static_cast<int>(i);
  rifai();
}
void SchermoClassifiche::rifai() {
  righe_.clear();
  std::vector<std::string> p;
  for (const size_t i : quali_) { p.push_back((*m_.piste)[i].chiave); righe_.push_back(c_.di(p.back(), sigla())); }
  tot_ = c_.generale(p, sigla());
}

SchermoClassifiche::Esito SchermoClassifiche::passo(const Tasti& t, double dt) {
  tempo_ += dt;
  const size_t n = quali_.size();
  const int a = static_cast<int>(m_.garage->size());
  if (n && t.su) scelta_ = (scelta_ + n - 1) % n;
  if (n && t.giu) scelta_ = (scelta_ + 1) % n;
  if (t.sinistra || t.destra) { filtro_ = (filtro_ + 1 + (t.destra ? 1 : a)) % (a + 1) - 1; rifai(); }
  if (t.battuto("Tab") || t.colpo(Fonte::rb) || t.colpo(Fonte::nord)) pagina_ = (pagina_ + 1) % 3;
  if (t.colpo(Fonte::lb)) pagina_ = (pagina_ + 2) % 3;
  if (t.indietro) return Esito::esci;
  if (t.conferma && n && pagina_ < 2) return Esito::corri;
  return Esito::resta;
}

void SchermoClassifiche::disegna(Tela& t, const Scritte& sc) {
  t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.6, 0.8);
  f_.titolo.disegna(t, 32, 20, "CLASSIFICHE", ORO, Allinea::sinistra, NERO);
  static constexpr const char* P[] = {"per pista", "per auto", "generale"};
  for (int i = 0; i < 3; ++i) { if (i == pagina_) t.rettangolo(250 + i * 104 + 24, 26, 98, 20, tinta(ARANCIO, 5)); f_.medio.disegna(t, 299 + i * 104 + 24, 31, P[i], i == pagina_ ? BIANCO : SPENTO, Allinea::centro); }
  const std::string f = filtro_ < 0 ? "tutte le auto" : breve(sigla());
  f_.grande.disegna(t, 912, 27, f, BIANCO, Allinea::destra, NERO);
  t.poligono({{928, 34}, {920, 28}, {920, 40}}, ORO); { const double x = 912 - f_.grande.misura(f) - 16; t.poligono({{x, 34}, {x + 8, 28}, {x + 8, 40}}, ORO); }
  if (quali_.empty()) { lastra(t, 24, 62, 912, 428); f_.grande.disegna(t, LARGO / 2, 260, "i tempi degli avversari non ci sono", SPENTO, Allinea::centro); }
  else if (pagina_ == 0) disegna_pista(t);
  else if (pagina_ == 1) disegna_auto(t);
  else disegna_generale(t);
  f_.piccolo.disegna(t, LARGO / 2, 512, (pagina_ < 2 ? "su e giù: pista     " : "") + std::string("sinistra e destra: auto     ") + (sc.pad ? "RB" : "Tab") + ": pagina     " + (pagina_ < 2 ? sc.conferma + ": corri qui     " : "") + sc.indietro + ": indietro", CHIARO, Allinea::centro);
}

void SchermoClassifiche::disegna_pista(Tela& t) {
  lastra(t, 24, 62, 280, 428);
  const int n = static_cast<int>(quali_.size()), vis = 17, da = std::clamp(static_cast<int>(scelta_) - vis / 2, 0, std::max(0, n - vis));
  for (int i = 0; i < vis && da + i < n; ++i) {
    const auto k = static_cast<size_t>(da + i);
    const bool q = k == scelta_;
    if (q) t.rettangolo(32, 69 + i * 24, 266, 22, tinta(ARANCIO, 5));
    f_.medio.disegna(t, 44, 75 + i * 24, (*m_.piste)[quali_[k]].titolo.substr(0, 20), q ? BIANCO : CHIARO);
    if (const auto* r = mia(righe_[k])) f_.medio.disegna(t, 288, 75 + i * 24, std::to_string(r->posto) + "º", q ? BIANCO : metallo(r->posto), Allinea::destra);
  }
  const auto& p = (*m_.piste)[quali_[scelta_]];
  const auto& v = righe_[scelta_];
  const Anteprima& a = m_.anteprima(quali_[scelta_]);
  lastra(t, 320, 62, 616, 428);
  disegna_pianta(t, a, 806, 78, 114, tempo_);
  f_.titolo.disegna(t, 338, 72, p.titolo, ORO, Allinea::sinistra, NERO);
  f_.medio.disegna(t, 338, 104, std::string(nome_scenario(a.scenario)) + ", " + virgola(a.lunghezza / 1000, 1) + " km", CHIARO);
  const auto* io = mia(v);
  std::string detto = io ? io->posto == 1 ? "nessuno qui è più veloce di te" : "per salire di un posto mancano " + virgola(io->tempo - v[static_cast<size_t>(io->posto - 2)].tempo, 2) + " s" : filtro_ < 0 ? "qui non hai ancora un tempo" : "qui non hai ancora un tempo con quest'auto";
  f_.medio.disegna(t, 338, 124, detto, io ? io->posto == 1 ? tinta(VERDE, 12) : BIANCO : SPENTO);
  int y = 204;
  const int alta = std::min(38, 284 / std::max<int>(1, static_cast<int>(v.size())));
  if (v.empty()) f_.medio.disegna(t, 338, 230, "con quest'auto nessuno arriva in fondo", SPENTO);
  for (const auto& r : v) {
    if (r.pilota.empty()) t.rettangolo(326, y - 1, 604, alta - 2, tinta(ARANCIO, 4));
    f_.grande.disegna(t, 366, y + alta / 2 - 9, std::to_string(r.posto), metallo(r.posto), Allinea::destra, NERO);
    disegna_volto(t, *m_.album, *m_.icone, r.pilota, 380, y, alta - 4);
    f_.medio.disegna(t, 464, y + alta / 2 - 13, nome(r.pilota), r.pilota.empty() ? ORO : BIANCO, Allinea::sinistra, NERO);
    f_.piccolo.disegna(t, 464, y + alta / 2 + 3, r.rimesse == 0 ? breve(r.auto_) : breve(r.auto_) + (r.rimesse == 1 ? ", una rimessa" : ", " + std::to_string(r.rimesse) + " rimesse"), r.pilota.empty() ? CHIARO : SPENTO);
    f_.grande.disegna(t, 800, y + alta / 2 - 9, tempo_testo(r.tempo), BIANCO, Allinea::destra, NERO);
    if (r.posto > 1) f_.medio.disegna(t, 916, y + alta / 2 - 7, secondi(r.tempo - v[0].tempo), CHIARO, Allinea::destra);
    y += alta;
  }
  // fuori classifica: i propri tempi con un assetto o con una mod
  double as = 0, mo = 0;
  for (auto i = c_.miei.lower_bound(p.chiave + " "); i != c_.miei.end() && i->first.rfind(p.chiave + " ", 0) == 0; ++i) {
    const std::string s = i->first.substr(p.chiave.size() + 1);
    if (i->second <= 0 || (filtro_ >= 0 && s.substr(0, s.find_first_of("~*")) != sigla())) continue;
    if (s.find_first_of("~*") == std::string::npos) continue;
    double& q = s.find('~') != std::string::npos ? mo : as;
    if (q == 0 || i->second < q) q = i->second;
  }
  if (as > 0) f_.piccolo.disegna(t, 338, 146, "fuori classifica, con un assetto: " + tempo_testo(as), CHIARO);
  if (mo > 0) f_.piccolo.disegna(t, 338, 160, "fuori classifica, con una mod: " + tempo_testo(mo), CHIARO);
  f_.piccolo.disegna(t, 338, 180, "tempi sull'asciutto, con auto di serie; gli avversari li hanno corsi davvero", SPENTO);
}

void SchermoClassifiche::disegna_auto(Tela& t) {
  lastra(t, 24, 62, 912, 428);
  static constexpr int X[] = {44, 330, 392, 500, 520, 740, 850};
  const char* T[] = {"pista", "posto", "il tuo tempo", "", "il più veloce", "il suo tempo", "distacco"};
  for (int i = 0; i < 7; ++i) f_.piccolo.disegna(t, X[i] + (i == 6 ? 66 : i == 5 ? 60 : i == 2 ? 80 : 0), 70, T[i], SPENTO, i == 1 || i == 2 || i == 5 || i == 6 ? Allinea::destra : Allinea::sinistra);
  const int n = static_cast<int>(quali_.size()), vis = 20, da = std::clamp(static_cast<int>(scelta_) - vis / 2, 0, std::max(0, n - vis));
  int fatte = 0, prime = 0;
  for (const auto& v : righe_) if (const auto* r = mia(v)) { ++fatte; prime += r->posto == 1; }
  for (int i = 0; i < vis && da + i < n; ++i) {
    const auto k = static_cast<size_t>(da + i);
    const auto& v = righe_[k];
    const int y = 86 + i * 19;
    if (k == scelta_) t.rettangolo(32, y - 3, 896, 18, tinta(ARANCIO, 5));
    f_.medio.disegna(t, X[0], y, (*m_.piste)[quali_[k]].titolo.substr(0, 24), k == scelta_ ? BIANCO : CHIARO);
    const auto* io = mia(v);
    f_.medio.disegna(t, X[1], y, io ? std::to_string(io->posto) + "º" : "–", io ? metallo(io->posto) : SPENTO, Allinea::destra);
    f_.medio.disegna(t, X[2] + 80, y, io ? tempo_testo(io->tempo) : "–", io ? BIANCO : SPENTO, Allinea::destra);
    const Classifiche::Riga* m = nullptr;
    for (const auto& r : v) if (!r.pilota.empty()) { m = &r; break; }
    if (!m) { f_.medio.disegna(t, X[4], y, "nessuno arriva in fondo", SPENTO); continue; }
    f_.medio.disegna(t, X[4], y, nome(m->pilota) + (filtro_ < 0 ? ", " + breve(m->auto_) : ""), CHIARO);
    f_.medio.disegna(t, X[5] + 60, y, tempo_testo(m->tempo), CHIARO, Allinea::destra);
    if (io) f_.medio.disegna(t, X[6] + 66, y, secondi(io->tempo - m->tempo), k == scelta_ ? BIANCO : tinta(io->tempo <= m->tempo ? VERDE : ROSSO, 12), Allinea::destra);
  }
  f_.medio.disegna(t, 44, 470, "hai un tempo su " + std::to_string(fatte) + " piste di " + std::to_string(n) + ", e sei davanti a tutti su " + std::to_string(prime), ORO);
}

void SchermoClassifiche::disegna_generale(Tela& t) {
  lastra(t, 24, 62, 912, 428);
  f_.piccolo.disegna(t, 480, 104, "ogni pista è una gara fra i tempi migliori: dieci punti al primo, poi 7, 5, 4, 3, 2 e 1", CHIARO, Allinea::centro);
  f_.grande.disegna(t, 480, 76, filtro_ < 0 ? std::string("la classifica del mondo") : "la classifica con " + breve(sigla()), ORO, Allinea::centro, NERO);
  static constexpr int X[] = {620, 710, 800, 912};
  const char* T[] = {"piste", "primi posti", "podi", "punti"};
  for (int i = 0; i < 4; ++i) f_.piccolo.disegna(t, X[i], 124, T[i], SPENTO, Allinea::destra);
  const int alta = std::min(50, 348 / std::max<int>(1, static_cast<int>(tot_.size())));
  const int pieno = tot_.empty() ? 1 : std::max(1, tot_[0].punti);
  for (size_t i = 0; i < tot_.size(); ++i) {
    const auto& r = tot_[i];
    const int y = 138 + static_cast<int>(i) * alta, cy = y + alta / 2;
    if (r.pilota.empty()) t.rettangolo(32, y - 1, 896, alta - 2, tinta(ARANCIO, 4));
    f_.titolo.disegna(t, 82, cy - 13, std::to_string(r.posto), metallo(r.posto), Allinea::destra, NERO);
    disegna_volto(t, *m_.album, *m_.icone, r.pilota, 100, y, alta - 4);
    f_.grande.disegna(t, 188, cy - 14, nome(r.pilota), r.pilota.empty() ? ORO : BIANCO, Allinea::sinistra, NERO);
    const int w = static_cast<int>(330.0 * r.punti / pieno);
    t.rettangolo(188, cy + 6, 330, 5, tinta(GRIGIO, 2));
    for (int k = 0; k < w; ++k) t.rettangolo(188 + k, cy + 6, 1, 5, tinta(r.pilota.empty() ? ARANCIO : BLU, 6 + k * 6 / 330));
    const int q[] = {r.piste, r.prime, r.podi, r.punti};
    for (int k = 0; k < 4; ++k) (k == 3 ? f_.titolo : f_.grande).disegna(t, X[k], cy - (k == 3 ? 13 : 9), std::to_string(q[k]), q[k] ? BIANCO : SPENTO, Allinea::destra, NERO);
  }
}

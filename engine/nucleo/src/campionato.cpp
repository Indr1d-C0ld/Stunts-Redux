#include "nucleo/campionato.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>

namespace nucleo {

double Solitaria::a(double metri) const {
  const double q = metri / OGNI;
  if (q <= 0) return 0;
  const auto i = static_cast<size_t>(q);
  if (i + 1 >= ogni.size()) return i < ogni.size() ? ogni[i] : -1;
  return ogni[i] + (ogni[i + 1] - ogni[i]) * (q - static_cast<double>(i));
}

Solitaria corre(const Pista& p, const Percorso& via, const Scheda& s, const Stile& stile, unsigned seme, const Regole& r, const std::atomic<bool>* basta) {
  Solitaria e;
  if (via.via.empty()) return e;
  Gara g(p, via, s, r);
  Pilota pil(via, g.auto_.scheda(), stile, seme, r.meteo);
  e.ogni.push_back(0);
  double meglio = 0, da = 0;
  const double limite = std::max(1200.0, via.lunghezza / 12);
  for (unsigned k = 0; g.fase != Fase::arrivo && g.rimesse < 15 && g.tempo < limite; ++k) {
    if (basta && k % 480 == 0 && *basta) return {};
    g.passo(pil.guida(g.auto_, g.indice));
    while (g.percorsi >= static_cast<double>(e.ogni.size()) * Solitaria::OGNI) e.ogni.push_back(static_cast<float>(g.tempo));
    if (std::fabs(g.percorsi - meglio) > 15) { meglio = g.percorsi; da = g.tempo; }
    if (g.fase == Fase::incidente || (g.fase == Fase::corsa && (g.tempo - da > 14 || pil.si_arrende()))) { g.rimetti(); pil.ripresa(); da = g.tempo; }
  }
  e.arrivata = g.fase == Fase::arrivo;
  e.tempo = e.arrivata ? g.tempo_finale : g.tempo;
  e.rimesse = g.rimesse; e.massima = g.velocita_massima;
  return e;
}

// ---- i file --------------------------------------------------------------------------------------------------------
namespace {
std::string rifila(const std::string& s) { const auto a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r"); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }
bool sigla(const std::string& s) { return !s.empty() && s.size() <= 32 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '~'; }); }
bool nome_pista(const std::string& s) { return !s.empty() && s.size() <= 64 && s.find_first_of("/\\\t") == std::string::npos && s[0] != '.'; }
int intero(const std::string& s, int da, int a, const char* che) {
  size_t fine = 0; int v = 0;
  try { v = std::stoi(s, &fine); } catch (const std::exception&) { fine = std::string::npos; }
  if (fine != s.size() || v < da || v > a) throw std::runtime_error(std::string(che) + ": atteso un numero da " + std::to_string(da) + " a " + std::to_string(a));
  return v;
}
// una voce di campionato; falso se la parola non è sua
bool voce(Campionato& c, const std::string& k, const std::string& v) {
  std::istringstream l(v);
  std::string q;
  const auto corto = [&](size_t n) { if (v.empty() || v.size() > n) throw std::runtime_error(k + ": da 1 a " + std::to_string(n) + " caratteri"); return v; };
  if (k == "titolo") c.titolo = corto(40);
  else if (k == "motto") c.motto = corto(200);
  else if (k == "icona") c.icona = corto(300);
  else if (k == "livello") c.livello = intero(v, 1, 6, "livello");
  else if (k == "auto") { c.auto_.clear(); while (l >> q) { if (q == "tutte") continue; if (!sigla(q)) throw std::runtime_error("auto: sigla non valida: " + q); c.auto_.push_back(q); } }
  else if (k == "rivali") {                        // "rivali uguali" oppure "rivali BR=COUN OP=VETT"
    c.sue.clear(); c.uguali = v == "uguali";
    if (!c.uguali) while (l >> q) { const size_t i = q.find('='); if (i == std::string::npos || !sigla(q.substr(0, i)) || !sigla(q.substr(i + 1))) throw std::runtime_error("rivali: atteso \"uguali\" oppure PILOTA=AUTO"); c.sue[q.substr(0, i)] = q.substr(i + 1); }
    if (!c.uguali && c.sue.empty()) throw std::runtime_error("rivali: atteso \"uguali\" oppure PILOTA=AUTO");
  }
  else if (k == "assetto") { if (v != "libero" && v != "serie") throw std::runtime_error("assetto: libero oppure serie"); c.assetto = v == "libero"; }
  else if (k == "ripartenze") c.ripartenze = v == "libere" ? -1 : intero(v, 0, 99, "ripartenze");
  else if (k == "punti") { c.punti.clear(); while (l >> q) c.punti.push_back(intero(q, 0, 1000, "punti")); if (c.punti.empty() || c.punti.size() > 20) throw std::runtime_error("punti: da 1 a 20 numeri"); for (size_t i = 1; i < c.punti.size(); ++i) if (c.punti[i] > c.punti[i - 1]) throw std::runtime_error("punti: chi arriva dopo non può prenderne di più"); }
  else if (k == "pulita") c.pulita = intero(v, 0, 1000, "pulita");
  else if (k == "tappa") {                         // "tappa DEFAULT pioggia notte auto=LM02"
    if (c.tappe.size() >= Campionato::MASSIMO) throw std::runtime_error("al massimo " + std::to_string(Campionato::MASSIMO) + " tappe");
    Tappa t;
    if (!(l >> t.pista) || !nome_pista(t.pista)) throw std::runtime_error("tappa: manca la pista");
    while (l >> q) {
      if (q == "sorpresa") t.sorpresa = true;
      else if (q.rfind("auto=", 0) == 0) { t.auto_ = q.substr(5); if (!sigla(t.auto_)) throw std::runtime_error("tappa: sigla non valida: " + t.auto_); }
      else if (!leggi(q, t.meteo.che) && !leggi(q, t.meteo.ora)) throw std::runtime_error("tappa: non conosco \"" + q + "\"");
    }
    c.tappe.push_back(t);
  } else return false;
  return true;
}
std::string meteo_testo(const Tappa& t) { return std::string(t.sorpresa ? " sorpresa" : "") + (t.meteo.che == Meteo::Che::sereno ? std::string() : std::string(" ") + chiave(t.meteo.che)) + (t.meteo.ora == Meteo::Ora::solita ? std::string() : std::string(" ") + chiave(t.meteo.ora)); }
template <class F> void per_riga(const std::string& testo, const std::string& dove, F f) {
  std::istringstream i(testo);
  std::string r;
  int n = 0;
  while (std::getline(i, r)) {
    if (++n > 5000 || r.size() > 2000) throw std::runtime_error(dove + ":" + std::to_string(n) + ": troppo lungo");
    if (n == 1 && r.rfind("\xEF\xBB\xBF", 0) == 0) r.erase(0, 3);
    r = rifila(r);
    if (r.empty() || r[0] == '#') continue;
    const size_t s = r.find_first_of(" \t");
    const std::string k = r.substr(0, s), v = s == std::string::npos ? "" : rifila(r.substr(s));
    try { f(k, v); } catch (const std::exception& e) { throw std::runtime_error(dove + ":" + std::to_string(n) + ": " + e.what()); }
  }
}
}  // namespace

bool Campionato::ammessa(const std::string& id) const { return auto_.empty() || std::find(auto_.begin(), auto_.end(), id) != auto_.end(); }

Campionato leggi_campionato(const std::string& testo, const std::string& chiave, const std::string& dove) {
  Campionato c;
  c.chiave = chiave;
  per_riga(testo, dove, [&](const std::string& k, const std::string& v) { if (!voce(c, k, v)) throw std::runtime_error("non conosco la voce \"" + k + "\""); });
  if (c.titolo.empty()) throw std::runtime_error(dove + ": manca il titolo");
  if (c.tappe.empty()) throw std::runtime_error(dove + ": non c'è nemmeno una tappa");
  return c;
}

std::string scrivi_campionato(const Campionato& c) {
  std::string s = "titolo " + c.titolo + "\n";
  if (!c.motto.empty()) s += "motto " + c.motto + "\n";
  s += "icona " + c.icona + "\nlivello " + std::to_string(c.livello) + "\nauto";
  if (c.auto_.empty()) s += " tutte";
  for (const auto& a : c.auto_) s += " " + a;
  s += "\nrivali";
  if (c.uguali || c.sue.empty()) s += " uguali"; else for (const auto& [p, a] : c.sue) s += " " + p + "=" + a;
  s += std::string("\nassetto ") + (c.assetto ? "libero" : "serie") + "\nripartenze " + (c.ripartenze < 0 ? "libere" : std::to_string(c.ripartenze)) + "\npunti";
  for (const int p : c.punti) s += " " + std::to_string(p);
  s += "\npulita " + std::to_string(c.pulita) + "\n";
  for (const auto& t : c.tappe) s += "tappa " + t.pista + meteo_testo(t) + (t.auto_.empty() ? "" : " auto=" + t.auto_) + "\n";
  return s;
}

std::vector<Campionato> leggi_campionati(const Strati& dati) {
  std::vector<Campionato> v;
  for (const auto& f : dati.elenco("campionati", ".txt")) {
    std::ifstream i(f.percorso, std::ios::binary);
    v.push_back(leggi_campionato({std::istreambuf_iterator<char>(i), {}}, f.nome, f.percorso));
    v.back().origine = f.di;
  }
  std::stable_sort(v.begin(), v.end(), [](const Campionato& a, const Campionato& b) { return a.livello < b.livello; });
  return v;
}

// ---- la stagione ---------------------------------------------------------------------------------------------------
std::string Stagione::sua_auto(size_t t, const std::string& p) const {
  if (!c.tappe[t].auto_.empty()) return c.tappe[t].auto_;
  if (const auto i = c.sue.find(p); !c.uguali && i != c.sue.end()) return i->second;
  return auto_;
}
unsigned Stagione::seme_di(size_t t, const std::string& p) const { return static_cast<unsigned>(impronta(std::to_string(seme) + "/" + std::to_string(t) + "/" + p) & 0x7fffffffu); }

void Stagione::chiudi(std::vector<Risultato> r) {
  if (finita()) return;
  // chi è arrivato, dal più svelto; poi i ritirati. A pari tempo passa davanti chi gioca: l'ha fatto guidando
  std::stable_sort(r.begin(), r.end(), [](const Risultato& a, const Risultato& b) {
    if ((a.tempo > 0) != (b.tempo > 0)) return a.tempo > 0;
    if (a.tempo != b.tempo) return a.tempo < b.tempo;
    return a.pilota.empty() && !b.pilota.empty();
  });
  for (size_t i = 0; i < r.size(); ++i) {
    r[i].posto = static_cast<int>(i) + 1;
    r[i].punti = r[i].tempo <= 0 ? 0 : (i < c.punti.size() ? c.punti[i] : 0) + (r[i].pulita() ? c.pulita : 0);
  }
  fatte.push_back(std::move(r));
  partenze = 0;
}

std::vector<Posto> Stagione::classifica(size_t dopo) const {
  dopo = std::min(dopo, fatte.size());
  std::vector<Posto> v(1);
  std::vector<std::vector<int>> arrivi;            // quante volte primo, secondo...: a pari punti decidono i piazzamenti, poi il tempo
  for (const auto& p : piloti) { v.emplace_back(); v.back().pilota = p; }
  arrivi.assign(v.size(), std::vector<int>(v.size() + 1, 0));
  for (size_t t = 0; t < dopo; ++t) for (const auto& r : fatte[t]) for (size_t i = 0; i < v.size(); ++i) if (v[i].pilota == r.pilota) {
    v[i].punti += r.punti; v[i].rimesse += r.rimesse;
    if (r.tempo <= 0) continue;
    ++v[i].gare; v[i].tempo += r.tempo; v[i].vittorie += r.posto == 1; v[i].podi += r.posto <= 3;
    if (static_cast<size_t>(r.posto) < arrivi[i].size()) ++arrivi[i][static_cast<size_t>(r.posto)];
  }
  std::vector<size_t> o(v.size());
  for (size_t i = 0; i < o.size(); ++i) o[i] = i;
  std::stable_sort(o.begin(), o.end(), [&](size_t a, size_t b) {
    if (v[a].punti != v[b].punti) return v[a].punti > v[b].punti;
    if (arrivi[a] != arrivi[b]) return arrivi[a] > arrivi[b];
    if (v[a].gare != v[b].gare) return v[a].gare > v[b].gare;
    return v[a].tempo < v[b].tempo;
  });
  std::vector<Posto> w;
  for (const size_t i : o) { w.push_back(v[i]); w.back().posto = static_cast<int>(w.size()); }
  if (dopo > 1) for (const auto& q : classifica(dopo - 1)) for (auto& x : w) if (x.pilota == q.pilota) x.prima = q.posto;
  return w;
}
Posto Stagione::io() const { for (const auto& p : classifica()) if (p.pilota.empty()) return p; return {}; }

std::string Stagione::diretto() const {
  const auto v = classifica();
  if (v.size() < 2) return "";
  if (fatte.empty()) return piloti.front();        // la prima volta si comincia dal più lento
  size_t io_ = 0;
  for (size_t i = 0; i < v.size(); ++i) if (v[i].pilota.empty()) io_ = i;
  if (io_ == 0) return v[1].pilota;
  if (io_ + 1 == v.size()) return v[io_ - 1].pilota;
  return v[io_ - 1].punti - v[io_].punti <= v[io_].punti - v[io_ + 1].punti ? v[io_ - 1].pilota : v[io_ + 1].pilota;      // a pari distanza chi sta davanti
}
bool Stagione::deciso() const {
  if (finita()) return true;
  const auto v = classifica();
  return v.size() < 2 || v[0].punti - v[1].punti > static_cast<int>(c.tappe.size() - fatte.size()) * ((c.punti.empty() ? 0 : c.punti[0]) + c.pulita);
}

std::string scrivi_stagione(const Stagione& s) {
  std::string t = "# stagione in corso: la scrive il gioco\nquando " + s.quando + "\nmia " + s.auto_ + "\nseme " + std::to_string(s.seme) + "\nrestano " + std::to_string(s.ripartenze) + "\npartenze " + std::to_string(s.partenze) + "\ndi_mod " + (s.di_mod ? "1" : "0") + "\npiloti";
  for (const auto& p : s.piloti) t += " " + p;
  t += "\nchiave " + s.c.chiave + "\n" + scrivi_campionato(s.c);
  char b[160];
  for (const auto& f : s.fatte) {
    t += "fatta\n";
    for (const auto& r : f) { std::snprintf(b, sizeof b, "arrivo %s %s %.10g %d %d %d\n", r.pilota.empty() ? "-" : r.pilota.c_str(), r.auto_.c_str(), r.tempo, r.rimesse, r.posto, r.punti); t += b; }
  }
  return t;
}
Stagione leggi_stagione(const std::string& testo, const std::string& dove) {
  Stagione s;
  s.c.tappe.clear();
  per_riga(testo, dove, [&](const std::string& k, const std::string& v) {
    std::istringstream l(v);
    if (k == "quando") s.quando = v;
    else if (k == "mia") { if (!sigla(v)) throw std::runtime_error("auto non valida"); s.auto_ = v; }
    else if (k == "seme") s.seme = static_cast<unsigned>(std::stoul(v));
    else if (k == "restano") s.ripartenze = intero(v, -1, 99, "restano");
    else if (k == "partenze") s.partenze = intero(v, 0, 100000, "partenze");
    else if (k == "di_mod") s.di_mod = v == "1";
    else if (k == "chiave") s.c.chiave = v;
    else if (k == "piloti") { std::string p; while (l >> p) { if (!sigla(p)) throw std::runtime_error("pilota non valido"); s.piloti.push_back(p); } }
    else if (k == "fatta") s.fatte.emplace_back();
    else if (k == "arrivo") {
      Risultato r;
      if (s.fatte.empty() || !(l >> r.pilota >> r.auto_ >> r.tempo >> r.rimesse >> r.posto >> r.punti) || !std::isfinite(r.tempo) || r.tempo < 0) throw std::runtime_error("risultato che non si capisce");
      if (r.pilota == "-") r.pilota.clear();
      s.fatte.back().push_back(r);
    } else if (!voce(s.c, k, v)) throw std::runtime_error("non conosco la voce \"" + k + "\"");
  });
  if (s.auto_.empty() || s.piloti.empty() || s.c.tappe.empty() || s.fatte.size() > s.c.tappe.size()) throw std::runtime_error(dove + ": la stagione è incompleta");
  s.c.mio = s.c.chiave.rfind("mio_", 0) == 0;
  return s;
}

TempiRivali TempiRivali::leggi(const std::string& file) {
  TempiRivali t;
  std::ifstream i(file, std::ios::binary);
  if (!i) return t;
  per_riga({std::istreambuf_iterator<char>(i), {}}, file, [&](const std::string& pista, const std::string& v) {      // "DEFAULT COUN BR=173.31 OP=157.22/1 SV=-"
    std::istringstream l(v);
    std::string a, q;
    if (!(l >> a)) throw std::runtime_error("manca l'auto");
    while (l >> q) {
      const size_t u = q.find('='), b = q.find('/');
      if (u == std::string::npos) throw std::runtime_error("atteso PILOTA=TEMPO");
      if (q.substr(u + 1) == "-") continue;        // non è arrivato
      Tempo x{q.substr(0, u), a, std::stod(q.substr(u + 1, b == std::string::npos ? b : b - u - 1)), b == std::string::npos ? 0 : intero(q.substr(b + 1), 0, 99, "rimesse")};
      if (!(x.tempo > 0)) throw std::runtime_error("tempo non valido");
      t.per_pista[pista].push_back(x);
    }
  });
  return t;
}

}  // namespace nucleo

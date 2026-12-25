#include "gioco_elenco.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>

#include "cornici.hpp"
#include "grafica/regia.hpp"
#include "nucleo/pista.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;
using comandi::Fonte;

namespace {
enum Bottone { B_GUARDA = 1, B_SFIDA, B_NOME, B_TOGLI, B_CARTELLA, B_QUALI };
constexpr int RIGHE = 10, LX = 24, LY = 62, LW = 430, ALTA = 39, DX = 466, DW = 470;
constexpr const char* QUALI[] = {"tutti", "tenuti", "primati"};
std::string peso(std::uintmax_t b) { return b < 1024 * 1024 ? std::to_string((b + 512) / 1024) + " kB" : virgola(static_cast<double>(b) / 1048576, 1) + " MB"; }
std::string taglia(const Carattere& f, std::string s, int largo) {
  if (f.misura(s) <= largo) return s;
  while (!s.empty() && f.misura(s + "...") > largo) { while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back(); if (!s.empty()) s.pop_back(); }
  return s + "...";
}
std::string giorno(const std::string& d) { return d.size() >= 10 ? d.substr(8, 2) + "/" + d.substr(5, 2) + "/" + d.substr(0, 4) + (d.size() >= 16 ? " " + d.substr(11, 5) : "") : d; }
}  // namespace

SchermoElenco::SchermoElenco(Nastri& n, const Caratteri& f, comandi::Banco& b, const Servizi& s) : n_(n), f_(f), banco_(b), s_(s) { rileggi(); }

std::string SchermoElenco::titolo(const Nastri::Voce& v) { return !v.carta.nome.empty() ? v.carta.nome : v.carta.titolo.empty() ? v.carta.pista : v.carta.titolo; }

void SchermoElenco::filtra() {
  const std::string era = voce() ? voce()->file : "";
  righe_.clear();
  for (size_t i = 0; i < n_.voci().size(); ++i) if (quali_ == 0 || (quali_ == 2) == n_.voci()[i].primato) righe_.push_back(i);
  i_ = 0;
  for (size_t k = 0; k < righe_.size(); ++k) if (n_.voci()[righe_[k]].file == era) i_ = k;
  fermo_ = 0;
}
void SchermoElenco::rileggi(const std::string& file) {
  const std::string era = file.empty() && voce() ? voce()->file : file;
  righe_.clear();
  n_.rileggi();
  if (!file.empty()) quali_ = 0;
  filtra();
  for (size_t k = 0; k < righe_.size(); ++k) if (n_.voci()[righe_[k]].file == era) i_ = k;
}
void SchermoElenco::ricevi(const std::string& file) {
  try { const std::string f = n_.importa(file); rileggi(f); if (voce()) di(titolo(*voce()) + ": adesso è fra i tuoi"); }
  catch (const std::exception& e) { di(e.what(), 8); }
}

void SchermoElenco::traccia() {
  const std::string file = voce() ? voce()->file : "";
  if (file == tracciato_ || fermo_ < 0.18) return; // chi scorre l'elenco in fretta non aspetta il disco
  tracciato_ = file; via_.clear(); massima_ = 30;
  if (file.empty()) return;
  try {
    const Replay r = Nastri::leggi(file);
    const size_t ogni = std::max<size_t>(1, r.mia.quanti() / 1600);
    for (size_t k = 0; k < r.mia.quanti(); k += ogni) {
      const Attimo a = r.mia.a_passo(static_cast<double>(k) * Traccia::OGNI);
      via_.push_back({static_cast<float>(a.pos.x / (LATO * CELLA)), static_cast<float>(a.pos.z / (LATO * CELLA)), static_cast<float>(norma(a.vel))});
      massima_ = std::max(massima_, via_.back().v);
    }
    // il riquadro si stringe attorno alla strada, e resta quadrato
    float a[2] = {1e9f, 1e9f}, b[2] = {-1e9f, -1e9f};
    for (const auto& q : via_) { a[0] = std::min(a[0], q.x); a[1] = std::min(a[1], q.z); b[0] = std::max(b[0], q.x); b[1] = std::max(b[1], q.z); }
    lato_ = std::max({b[0] - a[0], b[1] - a[1], 3.0f / LATO}) * 1.12f;
    x0_ = (a[0] + b[0] - lato_) / 2; z0_ = (a[1] + b[1] - lato_) / 2;
  } catch (const std::exception& e) { di(e.what(), 8); }
}

std::vector<SchermoElenco::Zona> SchermoElenco::bottoni(const Scritte& sc) const {
  std::vector<Zona> z;
  const auto* v = voce();
  const auto fam = [&](Fonte f) { return banco_.profilo() ? comandi::scritta(f, banco_.profilo()->famiglia) : std::string("?"); };
  int x = LX;
  const auto metti = [&](int id, const std::string& tasto, const std::string& testo, bool ok) { const std::string s = tasto + " " + testo; const int w = f_.medio.misura(s) + 18; z.push_back({x, 466, w, 26, id, s, !ok}); x += w + 5; };
  metti(B_GUARDA, sc.conferma, "guarda", v);
  metti(B_SFIDA, sc.pad ? fam(Fonte::nord) : "F", "corri contro il fantasma", v && v->carta.tempo > 0);
  metti(B_NOME, sc.pad ? fam(Fonte::ovest) : "N", v && v->primato ? "tieni una copia" : "cambia nome", v);
  metti(B_CARTELLA, sc.pad ? fam(Fonte::ls) : "O", "cartella", n_.scrivibile());
  metti(B_TOGLI, sc.pad ? fam(Fonte::back) : "Canc", "togli", v);
  return z;
}

SchermoElenco::Esito SchermoElenco::fai(int id) {
  const auto* v = voce();
  if (id == B_CARTELLA) { std::error_code e; std::filesystem::create_directories(n_.cartella(), e); if (s_.apri_cartella) s_.apri_cartella(n_.cartella()); di(n_.cartella()); return Esito::resta; }
  if (!v) return Esito::resta;
  scelto_ = v->file;
  switch (id) {
    case B_GUARDA: return Esito::guarda;
    case B_SFIDA: if (v->carta.tempo > 0) return Esito::sfida; di("non è arrivata al traguardo: non c'è un tempo da battere"); break;
    case B_NOME: foglio_ = Foglio::scrivi; testo_ = titolo(*v); intatto_ = true; if (s_.scrittura) s_.scrittura(true); break;
    case B_TOGLI: foglio_ = Foglio::domanda; risposta_ = 1; break;
    default: break;
  }
  return Esito::resta;
}

SchermoElenco::Esito SchermoElenco::passo(const Tasti& t, double dt) {
  tempo_ += dt; avviso_t_ = std::max(0.0, avviso_t_ - dt); fermo_ += dt;
  if (!t.file.empty() && foglio_ == Foglio::lista) { for (const auto& f : t.file) ricevi(f); return Esito::resta; }
  const auto sopra = [&](int x, int y, int w, int h) { return t.mouse.x >= x && t.mouse.x < x + w && t.mouse.y >= y && t.mouse.y < y + h; };
  const int n = static_cast<int>(righe_.size());
  if (foglio_ == Foglio::scrivi) {
    const auto togli = [&] { while (!testo_.empty() && (static_cast<unsigned char>(testo_.back()) & 0xC0) == 0x80) testo_.pop_back(); if (!testo_.empty()) testo_.pop_back(); };
    if (!t.testo.empty()) { if (intatto_) testo_.clear(); intatto_ = false; if (testo_.size() + t.testo.size() <= 40) testo_ += t.testo; }
    if (t.battuto("Backspace")) { intatto_ = false; togli(); }
    if (banco_.in_uso) {                           // col solo gamepad: su e giù cambiano la lettera, destra ne aggiunge una
      static const std::string L = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -";
      if (t.su || t.giu) { intatto_ = false; if (testo_.empty()) testo_ = "A"; else { const size_t i = L.find(maiuscole(testo_.substr(testo_.size() - 1))); togli(); testo_ += L[i == std::string::npos ? 0 : (i + (t.su ? 1 : L.size() - 1)) % L.size()]; } }
      if (t.destra && testo_.size() < 40) testo_ += "A";
      if (t.sinistra || t.colpo(Fonte::ovest)) togli();
    }
    if (!t.conferma && !t.indietro) return Esito::resta;
    if (s_.scrittura) s_.scrittura(false);
    foglio_ = Foglio::lista;
    while (!testo_.empty() && testo_.back() == ' ') testo_.pop_back();
    if (t.conferma && !testo_.empty() && voce()) {
      try {
        const size_t k = righe_[i_];
        const bool primato = n_.voci()[k].primato;
        const std::string f = primato ? n_.salva(Nastri::leggi(n_.voci()[k].file), testo_) : n_.rinomina(k, testo_);
        rileggi(f);
        di(primato ? "ne hai una copia: il primato può essere battuto, lei resta" : "adesso si chiama " + testo_);
      } catch (const std::exception& e) { di(e.what(), 8); }
    }
    return Esito::resta;
  }
  if (foglio_ == Foglio::domanda) {
    if (t.su || t.giu || t.sinistra || t.destra) risposta_ = 1 - risposta_;
    bool clic = false;
    if (t.mouse.mosso || t.mouse.premuto) for (int i = 0; i < 2; ++i) if (sopra(236, 262 + i * 30, 488, 30)) { risposta_ = i; clic = t.mouse.premuto; }
    if (t.indietro) foglio_ = Foglio::lista;
    else if (t.conferma || clic) {
      foglio_ = Foglio::lista;
      if (risposta_ == 0 && voce()) { const std::string chi = titolo(*voce()); const size_t i = i_, k = righe_[i_]; righe_.clear(); const bool ok = n_.cestina(k); filtra(); i_ = std::min(i, righe_.empty() ? 0 : righe_.size() - 1); di(ok ? chi + " è nel cestino, dentro la cartella dei replay" : "non si riesce a spostarla"); }
    }
    return Esito::resta;
  }
  const auto muovi = [&](int d) { if (n) { i_ = static_cast<size_t>((static_cast<int>(i_) + d % n + n) % n); fermo_ = 0; } };
  if (t.su) muovi(-1);
  if (t.giu) muovi(1);
  if (t.battuto("PageUp")) { i_ = i_ > RIGHE ? i_ - RIGHE : 0; fermo_ = 0; }
  if (t.battuto("PageDown") && n) { i_ = std::min(i_ + RIGHE, righe_.size() - 1); fermo_ = 0; }
  if (t.sinistra || t.destra) { quali_ = (quali_ + (t.destra ? 1 : 2)) % 3; filtra(); }
  if (t.mouse.rotella && n) { i_ = static_cast<size_t>(std::clamp(static_cast<int>(i_) - t.mouse.rotella, 0, n - 1)); fermo_ = 0; }
  if (t.mouse.premuto) {
    const int da = std::clamp(static_cast<int>(i_) - RIGHE / 2, 0, std::max(0, n - RIGHE));
    for (int i = 0; i < RIGHE && da + i < n; ++i) if (sopra(LX + 6, LY + 6 + i * ALTA, LW - 12, ALTA)) { const auto k = static_cast<size_t>(da + i); if (k == i_) return fai(B_GUARDA); i_ = k; fermo_ = 0; return Esito::resta; }
    for (const auto& z : bottoni(Scritte{})) if (sopra(z.x, z.y, z.w, z.h) && !z.spenta) return fai(z.id);
    for (int k = 0; k < 3; ++k) if (sopra(LX + 170 + k * 90, 26, 86, 24)) { quali_ = k; filtra(); }
  }
  traccia();
  if (t.indietro) return Esito::esci;
  if (t.conferma) return fai(B_GUARDA);
  if (t.battuto("F") || t.colpo(Fonte::nord)) return fai(B_SFIDA);
  if (t.battuto("N") || t.colpo(Fonte::ovest)) return fai(B_NOME);
  if (t.battuto("Delete") || t.colpo(Fonte::back)) return fai(B_TOGLI);
  if (t.battuto("O") || t.colpo(Fonte::ls)) return fai(B_CARTELLA);
  return Esito::resta;
}

void SchermoElenco::disegna(Tela& t, const Scritte& sc) {
  t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.6, 0.8);
  f_.titolo.disegna(t, 32, 20, "REPLAY", ORO, Allinea::sinistra, NERO);
  for (int k = 0; k < 3; ++k) {
    if (k == quali_) t.rettangolo(LX + 170 + k * 90, 26, 86, 24, tinta(ARANCIO, 5));
    f_.medio.disegna(t, LX + 213 + k * 90, 33, QUALI[k], k == quali_ ? BIANCO : SPENTO, Allinea::centro, NERO);
  }
  const int n = static_cast<int>(righe_.size()), da = std::clamp(static_cast<int>(i_) - RIGHE / 2, 0, std::max(0, n - RIGHE));
  f_.medio.disegna(t, LARGO - 32, 28, n == 1 ? "1 corsa" : std::to_string(n) + " corse", CHIARO, Allinea::destra);
  lastra(t, LX, LY, LW, RIGHE * ALTA + 10);
  for (int i = 0; i < RIGHE && da + i < n; ++i) {
    const auto& v = n_.voci()[righe_[static_cast<size_t>(da + i)]];
    const bool q = static_cast<size_t>(da + i) == i_;
    const int y = LY + 6 + i * ALTA;
    if (q) t.rettangolo(LX + 6, y, LW - 12, ALTA - 2, tinta(ARANCIO, 5));
    // il segno: una coppa per i primati, una pellicola per le corse tenute
    const int sx = LX + 24, sy = y + 18;
    if (v.primato) { t.poligono({{sx - 7.0, sy - 9.0}, {sx + 7.0, sy - 9.0}, {sx + 4.0, sy + 1.0}, {sx - 4.0, sy + 1.0}}, ORO); t.rettangolo(sx - 1, sy + 1, 3, 4, ORO); t.rettangolo(sx - 5, sy + 5, 11, 3, ORO); t.rettangolo(sx - 4, sy - 7, 2, 5, tinta(ARANCIO, 15)); }
    else { t.rettangolo(sx - 9, sy - 8, 19, 16, NERO); for (int k = 0; k < 5; ++k) { t.rettangolo(sx - 8 + k * 4, sy - 7, 2, 2, CHIARO); t.rettangolo(sx - 8 + k * 4, sy + 5, 2, 2, CHIARO); } t.rettangolo(sx - 8, sy - 4, 17, 8, tinta(VETRO, 9)); }
    f_.medio.disegna(t, LX + 46, y + 6, taglia(f_.medio, titolo(v), 260), q ? BIANCO : CHIARO, Allinea::sinistra, NERO);
    std::string sotto = v.carta.nome_auto.empty() ? v.carta.auto_ : v.carta.nome_auto;
    if (!v.carta.nome.empty() && v.carta.nome.find(v.carta.titolo) == std::string::npos) sotto = v.carta.titolo + ", " + sotto;
    if (!v.carta.meteo.asciutto()) sotto += std::string(", ") + nome(v.carta.meteo.che);
    if (v.carta.meteo.ora == Meteo::Ora::notte) sotto += ", di notte";
    if (!v.carta.nome_pilota.empty()) sotto += ", contro " + v.carta.nome_pilota;
    f_.piccolo.disegna(t, LX + 46, y + 23, taglia(f_.piccolo, sotto, 290), q ? CHIARO : SPENTO);
    f_.medio.disegna(t, LX + LW - 14, y + 6, v.carta.tempo > 0 ? tempo_testo(v.carta.tempo) : "senza arrivo", v.carta.tempo > 0 ? (q ? BIANCO : tinta(VERDE, 12)) : SPENTO, Allinea::destra, NERO);
    f_.piccolo.disegna(t, LX + LW - 14, y + 23, giorno(v.carta.data).substr(0, 10), q ? CHIARO : SPENTO, Allinea::destra);
  }
  if (da > 0) t.poligono({{LX + 212.0, LY + 5.0}, {LX + 222.0, LY + 5.0}, {LX + 217.0, LY + 1.0}}, ORO);
  if (da + RIGHE < n) t.poligono({{LX + 212.0, LY + RIGHE * ALTA + 5.0}, {LX + 222.0, LY + RIGHE * ALTA + 5.0}, {LX + 217.0, LY + RIGHE * ALTA + 9.0}}, ORO);
  if (!n) a_capo(t, f_.medio, LX + 24, LY + 24, "Qui si raccolgono le corse. La più veloce su ogni pista, con ogni auto, si conserva da sola appena si taglia il traguardo; le altre si tengono rivedendole e premendo S. Per vedere quella di un amico basta trascinare il suo file .replay sulla finestra.", LW - 48, CHIARO, 18);

  lastra(t, DX, LY, DW, RIGHE * ALTA + 10);
  if (const auto* v = voce()) {
    const auto& c = v->carta;
    f_.grande.disegna(t, DX + 18, LY + 12, taglia(f_.grande, titolo(*v), DW - 36), ORO, Allinea::sinistra, NERO);
    // la strada fatta, coi colori della velocità
    constexpr int M = 250; const int mx = DX + DW - M - 16, my = LY + 44;
    t.rettangolo(mx - 1, my - 1, M + 2, M + 2, NERO); t.cornice(mx - 2, my - 2, M + 4, M + 4, tinta(GRIGIO, 5));
    if (tracciato_ == v->file && !via_.empty()) {
      const float k_ = M / lato_;
      for (int k = 0; k <= LATO; ++k) {            // le celle della pista
        const int gx = static_cast<int>((static_cast<float>(k) / LATO - x0_) * k_), gy = M - 1 - static_cast<int>((static_cast<float>(k) / LATO - z0_) * k_);
        for (int q = 0; q < M; q += 3) { if (gx > 0 && gx < M) t.pixel(mx + gx, my + q, tinta(GRIGIO, 3)); if (gy > 0 && gy < M) t.pixel(mx + q, my + gy, tinta(GRIGIO, 3)); }
      }
      const auto pt = [&](size_t i) { return std::pair{static_cast<float>(mx) + (via_[i].x - x0_) * k_, static_cast<float>(my + M) - (via_[i].z - z0_) * k_}; };
      for (size_t i = 0; i + 1 < via_.size(); ++i) {
        const auto [ax, ay] = pt(i); const auto [bx, by] = pt(i + 1);
        if (std::hypot(bx - ax, by - ay) > 0.035f * k_) continue;          // rimessa in pista
        const float q = via_[i].v / massima_;
        t.linea(ax, ay, bx, by, tinta(q < 0.25f ? BLU : q < 0.55f ? VERDE : q < 0.8f ? ARANCIO : ROSSO, 8 + static_cast<int>(q * 4)), 3);
      }
      const auto [x, y] = pt(static_cast<size_t>(tempo_ * 60) % via_.size());
      t.disco(x, y, 4.5, NERO); t.disco(x, y, 3.2, BIANCO);
    }
    int y = LY + 46;
    const auto riga = [&](const char* k, const std::string& q, std::uint8_t col = BIANCO) { if (q.empty()) return; f_.piccolo.disegna(t, DX + 18, y, k, SPENTO); y += 12; f_.medio.disegna(t, DX + 18, y, taglia(f_.medio, q, DW - M - 52), col); y += 21; };
    riga("pista", c.titolo.empty() ? c.pista : c.titolo);
    riga("auto", c.nome_auto.empty() ? c.auto_ : c.nome_auto);
    riga("assetto", c.assetto.empty() ? "di serie" : c.assetto, c.assetto.empty() ? CHIARO : ORO);
    if (!c.nome_pilota.empty()) riga("contro", c.nome_pilota + (c.vinta ? ": vinta" : c.persa ? ": persa" : ""), c.vinta ? tinta(VERDE, 12) : c.persa ? tinta(ROSSO, 12) : BIANCO);
    riga("tempo", c.tempo > 0 ? tempo_testo(c.tempo) + (c.penalita > 0 ? ", di cui " + virgola(c.penalita, 0) + " s di penalità" : "") : "senza arrivo", c.tempo > 0 ? BIANCO : SPENTO);
    riga("velocità massima", std::to_string(static_cast<int>(c.massima + 0.5)) + " km/h");
    riga("rimesse in pista", std::to_string(c.rimesse));
    riga("quando", giorno(c.data));
    int yy = my + M + 12;
    const auto nota = [&](const std::string& s, std::uint8_t col) { f_.piccolo.disegna(t, DX + DW - 16, yy, s, col, Allinea::destra); yy += 13; };
    nota("dura " + tempo_testo(c.durata) + ", " + peso(v->peso), SPENTO);
    if (v->primato) nota("il primato: si aggiorna da solo", ORO);
    if (c.con_pista) nota("contiene la pista", tinta(VERDE, 11));
    if (c.ripresa) nota("in parte guidata da un replay", tinta(ARANCIO, 11));
    if (c.dimostrazione) nota("guidava il pilota automatico", tinta(ARANCIO, 11));
  }
  for (const auto& z : bottoni(sc)) { t.rettangolo(z.x, z.y, z.w, z.h, NERO); t.sfuma(z.x + 1, z.y + 1, z.w - 2, z.h - 2, GRIGIO, z.spenta ? 2.2 : 4.6, z.spenta ? 1.6 : 2.8); f_.medio.disegna(t, z.x + z.w / 2, z.y + 8, z.testo, z.spenta ? tinta(GRIGIO, 5) : BIANCO, Allinea::centro); }
  if (avviso_t_ > 0) {
    const int w = std::min(LARGO - 48, f_.medio.misura(avviso_) + 32);
    t.rettangolo((LARGO - w) / 2 - 1, 499, w + 2, 26, NERO); t.sfuma((LARGO - w) / 2, 500, w, 24, ARANCIO, 6, 4); f_.medio.disegna(t, LARGO / 2, 507, avviso_, BIANCO, Allinea::centro);
  } else f_.piccolo.disegna(t, LARGO / 2, 508, "su e giù: corsa     sinistra e destra: quali     un file .replay si può trascinare qui, o dare a chi si vuole     " + sc.indietro + ": indietro", CHIARO, Allinea::centro);
  if (foglio_ == Foglio::lista) return;
  for (int y = 0; y < ALTO; ++y) for (int x = 0; x < LARGO; ++x) { auto& c = t.riga(y)[x]; c = tono(static_cast<Rampa>(c >> 4), static_cast<float>(c & 15) * 0.4f, x, y); }
  lastra(t, 216, 176, 528, 156);
  if (foglio_ == Foglio::scrivi) {
    f_.grande.disegna(t, 236, 190, "Come si chiama", ORO, Allinea::sinistra, NERO);
    t.rettangolo(236, 226, 488, 40, NERO); t.cornice(236, 226, 488, 40, tinta(GRIGIO, 6));
    if (intatto_) t.rettangolo(248, 236, f_.grande.misura(testo_) + 4, 20, tinta(BLU, 6));
    { const Testi::Fatto fatto; f_.grande.disegna(t, 250, 239, testo_ + (std::fmod(tempo_, 0.9) < 0.5 ? "_" : ""), BIANCO); }
    f_.piccolo.disegna(t, 236, 280, sc.pad ? "su e giù cambiano la lettera, destra ne aggiunge una, sinistra la toglie" : "si scrive con la tastiera", SPENTO);
  } else if (voce()) {
    a_capo(t, f_.medio, 236, 192, "Togliere " + titolo(*voce()) + "? Finisce nel cestino, dentro la cartella dei replay: da lì si può riprendere." + (voce()->primato ? " Il tempo resta fra i primati." : ""), 488, BIANCO, 18);
    const char* v[] = {"Sì, nel cestino", "No, resta"};
    for (int i = 0; i < 2; ++i) { if (i == risposta_) t.rettangolo(236, 262 + i * 30, 488, 28, tinta(ARANCIO, 5)); f_.medio.disegna(t, 248, 271 + i * 30, v[i], i == risposta_ ? BIANCO : CHIARO); }
  }
}

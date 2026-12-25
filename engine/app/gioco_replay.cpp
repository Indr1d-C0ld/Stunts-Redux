#include "gioco_replay.hpp"

#include <algorithm>
#include <cmath>

#include "cornici.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;
using comandi::Fonte;

namespace {
constexpr int X0 = 24, LARGA = LARGO - 48, ALTA = 92, Y0 = ALTO - ALTA, YP = Y0 + 40, HP = 28;      // la striscia, e dentro il profilo
constexpr double RITMO[] = {0.125, 0.25, 0.5, 1, 2, 4, 8};
constexpr const char* DETTO[] = {"1/8", "1/4", "1/2", "1×", "2×", "4×", "8×"};
constexpr std::uint32_t SECONDO = 480, PRIMA = 720;           // a un segnalibro si arriva un secondo e mezzo prima
constexpr const char* RUOTE[] = {"davanti a sinistra", "davanti a destra", "dietro a sinistra", "dietro a destra"};

// i segni dei segnalibri, sette pixel per sette
struct Segno { Rampa r; int chiaro, peso; const char* riga[7]; };
const Segno& segno(Fatto::Che c) {
  static const Segno S[] = {
    {VERDE, 11, 6, {".#.....", ".###...", ".#####.", ".######", ".#####.", ".###...", ".#....."}},     // via
    {VETRO, 13, 2, {"...#...", "..###..", ".#####.", "...#...", "...#...", "...#...", "......."}},     // salto
    {ARANCIO, 11, 3, {"#..#..#", ".#.#.#.", "..###..", "#######", "..###..", ".#.#.#.", "#..#..#"}},   // botta
    {ARANCIO, 13, 4, {"##...##", "###.###", ".#####.", "...#...", "...#...", "..###..", "..###.."}},   // guasto
    {ROSSO, 11, 8, {"##...##", "###.###", ".#####.", "..###..", ".#####.", "###.###", "##...##"}},     // incidente
    {BLU, 12, 5, {"..###..", ".#...#.", "#....##", "#...###", "#......", ".#...#.", "..###.."}},       // rimessa
    {VERDE, 12, 7, {"...#...", "..###..", ".##.##.", "##.#.##", "..###..", ".##.##.", "##...##"}},     // sorpasso
    {ROSA, 11, 7, {"##...##", ".##.##.", "..###..", "##.#.##", ".##.##.", "..###..", "...#..."}},      // superato
    {ARANCIO, 9, 1, {".......", ".##.##.", "####.##", "###.###", "##.####", ".##.##.", "......."}},    // contatto
    {GRIGIO, 15, 9, {"##..##.", "##..##.", "..##..#", "..##..#", "##..##.", "##..##.", "#......"}},    // arrivo
    {GRIGIO, 10, 9, {"##..##.", "##..##.", "..##..#", "..##..#", "##..##.", "##..##.", "#......"}},
  };
  return S[static_cast<size_t>(c) % 11];
}
Rampa calore(float q) { return q < 0.25f ? BLU : q < 0.55f ? VERDE : q < 0.8f ? ARANCIO : ROSSO; }
std::string orario(double s) { return tempo_testo(std::max(0.0, s)); }
}  // namespace

SchermoReplay::SchermoReplay(Ripresa& r, Regia& regia, Campo campo, const Caratteri& f, comandi::Banco& banco, Vista vista, Che che)
    : r_(r), regia_(regia), campo_(campo), f_(f), banco_(banco), che_(std::move(che)) {
  if (!r_.aperta()) r_.apri();
  regia_.replay = true; regia_.segue_lui = false; regia_.rapporto = 0; regia_.vista = vista; regia_.sguardo = 0;
  profilo();
  r_.vai(std::min(che_.da, r_.passi()));
  regia_.salta();
  if (!che_.nota.empty()) di(che_.nota, 7);
}

void SchermoReplay::chiudi() {
  if (r_.aperta()) r_.chiudi();
  regia_.replay = regia_.pulita = regia_.segue_lui = false; regia_.basso = 0; regia_.rapporto = 0; regia_.avviso.clear();
  regia_.salta();
}

double SchermoReplay::velocita() const { return RITMO[marcia_]; }

void SchermoReplay::profilo() {
  const Traccia& t = regia_.segue_lui ? r_.sua() : r_.mia();
  velocita_.assign(static_cast<size_t>(LARGA), 0); quota_.assign(static_cast<size_t>(LARGA), 0);
  massima_ = 30;
  if (t.vuota()) return;
  const double passo = static_cast<double>(r_.passi()) / LARGA;
  for (size_t i = 0; i < velocita_.size(); ++i) {
    const Attimo a = t.a_passo((static_cast<double>(i) + 0.5) * passo);
    velocita_[i] = static_cast<float>(norma(a.vel));
    quota_[i] = a.appoggi ? 0.0f : 1.0f;           // in aria
    massima_ = std::max(massima_, velocita_[i]);
  }
}

int SchermoReplay::colonna(double passo) const { return X0 + static_cast<int>(limita(passo / std::max<double>(1, r_.passi()), 0, 1) * (LARGA - 1)); }

void SchermoReplay::vai(std::uint32_t passo) {
  passo = std::min(passo, r_.passi());
  if (passo == r_.ora()) return;
  r_.vai(passo); r_.staccato();
  resto_ = 0;
  regia_.salta(false);
}

void SchermoReplay::salta_a(int verso) {
  const std::uint32_t ora = r_.ora();
  std::uint32_t dove = verso > 0 ? r_.passi() : 0;
  for (const auto& f : r_.fatti()) {
    const std::uint32_t q = f.passo > PRIMA ? f.passo - PRIMA : 0;
    if (verso > 0 && q > ora + 60) { dove = q; break; }
    if (verso < 0 && q + SECONDO * 3 / 4 < ora) dove = q;      // appena arrivati si torna a quello ancora prima
  }
  vai(dove);
}

void SchermoReplay::cambia_vista(int quale) {
  int v = static_cast<int>(regia_.vista);
  if (quale >= 0) v = quale;
  else if (regia_.vista == Vista::ruota && regia_.ruota < 3) { ++regia_.ruota; di(nome_vista()); return; }
  else v = (v + 1) % static_cast<int>(Vista::conteggio);
  if (static_cast<Vista>(v) == Vista::abitacolo && regia_.segue_lui) v = static_cast<int>(quale >= 0 ? Vista::cofano : Vista::inseguimento);
  regia_.vista = static_cast<Vista>(v);
  if (regia_.vista == Vista::ruota) regia_.ruota = 0;
  regia_.salta();
  di(nome_vista());
}
std::string SchermoReplay::nome_vista() const {
  std::string s = std::string("vista: ") + nome(regia_.vista);
  if (regia_.vista == Vista::ruota) s += std::string(" ") + RUOTE[regia_.ruota & 3];
  return s;
}

void SchermoReplay::segui(bool lui) {
  if (!campo_.due) { di("in questa corsa non c'era nessun altro"); return; }
  regia_.segue_lui = lui; cambiata_ = true;
  if (lui && regia_.vista == Vista::abitacolo) regia_.vista = Vista::inseguimento;
  profilo(); regia_.salta();
  di(lui ? "si guarda " + campo_.due->stile().nome : "si guarda chi giocava");
}

SchermoReplay::Esito SchermoReplay::passo(const Tasti& t, double dt) {
  tempo_ += dt; avviso_t_ = std::max(0.0, avviso_t_ - dt); sicuro_t_ = std::max(0.0, sicuro_t_ - dt); moto_ += dt;
  urto_ = 0;
  const bool pad = banco_.in_uso;
  if (t.indietro) { if (regia_.rapporto) regia_.rapporto = 0; else return Esito::esci; }
  // fermare, ripartire; in fondo si ricomincia
  if (pad ? t.conferma : t.battuto("Space") || t.pausa) { if (r_.ora() >= r_.passi()) { vai(0); ferma_ = false; } else ferma_ = !ferma_; }
  if (t.su && marcia_ < 6) { ++marcia_; di(std::string("velocità ") + DETTO[marcia_]); }
  if (t.giu && marcia_ > 0) { --marcia_; di(std::string("velocità ") + DETTO[marcia_]); }
  // avanti e indietro: cinque secondi, uno, o un quadro alla volta
  if (t.sinistra || t.destra) {
    const std::uint32_t q = t.maiusc ? 8 : t.ctrl ? SECONDO : 5 * SECONDO, ora = r_.ora();
    if (t.maiusc) ferma_ = true;
    vai(t.destra ? ora + q : ora > q ? ora - q : 0);
  }
  if (t.battuto("PageDown") || t.colpo(Fonte::rb)) salta_a(1);
  if (t.battuto("PageUp") || t.colpo(Fonte::lb)) salta_a(-1);
  if (t.battuto("Home")) vai(0);
  if (t.battuto("End")) vai(r_.passi());
  // che cosa si vede
  if (pad ? t.colpo(Fonte::nord) : t.vista == 9) cambia_vista(-1); else if (!pad && t.vista >= 0 && t.vista < VISTE_GARA) cambia_vista(t.vista);
  for (int i = 0; i < static_cast<int>(Vista::conteggio); ++i) if (const char k[2] = {static_cast<char>('1' + i), 0}; t.battuto(k)) cambia_vista(i);
  if (t.battuto("Tab") || t.colpo(Fonte::rs)) segui(!regia_.segue_lui);
  if (pad ? t.colpo(Fonte::back) : t.informazioni) { striscia_ = (striscia_ + 1) % 3; moto_ = 0; }
  if (pad ? t.colpo(Fonte::ls) : t.danni) regia_.rapporto = (regia_.rapporto + 1) % 3;
  if (t.battuto("F") && regia_.fantasma()) { regia_.mostra_fantasma = !regia_.mostra_fantasma; di(regia_.mostra_fantasma ? "fantasma: sì" : "fantasma: no"); }
  if (t.battuto("S") || t.colpo(Fonte::ovest)) {
    if (!salvata_.empty()) di(salvata_, 4);
    else if (!che_.salva) di("questa corsa non si può salvare");
    else { salvata_ = che_.salva(); di(salvata_, 6); }
  }
  // riprendere a guidare: due volte, perché ciò che viene dopo si perde
  if (pad ? t.colpo(Fonte::start) : t.conferma) {
    const Fase fase = campo_.io().fase;
    if (!r_.esatta()) di("questa corsa si può solo guardare: con il gioco di oggi verrebbe diversa", 5);
    else if (!che_.si_riprende) di("da questa corsa non si può riprendere a guidare");
    else if (fase == Fase::arrivo) di("qui la corsa è già finita: per guidare bisogna tornare un po' indietro", 4);
    else if (sicuro_t_ > 0) return Esito::riprendi;
    else { sicuro_t_ = 4; ferma_ = true; di("premi ancora per guidare da qui: non varrà per i primati", 4); }
  }
  // il mouse: sulla striscia porta a quell'istante, altrove gira attorno all'auto
  const auto& m = t.mouse;
  if (m.mosso || m.premuto) moto_ = 0;
  const bool su = striscia_ == 0 && m.x >= X0 && m.x < X0 + LARGA && m.y >= YP - 12 && m.y < YP + HP + 4;
  sopra_ = su || trascina_ ? std::clamp(m.x - X0, 0, LARGA - 1) : -1;
  if (m.premuto && su) trascina_ = true;
  if (!m.tenuto && !m.premuto) trascina_ = false;
  if (trascina_ && (m.mosso || m.premuto)) vai(static_cast<std::uint32_t>(static_cast<double>(sopra_) / (LARGA - 1) * r_.passi()));
  double gira = 0, alza = 0;
  if (!trascina_ && m.tenuto && !su && m.mosso && std::abs(m.dx) + std::abs(m.dy) > 1) { gira = -m.dx * 0.008; alza = m.dy * 0.006; }
  if (pad) {
    const auto leva = [&](Fonte a, Fonte b) { const double q = banco_.stato.di(b) - banco_.stato.di(a); return std::fabs(q) > 0.2 ? (q - std::copysign(0.2, q)) / 0.8 : 0.0; };
    gira += -leva(Fonte::rx_meno, Fonte::rx_piu) * 2.4 * dt; alza += leva(Fonte::ry_meno, Fonte::ry_piu) * 1.6 * dt;
  }
  if (gira != 0 || alza != 0) {
    if (regia_.vista != Vista::orbita) cambia_vista(static_cast<int>(Vista::orbita));
    regia_.orbita.giro += gira; regia_.orbita.alza = limita(regia_.orbita.alza + alza, -0.05, 1.35);
  }
  if (m.rotella) { if (regia_.vista != Vista::orbita) cambia_vista(static_cast<int>(Vista::orbita)); regia_.orbita.lontano = limita(regia_.orbita.lontano * std::pow(0.88, m.rotella), 2.6, 40); }
  // i grilletti scorrono: a destra corre avanti, a sinistra torna indietro
  spinta_ = 0;
  if (pad) { const double q = banco_.stato.di(Fonte::rt) - banco_.stato.di(Fonte::lt); if (std::fabs(q) > 0.12) spinta_ = q; }

  // il tempo che passa
  const double ritmo = spinta_ != 0 ? spinta_ * 10 : trascina_ || ferma_ ? 0 : velocita();
  double scorso = 0;
  if (ritmo < 0) {
    scorre_ += dt;
    if (scorre_ > 0.10) { const auto q = static_cast<std::uint32_t>(-ritmo * scorre_ * SECONDO); vai(r_.ora() > q ? r_.ora() - q : 0); scorre_ = 0; }
  } else if (ritmo > 0) {
    scorre_ = 0;
    resto_ += std::min(dt, 0.1) * ritmo * SECONDO;
    const auto n = static_cast<std::uint32_t>(resto_);
    resto_ -= n;
    const std::uint32_t era = r_.ora();
    for (std::uint32_t k = 0; k < n; ++k) {
      if (!r_.avanza(1)) { ferma_ = true; break; }
      urto_ = std::max(urto_, (regia_.segue_lui ? *campo_.lui() : campo_.io()).auto_.urto());
    }
    scorso = static_cast<double>(r_.ora() - era) / SECONDO;
    if (r_.staccato()) regia_.salta(false);
  }
  regia_.basso = striscia_ == 0 ? ALTA : 0;
  regia_.pulita = striscia_ == 2;
  regia_.avviso.clear();
  regia_.avanza(scorso, regia_.segue_lui && campo_.due ? campo_.due->comandi_suoi() : r_.comandi());
  return Esito::resta;
}

std::string SchermoReplay::detto(const Fatto& f) const {
  std::string s = nome(f.che);
  switch (f.che) {
    case Fatto::Che::salto: s += ", " + virgola(f.valore, 1) + " s in aria"; break;
    case Fatto::Che::botta: s += ", " + std::to_string(static_cast<int>(f.valore * 3.6 + 0.5)) + " km/h persi"; break;
    case Fatto::Che::rimessa: if (f.valore > 0) s += ", +" + virgola(f.valore, 1) + " s"; break;
    case Fatto::Che::arrivo: case Fatto::Che::arrivo_suo: if (f.valore > 0) s += ", " + tempo_testo(f.valore); break;
    default: if (!f.testo.empty()) s = f.che == Fatto::Che::guasto ? f.testo : s + ": " + f.testo;
  }
  return s;
}

void SchermoReplay::disegna(Tela& t, const Scritte& sc) {
  regia_.disegna(t);
  if (avviso_t_ > 0 && (striscia_ < 2 || avviso_t_ > 1.4)) {
    const int w = f_.medio.misura(avviso_) + 32, y = regia_.vista == Vista::abitacolo ? 120 : 64;
    lastra(t, LARGO / 2 - w / 2, y, w, 26); f_.medio.disegna(t, LARGO / 2, y + 8, avviso_, BIANCO, Allinea::centro, NERO);
  }
  if (striscia_ == 2) { if (moto_ < 2) f_.piccolo.disegna(t, LARGO - 12, ALTO - 16, (sc.pad ? comandi::scritta(Fonte::back, banco_.profilo() ? banco_.profilo()->famiglia : comandi::Famiglia::xbox) : sc.dati) + ": comandi del replay", CHIARO, Allinea::destra, NERO); return; }
  if (striscia_ == 1) return;
  // la striscia
  for (int j = Y0; j < ALTO; ++j) for (int i = 0; i < LARGO; ++i) { auto& c = t.riga(j)[i]; c = tono(GRIGIO, 0.7f + static_cast<float>(c & 15) * 0.07f, i, j); }
  t.rettangolo(0, Y0, LARGO, 1, tinta(GRIGIO, 6)); t.rettangolo(0, Y0 + 1, LARGO, 1, NERO);
  const bool finita = r_.ora() >= r_.passi();
  // fermo, va, torna indietro: un disegno che si capisce al volo
  const int bx = X0, by = Y0 + 7;
  if (spinta_ < 0) { t.poligono({{bx + 0.0, by + 7.0}, {bx + 7.0, by + 0.0}, {bx + 7.0, by + 14.0}}, ORO); t.poligono({{bx + 7.0, by + 7.0}, {bx + 14.0, by + 0.0}, {bx + 14.0, by + 14.0}}, ORO); }
  else if (spinta_ > 0) { t.poligono({{bx + 0.0, by + 0.0}, {bx + 7.0, by + 7.0}, {bx + 0.0, by + 14.0}}, ORO); t.poligono({{bx + 7.0, by + 0.0}, {bx + 14.0, by + 7.0}, {bx + 7.0, by + 14.0}}, ORO); }
  else if (ferma_) { t.rettangolo(bx + 1, by, 4, 14, finita ? SPENTO : ORO); t.rettangolo(bx + 8, by, 4, 14, finita ? SPENTO : ORO); }
  else t.poligono({{bx + 1.0, by + 0.0}, {bx + 13.0, by + 7.0}, {bx + 1.0, by + 14.0}}, tinta(VERDE, 12));
  f_.medio.disegna(t, X0 + 22, Y0 + 9, orario(r_.ora() * PASSO), BIANCO, Allinea::sinistra, NERO);
  f_.piccolo.disegna(t, X0 + 84, Y0 + 12, "/ " + orario(r_.passi() * PASSO), SPENTO);
  f_.medio.disegna(t, X0 + 164, Y0 + 9, DETTO[marcia_], marcia_ == 3 ? CHIARO : ORO, Allinea::sinistra, NERO);
  f_.piccolo.disegna(t, X0 + 204, Y0 + 12, nome_vista(), CHIARO);
  f_.piccolo.disegna(t, X0 + LARGA, Y0 + 12, che_.titolo, CHIARO, Allinea::destra);
  // ciò che è appena successo, detto a parole
  const Fatto* detto_ = nullptr;
  for (const auto& f : r_.fatti()) if (f.passo <= r_.ora() && r_.ora() - f.passo < SECONDO * 5 / 2 && (!detto_ || segno(f.che).peso >= segno(detto_->che).peso)) detto_ = &f;
  if (detto_) { const auto& s = segno(detto_->che); f_.medio.disegna(t, LARGO / 2 + 40, Y0 + 9, detto(*detto_), tinta(s.r, s.chiaro), Allinea::centro, NERO); }
  // il profilo: alto quanto si andava forte, coi colori della velocità; il già visto è acceso
  const int io = colonna(r_.ora());
  t.rettangolo(X0 - 1, YP - 1, LARGA + 2, HP + 2, NERO);
  for (int i = 0; i < LARGA; ++i) {
    const float q = velocita_[static_cast<size_t>(i)] / massima_;
    const int h = std::max(1, static_cast<int>(q * HP));
    const bool visto = X0 + i <= io;
    for (int j = 0; j < h; ++j) t.pixel(X0 + i, YP + HP - 1 - j, tono(calore(q), (visto ? 6.0f : 2.6f) + static_cast<float>(j) / HP * (visto ? 5.0f : 2.4f), X0 + i, YP + HP - 1 - j));
    if (quota_[static_cast<size_t>(i)] > 0) t.pixel(X0 + i, YP + HP - 1 - h, tinta(VETRO, visto ? 14 : 8));      // per aria
  }
  // i segnalibri: una tacca ciascuno, e il segno per quelli che ci stanno, dai più importanti
  std::vector<const Fatto*> v;
  for (const auto& f : r_.fatti()) v.push_back(&f);
  std::stable_sort(v.begin(), v.end(), [](const Fatto* a, const Fatto* b) { return segno(a->che).peso > segno(b->che).peso; });
  std::vector<int> presi;
  for (const Fatto* f : v) {
    const auto& s = segno(f->che);
    const int x = colonna(f->passo);
    t.rettangolo(x, YP - 3, 1, 3, tinta(s.r, s.chiaro));
    if (std::any_of(presi.begin(), presi.end(), [&](int q) { return std::abs(q - x) < 9; })) continue;
    presi.push_back(x);
    const bool acceso = f == detto_;
    for (int j = 0; j < 7; ++j) for (int i = 0; i < 7; ++i) if (s.riga[j][i] == '#') t.pixel(x - 3 + i, YP - 11 + j, tinta(s.r, acceso ? 15 : s.chiaro));
  }
  // dove siamo
  t.rettangolo(io - 1, YP - 2, 3, HP + 4, NERO); t.rettangolo(io, YP - 3, 1, HP + 6, BIANCO);
  t.poligono({{io - 4.0, YP + HP + 6.0}, {io + 5.0, YP + HP + 6.0}, {io + 0.5, YP + HP + 1.0}}, BIANCO);
  if (sopra_ >= 0) {                               // dove porta il mouse
    const int x = X0 + sopra_;
    t.rettangolo(x, YP, 1, HP, ORO);
    const double passo = static_cast<double>(sopra_) / (LARGA - 1) * r_.passi();
    std::string s = orario(passo * PASSO) + "   " + std::to_string(static_cast<int>(velocita_[static_cast<size_t>(sopra_)] * 3.6f + 0.5f)) + " km/h";
    const Fatto* vicino = nullptr;
    for (const auto& f : r_.fatti()) if (std::abs(colonna(f.passo) - x) <= 4 && (!vicino || segno(f.che).peso > segno(vicino->che).peso)) vicino = &f;
    if (vicino) s += "   " + detto(*vicino);
    const int w = f_.piccolo.misura(s) + 16, xx = std::clamp(x - w / 2, 4, LARGO - 4 - w);
    t.rettangolo(xx, Y0 - 22, w, 18, NERO); t.cornice(xx, Y0 - 22, w, 18, tinta(GRIGIO, 6)); f_.piccolo.disegna(t, xx + 8, Y0 - 17, s, BIANCO);
  }
  std::string aiuto;
  if (sc.pad) {
    const auto k = banco_.profilo() ? banco_.profilo()->famiglia : comandi::Famiglia::xbox;
    const auto q = [&](Fonte f) { return comandi::scritta(f, k); };
    aiuto = sc.conferma + " ferma e va   " + q(Fonte::lt) + " " + q(Fonte::rt) + " scorri   " + q(Fonte::lb) + " " + q(Fonte::rb) + " segnalibri   " + q(Fonte::nord) + " vista   " + q(Fonte::rs) + " segui l'altro   " + q(Fonte::ls) + " danni   " + q(Fonte::start) + " guida da qui   " + q(Fonte::ovest) + " salva   " + q(Fonte::back) + " nascondi   " + sc.indietro + " esci";
  } else aiuto = "SPAZIO ferma e va   su e giù velocità   sinistra e destra 5 s   PagSu PagGiù segnalibri   C vista   TAB segui l'altro   INVIO guida da qui   S salva   H nascondi   ESC esci";
  f_.piccolo.disegna(t, LARGO / 2, ALTO - 15, aiuto, SPENTO, Allinea::centro);
}

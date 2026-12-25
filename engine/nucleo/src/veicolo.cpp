#include "nucleo/veicolo.hpp"

#include "nucleo/rilievo.hpp"

namespace nucleo {
namespace {
constexpr double ARIA = 1.20;           // kg/m3
constexpr double RILASSO_X = 0.18;      // m, lunghezza di rilassamento longitudinale
constexpr double RILASSO_Y = 0.32;      // m, trasversale
constexpr int MEZZI = 4;                // passi della ruota in un passo dell'auto
constexpr double PRESSIONE_DERIVA = 0.5, PRESSIONE_ROTOLA = 0.4, PRESSIONE_PRESA = 0.5;      // la pressione delle gomme: esponenti e quanta presa costa sbagliarla
constexpr double CAMPANATURA_DRITTA = 8, CAMPANATURA_CURVA = 12;      // 1/rad2: presa persa in frenata da una ruota inclinata, e in curva da una che non pende dei due gradi giusti
constexpr double PIENA_DERIVA = 0.12;   // quanto spinge una gomma inclinata rispetto a una che va di traverso dello stesso angolo

struct Terreno { double aderenza, picco, rotolamento; };   // fattore di mu, allargamento del picco, resistenza
// Le strade ghiacciate di Stunts si percorrono per intero: qui sono neve battuta e sabbiata, non un lago gelato.
double ghiaccio_sabbiato(const Scheda& s) { return 0.16 + s.gom.ghiaccio; }
Terreno terreno(Fondo f, const Scheda& s) {
  switch (f) {
    case Fondo::asfalto: return {1.0, 1.0, 0.013};
    case Fondo::duro: return {0.92, 1.0, 0.014};
    case Fondo::terra: return {s.gom.sterrato, 2.0, 0.028};
    case Fondo::ghiaccio: return {ghiaccio_sabbiato(s), 1.6, 0.014};
    case Fondo::neve: return {0.34 + s.gom.ghiaccio, 1.8, 0.03};
    case Fondo::erba: return {s.gom.erba, 2.2, 0.065};
    case Fondo::acqua: return {0.25, 2.5, 0.35};
  }
  return {1, 1, 0.013};
}
}  // namespace

double curva_gomma(double r) {
  // formula magica con C = 1,45 e picco esatto in r = 1
  constexpr double C = 1.45, B = 1.80, E = -0.1155;
  const double x = B * r;
  return std::sin(C * std::atan(x - E * (x - std::atan(x))));
}

Veicolo::Veicolo(const Scheda& s) : danni(s), s_(s), m_(s.massa.totale) {
  const double L = s.dim.passo, a = L * (1 - s.massa.anteriore), b = L * s.massa.anteriore, h = s.massa.baricentro, vera = s.altezza_baricentro();      // h: nel disegno della scocca; vera: da terra, con l'altezza regolata
  // inerzie: imbardata da m·a·b corretta dagli sbalzi, beccheggio poco meno, rollio dalla sagoma
  const double iy = m_ * (a * b * 0.92 + 0.012 * s.dim.lunghezza * s.dim.lunghezza);
  inerzia_ = {iy * 0.94, iy, m_ * (s.dim.larghezza * s.dim.larghezza + s.dim.altezza * s.dim.altezza) / 12 * 1.05};
  for (size_t i = 0; i < 4; ++i) {
    const bool ant = i < 2;
    const double f = ant ? s.sos.frequenza_ant : s.sos.frequenza_post;
    const double mw = m_ * (ant ? s.massa.anteriore : 1 - s.massa.anteriore) / 2;
    const double w = 2 * PI * f, affondo = GRAVITA / (w * w);
    mr_[i] = s.geo.non_sospesa[ant ? 0 : 1];
    const double sopra = mw - mr_[i];                   // ciò che la molla regge: l'angolo d'auto senza la sua ruota
    raggio_[i] = ant ? s.gom.raggio_ant : s.gom.raggio_post;
    carico0_[i] = mw * GRAVITA;
    k_[i] = sopra * w * w;
    c_[i] = 2 * s.sos.smorzamento * sopra * w;
    kg_[i] = s.geo.gomma[ant ? 0 : 1];
    cg_[i] = 2 * 0.06 * std::sqrt(kg_[i] * mr_[i]);
    libero_[i] = raggio_[i] + carico0_[i] / kg_[i];     // raggio della gomma non schiacciata
    const double alza = s.reg.alza[ant ? 0 : 1];        // più alta: più corsa verso il tampone e meno verso il basso
    const double estensione = std::min(affondo, s.sos.corsa * 0.5 - alza);
    riposo_[i] = estensione;
    base_[i] = affondo - estensione;                    // precarico della molla a ruota pendente
    fine_[i] = estensione + (s.sos.corsa * 0.5 + alza); // da qui lavora il tampone
    const double x = (ant ? s.dim.carreggiata_ant : s.dim.carreggiata_post) / 2 * (i % 2 ? 1 : -1);
    attacco_[i] = {x, -(h + alza - raggio_[i]) - estensione, ant ? a : -b};
    const double massa_ruota = 9 + 0.0085 * m_ * (ant ? 0.95 : 1.1);
    jr_[i] = 0.75 * massa_ruota * raggio_[i] * raggio_[i];
  }
  // ruote e scocca si dividono massa e inerzia: su e giù ognuna va per conto suo, nel piano della strada vanno insieme
  sospesa_ = m_; inerzia_sospesa_ = inerzia_;
  double leva = 0;
  for (size_t i = 0; i < 4; ++i) {
    sospesa_ -= mr_[i]; leva += mr_[i] * attacco_[i].z;
    inerzia_sospesa_.x -= mr_[i] * attacco_[i].z * attacco_[i].z;
    inerzia_sospesa_.z -= mr_[i] * attacco_[i].x * attacco_[i].x;
  }
  arretra_ = -leva / sospesa_;
  inerzia_sospesa_.x = std::max(inerzia_sospesa_.x, inerzia_.x * 0.5);
  inerzia_sospesa_.z = std::max(inerzia_sospesa_.z, inerzia_.z * 0.5);
  barra_[0] = k_[0] * s.sos.antirollio * s.sos.antirollio_ant * 2;
  barra_[1] = k_[2] * s.sos.antirollio * (1 - s.sos.antirollio_ant) * 2;
  if (s.reg.incrocio != 0) {                         // una diagonale più tesa dell'altra: il precarico che sposta quel peso, molla, barra e gomma comprese
    const double sposta = s.reg.incrocio * m_ * GRAVITA / 2;
    for (size_t i = 0; i < 4; ++i) {
      const double n = (i == 0 || i == 3 ? sposta : -sposta) * (i < 2 ? 1 : attacco_[1].x / attacco_[3].x);
      tesa_[i] = n * (1 + (k_[i] + 2 * barra_[i / 2]) / kg_[i]) / k_[i];
    }
  }
  for (int e = 0; e < 2; ++e) {
    const double pr = s.reg.gonfia[e];
    if (pr == 1) continue;
    gonfia_[e] = {pr, std::pow(pr, -PRESSIONE_DERIVA), std::pow(pr, -PRESSIONE_ROTOLA), std::pow(pr, 0.35), 1 + 0.22 * limita(1 - pr, -0.6, 0.6)};
  }
  const double qa = s.tra.integrale ? s.tra.quota_ant : 0;
  quota_ = {qa / 2, qa / 2, (1 - qa) / 2, (1 - qa) / 2};
  // quanta parte del beccheggio passa dai bracci, per newton di frenata e di trazione della ruota
  for (int e = 0; e < 2; ++e) {
    const double parte = e ? 1 - qa : qa, verso = e ? 1 : -1;
    anti_frena_[e] = verso * s.geo.anti[e] * vera / L / 0.5;
    anti_tira_[e] = parte > 0 ? verso * s.geo.anti[e] * vera / L / std::max(parte, 0.3) : 0;
  }
  for (const auto& p : s.mot.coppia) coppia_max_ = std::max(coppia_max_, p.second);
  su_ = s.giri_di_cambiata();
  const double pav = s.dim.lunghezza / 2 + (b - a) * -0.5, pdi = s.dim.lunghezza - pav;   // sporgenze dal baricentro
  const double lx = s.dim.larghezza / 2 * 0.96, basso = -(h - s.dim.luce), tetto = s.dim.altezza - h;
  const double cintura = basso + (s.dim.altezza - s.dim.luce) * 0.52;
  // paraurti: in pianta girano verso il fianco, quindi agli angoli finiscono prima; da sotto salgono almeno di undici gradi oltre le ruote
  const double sotto_a = std::max(basso + 0.07, (pav - a) * 0.194 - h), sotto_p = std::max(basso + 0.09, (pdi - b) * 0.194 - h);
  for (double x : {-lx, lx}) {
    for (const Vec3& p : {Vec3{x * 0.50, sotto_a, pav}, Vec3{x * 0.92, sotto_a + 0.02, pav - 0.24}, Vec3{x * 0.50, sotto_p, -pdi}, Vec3{x * 0.92, sotto_p + 0.02, -pdi + 0.18}, Vec3{x, cintura, pav * 0.94},
                          Vec3{x, cintura, -pdi * 0.96}, Vec3{x, basso + 0.02, 0}, Vec3{x * 0.62, tetto, -0.15}, Vec3{x * 0.62, tetto, -0.9}})
      punti_.push_back(p);
  }
  sani_ = punti_;
  ammaccata_ = danni.versione();
}

Vec3 Veicolo::dal_muso(const Vec3& braccio) const { const Vec3 p = q.antiruota(braccio); return {p.x, p.y + s_.massa.baricentro, s_.rob.muso + attacco_[0].z - p.z}; }

void Veicolo::posa(const Vec3& suolo, const Quat& assetto) {
  q = assetto;
  if (s_.reg.alza[0] != s_.reg.alza[1]) q = q * Quat::asse({1, 0, 0}, (s_.reg.alza[1] - s_.reg.alza[0]) / s_.dim.passo);      // più alta dietro: il muso guarda in giù
  pos = suolo + q.ruota({0, s_.altezza_baricentro(), 0});
  vel = {}; rot = {};
  for (size_t i = 0; i < 4; ++i) {
    Ruota& r = ruote[i];
    const double angolo = r.angolo, freno = r.temperatura_freno;
    r = Ruota{};
    r.angolo = angolo; r.temperatura_freno = freno;
    r.corsa = riposo_[i]; r.schiaccia = libero_[i] - raggio_[i];
    r.inclina = (i % 2 ? 1 : -1) * s_.geo.campanatura[i / 2]; r.punta = (i % 2 ? -1 : 1) * s_.geo.convergenza[i / 2];
  }
  cremagliera = torsione = motore_piega = sterza_ = fatica_ = motore_va_ = coppia_motore_ = 0;
  spinta_ = {}; carica_ = {}; suolo_[0] = suolo_[1] = 1;
  giri_rad = s_.mot.minimo * PI / 30;
  pressione = 0; marcia = 1; cambiata = 0; attesa_ = 0; retro_ = 0; taglio_ = 0; piede_ = 0; urto_ = 0; gas_effettivo = 0; da_fuori_ = 0; aria = {};
  acc_ = {0, GRAVITA, 0};
}

void Veicolo::nuova() {                             // una corsa ricominciata deve essere identica a una appena partita, bit per bit
  Veicolo f(s_);
  f.aiuti = aiuti;
  f.danni = std::move(danni);                       // sempre lo stesso contatore: chi disegna si accorge che è cambiata
  f.danni.nuova();
  *this = std::move(f);
}

void Veicolo::lancia(double v) {
  vel = avanti() * v;
  for (size_t i = 0; i < 4; ++i) ruote[i].omega = v / raggio_[i];
  marcia = 1;
  while (marcia < static_cast<int>(s_.tra.marce.size()) && v / raggio_[2] * rapporto(marcia) * 30 / PI > su_[static_cast<size_t>(marcia - 1)] * 0.85) ++marcia;
  giri_rad = std::max(s_.mot.minimo * PI / 30, v / raggio_[2] * rapporto(marcia));
}

double Veicolo::rapporto(int g) const {
  if (g == 0) return 0;
  if (g < 0) return -s_.tra.retromarcia * s_.tra.finale;
  return s_.tra.marce[static_cast<size_t>(g - 1)] * s_.tra.finale;
}

Vec3 Veicolo::mozzo_auto(int i) const {
  Vec3 p = attacco_[static_cast<size_t>(i)];
  p.y += ruote[static_cast<size_t>(i)].corsa;
  return p;
}
double Veicolo::bar(int i) const {                  // il manometro segna i bar sopra l'aria di fuori; l'aria nella gomma si scalda con lei
  const auto n = static_cast<size_t>(i);
  const double fredda = s_.gom.bar[i / 2] * s_.reg.gonfia[i / 2];
  return std::max(0.0, ((fredda + 1.013) * (ruote[n].gomma + 273) / 293 - 1.013) * danni.pressione(n));
}
Vec3 Veicolo::mozzo(int i) const { return pos + q.ruota(mozzo_auto(i)); }

void Veicolo::automatico(const Comandi& c, double dt) {
  const int n = static_cast<int>(s_.tra.marce.size());
  piede_ += (c.gas - piede_) * dt / (c.gas > piede_ ? 0.12 : 1.6);      // memoria del piede: niente cambiate a ogni ritocco del gas
  attesa_ = std::max(0.0, attesa_ - dt);
  const auto innesta = [&](int g) { marcia = g; cambiata = s_.tra.cambiata * danni.effetti().cambiata; attesa_ = s_.tra.cambiata + 0.25; };
  const auto buona = [&](int g, int verso) { while (g > 1 && g < n && !entra(g)) g += verso; return entra(g) ? g : marcia; };       // con un cambio ferito si salta la marcia che non c'è più
  if (!aiuti.cambio_automatico) {
    if (c.cambio && cambiata <= 0) {
      const int g = buona(static_cast<int>(limita(marcia + c.cambio, -1, n)), c.cambio);
      if (g != marcia && (g >= 0 || velocita() < 1.5)) innesta(g);
    }
    return;
  }
  // freno tenuto da fermi: retromarcia; gas: di nuovo in prima
  const double v = velocita();
  if (marcia > 0 && c.freno > 0.5 && c.gas < 0.1 && v < 0.6) retro_ += dt; else if (marcia > 0) retro_ = 0;
  if (marcia > 0 && retro_ > 0.45) { innesta(-1); return; }
  if (marcia < 0) { if (c.gas > 0.3 && v > -1.0) { innesta(1); retro_ = 0; } return; }
  if (marcia == 0) { innesta(1); return; }
  if (cambiata > 0 || attesa_ > 0 || appoggi() < 2) return;
  const double raggio = s_.gom.raggio_post;
  const auto giri_in = [&](int g) { return std::fabs(v) / raggio * rapporto(g) * 30 / PI; };
  const double carico = 0.50 + 0.50 * satura(piede_ * 1.1);
  // in piena curva o all'attacco di una salita ripida la marcia si tiene tirata: cambiare lì toglie la spinta quando serve
  const double tira = std::fabs(acc_.x) > 0.6 * GRAVITA || avanti().y > 0.12 ? 1.0 : carico;
  if (marcia < n && (giri_in(marcia) > su_[static_cast<size_t>(marcia - 1)] * tira)) { if (const int su = buona(marcia + 1, 1); su != marcia) innesta(su); return; }
  if (std::fabs(acc_.x) > 0.6 * GRAVITA && giri_in(marcia) > 0.42 * s_.mot.limitatore) return;     // non si scala in piena curva
  // in scalata si va dritti alla marcia giusta, senza passare per quelle in mezzo. In salita col piede giù si scala prima: la marcia lunga
  // non ce la fa. Mai però mentre il muso ruota: è il labbro di una rampa, e lì la spinta non si toglie
  const double giu = avanti().y > 0.12 && piede_ > 0.6 && std::fabs(rot.x) < 0.10 ? 0.80 : carico - 0.27;
  int g = marcia;
  while (g > 1 && giri_in(g - 1) < su_[static_cast<size_t>(g - 2)] * giu) --g;
  if (g != marcia && !entra(g)) g = buona(g, -1);
  if (g != marcia) innesta(g);
}

void Veicolo::trasmissione(const Comandi& c, double gas, double dt) {
  const auto& mt = s_.mot;
  const Effetti& ef = danni.effetti();
  const double giri_ora = giri(), wmin = mt.minimo * PI / 30;
  // sovralimentazione: la pressione insegue il gas, più in fretta se il motore gira alto
  const double richiesta = mt.turbo ? gas * satura((giri_ora - mt.soglia * 0.7) / (mt.piena - mt.soglia * 0.7)) : 0;
  if (mt.turbo) {
    const double tau = richiesta > pressione ? mt.ritardo * limita(mt.piena / std::max(giri_ora, 800.0), 0.5, 2.5) : 0.18;
    pressione += (richiesta - pressione) * satura(dt / tau);
  }
  double resa = 1;
  if (mt.turbo) {
    const double b = mescola(1.0, mt.base, satura((giri_ora - mt.soglia * 0.7) / (mt.piena - mt.soglia * 0.7)));
    resa = b + (1 - b) * pressione * ef.turbo;
  }
  // freno motore dalle perdite per attrito e pompaggio (pressione media in bar sulla cilindrata)
  const double bar = 0.9 + 1.1 * (giri_ora / 7000) * (giri_ora / 7000) + 0.6;
  const double trascinamento = mt.cilindrata * 1e-6 * bar * 1e5 / (4 * PI) * ef.trascina, limitatore = mt.limitatore * ef.giri;
  double g = cambiata > 0 ? 0 : gas;
  if (giri_ora > limitatore) g *= satura(1 - (giri_ora - limitatore) / 60);
  double t = g * s_.coppia_a(giri_ora) * resa * ef.coppia - (1 - g) * trascinamento;
  potenza_ = std::max(0.0, t) * giri_rad;
  coppia_motore_ = t;
  disco_ = 0;
  if (giri_rad < wmin && ef.coppia > 0) t = std::max(t, (wmin - giri_rad) * mt.inerzia * 25);     // regolatore del minimo
  giri_rad = std::max(giri_rad + t / mt.inerzia * dt, ef.coppia > 0 ? wmin * 0.5 : 0.0);

  // frizione: un impulso che pareggia le velocità, limitato da ciò che il disco può trasmettere
  const double R = rapporto(marcia);
  if (R != 0 && cambiata <= 0 && !ef.a_vuoto) {
    double wg = 0, cedevole = 0;
    for (size_t i = 0; i < 4; ++i) { wg += quota_[i] * ruote[i].omega * R; cedevole += quota_[i] * quota_[i] / jr_[i]; }
    cedevole *= R * R;
    // stacco: finché i dischi strisciano la frizione tiene il motore a un regime che cresce col gas, come fa un piede esperto
    // (e il turbo ha tempo di svegliarsi); quando le velocità si pareggiano si chiude del tutto
    const double corsa_giri = mt.limitatore * PI / 30 - wmin, basso = wmin * 1.08 + 0.40 * limita(c.gas, 0, 1) * corsa_giri;
    const bool chiusa = wg > wmin * 1.05 && std::fabs(giri_rad - wg) < 14;
    double presa = chiusa || wg > basso + 0.15 * corsa_giri ? 1.0 : satura((giri_rad - basso) / (0.15 * corsa_giri));
    if (!chiusa) presa *= 1 - 0.85 * taglio_;                       // chi parte forte alleggerisce anche la frizione
    if (c.freno_mano) presa = 0;
    double coppia_disco = 1.9 * coppia_max_ * presa * ef.disco;
    if (!chiusa && aiuti.antislittamento && marcia == 1) {
      // e lascia passare solo la coppia che le gomme reggono: in salita, da fermi, uno stacco brusco farebbe slittare e tagliare senza fine
      double tiene = 0;
      for (size_t i = 0; i < 4; ++i) {
        const Ruota& r = ruote[i];
        if (quota_[i] <= 0 || !r.contatto) continue;
        tiene += s_.gom.mu * terreno(r.fondo, s_).aderenza * intemperie(r, i, 0) * std::max(0.55, 1 - s_.gom.sensibilita * (r.carico / carico0_[i] - 1)) * r.carico * raggio_[i];
      }
      coppia_disco = std::min(coppia_disco, std::max(1.02 * tiene, 0.25 * m_ * GRAVITA * raggio_[2]) / (R * s_.tra.rendimento));
    }
    const double limite = coppia_disco * dt;
    const double p = limita((giri_rad - wg) / (1 / mt.inerzia + cedevole), -limite, limite);
    giri_rad -= p / mt.inerzia;
    const double rendimento = s_.tra.rendimento * ef.rendimento, resa_tr = p > 0 ? rendimento : 1 / rendimento;
    if (!chiusa) disco_ = std::fabs(p / dt * (giri_rad - wg));
    for (size_t i = 0; i < 4; ++i) ruote[i].omega += quota_[i] * R * p * resa_tr / jr_[i];
    // differenziali autobloccanti: attrito fra i due semiassi, in proporzione alla coppia più un precarico
    const double coppia_ponte = std::fabs(p / dt * R);
    const auto blocca = [&](size_t a, size_t b, double k, double quota) {
      if (k <= 0) return;
      const double lim = k * (coppia_ponte * quota * 0.5 + 60 + (k > 0.95 ? 5000 : 0)) * dt;
      const double d = limita((ruote[a].omega - ruote[b].omega) / (1 / jr_[a] + 1 / jr_[b]), -lim, lim);
      ruote[a].omega -= d / jr_[a];
      ruote[b].omega += d / jr_[b];
    };
    const bool staccati = s_.reg.fino_a > 0 && norma(vel) > s_.reg.fino_a;      // blocchi a comando che da soli si tolgono, come sulla Carrera 4
    const double centro = staccati ? s_.reg.oltre[1] : s_.tra.blocco_centro;
    blocca(2, 3, staccati ? s_.reg.oltre[2] : s_.tra.blocco_post, quota_[2] * 2);
    if (s_.tra.integrale) {
      blocca(0, 1, staccati ? s_.reg.oltre[0] : s_.tra.blocco_ant, quota_[0] * 2);
      if (centro > 0) {
        const double wa = (ruote[0].omega + ruote[1].omega) / 2, wp = (ruote[2].omega + ruote[3].omega) / 2;
        const double ja = 2 * jr_[0], jp = 2 * jr_[2];
        const double lim = std::min(centro, 1.0) * (coppia_ponte * 0.5 + 80 + (centro > 1 ? 5000 : 0)) * dt;      // oltre uno: innesto a denti, non slitta
        const double d = limita((wa - wp) / (1 / ja + 1 / jp), -lim, lim);
        ruote[0].omega -= d / ja; ruote[1].omega -= d / ja;
        ruote[2].omega += d / jp; ruote[3].omega += d / jp;
      }
    }
  }
}

void Veicolo::passo(const Comandi& ingresso, const Maglia& mondo, double dt) {
  Comandi c = ingresso;
  automatico(c, dt);
  cambiata = std::max(0.0, cambiata - dt);
  if (marcia < 0 && aiuti.cambio_automatico) std::swap(c.gas, c.freno);   // in retro il pedale del freno spinge indietro

  const Vec3 alto_ = alto(), avanti_ = avanti();
  const Vec3 w = q.ruota(rot);
  const Vec3 v_auto = q.antiruota(vel);
  const Vec3 v_aria = clima.attivo ? vel - aria - clima.vento : vel - aria;              // quanta aria incontra davvero: meno, in scia a un'altra auto
  const Effetti& ef = danni.effetti();
  Uso uso;
  // quanto gira dentro l'auto prima di questo passo: ciò che ruote e motore guadagnano, la scocca lo perde
  const auto trottola = [&] {
    double ruota = 0;
    for (size_t i = 0; i < 4; ++i) ruota += jr_[i] * ruote[i].omega;
    const double albero = s_.mot.inerzia * giri_rad;
    return s_.motore_trasverso ? Vec3{ruota + albero, 0, 0} : Vec3{ruota, 0, albero};
  };
  const Vec3 girava = trottola();

  // sterzo
  double delta = limita(c.sterzo, -1, 1) * s_.angolo_sterzo, eccesso = 0;
  if (aiuti.sterzo_assistito && v_auto.z > 4) {
    const double gamma = std::atan2(v_auto.x + rot.y * attacco_[0].z, v_auto.z);     // dove va davvero l'avantreno
    const double utile = s_.gom.deriva_picco * 1.15 * mescola(3.0, 1.0, satura((v_auto.z - 4) / 12));
    delta = limita(delta, gamma - utile, gamma + utile);
    // se il retrotreno passa il picco, le mani vanno da sole incontro alla sbandata
    const double coda = std::atan2(v_auto.x + rot.y * attacco_[2].z, v_auto.z), soglia = s_.gom.deriva_picco_post * 0.9;
    eccesso = std::fabs(coda) > soglia ? coda - segno(coda) * soglia : 0;
    delta += eccesso * 1.15;
    delta = limita(delta, -s_.angolo_sterzo, s_.angolo_sterzo);
  }
  // la scatola insegue le mani: una ventina di millesimi, il tempo che piantone e boccole si tendano
  sterza_ += ((delta - cremagliera) * 6400 - sterza_ * 150) * dt;
  cremagliera += sterza_ * dt;
  delta = cremagliera * ef.sterzo + ef.storto;
  const double curva = std::tan(delta) / s_.dim.passo;
  for (size_t i = 0; i < 2; ++i) ruote[i].sterzata = std::atan(s_.dim.passo * curva / (1 - attacco_[i].x * curva * 0.6));

  // antislittamento: toglie gas quando le motrici passano il picco
  double gas = limita(c.gas, 0, 1);
  if (aiuti.antislittamento && gas > 0) {
    double peggio = 0;
    for (size_t i = 0; i < 4; ++i)
      if (quota_[i] > 0 && ruote[i].contatto && ruote[i].ux > 0) peggio = std::max(peggio, ruote[i].rho);
    // un taglio che insegue lo slittamento: pronto a crescere, lento a calare, come una centralina ben tarata
    const double e = peggio - 0.92;
    taglio_ = limita(taglio_ + (e > 0 ? std::min(e, 1.0) * 14 : e * 3.5) * dt, 0, 0.92);
    gas *= (1 - taglio_) * (1 - 0.6 * satura((peggio - 1.1) / 0.5)) * (1 - 0.8 * satura(std::fabs(eccesso) / 0.12));
  } else {
    taglio_ = 0;
  }
  gas_effettivo = gas;
  trasmissione(c, gas, dt);

  // Le forze nel piano della strada muovono tutta l'auto; lungo il suo alto le molle muovono solo ciò che ci sta sopra.
  Vec3 forza{0, -m_ * GRAVITA, 0}, momento;
  double su = -sospesa_ * GRAVITA * alto_.y;
  // aerodinamica: chi vive di effetto suolo carica di più se il fondo si avvicina a terra, e quasi niente se lascia la strada
  const double vv = norma(vel), dinamica = 0.5 * ARIA * clima.densita * s_.aero.area * norma(v_aria), va = q.antiruota(v_aria).z;
  forza -= v_aria * (dinamica * s_.aero.cx * ef.cx);
  su -= dot(v_aria, alto_) * dinamica * s_.aero.cx * ef.cx;
  const double lungo = 0.5 * ARIA * clima.densita * s_.aero.area * va * std::fabs(va);
  if (clima.attivo) {                              // il vento di traverso preme sulla fiancata, un po' davanti al baricentro: l'auto scarroccia e gira dalla parte sua
    const double vl = q.antiruota(v_aria).x, f = -0.5 * ARIA * clima.densita * s_.dim.lunghezza * s_.dim.altezza * 0.62 * vl * std::fabs(vl);
    const Vec3 spinta = destra() * f;
    forza += spinta;
    momento += cross(avanti_ * (s_.dim.passo * 0.10), spinta);
  }
  for (size_t asse = 0; asse < 2; ++asse) {
    const Ruota &a = ruote[asse * 2], &b = ruote[asse * 2 + 1];
    const double giu = ((a.corsa + b.corsa) / 2 - riposo_[asse * 2] - s_.reg.alza[asse]) / s_.dim.luce;
    suolo_[asse] += ((a.contatto + b.contatto) / 2.0 * limita(1 + 0.35 * giu, 0.75, 1.25) - suolo_[asse]) * std::min(1.0, dt / 0.04);
    const double f = lungo * (1 - s_.effetto_suolo() * (1 - suolo_[asse] * ef.suolo)) * (asse ? s_.aero.cz_post + ef.cz_post : s_.aero.cz_ant + ef.cz_ant);
    su += f;
    forza += alto_ * f;
    momento += cross(q.ruota({0, 0, attacco_[asse * 2].z}), alto_ * f);
  }
  if (appoggi() == 0) momento -= w * (dinamica * 0.9 + 60);       // smorzamento dell'aria in volo

  // sospensioni e gomme
  sospensioni(mondo, dt);
  double fatica = 0;
  for (size_t i = 0; i < 4; ++i) {
    Ruota& r = ruote[i];
    const bool ant = i < 2;
    const size_t asse = i / 2;
    const double fianco = i % 2 ? 1 : -1;
    const Terreno te = terreno(r.fondo, s_);
    const double bagnata = intemperie(r, i, vv, &r.galleggia);
    su += r.molla;
    momento += cross(q.ruota(mozzo_auto(static_cast<int>(i))), alto_ * r.molla);
    // dove guarda e quanto pende: convergenza e campanatura da ferma, quelle che la corsa aggiunge, le boccole che cedono
    const double affonda = r.corsa - riposo_[i];
    r.punta = r.sterzata + ef.convergenza[i] - fianco * (s_.geo.convergenza[asse] + s_.geo.sterzo_corsa[asse] * affonda) + (ant ? -1 : 1) * s_.geo.cedevolezza[asse] * r.laterale;
    r.inclina = fianco * (s_.geo.campanatura[asse] - s_.geo.recupero[asse] * affonda) + (ant ? s_.geo.incidenza * std::sin(r.sterzata) : 0);
    double fx = 0;
    spinta_[i] = 0;
    double laterale = 0, tiro = 0;
    if (r.contatto && r.carico > 0) {
      const Vec3 braccio = r.punto - pos;
      const Vec3 vp = vel + cross(w, braccio);

      // terna della gomma sul piano di appoggio
      Vec3 muso = avanti_ * std::cos(r.punta) + destra() * std::sin(r.punta);
      muso = normale(muso - r.normale * dot(muso, r.normale));
      const Vec3 lato = cross(r.normale, muso);                   // verso destra
      const double vx = dot(vp, muso), vy = dot(vp, lato);
      const double vs = r.omega * raggio_[i] - vx;                // scorrimento del battistrada
      // stato transitorio della carcassa (integrazione implicita: stabile anche da fermi)
      const Gonfia& go = gonfia_[asse];
      const bool molle = te.picco > 1.5;                          // terra, neve, erba: il battistrada affonda
      const double elastica = molle ? 1 : go.picco;               // sul molle cede il terreno, non la gomma
      const double picco_x = s_.gom.scorrimento_picco * te.picco * ef.cedevole[i] * elastica, picco_y = ef.cedevole[i] * elastica * std::tan((ant ? s_.gom.deriva_picco : s_.gom.deriva_picco_post) * te.picco);
      r.ux = (r.ux + dt * vs) / (1 + dt * std::fabs(vx) / RILASSO_X);
      r.uy = (r.uy - dt * vy) / (1 + dt * std::fabs(vx) / RILASSO_Y);
      double sx = r.ux / RILASSO_X / picco_x, sy = r.uy / RILASSO_Y / picco_y;
      if (const double n = std::sqrt(sx * sx + sy * sy); n > 6) {
        r.ux *= 6 / n; r.uy *= 6 / n; sx *= 6 / n; sy *= 6 / n;
      }
      if (std::fabs(vx) < 2.5) {                                  // smorzamento della carcassa a passo d'uomo
        const double k = 0.5 * (1 + std::cos(PI * std::fabs(vx) / 2.5));
        sx += k * vs * 0.06 / picco_x; sy -= k * vy * 0.05 / picco_y;
      }
      // una ruota inclinata spinge verso dove pende; troppo inclinata, o inclinata dalla parte sbagliata, appoggia male
      const double pende = dot(alto_, lato) + r.inclina;
      sy += PIENA_DERIVA * pende / picco_y;
      r.rho = std::sqrt(sx * sx + sy * sy);
      const double sforzo = std::min(r.carico, carico0_[i] * 8) / carico0_[i];
      const double storta = r.rho > 1e-9 ? pende * segno(sy) - 0.035 : 0, traverso = r.rho > 1e-9 ? std::fabs(sy) / r.rho : 0;
      const double appoggia = 1 - std::min(0.16, 3.2 * storta * storta) * traverso;
      const double fuori = (r.gomma - 80) / 100, calda = 1 - std::min(0.22, 0.16 * fuori * fuori);
      // l'assetto, rispetto alla stessa gomma di serie nello stesso momento: di serie vale uno esatto
      double regolata = 1;
      if (go.x != 1) {                                            // gonfia d'aria calda più del giusto poggia al centro, meno poggia sui bordi
        const double caldo = (r.gomma + 273) / 353;
        regolata = molle ? go.morde : limita(1 - PRESSIONE_PRESA * (go.x - 1) * caldo * ((go.x + 1) * caldo - 2), 0.8, 1.05);
      }
      if (s_.reg.campanatura[asse] != 0) {                        // dritta, una ruota inclinata poggia su mezzo battistrada: frena e tira meno
        const double serie = pende - fianco * s_.reg.campanatura[asse], lungo_x = r.rho > 1e-9 ? std::fabs(sx) / r.rho : 0;
        const double di_serie = r.rho > 1e-9 ? serie * segno(sy) - 0.035 : 0;
        regolata *= 1 - limita(CAMPANATURA_DRITTA * (pende * pende - serie * serie), -0.04, 0.2) * lungo_x - limita(CAMPANATURA_CURVA * (storta * storta - di_serie * di_serie), -0.06, 0.15) * traverso;
      }
      const double mu = s_.gom.mu * te.aderenza * bagnata * ef.aderenza[i] * appoggia * calda * regolata * std::max(0.55, 1 - s_.gom.sensibilita * (sforzo - 1));
      double fy = 0;
      if (r.rho > 1e-9) {
        const double curva_g = te.picco > 1.5 ? std::max(curva_gomma(r.rho), r.rho > 1 ? 0.97 : 0.0) : curva_gomma(r.rho);
        const double tot = mu * sforzo * carico0_[i] * curva_g / r.rho;
        fx = tot * sx * 1.04;
        fy = tot * sy;
      }
      uso.striscia[i] = std::fabs(fx * vs) + std::fabs(fy * vy);
      double rot_res = -(te.rotolamento * (molle ? go.molle : go.duro) + ef.rotola[i]) * r.carico * limita(vx / 0.6, -1, 1);
      // l'acqua va spostata: in una pozza presa forte la ruota si sente trattenere, e se c'è entrata una sola l'auto tira da quella parte
      if (r.acqua > 0) rot_res -= std::min(r.carico * 0.25, 0.5 * 1000 * vx * vx * r.acqua * 0.001 * (ant ? 0.20 : 0.14)) * segno(vx) * satura(std::fabs(vx) / 3);
      const Vec3 fw = r.normale * r.carico + muso * (fx + rot_res) + lato * fy;
      spinta_[i] = dot(fw, alto_) - r.carico * dot(r.normale, alto_);
      const Vec3 piano = fw - alto_ * dot(fw, alto_);
      forza += piano;
      momento += cross(braccio, piano);
      laterale = dot(piano, destra()); tiro = dot(piano, avanti_);
      // il battistrada morde dietro il centro dell'impronta: è ciò che riallinea la ruota, e che sparisce quando scivola
      const double coda = 0.11 * raggio_[i] * std::max(0.0, 1 - r.rho) - 0.008 * satura(r.rho - 1);
      momento -= r.normale * (fy * coda);
      if (ant) fatica -= fy * (coda + raggio_[i] * std::sin(s_.geo.incidenza)) + fianco * fx * 0.012;
    } else {
      r.rho = 0;
      r.ux *= 0.95; r.uy *= 0.95;
    }
    const double presto = std::min(1.0, dt / 0.006);
    r.laterale += (laterale - r.laterale) * presto;
    r.tiro += (tiro - r.tiro) * presto;
    // ciò che passa dai bracci senza toccare le molle: centro di rollio e anti-affondamento
    carica_[i] = -fianco * r.laterale * s_.geo.centro_rollio[asse] / std::fabs(attacco_[i].x) + r.tiro * (r.tiro < 0 ? anti_frena_[asse] : anti_tira_[asse]);
    uso.sforzo[i] = (r.molla / carico0_[i] - 1) * GRAVITA;
    r.gomma += (uso.striscia[i] * 0.5 / (5200 * carico0_[i] / 3500) - (r.gomma - clima.aria) * (0.004 + 0.0004 * vv) * (1 + 2.5 * satura(r.acqua / 0.5))) * dt + std::fabs(r.omega) * r.schiaccia * 0.42 * dt;
    // ruota: reazione della gomma, poi freni come attrito che non inverte mai il moto
    r.omega -= fx * raggio_[i] * dt / jr_[i];
    double pedale = limita(c.freno, 0, 1);
    if ((aiuti.antibloccaggio || s_.fre.abs) && r.contatto && r.ux < 0 && std::fabs(v_auto.z) > 2)
      pedale *= 1 - satura((r.rho - 0.85) / 0.45);
    const double cotto = 1 - 0.45 * satura((r.temperatura_freno - 480) / 320);    // sbiadimento
    double tb = pedale * s_.fre.coppia_massima * (ant ? s_.fre.ripartizione : 1 - s_.fre.ripartizione) / 2 * cotto * ef.freno[i];
    uso.freno[i] = r.temperatura_freno;
    if (c.freno_mano && !ant) tb = std::max(tb, carico0_[i] * raggio_[i] * 1.3);
    const double dw = tb * dt / jr_[i];
    const double prima = r.omega;
    r.omega = std::fabs(r.omega) <= dw ? 0 : r.omega - segno(r.omega) * dw;
    const double calore = tb * std::fabs(prima + r.omega) / 2 * dt;
    const double cap = s_.fre.capacita_termica * (ant ? s_.fre.dischi : 1 - s_.fre.dischi) / 2;
    r.temperatura_freno += calore / cap - (r.temperatura_freno - clima.aria) * (0.010 + 0.0011 * vv) * dt;
    r.angolo = std::fmod(r.angolo + r.omega * dt, 2 * PI);
  }
  fatica_ += (fatica / s_.rapporto_sterzo * (1 - 0.8 * s_.servo) - fatica_) * std::min(1.0, dt / 0.012);
  // il motore sui supporti si piega dalla parte opposta alla coppia, e ci mette un po' a fermarsi
  motore_va_ += ((-coppia_motore_ / coppia_max_ * 0.045 - motore_piega) * 3900 - motore_va_ * 22) * dt;
  motore_piega += motore_va_ * dt;

  // corpo rigido, Eulero semi-implicito
  const Vec3 dv = (forza - alto_ * dot(forza, alto_)) / m_ + alto_ * (su / sospesa_);
  acc_ = q.antiruota(dv + Vec3{0, GRAVITA, 0}) * 0.08 + acc_ * 0.92;
  vel += dv * dt;
  momento -= cross(avanti_ * arretra_, alto_ * su);               // le molle spingono attorno al baricentro della scocca, non a quello di tutto
  const Vec3 mb = q.antiruota(momento), gira = trottola();
  const Vec3 iw{inerzia_sospesa_.x * rot.x, inerzia_.y * rot.y, inerzia_sospesa_.z * rot.z};
  const Vec3 giro = mb - cross(rot, iw + gira) - (gira - girava) / dt;
  rot += Vec3{giro.x / inerzia_sospesa_.x, giro.y / inerzia_.y, giro.z / inerzia_sospesa_.z} * dt;
  if (const double n = norma(rot); n > 25) rot *= 25 / n;
  scocca(mondo, dt);
  uso.potenza = potenza_; uso.giri = giri(); uso.gas = gas; uso.velocita = vv; uso.frizione = disco_;
  danni.passo(uso, dt);
  sportelli.passo(danni, g_auto(), vv, dt);
  pos += vel * dt;
  // la velocità dei mozzi è un vettore nel mondo: girando l'auto, cambia quanta ne vede lungo il proprio alto
  const Vec3 w2 = q.ruota(rot);
  std::array<Vec3, 4> va_mozzo;
  for (size_t i = 0; i < 4; ++i) { const Vec3 vm = vel + cross(w2, q.ruota(mozzo_auto(static_cast<int>(i)))); va_mozzo[i] = vm + alto_ * (ruote[i].salita - svolta_[i] * dt - dot(vm, alto_)); }
  const double ang = norma(rot) * dt;
  if (ang > 1e-12) { q = q * Quat::asse(normale(rot), ang); q.normalizza(); }
  const Vec3 dopo = alto();
  for (size_t i = 0; i < 4; ++i) ruote[i].salita = dot(va_mozzo[i], dopo);
}

// Quanta aderenza lasciano l'acqua, la sabbia e il sale. Con la strada asciutta è uno esatto.
double Veicolo::intemperie(const Ruota& r, size_t i, double v, double* galleggia) const {
  if (galleggia) *galleggia = 0;
  if (!clima.attivo) return 1;
  double k = r.acqua > 0 ? presa_bagnata(r.fondo, s_, r.acqua, v, bar(static_cast<int>(i)), galleggia) : 1;
  if (battuta_[i]) k *= SPAZZATA;
  if (clima.sabbia > 0 && (r.fondo == Fondo::asfalto || r.fondo == Fondo::duro)) k *= mescola(1.0, SABBIA_PRESA, clima.sabbia);
  return k;
}

// Ogni ruota sta fra due molle: quella della sospensione, che la tiene lontana dalla scocca, e la gomma, che la tiene lontana
// da terra. Pesa poco e trema in fretta, quindi si calcola a passi più corti; intanto la scocca, che pesa molto, sta ferma.
void Veicolo::sospensioni(const Maglia& mondo, double dt) {
  const Vec3 alto_ = alto(), w = q.ruota(rot);
  const Effetti& ef = danni.effetti();
  struct Appoggio { double cn = 0, vicino = 0, sale = 0, vn = 0, urta = 0, giro = 0, somma_n = 0, somma_f = 0; bool c = false; };
  std::array<Appoggio, 4> a;
  for (size_t i = 0; i < 4; ++i) {
    Ruota& r = ruote[i];
    Appoggio& p = a[i];
    const Vec3 esteso = pos + q.ruota(attacco_[i]);
    const double sopra = fine_[i] + 0.25;                         // il raggio parte sopra la ruota tutta compressa
    const Vec3 vm = vel + cross(w, q.ruota(mozzo_auto(static_cast<int>(i))));
    p.sale = dot(vm, alto_);
    svolta_[i] = dot(vm + alto_ * (r.salita - p.sale), cross(w, alto_));                      // ciò che serve per seguire l'alto che gira
    p.giro = svolta_[i] - GRAVITA * alto_.y;
    Colpo col;
    if (mondo.raggio(esteso + alto_ * sopra, -alto_, sopra + libero_[i] * 1.6, col) && dot(col.n, alto_) > 0.25) {
      p.cn = dot(col.n, alto_);
      col.t -= col.bomba / p.cn;
      r.normale = col.n;
      r.punto = esteso + alto_ * (sopra - col.t);
      r.fondo = clima.attivo ? fondo_in(col.mat, col.n.y, clima) : fondo_di(col.mat);
      battuta_[i] = r.fondo == Fondo::neve && fondo_di(col.mat) == Fondo::asfalto;
      r.acqua = clima.film > 0 ? acqua_in(r.punto, col.n.y, col.mat, clima) * (i >= 2 && std::fabs(r.sterzata) < 0.1 ? 0.75 : 1.0) : 0;      // le ruote dietro passano dove quelle davanti hanno già spazzato
      r.ampiezza = r.ampiezza > 0 ? r.ampiezza + (ruvido(r.fondo) - r.ampiezza) * std::min(1.0, dt / 0.05) : ruvido(r.fondo);
      const double ora = nucleo::rilievo(r.punto) * r.ampiezza;
      p.urta = r.contatto ? limita((ora - r.rilievo) / dt, -3, 3) : 0;
      r.rilievo = ora;
      p.vicino = libero_[i] - (col.t - sopra + r.corsa) * p.cn + ora - p.urta * dt;           // quanto la gomma è schiacciata adesso
      p.vn = dot(vm - alto_ * p.sale, r.normale);
      p.c = true;
    }
  }
  const double h = dt / MEZZI;
  for (int g = 0; g < MEZZI; ++g) {
    for (size_t i = 0; i < 4; ++i) {
      Ruota& r = ruote[i];
      Appoggio& p = a[i];
      const size_t asse = i / 2;
      double ds = r.salita - p.sale;
      const double gira = torsione * 0.5 * (asse ? -1 : 1);       // la parte di telaio a cui è attaccata si è girata un poco
      const double s = r.corsa - gira * attacco_[i].x - ef.abbassa[i], altra = ruote[i ^ 1].corsa + gira * attacco_[i].x;
      const double av = std::fabs(ds), piega = av < GINOCCHIO ? av : GINOCCHIO + (av - GINOCCHIO) * s_.sos.digressivo;
      const double cs = c_[i] * ef.smorza[i];
      double f = k_[i] * ef.molla[i] * (s + base_[i] + tesa_[i]) + cs * (ds > 0 ? 2 * s_.reg.comprime[asse] : 2 * s_.sos.ritorno * s_.reg.estende[asse]) / (1 + s_.sos.ritorno) * segno(ds) * piega;
      f += barra_[asse] * (r.corsa - gira * attacco_[i].x - altra);
      // tampone: un cono di poliuretano che comincia a lavorare a tre quinti della corsa e cresce fino a pacco; assorbe più della
      // metà di quello che riceve, perché una molla perfetta rilancerebbe l'auto
      const double cono = 0.4 * (fine_[i] - riposo_[i]);
      if (const double oltre = r.corsa - fine_[i] + cono; oltre > 0) {
        const double pieno = 1.3 * carico0_[i], preme = oltre < cono ? pieno * oltre * oltre / (cono * cono) : pieno * (2 * oltre / cono - 1);
        f += preme * mescola(0.4, 1.0, satura(0.5 + ds / 0.6)) + cs * 3 * std::max(ds, 0.0) * satura(oltre / cono);
      }
      if (r.corsa < 0) f += k_[i] * 30 * r.corsa + cs * 2 * std::min(ds, 0.0);      // la ruota pende: l'ammortizzatore la trattiene
      f = limita(f, -carico0_[i] * 4, carico0_[i] * 14) + limita(carica_[i], -carico0_[i], carico0_[i]);
      double n = 0;
      if (p.c && p.vicino > 0) {
        n = kg_[i] * p.vicino + cg_[i] * (p.urta - p.vn - r.salita * p.cn);
        if (const double cerchio = p.vicino - raggio_[i] * 0.2; cerchio > 0) n += kg_[i] * 6 * cerchio * mescola(0.3, 1.0, satura(0.5 + (p.urta - p.vn - r.salita * p.cn) / 0.6));      // la gomma è a pacco e picchia il cerchio: un colpo che rende poco
        n = limita(n, 0, carico0_[i] * 40);
      }
      r.salita += ((n * p.cn + spinta_[i] - f) / mr_[i] + p.giro) * h;
      ds = r.salita - p.sale;
      const double prima = r.corsa;
      r.corsa = limita(r.corsa + ds * h, -0.04, fine_[i] + 0.2);
      if (r.corsa != prima + ds * h) r.salita = p.sale;
      p.vicino = std::min(p.vicino + (p.urta - p.vn - r.salita * p.cn) * h, raggio_[i] * 0.5);
      p.somma_n += n; p.somma_f += f;
    }
  }
  for (size_t i = 0; i < 4; ++i) {
    Ruota& r = ruote[i];
    r.carico = a[i].somma_n / MEZZI;
    r.molla = a[i].somma_f / MEZZI;
    r.schiaccia = a[i].c ? std::max(0.0, a[i].vicino) : 0;
    r.contatto = a[i].c && (r.carico > 0 || a[i].vicino > -0.012);        // un sobbalzo di un centimetro non è un volo
  }
  // il telaio si torce sotto i due treni che spingono diverso
  const double davanti = (ruote[1].molla - ruote[0].molla) * attacco_[1].x, dietro = (ruote[3].molla - ruote[2].molla) * attacco_[3].x;
  torsione += (limita((davanti - dietro) / (2 * s_.geo.torsione), -0.15, 0.15) - torsione) * std::min(1.0, dt / 0.012);
}

double Veicolo::cedevolezza(const Vec3& r, const Vec3& n) const {
  const Vec3 rn = q.antiruota(cross(r, n));
  return 1 / m_ + rn.x * rn.x / inerzia_.x + rn.y * rn.y / inerzia_.y + rn.z * rn.z / inerzia_.z;
}
void Veicolo::spingi(const Vec3& r, const Vec3& j) {
  const Vec3 su = alto(), prima = q.ruota(rot), t = q.antiruota(cross(r, j));
  vel += j / m_;
  rot += Vec3{t.x / inerzia_.x, t.y / inerzia_.y, t.z / inerzia_.z};
  // un urto muove l'auto intera, ruote comprese
  const Vec3 dw = q.ruota(rot) - prima;
  for (size_t i = 0; i < 4; ++i) ruote[i].salita += dot(j / m_ + cross(dw, q.ruota(mozzo_auto(static_cast<int>(i)))), su);
}
void Veicolo::colpisci(const Vec3& r, const Vec3& j, double energia, double striscio) {
  spingi(r, j);
  const double dv = norma(j) / m_;
  da_fuori_ += dv;
  if (energia > 0 || striscio > 0) { const Vec3 n = q.antiruota(j); danni.urto(dal_muso(r), {n.x, n.y, -n.z}, energia, dv, striscio); }
}

void Veicolo::scocca(const Maglia& mondo, double) {
  urto_ = da_fuori_;
  da_fuori_ = 0;
  if (ammaccata_ != danni.versione()) {            // la scocca schiacciata tocca più tardi: gli spigoli rientrano con lei
    ammaccata_ = danni.versione();
    for (size_t i = 0; i < sani_.size(); ++i) {
      const Vec3& p = sani_[i];
      const Vec3 d{p.x, p.y + s_.massa.baricentro, s_.rob.muso + attacco_[0].z - p.z};
      punti_[i] = p;
      punti_[i].z -= segno(p.z) * (std::fabs(p.z) > 0.8 ? danni.rientro(d, {0, 0, p.z > 0 ? 1.0 : -1.0}) : 0.0);
      punti_[i].x -= segno(p.x) * danni.rientro(d, {-segno(p.x), 0, 0});
      if (p.y > 0.2) punti_[i].y -= danni.rientro(d, {0, -1, 0}); else punti_[i].y += danni.rientro(d, {0, 1, 0});
    }
  }
  for (const Vec3& p : punti_) {
    const Vec3 dentro{p.x * 0.35, 0.02, p.z * 0.55};
    const Vec3 a = pos + q.ruota(dentro), b = pos + q.ruota(p);
    const double lungo = norma(b - a);
    const Vec3 d = (b - a) / lungo;
    Colpo c;
    if (!mondo.raggio(a, d, lungo + 0.06, c)) continue;
    c.t -= c.bomba / std::max(0.2, std::fabs(dot(d, c.n)));
    if (c.t > lungo) continue;
    const double fondo = (lungo - c.t) * std::fabs(dot(d, c.n));
    const Vec3 r = b - pos;
    const auto inversa = [&](const Vec3& n) { return cedevolezza(r, n); };
    const auto applica = [&](const Vec3& j) { spingi(r, j); };
    const Vec3 vp = vel + cross(q.ruota(rot), r);
    const double vn = dot(vp, c.n);
    if (vn < 0) {
      const double e = vn < -2 ? 0.12 : 0.0, cede = inversa(c.n), jn = -(1 + e) * vn / cede;
      const Vec3 vt = vp - c.n * vn;
      const double st = norma(vt);
      double striscio = 0;
      applica(c.n * jn);
      if (st > 1e-6) {
        const Vec3 t = vt / st;
        const double jt = std::min(0.32 * jn, st / inversa(t));
        applica(t * -jt);
        striscio = jt * st;
      }
      const Vec3 na = q.antiruota(c.n);
      danni.urto(dal_muso(r), {na.x, na.y, -na.z}, 0.5 * vn * vn * (1 - e * e) / cede, jn / m_, striscio);
      urto_ += jn / m_ * (dot(c.n, alto()) > 0.7 ? 0.35 : 1.0);      // toccare col fondo piatto costa scintille, non la corsa
    }
    pos += c.n * (fondo * 0.15);
  }
}

void Veicolo::impronta(Impronta& h) const {
  for (double v : {pos.x, pos.y, pos.z, vel.x, vel.y, vel.z, q.w, q.x, q.y, q.z, rot.x, rot.y, rot.z, giri_rad, pressione, cremagliera, torsione}) h.aggiungi(v);
  for (const auto& r : ruote) { h.aggiungi(r.salita); h.aggiungi(r.gomma); h.aggiungi(r.omega); h.aggiungi(r.corsa); h.aggiungi(r.ux); h.aggiungi(r.uy); }
  if (!danni.intatta()) for (const double v : danni.stato()) h.aggiungi(v);
}

}  // namespace nucleo

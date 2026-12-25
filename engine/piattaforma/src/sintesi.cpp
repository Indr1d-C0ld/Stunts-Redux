#include "piattaforma/sintesi.hpp"

#include <algorithm>
#include <cmath>
#include <string>

using namespace nucleo;

namespace {
constexpr float TAU = 6.2831853f;
bool ha(const std::string& s, const char* q) { return s.find(q) != std::string::npos; }
}  // namespace

Suoni Suoni::da(const Veicolo& v, bool dentro) {
  Suoni s;
  s.giri = static_cast<float>(v.giri());
  s.gas = static_cast<float>(v.cambiata > 0 ? 0 : v.gas_effettivo);
  s.turbo = static_cast<float>(v.pressione);
  const double vel = norma(v.vel);
  if (v.clima.attivo) {                            // il tempo: tetto e strada
    s.pioggia = static_cast<float>(std::sqrt(limita(v.clima.pioggia / 45, 0, 1)));
    for (const auto& r : v.ruote) if (r.contatto) s.schizzi += 0.25f * static_cast<float>(limita(r.acqua / 1.6, 0, 1.6) * limita(vel / 38, 0, 1.2));
  }
  for (const auto& r : v.ruote) {
    if (!r.contatto) continue;
    const float peso = static_cast<float>(std::min(1.0, r.carico / (v.massa() * 2.4)));
    if (r.fondo == Fondo::asfalto || r.fondo == Fondo::duro) {
      s.stridio += peso * static_cast<float>(limita((r.rho - 0.92) * 1.3, 0, 1)) * static_cast<float>(limita((vel + std::fabs(r.omega) * 0.3) / 8, 0, 1)) * 0.5f;
      s.rotolio += 0.25f * static_cast<float>(limita(vel / 60, 0, 1));
    } else s.sterrato += 0.25f * static_cast<float>(limita(vel / 28 + (r.rho > 1 ? 0.25 : 0), 0, 1));
  }
  const double aria = norma(v.vel - v.clima.vento);       // le raffiche si sentono anche da fermi
  s.vento = static_cast<float>(limita((v.clima.attivo ? aria * aria + 60 * norma(v.clima.vento) : vel * vel) / 6400, 0, 1.4));
  s.urto = static_cast<float>(limita(v.urto() * 0.12, 0, 1));
  // la sospensione arrivata a pacco si sente: un tonfo tanto più secco quanto più forte picchia
  const double va = dot(v.vel, v.alto());
  for (size_t i = 0; i < 4; ++i) {
    const auto& r = v.ruote[i];
    const int k = static_cast<int>(i);
    if (r.corsa > v.corsa_piena(k)) s.urto = std::max(s.urto, static_cast<float>(limita((r.carico / v.carico_fermo(k) - 3.5) * 0.09, 0, 0.7)));
    if (r.contatto) s.sobbalzo += 0.25f * static_cast<float>(std::min(1.5, std::fabs(r.salita - va)));
  }
  s.fatica = static_cast<float>(v.fatica());
  s.scalata = v.cambiata > 0 ? 1.0f : 0.0f;
  s.dentro = dentro;
  const Danni& d = v.danni;
  if (d.intatta()) return s;
  const auto manca = [&](Pezzo p, double da) { return static_cast<float>(limita((da - d.salute(p)) / da, 0, 1)); };
  s.acceso = v.giri() > 250;
  s.perde_colpi = std::max({manca(Pezzo::motore, 0.85), manca(Pezzo::impianto, 0.85), static_cast<float>(limita((d.acqua() - 118) / 40, 0, 0.7))});
  s.scarico_aperto = manca(Pezzo::scarico, 0.8);
  s.batte = std::max(manca(Pezzo::motore, 0.5), static_cast<float>(limita(1 - d.pressione_olio() / 1.0, 0, 1)));
  s.vapore = d.robustezza().ad_aria ? 0.0f : d.livello_acqua() > 0.02 ? std::max(manca(Pezzo::raffreddamento, 0.92), static_cast<float>(limita((d.acqua() - 114) / 20, 0, 1))) : 0.0f;
  for (size_t i = 0; i < 4; ++i) if (const float g = static_cast<float>(1 - d.pressione(i)); g > s.floscia && v.ruote[i].contatto) { s.floscia = g; s.giro_ruota = static_cast<float>(std::fabs(v.ruote[i].omega) / (2 * PI)); }
  const auto& c = d.ultimo_colpo();
  if (d.tempo() - c.quando < 0.05) {
    s.schianto = static_cast<float>(limita(std::sqrt(std::max(0.0, c.energia - 600) / 45000), 0, 1));
    s.sfrega = static_cast<float>(limita(std::sqrt(c.striscio / 9000), 0, 1));
  }
  for (auto n = d.notizie().rbegin(); n != d.notizie().rend() && d.tempo() - n->quando < 0.05; ++n)
    if (n->grado == 3 && n_di(n->chi) < CARROZZERIA) { if (trasparente(d.robustezza().parti[n_di(n->chi)].di)) s.vetro = 1; else s.schianto = std::max(s.schianto, 0.5f); }
  return s;
}

Altrui Altrui::da(const Veicolo& io, const Veicolo& lei, bool dentro) {
  Altrui a;
  a.s = Suoni::da(lei, dentro);
  a.s.vento = 0; a.s.urto = 0; a.s.pioggia = a.s.tergi = a.s.tuono = 0; a.s.rotolio *= 0.4f; a.s.floscia *= 0.4f;
  const Vec3 r = lei.pos - io.pos;
  const double d = norma(r);
  if (d > 400) return a;
  const Vec3 n = d > 0.5 ? r / d : io.avanti();
  a.volume = static_cast<float>(0.85 / (1 + std::pow(d / 10, 1.5)));
  a.lato = static_cast<float>(limita(io.q.antiruota(r).x / (d + 2), -1, 1));
  // effetto Doppler: chi si avvicina suona più acuto, chi si allontana più grave
  a.s.giri *= static_cast<float>((343 + dot(io.vel, n)) / std::max(120.0, 343 + dot(lei.vel, n)));
  return a;
}

void Sintesi::Risuona::accorda(float hz, float q, float forza) {
  const float w = TAU * hz / FREQUENZA, r = std::exp(-w / (2 * q));
  a1 = -2 * r * std::cos(w); a2 = r * r; g = (1 - r) * forza;
}

Sintesi::Sintesi(const Scheda& s) : limitatore_(static_cast<float>(s.mot.limitatore)), sovra_(s.mot.turbo), corsa_(s.categoria == "endurance" || s.categoria == "monoposto") {
  const std::string& m = s.motore;
  // intervalli d'accensione in gradi di manovella su 720: è questo che distingue un cinque cilindri da un V12
  std::vector<float> a;
  float basso = 90, squillo = 1, irregolare = 0.10f;
  if (ha(m, "V12")) { for (int i = 0; i < 12; ++i) a.push_back(static_cast<float>(i) * 60); basso = 105; squillo = 1.25f; irregolare = 0.07f; }
  else if (ha(m, "V8")) {
    for (int i = 0; i < 8; ++i) a.push_back(static_cast<float>(i) * 90);
    irregolare = ha(m, "LT5") ? 0.30f : 0.10f;     // albero a croce: le due bancate scaricano a intervalli disuguali, da qui il borbottio
    basso = ha(m, "LT5") ? 70.0f : 110.0f;
  } else if (ha(m, "V6")) { for (int i = 0; i < 6; ++i) a.push_back(static_cast<float>(i) * 120); basso = 120; squillo = 1.15f; }
  else if (ha(m, "5 cilindri")) { for (int i = 0; i < 5; ++i) a.push_back(static_cast<float>(i) * 144); basso = 95; irregolare = 0.24f; squillo = 1.1f; }
  else if (ha(m, "boxer")) { for (int i = 0; i < 6; ++i) a.push_back(static_cast<float>(i) * 120); basso = 82; irregolare = 0.20f; squillo = 0.9f; }
  else { for (int i = 0; i < 4; ++i) a.push_back(static_cast<float>(i) * 180); basso = 88; irregolare = 0.12f; }
  // una mod può dire tutto da sé nella sezione [suono]
  if (!s.suono.accensioni.empty()) { a.clear(); for (const double g : s.suono.accensioni) a.push_back(static_cast<float>(g)); basso = 90; squillo = 1; irregolare = 0.10f; }
  if (s.suono.basso > 0) basso = static_cast<float>(s.suono.basso);
  if (s.suono.squillo > 0) squillo = static_cast<float>(s.suono.squillo);
  if (s.suono.irregolare >= 0) irregolare = static_cast<float>(s.suono.irregolare);
  static constexpr float VARIA[12] = {0.0f, 0.9f, -0.7f, 0.5f, -1.0f, 0.3f, -0.4f, 1.0f, -0.2f, 0.7f, -0.8f, 0.1f};
  for (size_t i = 0; i < a.size(); ++i) { accensioni_.push_back(a[i] / 720); forza_.push_back(1 + irregolare * VARIA[i % 12]); }
  const float k = std::pow(static_cast<float>(s.mot.cilindrata) / static_cast<float>(a.size()) / 400.0f, -0.22f);
  scarico_[0].accorda(basso * k, 3.2f, 5.0f);
  scarico_[1].accorda(basso * 2.7f * k, 4.0f, 4.2f);
  scarico_[2].accorda(basso * 6.1f * k, 4.5f, 3.2f * squillo);
  scarico_[3].accorda(basso * 13.5f * k, 3.5f, (corsa_ ? 3.0f : 1.7f) * squillo);
  gomma_.accorda(980, 14, 9); gomma2_.accorda(1490, 18, 7);
  biella_.accorda(760, 7, 60); lama_.accorda(1720, 9, 8); lama2_.accorda(3150, 12, 7);
  lamiera_[0].accorda(210, 5, 20); lamiera_[1].accorda(540, 9, 18); lamiera_[2].accorda(1260, 12, 14);
  schegge_[0].accorda(3350, 60, 260); schegge_[1].accorda(4720, 70, 260); schegge_[2].accorda(6480, 80, 260);
  tetto_[0].accorda(340, 5, 9); tetto_[1].accorda(820, 6, 8); tetto_[2].accorda(1650, 5, 6); gommino_.accorda(610, 9, 9);
  voci_[0].accorda(480, 3, 4); voci_[1].accorda(920, 4, 4); voci_[2].accorda(1750, 4, 3);
  oh_[0].accorda(420, 7, 7); oh_[1].accorda(790, 8, 6); oh_[2].accorda(2400, 6, 1.5f);
  battimani_[0].accorda(1050, 3, 5); battimani_[1].accorda(1720, 4, 4); battimani_[2].accorda(2650, 4, 3);
  campana_[0].accorda(562, 60, 60); campana_[1].accorda(843, 50, 45);
  cicala_.accorda(5200, 9, 6); folata_.accorda(430, 2.5f, 3);
  // si ascolta da sola per un quinto di secondo e regola il guadagno
  Suoni prova;
  prova.giri = 0.62f * limitatore_; prova.gas = 1; prova.dentro = false;
  s_ = prova;
  std::vector<float> b(FREQUENZA / 5);
  riempi(b.data(), FREQUENZA / 10, prova);
  misura_ = true;
  riempi(b.data(), FREQUENZA / 5, prova);
  misura_ = false;
  guadagno_ = 1.1f / std::sqrt(static_cast<float>(misurato_ / std::max(1, misurati_)) + 1e-9f);
  s_ = {}; dc_ = dcx_ = basso2_ = 0;
}

// Lamiera che si accartoccia, vetri, ferro contro cemento, vapore, biella e gomma a terra. Un'auto sana qui non passa mai.
float Sintesi::guasti(const Suoni& m) {
  float y = 0;
  if (schianto_ > 0.004f) {                        // a grani: ogni piega è uno scatto
    if (--prossima_grana_ <= 0) { grana_ = (0.25f + 0.75f * std::fabs(caso())) * schianto_; prossima_grana_ = 90 + static_cast<int>(700 * std::fabs(caso()) * (1.2f - schianto_)); }
    grana_ *= 0.9972f;
    const float x = caso() * grana_;
    y += (lamiera_[0].passo(x) * 0.9f + lamiera_[1].passo(x) * 0.6f + lamiera_[2].passo(x) * 0.4f + x * 0.35f) * 0.55f;
    schianto_ *= 0.99991f;
  }
  if (vetro_ > 0.004f) {
    for (auto& k : schegge_) y += k.passo(std::fabs(caso()) > 1 - 0.004f * vetro_ ? caso() : 0.0f) * 0.10f;
    y += caso() * vetro_ * vetro_ * vetro_ * 0.25f;
    vetro_ *= 0.99988f;
  }
  if (s_.sfrega > 0.01f) { const float x = caso() * (0.6f + 0.4f * std::sin(static_cast<float>(fase_) * 40)); y += (lama_.passo(x) + 0.7f * lama2_.passo(x)) * s_.sfrega * 0.35f; }
  if (s_.vapore > 0.01f) { const float x = caso(); y += (x - soffio_) * s_.vapore * 0.05f; soffio_ += (x - soffio_) * 0.35f; }
  if (s_.floscia > 0.05f && m.giro_ruota > 0.3f) {
    fase_floscia_ += m.giro_ruota / FREQUENZA;
    if (fase_floscia_ >= 1) { fase_floscia_ -= 1; tonfo_ = s_.floscia; }
    tonfo_ *= 0.9988f;
    y += (sottofondo_ * 5.0f + terra_ * 0.7f) * tonfo_ * 0.55f;
  }
  return y;
}

// Le gocce sono colpetti sparsi che fanno suonare il tetto; fuori resta il fruscio. Il tuono comincia con lo schiocco, se è vicino, e poi
// rotola: tante spinte lente, ognuna più debole di quella prima.
float Sintesi::cielo(const Suoni& m) {
  float y = 0;
  const float w = caso();
  if (s_.pioggia > 0.01f) {
    brusio_ += (w - brusio_) * 0.55f;
    const float fine = w - brusio_;                // solo gli acuti
    goccia_ *= 0.986f;
    if (std::fabs(caso()) > 1 - 0.0035f * s_.pioggia * s_.pioggia - 0.0004f * s_.pioggia) goccia_ += (0.35f + 0.65f * std::fabs(caso())) * (0.4f + 0.6f * s_.pioggia);
    const float x = goccia_ * caso();
    if (m.dentro) y += (tetto_[0].passo(x) + 0.7f * tetto_[1].passo(x) + 0.4f * tetto_[2].passo(x)) * 0.34f + fine * 0.05f * s_.pioggia;
    else y += fine * 0.11f * s_.pioggia + x * 0.10f;
  }
  if (s_.schizzi > 0.01f) {
    scroscio_ += (caso() - scroscio_) * 0.34f; scroscio2_ += (scroscio_ - scroscio2_) * 0.03f;
    y += (scroscio_ - scroscio2_) * s_.schizzi * 0.42f;
  }
  if (s_.tergi > 0.01f) y += (gommino_.passo(caso()) * 0.5f + brusio_ * 0.10f) * s_.tergi * 0.10f;
  if (tuono_ > 0.002f) {
    if (--prossima_onda_ <= 0) { meta_onda_ = 0.35f + 0.65f * std::fabs(caso()); prossima_onda_ = 2600 + static_cast<int>(9000 * std::fabs(caso())); }
    onda_ += (meta_onda_ - onda_) * 0.0007f;
    rombo_ += (caso() - rombo_) * 0.012f; rombo2_ += (rombo_ - rombo2_) * 0.02f;
    y += rombo2_ * onda_ * tuono_ * 26 + caso() * schiocco_ * 0.55f;
    schiocco_ *= 0.9994f; tuono_ *= 0.999986f;
  }
  return y;
}

// La gente è un brusio che si gonfia: rumore dentro tre bocche, ognuna col suo respiro. L'applauso sono mani una per una, lo spavento è una
// «o» che cala. Gli uccelli fischiano scivolando da una nota all'altra, i grilli battono a terzine, il mare va e viene in dieci secondi.
float Sintesi::attorno(const Suoni& /*meta*/) {
  constexpr double DT = 1.0 / FREQUENZA;
  tempo_vita_ += DT;
  float y = 0;
  if (--conta_vita_ <= 0) {                        // otto volte al secondo si decide che cosa succede
    conta_vita_ = FREQUENZA / 8;
    for (auto& m : meta_sale_) m = 0.45f + 0.55f * std::fabs(caso());
    ventata_ += (0.25f + 0.75f * std::fabs(caso()) - ventata_) * 0.15f;
    if (s_.uccelli > 0.02f) for (auto& v : versi_) if (v.eta >= v.dura && std::fabs(caso()) < 0.13f * s_.uccelli + 0.03f) {
      v.da = 2300 + 2300 * std::fabs(caso()); v.a = v.da * (0.75f + 0.6f * std::fabs(caso())); v.dura = 0.05f + 0.12f * std::fabs(caso()); v.eta = -0.1f * std::fabs(caso()); v.forza = 0.3f + 0.7f * std::fabs(caso());
    }
    if (s_.campane > 0.03f && std::fabs(caso()) < 0.22f) colpetto_ = 0.4f + 0.6f * std::fabs(caso());
  }
  if (s_.folla > 0.01f || s_.applauso > 0.01f || s_.spavento > 0.01f) {
    float v = 0;
    const float w = caso();
    for (size_t i = 0; i < 3; ++i) { sale_[i] += (meta_sale_[i] - sale_[i]) * 0.00035f; v += voci_[i].passo(w) * sale_[i]; }
    y += v * (s_.folla * 0.030f + s_.applauso * 0.10f);
    if (s_.applauso > 0.01f) {
      mani_ *= 0.988f;
      if (std::fabs(caso()) > 1 - 0.0045f * s_.applauso) mani_ += 0.4f + 0.6f * std::fabs(caso());
      const float x = mani_ * caso();
      y += (battimani_[0].passo(x) + battimani_[1].passo(x) + battimani_[2].passo(x)) * 0.07f * std::min(1.0f, s_.applauso * 1.5f);
    }
    if (s_.spavento > 0.01f) y += (oh_[0].passo(w) + oh_[1].passo(w) + oh_[2].passo(w)) * s_.spavento * s_.spavento * 0.085f;
  }
  if (s_.trombe > 0.02f) {                         // due trombe da stadio, a squilli
    const double q = std::fmod(tempo_vita_, 3.4);
    const float su = (q < 0.28 || (q > 0.36 && q < 0.64) || (q > 0.72 && q < 1.5)) ? 1.0f : 0.0f;
    tromba_ += 392 * DT; tromba2_ += 494 * DT; tromba_ -= std::floor(tromba_); tromba2_ -= std::floor(tromba2_);
    y += (std::tanh(4 * static_cast<float>(std::sin(tromba_ * 2 * nucleo::PI))) + 0.8f * std::tanh(4 * static_cast<float>(std::sin(tromba2_ * 2 * nucleo::PI)))) * su * s_.trombe * 0.030f;
  }
  if (s_.campane > 0.01f || colpetto_ > 0.001f) { const float x = colpetto_ * caso(); colpetto_ *= 0.975f; y += (campana_[0].passo(x) + campana_[1].passo(x)) * s_.campane * 0.05f; }
  if (s_.elica > 0.01f) {                          // le pale: undici schiaffi al secondo, e un soffio sotto
    fase_elica_ += 11.3 * DT; fase_elica_ -= std::floor(fase_elica_);
    elica_lp_ += (caso() - elica_lp_) * 0.05f;
    y += elica_lp_ * (0.25f + 1.3f * static_cast<float>(std::exp(-fase_elica_ * 9))) * s_.elica * 0.55f;
  }
  if (s_.uccelli > 0.01f) for (auto& v : versi_) if (v.eta < v.dura) {
    v.eta += static_cast<float>(DT);
    if (v.eta <= 0) continue;
    const float t = std::min(1.0f, v.eta / v.dura);
    v.fase += (v.da + (v.a - v.da) * t) * DT; v.fase -= std::floor(v.fase);
    y += static_cast<float>(std::sin(v.fase * 2 * nucleo::PI) * std::sin(t * nucleo::PI)) * v.forza * s_.uccelli * 0.045f;
  }
  if (s_.cicale > 0.01f) y += cicala_.passo(caso()) * (0.4f + 0.6f * static_cast<float>(std::sin(tempo_vita_ * 2 * nucleo::PI * 43) > 0)) * (0.6f + 0.4f * static_cast<float>(std::sin(tempo_vita_ * 0.9))) * s_.cicale * 0.020f;
  if (s_.grilli > 0.01f) {
    fase_grillo_ += 4350 * DT; fase_grillo_ -= std::floor(fase_grillo_);
    const double q = std::fmod(tempo_vita_, 0.42), p = std::fmod(q, 0.045) / 0.045;
    if (q < 0.135) y += static_cast<float>(std::sin(fase_grillo_ * 2 * nucleo::PI) * std::sin(p * nucleo::PI)) * s_.grilli * 0.022f;
  }
  if (s_.mare > 0.01f) {
    onda_mare_ += (caso() - onda_mare_) * 0.12f; onda_mare2_ += (onda_mare_ - onda_mare2_) * 0.01f;
    const float s = 0.5f + 0.5f * static_cast<float>(std::sin(tempo_vita_ * 0.62));
    y += (onda_mare_ - onda_mare2_) * (0.15f + 0.85f * s * s) * s_.mare * 0.13f;
  }
  if (s_.citta > 0.01f) { strada_ += (caso() - strada_) * 0.018f; strada2_ += (strada_ - strada2_) * 0.004f; y += (strada_ - strada2_) * s_.citta * 0.42f; }
  if (s_.aria > 0.01f) y += folata_.passo(caso()) * ventata_ * s_.aria * 0.045f;
  return y;
}

void Sintesi::riempi(float* out, int n, const Suoni& meta) {
  schianto_ = std::max(schianto_, meta.schianto); vetro_ = std::max(vetro_, meta.vetro);
  if (meta.tuono > 0.02f && meta.tuono > tuono_ * 0.6f) { tuono_ = meta.tuono; schiocco_ = std::max(0.0f, meta.tuono - 0.55f) * 2; onda_ = 0.2f; prossima_onda_ = 0; }
  const bool fuori = meta.pioggia > 0.01f || meta.schizzi > 0.01f || meta.tergi > 0.01f || tuono_ > 0.002f || s_.pioggia > 0.01f || s_.schizzi > 0.01f || s_.tergi > 0.01f;
  // chi sta in macchina sente il mondo attraverso i vetri
  Suoni n_;
  const float vetri = meta.dentro ? 0.42f : 1.0f;
  static constexpr std::array<float Suoni::*, 12> VITA = {&Suoni::folla, &Suoni::applauso, &Suoni::spavento, &Suoni::trombe, &Suoni::campane, &Suoni::elica, &Suoni::uccelli, &Suoni::cicale, &Suoni::grilli, &Suoni::mare, &Suoni::citta, &Suoni::aria};
  bool gente = false;
  for (const auto c : VITA) { n_.*c = meta.*c * vetri; gente = gente || meta.*c > 0.004f || s_.*c > 0.004f; }
  const float lento = 1 - std::exp(-1.0f / (0.12f * FREQUENZA));
  if (meta.urto > 0.04f) colpo_ = std::max(colpo_, meta.urto);
  if (sovra_ && ultimo_gas_ > 0.6f && meta.gas < 0.2f && s_.turbo > 0.45f) sfiato_ = s_.turbo;
  ultimo_gas_ = meta.gas;
  const float k = 1 - std::exp(-1.0f / (0.012f * FREQUENZA));
  for (int i = 0; i < n; ++i) {
    const auto va = [&](float& x, float m) { x += (m - x) * k; };
    va(s_.giri, meta.giri); va(s_.gas, meta.gas); va(s_.turbo, meta.turbo); va(s_.stridio, meta.stridio); va(s_.rotolio, meta.rotolio); va(s_.sterrato, meta.sterrato); va(s_.vento, meta.vento);
    va(s_.perde_colpi, meta.perde_colpi); va(s_.scarico_aperto, meta.scarico_aperto); va(s_.batte, meta.batte); va(s_.vapore, meta.vapore); va(s_.floscia, meta.floscia); va(s_.sfrega, meta.sfrega);
    if (gente) for (const auto c : VITA) s_.*c += (n_.*c - s_.*c) * lento;
    if (fuori) { va(s_.pioggia, meta.pioggia); va(s_.schizzi, meta.schizzi); va(s_.tergi, meta.tergi); }
    float motore = 0;
    if (meta.acceso && s_.giri > 200) {
      fase_ += s_.giri / 120.0 / FREQUENZA;        // un ciclo ogni due giri
      if (fase_ >= 1) { fase_ -= 1; prossimo_ = 0; }
      while (prossimo_ < accensioni_.size() && fase_ >= accensioni_[prossimo_]) {
        const float carico = 0.24f + 0.76f * s_.gas;
        if (s_.perde_colpi < 0.02f || std::fabs(caso()) > s_.perde_colpi * 0.62f) scoppio_ += forza_[prossimo_] * carico * (1 + 0.10f * caso());
        else if (caso() > 0.72f) scoppio_ += 1.5f;       // la miscela non bruciata scoppia nello scarico
        if (s_.batte > 0.03f && prossimo_ == 1) batti_ = s_.batte * (0.4f + 0.6f * s_.gas);
        // in rilascio qualche cilindro borbotta nello scarico
        if (s_.gas < 0.08f && s_.giri > 0.45f * limitatore_ && caso() > 0.86f) scoppio_ += 0.9f;
        ++prossimo_;
      }
      // lo scoppio finisce prima del successivo: se si sovrapponessero resterebbe un soffio, senza nota
      const float intervallo = 120.0f / std::max(300.0f, s_.giri) / static_cast<float>(accensioni_.size());
      calo_ = std::exp(-1.0f / (std::min(0.0016f, 0.26f * intervallo) * FREQUENZA));
      const float x = scoppio_;
      scoppio_ *= calo_;
      coda_ += (x - coda_) * 0.42f;
      const float sporco = coda_ * (1 + 0.35f * caso() * (0.4f + s_.gas));
      const float r = s_.giri / limitatore_;
      const float diretto = sporco - livello_;     // la nota nuda dell'accensione, senza il livello medio
      livello_ += diretto * 0.0035f;
      motore = scarico_[0].passo(diretto) * (1.25f - 0.5f * r) + scarico_[1].passo(diretto) + scarico_[2].passo(diretto) * (0.30f + 0.6f * r) + scarico_[3].passo(diretto) * (0.10f + 0.7f * r * r);
      motore += diretto * 0.55f;
      if (s_.scarico_aperto > 0.02f) motore += (scarico_[3].passo(diretto) * 0.8f + diretto * (0.9f + 0.8f * caso())) * s_.scarico_aperto * (0.4f + 0.6f * s_.gas);
      if (s_.batte > 0.03f) { motore += biella_.passo(batti_ * caso()) * 0.6f; batti_ *= 0.990f; }
      // la meccanica: ingranaggi e distribuzione, più forti nelle auto da corsa
      fase_ingr_ += s_.giri / 60.0 * 13.0 / FREQUENZA; fase_ingr_ -= std::floor(fase_ingr_);
      motore += std::sin(TAU * static_cast<float>(fase_ingr_)) * (corsa_ ? 0.055f : 0.014f) * (0.3f + r);
      basso_ += (caso() - basso_) * 0.10f;         // aspirazione
      motore += basso_ * s_.gas * r * (sovra_ ? 0.35f : 0.6f);
      if (misura_) { misurato_ += motore * motore; ++misurati_; }
      motore = std::tanh(motore * guadagno_) * (0.50f + 0.30f * r + 0.12f * s_.gas + 0.16f * s_.scarico_aperto);
    }
    float turbo = 0;
    if (sovra_) {
      fase_turbo_ += (1600.0 + 5200.0 * s_.turbo + 0.12 * s_.giri) / FREQUENZA; fase_turbo_ -= std::floor(fase_turbo_);
      turbo = std::sin(TAU * static_cast<float>(fase_turbo_)) * 0.050f * s_.turbo * s_.turbo;
      sfiato_lp_ += (caso() - sfiato_lp_) * 0.45f;
      turbo += sfiato_lp_ * sfiato_ * 0.30f; sfiato_ *= 0.99985f;
    }
    const float w = caso();
    fase_gomma_ += (820.0 + 160.0 * s_.stridio + 40 * w) / FREQUENZA; fase_gomma_ -= std::floor(fase_gomma_);
    const float nota = std::fabs(2 * static_cast<float>(fase_gomma_) - 1) * 2 - 1;
    const float gomme = (gomma_.passo(w * 0.5f + nota * 0.5f) + 0.6f * gomma2_.passo(w)) * std::min(1.0f, s_.stridio) * 0.42f;
    sottofondo_ += (w - sottofondo_) * 0.035f;
    terra_ += (caso() - terra_) * 0.16f;
    vento_ += (caso() - vento_) * (0.02f + 0.05f * s_.vento); vento2_ += (vento_ - vento2_) * 0.2f;
    colpo_lp_ += (caso() - colpo_lp_) * 0.12f;
    float y = (motore + turbo) * misto.motore + (gomme + sottofondo_ * s_.rotolio * 0.75f + terra_ * s_.sterrato * 0.9f) * misto.gomme + vento2_ * s_.vento * 1.5f * misto.vento + colpo_lp_ * colpo_ * 2.6f * misto.urti;
    y += guasti(meta) * misto.urti;
    if (fuori) y += cielo(meta) * misto.pioggia;
    if (gente) y += attorno(meta) * misto.folla;
    colpo_ *= 0.99975f;
    if (meta.dentro) { basso2_ += (y - basso2_) * 0.30f; y = basso2_ * 1.08f; }          // la lamiera toglie gli acuti
    dc_ = y - dcx_ + 0.996f * dc_; dcx_ = y;
    out[i] = std::tanh(dc_ * 0.95f) * 0.8f;
  }
}

std::vector<float> squillo(int metallo) {
  struct Nota { double quando, hz, forza, dura; };
  constexpr double DO = 523.251, RE = 587.330, MI = 659.255, SOL = 783.991, SI = 987.767, DO2 = 1046.502, MI2 = 1318.510, SOL2 = 1567.982;
  std::vector<Nota> n;
  switch (std::clamp(metallo, 0, 3)) {
    case 0: n = {{0, SOL, 0.8, 0.35}, {0.11, DO2, 1, 0.7}}; break;
    case 1: n = {{0, MI, 0.8, 0.3}, {0.10, SOL, 0.9, 0.35}, {0.20, DO2, 1, 0.9}, {0.20, MI2, 0.5, 0.8}}; break;
    case 2: n = {{0, DO, 0.8, 0.3}, {0.09, MI, 0.85, 0.3}, {0.18, SOL, 0.9, 0.35}, {0.30, DO2, 1, 1.2}, {0.30, MI2, 0.6, 1.1}, {0.30, SOL, 0.5, 1.2}}; break;
    default: n = {{0, DO, 0.8, 0.3}, {0.09, SOL, 0.9, 0.3}, {0.18, RE, 0.8, 0.3}, {0.27, SI, 0.9, 0.35}, {0.42, DO2, 1, 1.7}, {0.42, MI2, 0.7, 1.6}, {0.42, SOL2, 0.5, 1.5}, {0.42, DO / 2, 0.7, 1.7}, {0.62, SOL2, 0.4, 1.2}, {0.74, 2 * DO2, 0.35, 1.2}}; break;
  }
  double fine = 0;
  for (const auto& q : n) fine = std::max(fine, q.quando + q.dura);
  std::vector<float> s(static_cast<size_t>((fine + 0.05) * Sintesi::FREQUENZA), 0.0f);
  constexpr double GIRO = 6.283185307179586;
  for (const auto& q : n) {
    const auto da = static_cast<size_t>(q.quando * Sintesi::FREQUENZA), quanti = static_cast<size_t>(q.dura * Sintesi::FREQUENZA);
    for (size_t i = 0; i < quanti && da + i < s.size(); ++i) {
      const double t = static_cast<double>(i) / Sintesi::FREQUENZA, spegni = std::min(1.0, (q.dura - t) / 0.04), attacco = std::min(1.0, t / 0.004);
      double v = std::sin(GIRO * q.hz * t) * std::exp(-t * 4.2 / q.dura) + 0.35 * std::sin(GIRO * q.hz * 2 * t) * std::exp(-t * 7 / q.dura) + 0.16 * std::sin(GIRO * q.hz * 2.756 * t) * std::exp(-t * 16 / q.dura);
      s[da + i] += static_cast<float>(v * q.forza * attacco * spegni);
    }
  }
  float m = 0;
  for (const float v : s) m = std::max(m, std::fabs(v));
  for (float& v : s) v *= 0.5f / m;
  return s;
}

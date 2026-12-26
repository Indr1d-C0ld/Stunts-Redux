#include "nucleo/cronista.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <stdexcept>

namespace nucleo {
namespace {
std::string breve(double v, int cifre = 3) {       // niente zeri inutili
  if (std::fabs(v) < 5e-7) return "0";
  char b[40];
  std::snprintf(b, sizeof b, "%.*f", cifre, v);
  std::string s = b;
  if (s.find('.') != std::string::npos) { while (s.back() == '0') s.pop_back(); if (s.back() == '.') s.pop_back(); }
  return s == "-0" ? "0" : s;
}
bool vetro(size_t i) { return i >= n_di(Pezzo::parabrezza) && i <= n_di(Pezzo::specchio_d); }
}  // namespace

std::string sigla(Pezzo p) {                       // il nome del pezzo senza spazi: "sospensione ant. sinistra" -> "sospensione_ant_sinistra"
  std::string s;
  for (const char* c = nome(p); *c; ++c) { if (*c == '.') continue; s += *c == ' ' ? '_' : *c; }
  return s;
}

// ---- osservare -------------------------------------------------------------------------------------------------------
void Cronista::rimessa() {
  in_aria_ = false; volo_ = 0; intero_ = false; dentro_ = Tipo::rettilineo; sotto_sopra_ = false; due_ = deriva_ = 0; avanti_da_ = 9; girata_ = false; dal_colpo_ = 0;
}

void Cronista::acrobazie(const Gara& g, double v, double ds) {
  const Veicolo& a = g.auto_;
  const int n = a.appoggi();
  // voli
  if (n == 0 && a.urto() == 0) {
    if (!in_aria_) { in_aria_ = true; volo_ = 0; stacco_ = a.pos; gira_[0] = gira_[1] = 0; }
    volo_ += PASSO; gira_[0] += a.rot.x * PASSO; gira_[1] += a.rot.z * PASSO;
  } else if (in_aria_) {
    in_aria_ = false;
    if (volo_ > 0.25) {
      const Vec3 d = a.pos - stacco_;
      const double m = std::hypot(d.x, d.z);
      ++salti_; volo_tot_ += volo_; volo_m_tot_ += m; volo_max_ = std::max(volo_max_, volo_); volo_m_ = std::max(volo_m_, m);
      if (n > 0) atterra_ = std::max(atterra_, g.ultimo_atterraggio);
      if (n > 1 && a.alto().y > 0.5) capriola_ = std::max({capriola_, std::fabs(gira_[0]) * 180 / PI, std::fabs(gira_[1]) * 180 / PI});
    }
  }
  if (g.via().via.empty()) return;
  // elementi: contano se ci si è entrati da soli e se ne è usciti dall'altra parte
  const auto& q = g.via().via[g.indice];
  Tipo t = q.tipo;
  if (t == Tipo::imbocco_tubo || t == Tipo::tubo_ostruito) t = Tipo::tubo;
  if (t != dentro_) {
    if (intero_) ++passati_[static_cast<size_t>(dentro_)];
    dentro_ = t; intero_ = true;
  }
  const bool giu = a.alto().y < -0.5 && n >= 2;
  if (giu) {
    testa_ += PASSO; testa_kmh_ = std::max(testa_kmh_, a.kmh());
    if (!sotto_sopra_) { sotto_sopra_ = true; giri_ += t == Tipo::giro_della_morte; viti_ += t == Tipo::avvitamento; }
  } else if (a.alto().y > 0.2) sotto_sopra_ = false;
  // su due ruote, dalla stessa parte
  const bool s = a.ruote[0].contatto && a.ruote[2].contatto, d = a.ruote[1].contatto && a.ruote[3].contatto;
  if (n == 2 && s != d && v > 5 && a.alto().y > 0.3) {
    due_ += PASSO;
    if (due_ > 0.5) { due_tot_ += due_ - PASSO <= 0.5 ? due_ : PASSO; due_max_ = std::max(due_max_, due_); }
  } else due_ = 0;
  // di traverso
  const double av = dot(a.vel, a.avanti()), la = dot(a.vel, a.destra()), angolo = std::atan2(std::fabs(la), std::fabs(av)) * 180 / PI;
  if (n >= 3 && v > 10 && angolo > 10) {
    deriva_ += PASSO;
    if (deriva_ > 0.5) { deriva_tot_ += deriva_ - PASSO <= 0.5 ? deriva_ : PASSO; deriva_max_ = std::max(deriva_max_, deriva_); angolo_ = std::max(angolo_, angolo); }
  } else deriva_ = 0;
  if (v > 8 && n >= 2) {
    if (av > 0.7 * v) { avanti_da_ = 0; girata_ = false; }
    else if (av < -0.5 * v && !girata_ && avanti_da_ < 3) { girata_ = true; ++testacoda_; }
  }
  avanti_da_ += PASSO;
  if (av < -0.5 && a.marcia < 0) retro_ += ds;
}

void Cronista::guasti(const Gara& g) {
  const Danni& d = g.auto_.danni;
  for (size_t i = 0; i < PEZZI; ++i) {
    const auto p = static_cast<Pezzo>(i);
    if (!d.presente(p)) continue;
    const bool ko = d.salute(p) <= 1e-3;
    if (!ko) rotto_[i] = false;                    // aggiustato: può rompersi un'altra volta
    else if (!rotto_[i]) { ++rotti_; rotto_[i] = mai_rotto_[i] = true; vetri_ += vetro(i); forate_ += i >= n_di(Pezzo::gomma_as); }
    if (d.staccato(p) && !via_[i]) { via_[i] = true; ++staccati_; }
  }
}

void Cronista::passo(const Campo& c, const Comandi& u) {
  const Gara& g = c.io();
  const Veicolo& a = g.auto_;
  if (g.fase == Fase::semaforo) { benzina_ = a.danni.benzina(); return; }
  if (g.fase != fase_) {
    if (g.fase == Fase::incidente) { ++incidenti_; capovolte_ += g.causa == "auto capovolta"; ammollo_ += g.causa == "finita in acqua"; }
    if (g.fase == Fase::arrivo) guasti(g);
    fase_ = g.fase;
  }
  if (++passi_ % 48 == 0 || g.fase == Fase::incidente) if (g.fase != Fase::arrivo) guasti(g);
  if (g.fase != Fase::corsa) return;
  aiuti_ |= Nastro::in_byte(a.aiuti);
  severita_ = std::min(severita_, static_cast<int>(a.danni.severita));
  const double v = norma(a.vel), ds = v * PASSO;
  metri_ += ds; secondi_ += PASSO;
  for (const auto& r : a.ruote) {
    if (r.contatto) fondo_[static_cast<size_t>(r.fondo)] += ds / 4;
    freni_ = std::max(freni_, r.temperatura_freno); gomme_ = std::max(gomme_, r.gomma);
  }
  if (a.clima.attivo) {
    double via = 0, fonda = 0;
    for (const auto& r : a.ruote) if (r.contatto) { if (r.acqua > 0.1) bagnato_ += ds / 4; via = std::max(via, r.galleggia); fonda = std::max(fonda, r.acqua - a.clima.film); }
    if (via > 0.25 && v > 8) { nuota_ += PASSO; nuota_tot_ += PASSO; nuota_max_ = std::max(nuota_max_, nuota_); } else nuota_ = 0;
    if (fonda > 0.8 && v > 5) { pozze_ += da_pozza_ > 0.4; da_pozza_ = 0; } else da_pozza_ += PASSO;
  }
  acrobazie(g, v, ds);
  // comandi e meccanica
  if (u.gas > 0.95) gas_ += PASSO;
  if (u.freno > 0.1) freno_ += PASSO;
  if (u.freno_mano && v > 3) mano_ += PASSO;
  if (a.marcia != marcia_) { if (a.marcia != 0) { cambi_ += marcia_ != 0 || a.marcia > 1; marcia_max_ = std::max(marcia_max_, a.marcia); } marcia_ = a.marcia; }
  giri_max_ = std::max(giri_max_, a.giri());
  if (a.giri() > a.scheda().mot.limitatore * 0.985) limita_ += PASSO;
  acqua_ = std::max(acqua_, a.danni.acqua()); olio_ = std::max(olio_, a.danni.olio());
  if (const double b = a.danni.benzina(); b < benzina_) { litri_ += benzina_ - b; benzina_ = b; } else benzina_ = b;
  if (g.rimesse == 0) {
    if (cento_ <= 0 && a.kmh() >= 100) cento_ = secondi_;
    if (duecento_ <= 0 && a.kmh() >= 200) duecento_ = secondi_;
    if (quattrocento_ <= 0 && metri_ >= 400) quattrocento_ = secondi_;
  }
  // accelerazioni: quelle che si tengono, non i colpi
  if (a.urto() > 0) dal_colpo_ = 0; else dal_colpo_ += PASSO;
  const Vec3 q = a.g_auto();
  lato_.passo(a.appoggi() >= 3 && dal_colpo_ > 0.4 ? q.x : 0); lungo_.passo(a.appoggi() >= 3 && dal_colpo_ > 0.4 ? q.z : 0);
  g_curva_ = std::max(g_curva_, std::fabs(lato_.x)); g_frenata_ = std::max(g_frenata_, -lungo_.x); g_spinta_ = std::max(g_spinta_, lungo_.x);
  // botte: una sola anche se la lamiera tocca per più passi di fila
  botta_ = std::max(0.0, botta_ - PASSO * 6) + a.urto();
  if (botta_ > 2.5) { if (!in_botta_) { in_botta_ = true; ++botte_; } } else if (botta_ < 0.5) in_botta_ = false;
  if (const Duello* d = c.due) {
    if (d->scia_mia() > 0.2) scia_ += PASSO;
    if (d->distacco_noto()) { if (d->distacco() > 0) davanti_ += PASSO; svantaggio_ = std::max(svantaggio_, -d->distacco()); vantaggio_ = std::max(vantaggio_, d->distacco()); }
  }
  if (!g.via().via.empty()) {
    const double m = g.metri();
    if (m >= static_cast<double>(tel_.p.size()) * Telemetria::OGNI && tel_.p.size() < 4000) {
      // chi è stato portato avanti da una rimessa lascia un vuoto: i campioni mancanti si ripetono, il posto di ognuno resta quello
      const Telemetria::Punto x{static_cast<float>(m), static_cast<float>(g.tempo), static_cast<float>(a.kmh()), static_cast<float>(a.giri()), static_cast<float>(u.gas), static_cast<float>(u.freno), static_cast<float>(u.sterzo),
                                static_cast<float>(lato_.x), static_cast<float>(lungo_.x), static_cast<float>(a.pos.y), static_cast<std::int8_t>(a.marcia), static_cast<std::int8_t>(a.appoggi())};
      while (m >= static_cast<double>(tel_.p.size()) * Telemetria::OGNI && tel_.p.size() < 4000) { tel_.p.push_back(x); tel_.p.back().metri = static_cast<float>(static_cast<double>(tel_.p.size() - 1) * Telemetria::OGNI); }
    }
  }
}

Referto Cronista::referto(const Campo& c) const {
  const Gara& g = c.io();
  const Veicolo& a = g.auto_;
  Referto r;
  auto& n = r.n;
  const auto metti = [&](const char* k, double v) { if (v != 0) n[k] = v; };      // ciò che vale zero non si scrive
  const auto passati = [&](Tipo t) { return static_cast<double>(passati_[static_cast<size_t>(t)]); };
  const bool arrivo = g.fase == Fase::arrivo;
  metti("arrivo", arrivo); metti("tempo", arrivo ? g.tempo_finale : g.tempo); metti("penalita", g.penalita); metti("officina", g.officina); metti("rimesse", g.rimesse);
  if (arrivo) metti("centesimi", static_cast<double>(std::llround(std::floor(g.tempo_finale * 100 + 1e-6)) % 100));
  metti("percorso", arrivo ? 100 : limita(g.avanzamento() * 100, 0, 99)); metti("lunghezza", g.via().lunghezza); metti("scenario", g.pista().scenario);
  metti("metri", metri_); metti("guida", secondi_);
  metti("vmax", g.velocita_massima); if (secondi_ > 1) metti("vmedia", metri_ / secondi_ * 3.6);
  metti("gmax", g.g_massimo); metti("g_curva", g_curva_); metti("g_frenata", g_frenata_); metti("g_spinta", g_spinta_);
  metti("cento", cento_); metti("duecento", duecento_); metti("quattrocento", quattrocento_);
  metti("salti", salti_); metti("volo", volo_max_); metti("volo_tot", volo_tot_); metti("volo_metri", volo_m_); metti("volo_metri_tot", volo_m_tot_); metti("atterraggio", atterra_); metti("capriola", capriola_);
  metti("giri_morte", giri_); metti("viti", viti_); metti("tubi", passati(Tipo::tubo)); metti("gallerie", passati(Tipo::galleria)); metti("slalom", passati(Tipo::slalom)); metti("chiocciole", passati(Tipo::chiocciola));
  metti("paraboliche", passati(Tipo::curva_sopraelevata)); metti("chicane", passati(Tipo::chicane)); metti("tornanti", passati(Tipo::curva_stretta));
  metti("testa", testa_); metti("testa_kmh", testa_kmh_); metti("due_ruote", due_max_); metti("due_ruote_tot", due_tot_); metti("deriva", deriva_max_); metti("deriva_tot", deriva_tot_); metti("deriva_angolo", angolo_); metti("testacoda", testacoda_);
  constexpr const char* FONDI[7] = {"asfalto", "terra", "ghiaccio", "neve", "erba", "acqua", "duro"};
  for (size_t i = 0; i < 7; ++i) metti(FONDI[i], fondo_[i]);
  metti("bagnato", bagnato_); metti("acquaplaning", nuota_max_); metti("acquaplaning_tot", nuota_tot_); metti("pozze", pozze_);
  r.t["cielo"] = chiave(g.meteo().che); r.t["luce"] = chiave(g.meteo().ora);      // "solita" è la luce di sempre
  if (g.meteo().ora == Meteo::Ora::notte) metti("al_buio", metri_);
  metti("gelo", fondo_[2] + fondo_[3]);
  metti("retro", retro_); metti("gas_pieno", gas_); metti("freno", freno_); metti("mano", mano_); metti("cambi", cambi_); metti("marcia_max", marcia_max_); metti("giri_max", giri_max_); metti("limitatore", limita_);
  metti("litri", litri_); metti("freni_max", freni_); metti("gomme_max", gomme_); metti("acqua_max", acqua_); metti("olio_max", olio_);
  n["carrozzeria"] = a.danni.carrozzeria() * 100; n["meccanica"] = a.danni.meccanica() * 100;
  metti("intatta", a.danni.intatta() && g.rimesse == 0);
  metti("rotti", rotti_); metti("staccati", staccati_); metti("forate", forate_); metti("vetri", vetri_); metti("botte", botte_); metti("botta", g.colpo_massimo);
  int terra = 0; for (size_t i = 0; i < 4; ++i) terra += a.danni.pressione(i) < 0.3;
  metti("a_terra", terra);
  for (size_t i = 0; i < PEZZI; ++i) { if (mai_rotto_[i]) n["rotto:" + sigla(static_cast<Pezzo>(i))] = 1; if (via_[i]) n["perso:" + sigla(static_cast<Pezzo>(i))] = 1; }
  metti("incidenti", incidenti_); metti("capovolte", capovolte_); metti("ammollo", ammollo_);
  metti("senza_aiuti", aiuti_ == 0); metti("manuale", !(aiuti_ & 1)); metti("severita", severita_);
  if (!g.causa.empty() && !arrivo) r.t["causa"] = g.causa;
  if (const Duello* d = c.due) {
    metti("duello", 1); metti("contatti", d->contatti); metti("sorpassi", d->sorpassi_miei); metti("superato", d->sorpassi_suoi); metti("scia", scia_); metti("davanti", davanti_);
    metti("svantaggio_max", svantaggio_); metti("vantaggio_max", vantaggio_);
    const auto e = d->esito();
    if (arrivo) { metti("vinta", e == Esito::vinta); metti("persa", e == Esito::persa); metti("pari", e == Esito::pari); }      // finché si guida non si è ancora perso niente
    // positivo se si è vinto. Se l'altro è ancora in pista vale l'ultimo distacco misurato, che non può essere meno di quanto è già in ritardo
    if (arrivo && d->lui.fase == Fase::arrivo) metti("distacco", d->lui.tempo_finale - g.tempo_finale);
    else if (e == Esito::vinta && arrivo && d->distacco_noto()) metti("distacco", std::max(d->distacco(), d->lui.tempo - g.tempo_finale));
  }
  return r;
}

// ---- telemetria ------------------------------------------------------------------------------------------------------
double Telemetria::tempo_a(double m) const {
  if (p.empty() || m < 0) return -1;
  const double x = m / OGNI;
  const auto i = static_cast<size_t>(x);
  if (i + 1 >= p.size()) return i < p.size() ? static_cast<double>(p[i].tempo) : -1;
  const double t = x - static_cast<double>(i);
  return static_cast<double>(p[i].tempo) * (1 - t) + static_cast<double>(p[i + 1].tempo) * t;
}
namespace { constexpr const char* TESTA = "metri;tempo;kmh;marcia;giri;gas;freno;sterzo;g_lato;g_lungo;quota;ruote_a_terra"; }
std::string Telemetria::csv() const {
  std::string s = std::string(TESTA) + "\n";
  s.reserve(p.size() * 64);
  for (const auto& q : p) {
    char b[200];
    std::snprintf(b, sizeof b, "%.0f;%.3f;%.1f;%d;%.0f;%.2f;%.2f;%.3f;%.2f;%.2f;%.2f;%d\n", static_cast<double>(q.metri), static_cast<double>(q.tempo), static_cast<double>(q.kmh), q.marcia, static_cast<double>(q.giri), static_cast<double>(q.gas),
                  static_cast<double>(q.freno), static_cast<double>(q.sterzo), static_cast<double>(q.g_lato), static_cast<double>(q.g_lungo), static_cast<double>(q.quota), q.appoggi);
    for (char* c = b; *c; ++c) if (*c == '.') *c = ',';
    s += b;
  }
  return s;
}
Telemetria Telemetria::leggi(const std::string& csv) {
  Telemetria t;
  std::istringstream f(csv);
  std::string riga;
  if (!std::getline(f, riga)) throw std::runtime_error("telemetria vuota");
  if (!riga.empty() && riga.back() == '\r') riga.pop_back();
  if (riga != TESTA) throw std::runtime_error("telemetria: la prima riga non dice le colonne giuste");
  while (std::getline(f, riga) && t.p.size() < 4000) {
    if (riga.size() < 5) continue;
    for (auto& c : riga) c = c == ',' ? '.' : c == ';' ? ' ' : c;
    std::array<float, 12> v{};
    const char* c = riga.c_str();
    for (auto& x : v) { char* fine = nullptr; x = std::strtof(c, &fine); if (fine == c || !std::isfinite(x)) throw std::runtime_error("telemetria: riga " + std::to_string(t.p.size() + 2) + " non va"); c = fine; }
    t.p.push_back({v[0], v[1], v[2], v[4], v[5], v[6], v[7], v[8], v[9], v[10], static_cast<std::int8_t>(limita(static_cast<double>(v[3]), -1, 9)), static_cast<std::int8_t>(limita(static_cast<double>(v[11]), 0, 4))});
  }
  return t;
}

// ---- referto ---------------------------------------------------------------------------------------------------------
std::string Referto::riga() const {
  std::string s;
  const auto campo = [&](const std::string& k, const std::string& v) { if (!s.empty()) s += '\t'; s += k + "=" + v; };
  if (const auto i = t.find("quando"); i != t.end()) campo("quando", "\"" + i->second + "\"");
  for (const auto& [k, v] : t) {
    if (k == "quando" || v.empty()) continue;
    std::string q;
    for (const char c : v) q += c == '\t' || c == '\n' || c == '\r' || c == '"' ? ' ' : c;
    campo(k, "\"" + q + "\"");
  }
  for (const auto& [k, v] : n) campo(k, breve(v));
  return s;
}
Referto Referto::leggi(const std::string& riga) {
  Referto r;
  std::istringstream f(riga);
  std::string c;
  while (std::getline(f, c, '\t')) {
    while (!c.empty() && (c.back() == '\r' || c.back() == ' ')) c.pop_back();
    if (c.empty()) continue;
    const size_t i = c.find('=');
    if (i == std::string::npos || i == 0) throw std::runtime_error("\"" + c.substr(0, 30) + "\" non è nome=valore");
    const std::string k = c.substr(0, i), v = c.substr(i + 1);
    if (v.size() >= 2 && v.front() == '"' && v.back() == '"') { r.t[k] = v.substr(1, v.size() - 2); continue; }
    char* fine = nullptr;
    const double x = std::strtod(v.c_str(), &fine);
    if (v.empty() || *fine || !std::isfinite(x)) throw std::runtime_error(k + ": \"" + v.substr(0, 20) + "\" non è un numero");
    r.n[k] = x;
  }
  if (r.testo("pista").empty() || r.testo("auto").empty()) throw std::runtime_error("mancano la pista o l'auto");
  return r;
}

// ---- contatori -------------------------------------------------------------------------------------------------------
Contatori contatori(const Referto& r) {
  Contatori c;
  const auto piu = [&](const std::string& k, double v) { if (v > 0) c[k] += v; };
  const bool arrivo = r.arrivata(), vinta = r.num("vinta") > 0;
  std::string auto_ = r.testo("auto");
  const bool assetto = !auto_.empty() && auto_.back() == '*';
  if (assetto) auto_.pop_back();
  const std::string& pista = r.testo("pista");
  const std::string& pilota = r.testo("pilota");
  const std::string giorno = r.testo("quando").substr(0, 10);
  if (auto_.find('~') != std::string::npos || pilota.find('~') != std::string::npos) {      // un'auto o un avversario cambiati da una mod: vale per i conti delle mod, non per la carriera
    piu("corse_mod", 1); piu("arrivi_mod", arrivo); piu("vinte_mod", vinta); piu("km_mod", r.num("metri") / 1000);
    const std::string id = auto_.substr(0, auto_.find('~'));      // e auto per auto, perché una mod possa dare obiettivi alla sua
    piu("corse_mod/auto:" + id, 1); piu("arrivi_mod/auto:" + id, arrivo); piu("vinte_mod/auto:" + id, vinta); piu("km_mod/auto:" + id, r.num("metri") / 1000);
    if (!giorno.empty()) c["giorni/" + giorno] = 1;
    return c;
  }
  const double km = r.num("metri") / 1000;
  if (r.num("lento") > 0) {                        // al rallentatore: si conta a parte, la carriera è fatta a velocità vera
    piu("corse_lente", 1); piu("arrivi_lenti", arrivo); piu("km_lenti", km);
    if (!giorno.empty()) c["giorni/" + giorno] = 1;
    return c;
  }
  piu("corse", 1); piu("arrivi", arrivo); piu("abbandoni", !arrivo); piu("km", km); piu("ore", r.num("guida") / 3600);
  piu("km/auto:" + auto_, km); piu("corse/auto:" + auto_, 1); piu("ore/auto:" + auto_, r.num("guida") / 3600);
  if (!pista.empty()) piu("corse/pista:" + pista, 1);      // senza nome: la pista di un replay altrui, che fra le proprie non c'è
  piu("km/scenario:" + std::to_string(static_cast<int>(r.num("scenario"))), km);
  for (const char* f : {"asfalto", "terra", "ghiaccio", "neve", "erba"}) piu(std::string("km_") + f, r.num(f) / 1000);
  piu("km_bagnato", r.num("bagnato") / 1000); piu("km_notte", r.num("al_buio") / 1000); piu("acquaplaning", r.num("acquaplaning_tot")); piu("pozze", r.num("pozze"));
  const std::string &cielo = r.testo("cielo"), &luce = r.testo("luce");
  if (!cielo.empty()) piu("km/cielo:" + cielo, km);
  piu("km_gelo", (r.num("ghiaccio") + r.num("neve")) / 1000);
  if (!giorno.empty()) c["giorni/" + giorno] = 1;
  for (const char* k : {"salti", "viti", "tubi", "gallerie", "slalom", "chiocciole", "paraboliche", "chicane", "tornanti", "testa", "testacoda", "cambi", "litri", "mano", "rimesse", "incidenti", "capovolte", "ammollo", "rotti", "staccati",
                        "forate", "vetri", "botte", "contatti", "sorpassi", "superato", "scia", "retro", "giri_morte"}) piu(k, r.num(k));
  piu("volo", r.num("volo_tot")); piu("volo_km", r.num("volo_metri_tot") / 1000); piu("due_ruote", r.num("due_ruote_tot")); piu("deriva", r.num("deriva_tot")); piu("davanti", r.num("davanti") / 60);
  piu("officina", r.num("officina") / 60); piu("gas_pieno", r.num("gas_pieno") / 60);
  for (const auto& [k, v] : r.n) if (k.rfind("rotto:", 0) == 0) piu("rotti/pezzo:" + k.substr(6), v); else if (k.rfind("perso:", 0) == 0) piu("persi/pezzo:" + k.substr(6), v);
  if (r.num("pad") > 0) piu("km_pad", km);
  piu("spettacolo", r.num("spettacolo")); piu("figure", r.num("figure")); piu("serie_perse", r.num("serie_perse")); piu("atterraggi_puliti", r.num("puliti")); piu("firme", r.num("firme"));
  if (r.num("firme") > 0) piu("firme/auto:" + auto_, r.num("firme"));
  for (const auto& [k, v] : r.n) if (k.rfind("figura:", 0) == 0) piu("figure/" + k, v);
  if (arrivo) {
    piu("arrivi/auto:" + auto_, 1); if (!pista.empty()) piu("arrivi/pista:" + pista, 1); piu("arrivi_mie", r.num("pista_mia")); piu("arrivi/scenario:" + std::to_string(static_cast<int>(r.num("scenario"))), 1);
    if (!cielo.empty()) piu("arrivi/cielo:" + cielo, 1);
    if (!luce.empty() && luce != "solita") piu("arrivi/ora:" + luce, 1);
    piu("puliti", r.num("rimesse") <= 0); piu("intatte", r.num("intatta")); piu("senza_aiuti", r.num("senza_aiuti")); piu("manuali", r.num("manuale")); piu("arrivi_assetto", assetto);
    piu("primati", r.num("primato")); if (r.num("primato") > 0 && !pista.empty()) piu("primati/pista:" + pista, 1);
    piu("fantasmi", r.num("fantasma"));
    static constexpr const char* METALLI[4] = {"spett_bronzo", "spett_argento", "spett_oro", "spett_platino"};
    for (int i = 0; i < 4 && i < static_cast<int>(r.num("medaglia")); ++i) if (!pista.empty()) piu(std::string(METALLI[i]) + "/pista:" + pista, 1);      // chi ha l'oro ha anche l'argento
    if (r.num("medaglia") >= 3) piu("spett_oro/auto:" + auto_, 1);
    piu("primati_spettacolo", r.num("primato_spettacolo"));
  }
  if (r.num("duello") > 0 && (vinta || r.num("persa") > 0 || r.num("pari") > 0)) {
    piu("sfide", 1); piu("vinte", vinta); piu("perse", r.num("persa")); piu("pari", r.num("pari"));
    piu("sfide/pilota:" + pilota, 1);
    if (vinta && r.num("bagnato") > 0) piu("vinte_bagnato", 1);
    if (vinta) { piu("vinte/pilota:" + pilota, 1); piu("vinte/auto:" + auto_, 1); if (!pista.empty()) piu("vinte/pista:" + pista, 1); piu("vinte_pulite", r.num("contatti") <= 0); }
  }
  for (const char* k : {"vmax", "gmax", "g_curva", "g_frenata", "volo", "volo_metri", "botta", "atterraggio", "due_ruote", "deriva", "deriva_angolo", "freni_max", "testa_kmh", "capriola", "salti", "giri_max", "gomme_max", "acquaplaning", "spettacolo", "serie", "diverse"}) if (r.num(k) > 0) c[std::string("max/") + k] = r.num(k);
  if (arrivo && r.num("rimesse") <= 0 && r.num("vmedia") > 0) c["max/vmedia"] = r.num("vmedia");
  for (const char* k : {"cento", "duecento", "quattrocento"}) if (r.num(k) > 0) { c[std::string("min/") + k] = r.num(k); c[std::string("min/") + k + "/auto:" + auto_] = r.num(k); }
  if (r.num("vmax") > 0) c["max/vmax/auto:" + auto_] = r.num("vmax");
  return c;
}
void somma(Contatori& a, const Contatori& b) {
  for (const auto& [k, v] : b) {
    if (k.rfind("max/", 0) == 0) { auto& x = a[k]; x = std::max(x, v); }
    else if (k.rfind("min/", 0) == 0) { const auto i = a.find(k); if (i == a.end() || v < i->second) a[k] = v; }
    else if (k.rfind("giorni/", 0) == 0) a[k] = 1;
    else a[k] += v;
  }
}
double valore(const Contatori& c, const std::string& k) {
  if (k.empty() || k.back() != '*') { const auto i = c.find(k); return i == c.end() ? 0 : i->second; }
  const std::string p = k.substr(0, k.size() - 1);
  double n = 0;
  for (auto i = c.lower_bound(p); i != c.end() && i->first.compare(0, p.size(), p) == 0; ++i) n += i->second > 0;
  return n;
}

}  // namespace nucleo

#include "nucleo/gara.hpp"

namespace nucleo {

Gara::Gara(const Pista& p, const Percorso& via, const Scheda& s, Regole r) : auto_(monta(s, r.meteo)), pista_(&p), via_(&via), r_(r) {
  auto_.danni.severita = r.severita;
  if (!via.via.empty()) and_ = std::make_shared<const Andatura>(calcola_andatura(via, auto_.scheda(), 0.82, nullptr, 0, r.meteo));
  ricomincia();
}

void Gara::schiera(size_t i, double indietro, double lato) {
  if (via_->via.empty()) {        // pista che non si chiude: si parte dal traguardo, senza percorso
    const auto& t = pista_->traguardo;
    auto_.posa(t.valido ? t.centro - t.avanti * indietro + t.destra * lato : Vec3{LATO * CELLA / 2, 0, LATO * CELLA / 2}, Quat::guarda(t.valido ? t.avanti : Vec3{0, 0, 1}, {0, 1, 0}));
    return;
  }
  const auto& q = via_->via[i];
  auto_.posa(q.c - q.v * indietro + q.d * lato, Quat::guarda(q.v, q.a));
  indice = i;
}

void Gara::ricomincia() {
  fase = Fase::semaforo;
  conto = r_.conto;
  tempo = penalita = tempo_finale = percorsi = 0;
  velocita_massima = 0; g_massimo = 1; volo = volo_piu_lungo = ultimo_atterraggio = 0;
  salti = rimesse = 0; fermo_ = capovolta_ = integrita_ = vy_ = 0;
  causa.clear(); saltato = false; guai_.clear();
  riparazione = officina = colpo_massimo = 0;
  auto_.nuova();
  cielo_ = 0; auto_.clima = r_.meteo.clima(0);
  sicuro_ = 0; percorsi_sicuri_ = su_strada_ = 0; altro_ramo_ = false;
  if (da_li_) {
    conto = 0.8;
    if (via_->via.empty()) auto_.posa(li_ + Vec3{0, 0.6, 0}, Quat{}); else { schiera(inizio_, 0, 0); sicuro_ = indice; }
    return;
  }
  schiera(0, 0, posto);
  if (!via_->via.empty()) indice = via_->vicino(auto_.pos);
}

void Gara::parti_da(const Vec3& dove) {
  da_li_ = true; li_ = dove; inizio_ = 0;
  if (!via_->via.empty()) {                        // mai a mezz'aria o a testa in giù: si torna indietro fino a un punto dove si può stare fermi
    const size_t n = via_->via.size();
    size_t k = via_->vicino(dove);
    for (size_t i = 0; i < n; ++i, k = (k + n - 1) % n) if (!via_->via[k].volo && via_->via[k].a.y > 0.93) break;
    inizio_ = k;
  }
  ricomincia();
}

void Gara::rimetti(const Vec3* occupato) {
  if (fase == Fase::arrivo || fase == Fase::semaforo) return;
  if (via_->via.empty()) { schiera(0, 0); fase = Fase::corsa; return; }
  // Si riparte già lanciati da un tratto in piano prima del guaio; al terzo errore nello stesso punto si riparte dopo,
  // con penalità doppia: chi non riesce in un'acrobazia non deve restarci davanti per sempre.
  if (altro_ramo_) { indice = sicuro_; percorsi = percorsi_sicuri_; }
  altro_ramo_ = false; su_strada_ = 0;
  const size_t n = via_->via.size();
  const auto distanza = [&](size_t a, size_t b) { const size_t d = (a + n - b) % n; return std::min(d, n - d); };
  auto qui = std::find_if(guai_.begin(), guai_.end(), [&](const Guaio& x) { return distanza(indice, x.dove) < 50; });
  if (qui == guai_.end()) qui = guai_.insert(guai_.end(), {indice, 0});
  saltato = ++qui->volte >= 3;
  const auto buono = [&](size_t k) {
    const auto& q = via_->via[k];
    return !q.volo && q.a.y > 0.98 && std::fabs(q.v.y) < 0.03 &&
           (q.tipo == Tipo::rettilineo || q.tipo == Tipo::traguardo || q.tipo == Tipo::viadotto || q.tipo == Tipo::curva_larga || q.tipo == Tipo::autostrada ||
            q.tipo == Tipo::curva_stretta || q.tipo == Tipo::incrocio || q.tipo == Tipo::bivio || q.tipo == Tipo::curva_viadotto);
  };
  const auto tranquillo = [&](size_t k) {          // piano qui e per i venti metri che seguono
    for (size_t j = 0; j < 10; ++j) if (!buono((k + j) % n)) return false;
    return true;
  };
  size_t i = indice;
  long spostati = 0;
  if (saltato) {
    while (spostati < static_cast<long>(n) && !(spostati > 20 && tranquillo(i))) { i = (i + 1) % n; ++spostati; }
    qui->volte = 0;
  } else {
    while (-spostati < static_cast<long>(n) && !(spostati < -25 && tranquillo(i))) { i = (i + n - 1) % n; --spostati; }
    for (int k = 0; k < 40 && i != 0 && tranquillo((i + n - 1) % n); ++k) { i = (i + n - 1) % n; --spostati; }
  }
  // chi salta un ostacolo a cavallo del traguardo deve ancora tagliarlo
  if (saltato && percorsi + static_cast<double>(spostati) * PASSO_VIA > via_->lunghezza - 40) { spostati = 0; i = 3; percorsi = via_->lunghezza - 10; }
  const double prima = percorsi;
  double lato = 0;
  if (occupato)
    if (const Vec3 r = *occupato - via_->via[i].c; norma(r) < 16) lato = dot(r, via_->via[i].d) > 0 ? -3.2 : 3.2;
  schiera(i, 0, lato);
  auto_.lancia(limita(and_->massima[i] * 0.9, std::min(and_->minima[i] * 1.05, 45.0), 33.0));
  percorsi = limita(prima + static_cast<double>(spostati) * PASSO_VIA, 0, via_->lunghezza - 10);
  if (percorsi <= 0) { schiera(0, 0, lato != 0 ? lato : posto); percorsi = 0; }
  if (saltato) { tempo += r_.penalita; penalita += r_.penalita; }
  // i meccanici fanno il possibile: la meccanica torna a lavorare, la carrozzeria resta com'è. Il tempo che ci mettono si paga.
  riparazione = auto_.danni.ripara();
  officina += riparazione;
  fase = Fase::corsa;
  tempo += r_.penalita + riparazione;
  penalita += r_.penalita + riparazione;
  ++rimesse;
  fermo_ = capovolta_ = integrita_ = 0; volo = 0;
  causa.clear();
}

void Gara::passo(const Comandi& c) {
  cielo_ += PASSO;                                 // anche col sereno: è l'orologio di chi sta attorno alla pista
  if (!r_.meteo.asciutto()) { auto_.clima = r_.meteo.clima(cielo_); }
  if (fase == Fase::semaforo) {
    conto -= PASSO;
    Comandi f = c;                // si può salire di giri, ma l'auto resta frenata
    f.freno_mano = true; f.freno = 0; f.sterzo = c.sterzo; f.cambio = 0;
    auto_.passo(f, pista_->maglia);
    if (conto <= 0) { conto = 0; fase = Fase::corsa; }
    return;
  }
  Comandi u = c;
  if (fase == Fase::arrivo) { u.gas = 0; u.freno = auto_.velocita() > 0.7 ? std::max(0.25, c.freno) : 0; }      // tagliato il traguardo si frena, ma si sterza ancora
  else if (fase != Fase::corsa) { u = {}; u.freno = auto_.velocita() > 0.7 ? 0.6 : 0; }
  vy_ = auto_.vel.y;
  auto_.passo(u, pista_->maglia);
  if (fase == Fase::arrivo) { if (!via_->via.empty()) indice = via_->vicino(auto_.pos, indice, 12); return; }      // chi frena oltre il traguardo segue ancora la strada
  if (fase == Fase::corsa || !r_.aspetta) tempo += PASSO;
  velocita_massima = std::max(velocita_massima, auto_.kmh());
  g_massimo = std::max(g_massimo, norma(auto_.g_auto()));

  // voli
  if (auto_.appoggi() == 0 && auto_.urto() == 0) {
    volo += PASSO;
  } else {
    if (volo > 0.25) { ++salti; volo_piu_lungo = std::max(volo_piu_lungo, volo); ultimo_atterraggio = std::max(0.0, -vy_); }
    volo = 0;
  }

  // avanzamento
  if (!via_->via.empty()) {
    const size_t n = via_->via.size(), prima = indice;
    size_t k = via_->vicino(auto_.pos, indice, 12);
    if (norma(via_->via[k].c - auto_.pos) > 45) {      // molto fuori: si cerca su tutto il giro (scorciatoie e altri rami)
      const size_t w = via_->vicino(auto_.pos);
      if (norma(via_->via[w].c - auto_.pos) < 12) {
        const size_t av = (w + n - indice) % n;
        if (av < n / 2 && av > 80) { const double p = static_cast<double>(av) * PASSO_VIA / 45; tempo += p; penalita += p; causa = "scorciatoia"; }
        k = w;
        altro_ramo_ = true; su_strada_ = 0;
      }
    }
    long d = static_cast<long>(k) - static_cast<long>(prima);
    if (d > static_cast<long>(n) / 2) d -= static_cast<long>(n);
    if (d < -static_cast<long>(n) / 2) d += static_cast<long>(n);
    indice = k;
    percorsi += static_cast<double>(d) * PASSO_VIA;
    if (const auto& q = via_->via[indice]; auto_.appoggi() > 1) {
      const Vec3 r = auto_.pos - q.c;
      su_strada_ = std::fabs(dot(r, q.d)) < q.m + 1 && std::fabs(dot(r, q.a)) < 2.5 ? su_strada_ + PASSO : 0;
      if (su_strada_ > 1) { sicuro_ = indice; percorsi_sicuri_ = percorsi; altro_ramo_ = false; }
    }
    if (fase == Fase::corsa && percorsi > via_->lunghezza * 0.5) {
      const auto& t = pista_->traguardo;
      const Vec3 r = auto_.pos - t.centro;
      const bool sulla_linea = percorsi >= via_->lunghezza - 14 && dot(r, t.avanti) + auto_.scheda().dim.lunghezza / 2 >= 0 && std::fabs(dot(r, t.destra)) < t.mezza + 3;
      if (sulla_linea || percorsi > via_->lunghezza + 30) {          // chi la passa di fianco, sull'erba, è arrivato lo stesso
        fase = Fase::arrivo;
        tempo_finale = tempo;
        return;
      }
    }
  }

  // incidenti
  if (fase == Fase::corsa) {
    integrita_ = std::max(0.0, integrita_ - PASSO * 6);
    integrita_ += auto_.urto();
    colpo_massimo = std::max(colpo_massimo, integrita_);
    if (r_.danni && integrita_ > 13) { fase = Fase::incidente; causa = "urto violento"; }
    if (const char* rotto = auto_.danni.fatale(); rotto && fase == Fase::corsa) { fase = Fase::incidente; causa = rotto; }
    capovolta_ = auto_.alto().y < -0.2 && norma(auto_.vel) < 4 ? capovolta_ + PASSO : 0;
    if (capovolta_ > 1.5) { fase = Fase::incidente; causa = "auto capovolta"; }
    for (const auto& w : auto_.ruote) if (w.contatto && w.fondo == Fondo::acqua) fermo_ += PASSO / 4;
    if (fermo_ > 0.6) { fase = Fase::incidente; causa = "finita in acqua"; fermo_ = 0; }
  }
}

double Gara::metri() const {
  if (via_->via.empty()) return 0;
  const auto& q = via_->via[indice];
  return percorsi + limita(dot(auto_.pos - q.c, q.v), -PASSO_VIA, PASSO_VIA);
}

unsigned long long Gara::impronta() const {
  Impronta h;
  auto_.impronta(h);
  h.aggiungi(tempo); h.aggiungi(percorsi);
  return h.valore();
}

}  // namespace nucleo

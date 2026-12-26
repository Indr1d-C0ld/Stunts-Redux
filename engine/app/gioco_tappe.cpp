// Il campionato visto dal gioco: si parte per una tappa, gli altri la corrono in disparte, e alla fine si mettono insieme i risultati.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>

#include "cornici.hpp"
#include "gioco.hpp"
#include "gioco_classifiche.hpp"
#include "gioco_schermo_campionato.hpp"
#include "vetrina.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;

void Gioco::apri_campionato(const std::string& chiave) {
  if (!schermo_campionato_) schermo_campionato_ = std::make_unique<SchermoCampionato>(campionati_, f_, servizi_, SchermoCampionato::Mondo{&garage_, &piloti_, &piste_, album_.get(), icone_.get(),
    [this](size_t i) -> const Anteprima& { return anteprima(i); }, [this](size_t i) { return i < anteprime_.size() && anteprime_[i].pronta; },
    [this](Tela& t, size_t i, int x, int y, int w, int h) { mostra(t, garage_[i], x, y, w, h); },
    [this](const Campionato& c, const std::string& a) { return iscrizione(c, a); },
    [this](const std::string& k, double q) { registro_.conta(k, q); },
    [this](size_t i) { return !assetti_.su(garage_[i]).a.di_serie(); }});
  if (chiave.empty()) schermo_campionato_->apri(); else schermo_campionato_->apri_stagione(chiave);
  vai(Dove::campionato);
}
void Gioco::apri_classifiche() {
  if (!schermo_classifiche_) schermo_classifiche_ = std::make_unique<SchermoClassifiche>(f_, SchermoClassifiche::Mondo{&garage_, &piloti_, &piste_, album_.get(), icone_.get(), [this](size_t i) -> const Anteprima& { return anteprima(i); }});
  Classifiche c{rivali_, {}};
  for (const auto& [k, t] : primati_.tutti()) if (k.find('%') == std::string::npos) c.miei[k] = t;
  schermo_classifiche_->apri(std::move(c), pista_, "");
  vai(Dove::classifiche);
}

Stagione Gioco::iscrizione(const Campionato& c, const std::string& a) {
  std::random_device d;
  Stagione s;
  s.c = c; s.auto_ = a; s.quando = Registro::adesso(); s.seme = d(); s.ripartenze = c.ripartenze;
  s.di_mod = !c.origine.empty();
  for (const auto& p : piloti_) if (s.piloti.size() < 11) { s.piloti.push_back(p.id); s.di_mod |= chiave_pilota(p).find('~') != std::string::npos; }
  for (size_t t = 0; t < s.c.tappe.size(); ++t) {
    auto& q = s.c.tappe[t];
    const int i = archivio_->trova(q.pista);
    if (i >= 0 && q.sorpresa) q.meteo = sorteggia(anteprima(static_cast<size_t>(i)).scenario);      // deciso adesso, svelato il giorno della gara
    for (const auto& x : garage_) if (x.id == s.mia_auto(t)) s.di_mod |= chiave_auto(x).find('~') != std::string::npos;
  }
  return s;
}

void Gioco::prepara_griglia(const Stagione& s) {
  const std::string di = s.c.chiave + " " + s.quando + " " + std::to_string(s.tappa()) + " " + std::to_string(static_cast<int>(severita_));
  if (griglia_ && griglia_di_ == di) return;       // si è ricominciato: chi corre in disparte ha già corso
  griglia_.reset();
  const Tappa& q = s.prossima();
  std::vector<Griglia::Chi> chi;
  for (const auto& p : s.piloti) {
    const std::string a = s.sua_auto(s.tappa(), p);
    const auto st = std::find_if(piloti_.begin(), piloti_.end(), [&](const Stile& x) { return x.id == p; });
    const auto sc = std::find_if(garage_.begin(), garage_.end(), [&](const Scheda& x) { return x.id == a; });
    if (st != piloti_.end() && sc != garage_.end()) chi.push_back({*st, *sc, s.seme_di(s.tappa(), p)});
  }
  const int i = archivio_->trova(q.pista);
  if (i < 0) chi.clear();                          // la pista non c'è più: nessuno corre
  Regole r;
  r.meteo = q.meteo; r.severita = severita_;
  griglia_ = std::make_unique<Griglia>(i < 0 ? std::vector<std::uint8_t>{} : Archivio::apri(piste_[static_cast<size_t>(i)].file).trk(), std::move(chi), r);
  griglia_di_ = di;
}

void Gioco::corri_tappa(bool prova) {
  const std::string k = schermo_campionato_->chiave();
  Stagione* s = campionati_.stagione(k);
  if (!s || s->finita()) return;
  const Tappa& q = s->prossima();
  const int i = archivio_->trova(q.pista);
  if (i < 0) { schermo_campionato_->di("manca la pista " + q.pista); return; }
  pista_ = static_cast<size_t>(i);
  const auto& v = piste_[pista_];
  Avvio a{Archivio::apri(v.file).trk(), v.titolo, v.chiave, s->mia_auto(s->tappa()), "", "", false, false, false, {}, !v.mia && v.mod.empty(), q.meteo, q.sorpresa, prova ? "" : k, prova ? k : "", !s->c.assetto, nullptr};
  if (!prova) {
    a.pilota = schermo_campionato_->accanto();
    if (std::none_of(piloti_.begin(), piloti_.end(), [&](const Stile& p) { return p.id == a.pilota; })) a.pilota.clear();
    if (!a.pilota.empty()) a.sua = s->sua_auto(s->tappa(), a.pilota);
    s->parte(); campionati_.salva(k);              // da adesso è partito: chiudere il gioco non cancella la partenza
    prepara_griglia(*s);
  }
  lancia(a);
}

void Gioco::ritirati() {
  const std::string k = corsa_ ? corsa_->camp : schermo_campionato_->chiave();
  const Stagione* s = campionati_.stagione(k);
  if (!s || s->finita()) return;
  prepara_griglia(*s);
  scrivi_corsa();
  if (corsa_) { sicuro(); corsa_.reset(); }
  apri_campionato(k);
  ritiro_ = true;
  schermo_campionato_->attesa(k);
}

bool Gioco::lui_finito() const {
  const Duello* d = corsa_->duello.get();
  return !d || d->lui.fase == Fase::arrivo || d->lui.rimesse >= 15 || d->lui.tempo > std::max(1200.0, corsa_->via.lunghezza / 12);
}

void Gioco::chi_e_avanti() {
  Regia& r = *corsa_->regia;
  const Gara& g = *corsa_->gara;
  if (!griglia_ || !griglia_->pronta()) return;
  const int n = static_cast<int>(g.percorsi / Solitaria::OGNI);
  const bool fine = g.fase == Fase::arrivo;
  if (n < 1 || (n <= corsa_->segno && !fine) || (fine && corsa_->segno < 0)) return;
  corsa_->segno = fine && lui_finito() ? -1 : n;
  const double qui = fine ? g.tempo_finale : g.tempo;
  const Duello* d = corsa_->duello.get();
  double davanti = -1e9, dietro = 1e9;             // s di chi precede e di chi segue, rispetto a chi gioca
  std::string chi_d, chi_s;
  int posto = 1, su = 1;
  for (size_t i = 0; i < griglia_->chi().size(); ++i) {
    const auto& c = griglia_->chi()[i];
    ++su;
    double q;                                      // negativo: è passato prima
    if (d && c.stile.id == d->stile().id) {
      if (fine) q = d->lui.fase == Fase::arrivo ? d->lui.tempo_finale - qui : 1e6; else { if (!d->distacco_noto()) continue; q = d->distacco(); }
    } else {
      const auto& e = griglia_->esito(i);
      const double t = fine ? (e.arrivata ? e.tempo : -1) : e.a(n * Solitaria::OGNI);
      q = t < 0 ? 1e6 : t - qui;
    }
    if (q < 0) { ++posto; if (q > davanti) { davanti = q; chi_d = c.stile.nome; } }
    else if (q < dietro) { dietro = q; chi_s = c.stile.nome; }
  }
  r.posto = std::to_string(posto) + "º su " + std::to_string(su);
  r.posto_bene = posto == 1;
  r.posto_da = posto > 1 ? "a " + virgola(-davanti, 1) + " s da " + chi_d : dietro < 1e5 ? virgola(dietro, 1) + " s su " + chi_s : "";
}

// I risultati di una tappa: chi gioca, chi gli era accanto con la corsa fatta insieme, e gli altri con la loro.
bool Gioco::chiudi_tappa() {
  const std::string k = corsa_ ? corsa_->camp : schermo_campionato_ ? schermo_campionato_->chiave() : "";
  Stagione* s = campionati_.stagione(k);
  if (!s || s->finita() || !griglia_ || !griglia_->pronta()) return false;
  if (!ritiro_ && (!corsa_ || corsa_->gara->fase != Fase::arrivo || !lui_finito())) return false;
  const size_t t = s->tappa();
  std::vector<Risultato> v;
  const Gara* g = ritiro_ ? nullptr : corsa_->gara;
  v.push_back({"", s->mia_auto(t), g ? g->tempo_finale : 0, g ? g->rimesse : 0, 0, 0});
  const Duello* d = g ? corsa_->duello.get() : nullptr;
  for (const auto& p : s->piloti) {
    Risultato r{p, s->sua_auto(t, p), 0, 0, 0, 0};
    if (d && d->stile().id == p) { if (d->lui.fase == Fase::arrivo) r.tempo = d->lui.tempo_finale; r.rimesse = d->lui.rimesse; }
    else for (size_t i = 0; i < griglia_->chi().size(); ++i) if (griglia_->chi()[i].stile.id == p) { const auto& e = griglia_->esito(i); if (e.arrivata) r.tempo = e.tempo; r.rimesse = e.rimesse; }
    v.push_back(r);
  }
  ritiro_ = false;
  s->chiudi(std::move(v));
  griglia_.reset(); griglia_di_.clear();
  campionati_.salva(k);
  // i conti: solo se è il gioco com'è, senza mod
  const Risultato* io = nullptr;
  for (const auto& r : s->fatte.back()) if (r.pilota.empty()) io = &r;
  if (!s->di_mod && io) {
    const auto c = [&](const std::string& q, double n = 1) { if (n > 0) registro_.conta(q, n); };
    c("camp/gare"); c("camp/punti", io->punti);
    if (io->tempo <= 0) c("camp/ritiri");
    else { c("camp/vinte", io->posto == 1); c("camp/podi", io->posto <= 3); c("camp/pulite", io->pulita()); if (io->posto == 1) registro_.segna("camp/vinta/pista:" + s->c.tappe[t].pista); }
    if (io->posto == 1 && io->tempo > 0 && !s->c.tappe[t].meteo.asciutto()) c("camp/vinte_bagnato");
    if (s->classifica()[0].pilota.empty()) c("camp/in_testa");
  }
  if (s->finita()) {
    const Posto f = s->io();
    if (!s->di_mod) {
      registro_.conta("camp/finiti");
      if (f.posto <= 3) registro_.conta("camp/podi_finali");
      if (f.posto == 1 && s->c.mio) registro_.conta("titoli_miei");
      if (f.posto == 1 && !s->c.mio) {
        registro_.conta("titoli"); registro_.conta("titoli/campionato:" + k); registro_.conta("titoli/auto:" + s->auto_);
        if (f.vittorie == static_cast<int>(s->c.tappe.size())) registro_.conta("titoli/tutte_vinte");
        if (f.vittorie == 0) registro_.conta("titoli/senza_vittorie");
        if (f.rimesse == 0) registro_.conta("titoli/puliti");
        if (s->c.ripartenze > 0 && s->ripartenze == s->c.ripartenze) registro_.conta("titoli/senza_ripartenze");
        const auto cl = s->classifica();
        if (cl.size() > 1 && cl[0].punti - cl[1].punti <= 1) registro_.conta("titoli/di_un_soffio");
        for (const auto& p : s->classifica(s->c.tappe.size() / 2)) if (p.pilota.empty() && p.posto >= 4) registro_.conta("titoli/rimonta");
      }
    }
    schermo_campionato_ ? schermo_campionato_->apri_stagione(k, true) : void();      // la premiazione si vede anche dopo che è nell'albo
    campionati_.archivia(k);
  }
  registro_.controlla();
  return true;
}

void Gioco::finisci_tappa() {
  if (!corsa_ || corsa_->camp.empty() || corsa_->gara->fase != Fase::arrivo || !griglia_) return;
  griglia_->aspetta();
  while (!lui_finito()) { const Comandi u{0, 0.35, 0, false, 0}; corsa_->ripresa->passo(u); }
  segna_sfida();
  chiudi_tappa();
}

void Gioco::passo_campionato(const Tasti& t, double dt) {
  const std::string k = schermo_campionato_->chiave();
  if (ritiro_ || (corsa_ && !corsa_->camp.empty())) {      // si aspettano gli altri
    if (corsa_ && corsa_->duello && !lui_finito()) {
      const Campo campo{corsa_->sola.get(), corsa_->duello.get()};
      const auto da = std::chrono::steady_clock::now();
      while (!lui_finito() && std::chrono::steady_clock::now() - da < std::chrono::milliseconds(12))
        for (int i = 0; i < 48 && !lui_finito(); ++i) { const Comandi u{0, 0.35, 0, false, 0}; corsa_->ripresa->passo(u); corsa_->cronista.passo(campo, u); }
    }
    if (corsa_) segna_sfida();
    if (chiudi_tappa()) {
      const bool finita = !campionati_.stagione(k);
      if (corsa_) { sicuro(); scrivi_corsa(); conserva(); corsa_.reset(); }
      if (!finita) schermo_campionato_->apri_stagione(k, true);
      luce_ = 0;
    }
  }
  const auto e = schermo_campionato_->passo(t, dt);
  using E = SchermoCampionato::Esito;
  if (e == E::esci) { vai(Dove::titolo); voce_ = 2; }
  else if (e == E::corri) corri_tappa(false);
  else if (e == E::prova) corri_tappa(true);
  else if (e == E::ritiro) ritirati();
  else if (e == E::assetto) if (const Stagione* s = campionati_.stagione(k); s && !s->finita()) {
    for (size_t i = 0; i < garage_.size(); ++i) if (garage_[i].id == s->mia_auto(s->tappa())) scelta_ = i;
    apri_assetto();
  }
}

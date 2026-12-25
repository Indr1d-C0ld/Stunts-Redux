// La scelta dell'ora e del tempo: si guarda dalla finestra com'è là fuori, con la propria auto già sulla strada.
#include <cmath>
#include <random>

#include "cornici.hpp"
#include "gioco.hpp"
#include "vetrina.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;

struct Gioco::Finestra {
  Pista pista;
  Percorso via;
  Meteo meteo;
  int scenario = 0;
  std::string colore;
  std::unique_ptr<Scena> scena;
  Finestra(int sc, const Meteo& m, const std::string& col) : meteo(m), scenario(sc), colore(col) {
    std::vector<std::uint8_t> trk(1802, 0);        // un rettilineo che va da un bordo all'altro
    for (size_t z = 0; z < 30; ++z) trk[z * 30 + 15] = 0x04;
    trk[900] = static_cast<std::uint8_t>(sc);
    pista = Pista::costruisci(trk, "finestra");
    scena = std::make_unique<Scena>(pista, via, Tavolozza::crea(sc, col, m));
  }
  bool uguale(int sc, const Meteo& m, const std::string& col) const { return scenario == sc && meteo == m && colore == col; }
};

namespace {
constexpr const char* DICE[] = {
    "Strada asciutta, si vede lontano.",
    "Il sole non c'è, la strada è asciutta. I tempi sono gli stessi del sereno.",
    "Oltre i cento metri non si vede. La strada è asciutta: i primati sono quelli di sempre, ed è lì che si imparano le note a memoria.",
    "Un velo d'acqua: basta a lucidare l'asfalto, non a fare le pozze profonde.",
    "Asfalto lucido e pozze dove il fondo è basso, sempre negli stessi punti. Chi passa in una pozza forte sente la ruota tirare.",
    "Acqua alta, raffiche di traverso e lampi. Sopra una certa velocità le gomme larghe galleggiano: conviene alzare il piede prima.",
    "Il temporale è appena passato. La strada si asciuga giro dopo giro, e chi aspetta troppo a spingere perde tempo.",
    "Si parte sull'asciutto. Dopo una ventina di secondi arriva l'acqua, e in meno di un minuto è dappertutto.",
    "La neve copre tutto ciò che non è ripido. Con le chiodate cambia la vita; con le stradali ci vuole il guanto di velluto.",
    "Lingue di sabbia sull'asfalto e un vento che sposta l'auto. Non si vede oltre i centocinquanta metri."};
bool gocciola(const Gara& g) { return g.auto_.clima.pioggia >= 0.3 || g.auto_.clima.neve > 0; }
constexpr const char* ORE_DICE[] = {"com'è di solito in questo posto", "il sole appena sorto, radente", "sole alto e ombre corte", "luce d'oro e ombre lunghe", "si vede dove arrivano i fari, e un faro rotto si paga"};
}  // namespace

Meteo Gioco::cielo_qui() const {
  const Anteprima& a = anteprime_[pista_];
  Meteo m = cielo_;
  if (a.pronta && !m.possibile(a.scenario)) m.che = Meteo::Che::sereno;
  return m;
}
Meteo Gioco::sorteggia(int scenario) const {
  std::random_device d;
  Meteo m;
  m.ora = static_cast<Meteo::Ora>(d() % Meteo::ORE);
  if (d() % 3) do m.che = static_cast<Meteo::Che>(d() % Meteo::QUANTI); while (!m.possibile(scenario));      // una volta su tre almeno c'è il sole
  return m;
}
std::string Gioco::detto_cielo() const {
  const Meteo m = cielo_qui();
  static constexpr const char* ORA[] = {"", "all'alba", "a mezzogiorno", "al tramonto", "di notte"};
  const std::string o = ORA[static_cast<size_t>(m.ora)], c = nome(m.che);
  return o.empty() ? c : c + ", " + o;
}

void Gioco::intorno(Suoni& s) {
  const Gara* g = seguita();
  if (!g) return;
  const Ascolto a = corsa_->regia->vita().ascolta(corsa_->regia->orecchio());
  const auto n = [&](Natura q) { return a.natura[static_cast<size_t>(q)]; };
  s.folla = a.folla; s.applauso = a.applauso; s.spavento = a.spavento; s.trombe = a.trombe; s.campane = a.campane; s.elica = a.elica;
  s.uccelli = n(Natura::uccelli); s.cicale = n(Natura::cicale); s.grilli = n(Natura::grilli); s.mare = n(Natura::mare); s.citta = n(Natura::citta); s.aria = n(Natura::vento);
  if (g->meteo().asciutto()) return;
  const double ora = g->cielo();
  if (corsa_->regia->al_riparo()) s.pioggia *= 0.12f;
  if (gocciola(*g) && dentro()) { const double q = corsa_->regia->spazzola(); s.tergi = static_cast<float>(std::fabs(std::sin(q * 2 * PI))); }
  if (g->meteo().che == Meteo::Che::temporale && ora > tuono_da_ && ora < tuono_da_ + 1)      // tornando indietro in un replay si ricomincia a guardare da lì
    for (int k = std::max(0, static_cast<int>(tuono_da_ / 9) - 3); k <= static_cast<int>(ora / 9); ++k) {
      const Fulmine f = fulmine(k);
      if (const double q = f.quando + f.lontano / 340; q > tuono_da_ && q <= ora) s.tuono = static_cast<float>(std::clamp(1.05 - f.lontano / 3000, 0.2, 1.0));
    }
  tuono_da_ = ora;
}

const Tavolozza* Gioco::tavolozza_cielo() const { return finestra_ ? &finestra_->scena->tavolozza() : nullptr; }
bool Gioco::cielo_pronto() const { return finestra_ && !finestra_arriva_.valid() && finestra_->uguale(anteprime_[pista_].scenario, cielo_qui(), garage_[scelta_].colore); }

void Gioco::apri_cielo() {
  torna_cielo_ = dove_; cielo_era_ = cielo_; sorpresa_era_ = sorpresa_;
  anteprima(pista_);
  cielo_ = cielo_qui();
  vai(Dove::cielo);
}

void Gioco::passo_cielo(const Tasti& t) {
  const int sc = anteprima(pista_).scenario;
  std::vector<int> voci{-1};                       // a sorpresa, poi quelli che qui possono capitare
  for (int i = 0; i < Meteo::QUANTI; ++i) if (Meteo{static_cast<Meteo::Che>(i), {}}.possibile(sc)) voci.push_back(i);
  const int n = static_cast<int>(voci.size());
  int q = 0;
  for (int i = 1; i < n; ++i) if (!sorpresa_ && voci[static_cast<size_t>(i)] == static_cast<int>(cielo_.che)) q = i;
  if (t.su || t.giu) {
    q = (q + (t.giu ? 1 : n - 1)) % n;
    sorpresa_ = q == 0;
    if (!sorpresa_) cielo_.che = static_cast<Meteo::Che>(voci[static_cast<size_t>(q)]);
  }
  if (!sorpresa_ && (t.sinistra || t.destra)) cielo_.ora = static_cast<Meteo::Ora>((static_cast<int>(cielo_.ora) + (t.destra ? 1 : Meteo::ORE - 1)) % Meteo::ORE);
  // la finestra si costruisce da parte: intanto si guarda quella di prima
  if (finestra_arriva_.valid() && finestra_arriva_.wait_for(std::chrono::seconds(0)) == std::future_status::ready) try { finestra_ = finestra_arriva_.get(); } catch (const std::exception&) {}
  const Meteo m = cielo_qui();
  if (!finestra_arriva_.valid() && (!finestra_ || !finestra_->uguale(sc, m, garage_[scelta_].colore)))
    finestra_arriva_ = std::async(std::launch::async, [sc, m, col = garage_[scelta_].colore] { return std::make_shared<Finestra>(sc, m, col); });
  if (!t.conferma && !t.indietro) return;
  if (t.indietro) { cielo_ = cielo_era_; sorpresa_ = sorpresa_era_; }
  scrivi_opzioni();
  const Dove dove = torna_cielo_;
  if (dove == Dove::pausa) {
    if (!t.indietro && (sorpresa_ || !(ultimo_.meteo == m))) { ultimo_.meteo = sorpresa_ ? sorteggia(sc) : m; ultimo_.sorpresa = sorpresa_; lancia(ultimo_); return; }      // non si cambia il cielo a metà corsa: si riparte
    const int era = voce_;
    dove_ = Dove::pausa; luce_ = 1; voce_ = era;
    return;
  }
  const size_t r = rivale_;
  vai(dove);
  rivale_ = r;
}

void Gioco::disegna_cielo(Tela& t) {
  const Scheda& serie = mia_;
  const Meteo m = cielo_qui();
  if (finestra_) {
    Finestra& f = *finestra_;
    vetrina_->scegli(serie, strati_);
    const Carrozzeria& a = *vetrina_->auto_.at(vetrina_->quale);
    const Vec3 dove{15.5 * CELLA + 2.2, 0, 14 * CELLA};
    std::vector<Istanza> is;
    const bool accesi = f.scena->tavolozza().buio > 0.2f;
    a.ferma(dove, Quat{}, is, 0, accesi);
    Camera c;
    const double g = 0.62 + std::sin(tempo_ * 0.12) * 0.30, lontano = 5.9 + serie.dim.lunghezza * 1.0;
    c.campo = 58;
    c.pos = dove + Vec3{-std::sin(g) * lontano, 1.45, std::cos(g) * lontano};
    c.q = Quat::guarda(dove + Vec3{0, 0.55, 0} - c.pos, {0, 1, 0}) * Quat::asse({0, 1, 0}, 0.04);      // appena a sinistra: a destra c'è il riquadro
    Atmosfera& at = f.scena->aria;
    const double ora = f.meteo.che == Meteo::Che::scroscio ? std::fmod(tempo_ * 6, 110.0) : f.meteo.che == Meteo::Che::asciuga ? std::fmod(tempo_ * 8, 160.0) : tempo_;
    at.clima = f.meteo.clima(ora);
    at.lampo = static_cast<float>(lampo(f.meteo, tempo_));
    at.fari.clear(); at.aloni.clear();
    if (accesi) for (const double l : {-1.0, 1.0}) {
      const Vec3 p = dove + Vec3{l * serie.dim.larghezza * 0.37, serie.luci.quota, serie.dim.lunghezza * 0.46};
      const float forza = std::min(1.0f, (f.scena->tavolozza().buio - 0.15f) / 0.45f);
      at.fari.push_back({p, normale(Vec3{0, -0.018, 1}), {1, 0, 0}, forza * 0.95f, static_cast<float>(serie.luci.portata), static_cast<float>(serie.luci.apertura), 0.10f});
      at.aloni.push_back({p, 0.42, forza * 0.6f, ARANCIO});
    }
    f.scena->disegna(t, c, tempo_, is, {a.ombra_ferma(dove, Quat{})});
  } else t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.6, 0.8);
  // il tempo, a sinistra
  const int sc = anteprime_[pista_].scenario;
  std::vector<int> voci{-1};
  for (int i = 0; i < Meteo::QUANTI; ++i) if (Meteo{static_cast<Meteo::Che>(i), {}}.possibile(sc)) voci.push_back(i);
  lastra(t, 24, 18, f_.titolo.misura("ORA E TEMPO") + 32, 40);
  f_.titolo.disegna(t, 38, 25, "ORA E TEMPO", ORO, Allinea::sinistra, NERO);
  lastra(t, 24, 66, 212, static_cast<int>(voci.size()) * 26 + 12);
  for (size_t i = 0; i < voci.size(); ++i) {
    const bool q = sorpresa_ ? i == 0 : voci[i] == static_cast<int>(cielo_.che);
    const int y = 72 + static_cast<int>(i) * 26;
    if (q) t.rettangolo(30, y, 200, 24, tinta(ARANCIO, 5));
    f_.medio.disegna(t, 42, y + 6, voci[i] < 0 ? "a sorpresa" : nome(static_cast<Meteo::Che>(voci[i])), q ? BIANCO : CHIARO, Allinea::sinistra, NERO);
  }
  // che cosa vuol dire per quest'auto, a destra
  const int x = 648, y0 = 66;
  lastra(t, x, y0, 288, sorpresa_ ? 96 : 236);
  f_.medio.disegna(t, x + 16, y0 + 12, sorpresa_ ? "A SORPRESA" : m.asciutto() ? "STRADA ASCIUTTA" : "LA STRADA", ORO, Allinea::sinistra, NERO);
  if (sorpresa_) a_capo(t, f_.piccolo, x + 16, y0 + 34, "L'ora e il tempo si scoprono alla partenza, fra quelli possibili in questo posto. Ricominciando restano gli stessi.", 256, CHIARO, 13);
  else {
    int y = a_capo(t, f_.piccolo, x + 16, y0 + 34, DICE[static_cast<size_t>(m.che)], 256, CHIARO, 13) + 8;
    const auto riga = [&](const char* n, const std::string& v, std::uint8_t c = BIANCO) { f_.medio.disegna(t, x + 16, y, n, SPENTO); f_.medio.disegna(t, x + 272, y, v, c, Allinea::destra); y += 20; };
    const Clima c = m.peggio();
    const Scheda s = monta(serie, m);
    riga("aria", virgola(c.aria, 0) + " °C");
    const Fondo f = fondo_in(Mat::asfalto, 1, c);
    double presa = f == Fondo::neve ? (0.34 + s.gom.ghiaccio) * SPAZZATA : presa_bagnata(Fondo::asfalto, s, c.film, 25, s.gom.bar[1]) * (c.sabbia > 0 ? SABBIA_PRESA : 1);
    presa *= s.gom.mu / serie.gom.mu;
    riga("aderenza a 90 km/h", virgola(presa * 100, 0) + "%", presa > 0.85 ? tinta(VERDE, 12) : presa > 0.6 ? ORO : tinta(ROSSO, 12));
    if (c.film > 0) {
      riga("acqua sulla strada", virgola(c.film, 1) + " mm");
      int nuota = 0;                               // in una pozza qualunque, non nella peggiore
      for (int v = 40; v <= 400 && !nuota; v += 2) { double g = 0; presa_bagnata(Fondo::asfalto, s, c.film + 2.0 * std::min(1.0, c.film / 0.6), v / 3.6, s.gom.bar[1], &g); if (g > 0.2) nuota = v; }
      riga("in una pozza galleggia a", nuota ? std::to_string(nuota) + " km/h" : "mai", nuota && nuota < 130 ? tinta(ROSSO, 12) : BIANCO);
    }
    if (s.reg.montate.size() > serie.reg.montate.size()) {
      const auto& [id, k] = s.reg.montate.back();
      for (const auto& q : s.officina.scelte) if (q.id == id && static_cast<size_t>(k) < q.posizioni.size()) { f_.piccolo.disegna(t, x + 16, y + 2, "i meccanici montano: " + q.posizioni[static_cast<size_t>(k)], tinta(VERDE, 12)); y += 16; }
    }
    if (!m.asciutto()) f_.piccolo.disegna(t, x + 16, y + 2, "primati e fantasma sono a parte", tinta(VETRO, 13));
  }
  // l'ora, in basso
  if (!sorpresa_) {
    lastra(t, 180, 440, 600, 62);
    static constexpr const char* N[] = {"LA SOLITA", "ALBA", "GIORNO", "TRAMONTO", "NOTTE"};
    for (int i = 0; i < Meteo::ORE; ++i) {
      const bool q = i == static_cast<int>(cielo_.ora);
      if (q) t.rettangolo(188 + i * 117, 446, 115, 24, tinta(ARANCIO, 5));
      f_.medio.disegna(t, 245 + i * 117, 452, N[i], q ? BIANCO : CHIARO, Allinea::centro, NERO);
    }
    f_.piccolo.disegna(t, LARGO / 2, 480, ORE_DICE[static_cast<size_t>(cielo_.ora)], SPENTO, Allinea::centro);
  }
  if (!sorpresa_ && !cielo_pronto()) f_.piccolo.disegna(t, LARGO / 2, 426, "si guarda dalla finestra...", CHIARO, Allinea::centro, NERO);
  lastra(t, 180, 508, 600, 22);
  f_.piccolo.disegna(t, LARGO / 2, 514, "su e giù: tempo     sinistra e destra: ora     " + sc_.conferma + ": va bene     " + sc_.indietro + ": lascia com'era", CHIARO, Allinea::centro);
}

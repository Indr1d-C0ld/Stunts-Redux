// Ciò che la regia sa fare quando si rivede una corsa, e il fantasma che corre accanto.
#include <algorithm>
#include <cmath>

#include "grafica/regia.hpp"

namespace grafica {

using namespace nucleo;

Vista Regia::inquadratura() const {
  const Vista v = vista == Vista::regista ? scelta_ : vista;
  return v == Vista::abitacolo && lui_in_quadro() ? Vista::cofano : v;                       // di lui non si conosce il cruscotto
}

void Regia::salta(bool tutto) {
  mie_ = {}; sue_ = {}; segni_.clear(); segno_ = 0; gocce_.clear();
  pronta_ = false; fumo_.clear(); relitti_.clear(); annunci_.clear();
  dal_volo_ = 9; dal_guaio_ = 0; testa_ = {};
  const auto rimetti = [&](const Danni& d, Carrozzeria& c, Occhio& o) {
    if (tutto || o.vista != d.versione()) c.rifai(d);
    o = {d.versione(), d.dette(), 1};
  };
  rimetti(gara_->auto_.danni, *carrozzeria_, mio_);
  if (altra_) rimetti(duello_->lui.auto_.danni, *altra_, suo_);
  memoria_.clear();
  vita_->salta();
  if (tutto) resta_ = 0;
}

bool Regia::postazione_buona(size_t i, double lontano) const {
  const Vec3 d = chi().auto_.pos + Vec3{0, 0.8, 0} - postazioni_[i];
  const double n = norma(d);
  Colpo k;
  return n < lontano && n > 3 && !pista_->maglia.raggio(postazioni_[i], d / n, n - 1.5, k);
}

// Il regista: la tribuna quando l'auto le passa davanti, e fra una e l'altra uno stacco più vicino. Cambia presto, ma mai a metà di un salto.
void Regia::dirige(double dt) {
  const Gara& g = chi();
  const Veicolo& v = g.auto_;
  resta_ -= dt;
  const bool in_aria = v.appoggi() == 0 && norma(v.vel) > 8;
  if (scelta_ == Vista::orbita) orbita.giro += dt * 0.32;
  const bool finita = scelta_ == Vista::tribuna ? !postazione_buona(postazione_, 105) : resta_ <= 0 && !in_aria;
  if (!finita && resta_ > -6) return;
  ++stacchi_;
  const Vista prima = scelta_;
  const auto caso = [&](std::uint32_t k) { return a_caso(static_cast<int>(stacchi_ & 0xffff), static_cast<int>(k), 53); };
  const bool acrobazia = !g.via().via.empty() && [&] { const Tipo q = g.via().via[g.indice].tipo; return q == Tipo::giro_della_morte || q == Tipo::avvitamento || q == Tipo::tubo || q == Tipo::imbocco_tubo; }();
  if (prima != Vista::tribuna && postazione_buona(postazione_, 70)) { scelta_ = Vista::tribuna; resta_ = 7; return; }
  if (acrobazia) { scelta_ = Vista::inseguimento; resta_ = 3; pronta_ = false; return; }
  static constexpr Vista GIRO[] = {Vista::inseguimento, Vista::ruota, Vista::elicottero, Vista::orbita, Vista::cofano, Vista::abitacolo};
  const float quante = basso > 0 ? 4.99f : 5.99f;  // dentro l'auto no, se il volante è coperto dai comandi del replay
  do { scelta_ = GIRO[static_cast<size_t>(caso(1) * quante)]; ++stacchi_; } while (scelta_ == prima);
  resta_ = 2.8 + 2.2 * caso(2);
  if (scelta_ == Vista::ruota) ruota = static_cast<int>(caso(3) * 3.99f);
  if (scelta_ == Vista::orbita) { const Vec3 a = v.avanti(); orbita = {std::atan2(a.x, a.z) + (caso(4) < 0.5f ? -1 : 1) * (0.5 + caso(5)), 0.10 + 0.25 * caso(6), 5.2 + 2.5 * caso(7)}; }
  pronta_ = false;
}

void Regia::metti_fantasma(std::shared_ptr<const Fantasma> f, const Scheda& s, const Cartella& c, const std::string& chi_) {
  fant_ = std::move(f);
  fant_chi_ = chi_; fant_noto_ = false; fant_distacco_ = fant_mostra_ = fant_da_ = 0;
  if (!fant_) return;
  if (!fant_c_ || fant_forma_ != s.id) {
    fant_c_ = std::make_unique<Carrozzeria>(s, c.file("forme/" + s.corpo + ".txt"), Livrea{VETRO, 11.0f}, false, Corredo::di(c, s.corpo));
    fant_forma_ = s.id;
  }
  fant_v_ = std::make_unique<Veicolo>(s);
  fant_->dove(gara_->orologio()).su(*fant_v_);
}

void Regia::insegue_fantasma(double dt) {
  if (!fant_) return;
  const Attimo a = fant_->dove(gara_->orologio());
  a.su(*fant_v_);
  fant_freno_ = a.freno > 0.05 || a.fase == Fase::arrivo;
  if (gara_->fase == Fase::semaforo) { fant_noto_ = false; return; }
  if (gara_->fase != Fase::arrivo) {
    const double m = gara_->metri(), t = m > 20 ? fant_->tempo_a(m) : -1;
    if (t >= 0) { fant_distacco_ = t - gara_->tempo; fant_noto_ = true; }
  } else if (fant_noto_) if (const auto& p = fant_->finale(); p > 0) fant_distacco_ = p - gara_->tempo_finale;
  fant_da_ += dt;                                  // le cifre si leggono solo se non corrono: cinque volte al secondo
  if (fant_da_ > 0.2 || gara_->fase == Fase::arrivo) { fant_da_ = 0; fant_mostra_ = fant_distacco_; }
}

void Regia::pannello_fantasma(Tela& t) const {
  const std::uint8_t bianco = tinta(GRIGIO, 15), nero = tinta(GRIGIO, 0);
  for (int j = 70; j < 116; ++j) for (int i = 12; i < 188; ++i) { auto& c = t.riga(j)[i]; if ((j == 70 || j == 115) && (i == 12 || i == 187)) continue; c = j == 70 ? tinta(GRIGIO, 6) : tono(GRIGIO, 0.9f + static_cast<float>(c & 15) * 0.13f, i, j); }
  for (int j = 73; j < 113; ++j) for (int i = 14; i < 19; ++i) if (((i + j) & 1) == 0) t.pixel(i, j, tinta(VETRO, 13));
  f_->medio.disegna(t, 24, 76, "fantasma", bianco, Allinea::sinistra, nero);
  f_->piccolo.disegna(t, 180, 78, fant_chi_, tinta(VETRO, 13), Allinea::destra);
  if (fant_noto_) {
    f_->grande.disegna(t, 24, 93, distacco_testo(fant_mostra_, 2), tinta(fant_mostra_ > -0.005 ? VERDE : ROSSO, 12), Allinea::sinistra, nero);
    f_->piccolo.disegna(t, 180, 97, fant_mostra_ > -0.005 ? "avanti" : "indietro", tinta(GRIGIO, 10), Allinea::destra);
  } else f_->piccolo.disegna(t, 24, 97, tempo_testo(fant_->finale()), tinta(GRIGIO, 11));
}

}  // namespace grafica

// Le impostazioni dentro al gioco: chi conosce i valori veri, che cosa succede quando cambiano, e la regola della velocità.
#include <algorithm>

#include "gioco.hpp"
#include "gioco_impostazioni.hpp"
#include "grafica/testi.hpp"

using namespace nucleo;
using namespace grafica;
using impostazioni::V;

namespace {
// le mod che portano solo parole: ognuna è una lingua fra cui scegliere
std::vector<size_t> lingue(const Catalogo& c) { std::vector<size_t> v; for (size_t i = 0; i < c.mod().size(); ++i) if (const Mod& m = c.mod()[i]; m.errori.empty() && !m.sospesa && m.quante("testi") && m.quante("testi") + m.quante("guida") == m.cose.size()) v.push_back(i); return v; }
}  // namespace

int Gioco::valore(V v) const {
  switch (v) {
    case V::danni: return static_cast<int>(severita_);
    case V::vita: return vita_;
    case V::fantasma: return static_cast<int>(contro_ == Contro::scelto ? Contro::mio : contro_);
    case V::lingua: { int q = 0, n = 0; for (const size_t i : lingue(*catalogo_)) { ++n; if (catalogo_->mod()[i].attiva) q = n; } return q; }
    default: return scelte_.di(v);
  }
}

std::vector<std::string> Gioco::scelte_di(V v) const {
  std::vector<std::string> s;
  if (v == V::monitor) { s = {"dove si trova"}; if (servizi_.schermi) { int n = 0; for (const auto& q : servizi_.schermi()) s.push_back(std::to_string(++n) + ", " + q); } if (s.size() > 9) s.resize(9); }
  if (v == V::lingua) { s = {"italiano"}; for (const size_t i : lingue(*catalogo_)) s.push_back(catalogo_->mod()[i].carta.nome); }
  return s;
}

std::string Gioco::ferma(V v) const {
  if (!corsa_) return "";
  if (v == V::lingua || v == V::mod) return "Si cambia dal menu principale: qui c'è una corsa in pista.";
  if (v == V::danni && !corsa_->camp.empty()) return "Durante una tappa di campionato i danni restano quelli del regolamento.";
  return "";
}

void Gioco::imposta(V v, int n) {
  if (!ferma(v).empty()) return;
  cambiata_v_ = v;
  switch (v) {
    case V::danni: severita_ = static_cast<Severita>(std::clamp(n, 0, 3)); if (corsa_) { corsa_->gara->severita(severita_); if (corsa_->duello) corsa_->duello->lui.severita(severita_); } break;
    case V::vita: vita_ = std::clamp(n, 0, 2); if (corsa_) corsa_->regia->vita().quanto = vita_; break;
    case V::fantasma: contro_ = static_cast<Contro>(std::clamp(n, 0, 2)); break;
    case V::lingua: {                              // una alla volta: si spegne quella di prima e si accende quella nuova
      std::vector<std::string> id;
      for (const size_t i : lingue(*catalogo_)) id.push_back(catalogo_->mod()[i].carta.id);
      for (size_t k = 0; k < id.size(); ++k) if (const int i = catalogo_->trova(id[k]); i >= 0 && catalogo_->mod()[static_cast<size_t>(i)].accesa != (static_cast<int>(k) + 1 == n)) catalogo_->accendi(static_cast<size_t>(i), static_cast<int>(k) + 1 == n);
      if (catalogo_->giro() != giro_mod_) ricarica();
      break;
    }
    default: scelte_.metti(v, n);
  }
  applica();
  scrivi_opzioni();
}

void Gioco::applica() {
  ++giro_scelte_;
  if (cambiata_v_ == V::vista) vista_ = static_cast<Vista>(scelte_.di(V::vista) % VISTE_GARA);
  aiuti_ = {scelte_.si(V::cambio), scelte_.si(V::abs), scelte_.si(V::trazione), scelte_.si(V::sterzo)};
  if (!corsa_) return;
  Regia& r = *corsa_->regia;
  r.informazioni = scelte_.si(V::strumenti); r.note = scelte_.si(V::note); r.specchietto = scelte_.si(V::specchio);
  r.mostra = {scelte_.si(V::cronometro), scelte_.si(V::mappa), scelte_.si(V::tachimetro), scelte_.si(V::spinte), scelte_.si(V::guasti), scelte_.si(V::cielo), scelte_.si(V::distacco), scelte_.si(V::radio), scelte_.si(V::frecce), scelte_.si(V::spettacolo)};
  r.occhi = {static_cast<double>(scelte_.di(V::campo)), scelte_.cento(V::testa), scelte_.cento(V::distanza), scelte_.cento(V::quota)};
  r.nuvole = scelte_.di(V::fumo);
  r.ritmo = static_cast<int>(ritmo() * 100 + 0.5);
  if (dove_ == Dove::replay || corsa_->da_file) return;      // lì vista e aiuti sono quelli della corsa registrata
  if (cambiata_v_ == V::vista && r.vista != vista_) { r.vista = vista_; r.azzera(); }
  if (!demo_) corsa_->gara->auto_.aiuti = aiuti_ora();
}

double Gioco::ritmo() const {
  if (corsa_ && corsa_->da_file) return 1;         // un replay ha la sua velocità, e la decide chi guarda
  const int q = scelte_.di(V::velocita);
  return (corsa_ && !corsa_->camp.empty() ? std::max(100, q) : q) / 100.0;
}

// Basta un momento al rallentatore perché il tempo di questa corsa vada a parte: si dice subito, e il migliore da battere diventa quello.
void Gioco::conta_ritmo() {
  const int q = static_cast<int>(ritmo() * 100 + 0.5);
  const Gara& g = *corsa_->gara;
  if (demo_ || g.fase != Fase::corsa || q >= corsa_->ritmo) return;
  const bool prima = corsa_->ritmo >= 100;
  corsa_->ritmo = q;
  if (prima && corsa_->lezione) avviso("al rallentatore si impara, ma il voto si prende a velocità piena");
  else if (prima && !prova_ && corsa_->vale) { corsa_->regia->migliore = primati_.di(chiave_tempo(), corsa_->chiave_auto); corsa_->regia->spettacolo_migliore = spettacoli_.di(chiave_tempo(), chiave_spettacolo()).punti; avviso("al rallentatore: questo tempo va a parte"); }
}

void Gioco::apri_impostazioni(int pagina) {
  if (!schermo_impostazioni_) {
    SchermoImpostazioni::Mondo m;
    m.leggi = [this](V v) { return valore(v); };
    m.imposta = [this](V v, int n) { imposta(v, n); };
    m.scelte = [this](V v) { return scelte_di(v); };
    m.fermo = [this](V v) { return ferma(v); };
    m.nome_tasto = servizi_.nome_tasto;
    m.tasti = &scelte_.tasti;
    m.tasti_cambiati = [this] { ++giro_scelte_; scrivi_opzioni(); };
    schermo_impostazioni_ = std::make_unique<SchermoImpostazioni>(f_, *banco_, std::move(m));
  }
  schermo_impostazioni_->apri(pagina);
  cambiata_v_ = V::quante;
  torna_scelte_ = dove_ == Dove::pausa ? Dove::pausa : Dove::titolo;
  vai(Dove::impostazioni);
}

#include "gioco_annunci.hpp"
#include "cornici.hpp"

#include <cmath>

using namespace nucleo;
using namespace grafica;
using namespace cornici;

Medaglia medaglia_di(const Obiettivi& ob, const Obiettivo& o, size_t i) {
  Medaglia m;
  if (const Categoria* c = ob.categoria(o.categoria)) {
    if (Medaglia::forma_nota(c->forma)) m.forma = c->forma;
    if (Medaglia::trama_nota(c->trama)) m.trama = c->trama;
    if (const int r = Medaglia::rampa(c->smalto); r >= 0) m.smalto = static_cast<Rampa>(r);
  }
  m.grado = o.metallo(i);
  return m;
}
std::uint8_t tinta_metallo(int g) { return g == 0 ? tinta(ARANCIO, 9) : g == 1 ? tinta(GRIGIO, 13) : g == 2 ? tinta(ARANCIO, 13) : tinta(VETRO, 14); }
const char* nome_metallo(int g) { return g == 0 ? "bronzo" : g == 1 ? "argento" : g == 2 ? "oro" : "platino"; }

namespace {
std::pair<const Obiettivo*, size_t> cerca(const Obiettivi& ob, const std::string& id) {
  const size_t k = id.rfind('#');
  const int i = ob.trova(k == std::string::npos ? id : id.substr(0, k));
  if (i < 0) return {nullptr, 0};
  const Obiettivo& o = ob.tutti()[static_cast<size_t>(i)];
  const size_t g = k == std::string::npos ? 0 : static_cast<size_t>(id.back() - '1');
  return g < o.quanti() ? std::pair{&o, g} : std::pair<const Obiettivo*, size_t>{nullptr, 0};
}
}  // namespace

void Annunci::passo(double dt) {
  if (coda_.empty()) return;
  da_ += dt;
  if (da_ >= dura()) { coda_.pop_front(); da_ = 0; suonato_ = false; }
}
int Annunci::squillo(const Obiettivi& ob) {
  if (coda_.empty() || suonato_) return -1;
  suonato_ = true;
  const auto [o, i] = cerca(ob, coda_.front());
  return o ? o->metallo(i) : -1;
}

void Annunci::disegna(Tela& t, const Obiettivi& ob, Icone& ic, const Caratteri& f, bool in_gara) const {
  if (coda_.empty()) return;
  const auto [o, i] = cerca(ob, coda_.front());
  if (!o) return;                                  // era di una mod appena spenta
  const double fine = dura(), e = std::clamp(std::min(da_ / 0.28, (fine - da_) / 0.28), 0.0, 1.0), q = 1 - (1 - e) * (1 - e);
  const std::string nome = o->nomi[i], cosa = o->descrizione(i);
  const int testo = std::clamp(std::max(f.grande.misura(nome), f.piccolo.misura(cosa)), 190, 330), w = testo + 82, h = 64;
  const int righe = f.piccolo.misura(cosa) > testo ? 2 : 1;
  const int g = o->metallo(i);
  // in corsa sta a sinistra, dove non copre la strada (dall'abitacolo, per pochi secondi, solo gli strumentini di sinistra); nei menu in alto
  const int x = in_gara ? static_cast<int>(12 - (1 - q) * (w + 16)) : (LARGO - w) / 2, y = in_gara ? 374 : static_cast<int>(10 - (1 - q) * (h + 14));
  lastra(t, x, y, w, h);
  t.rettangolo(x, y, 3, h, tinta_metallo(g));
  const auto& d = ic.icona(o->icone[i], medaglia_di(ob, *o, i), 48);
  Icone::disegna(t, x + 10, y + 8, d);
  if (const double l = (da_ - 0.35) / 0.45; l > 0 && l < 1) {      // un lampo che attraversa l'icona
    const int k = static_cast<int>(l * 96);
    for (int v = 0; v < 48; ++v) for (int u = std::max(0, k - v - 6); u < std::min(48, k - v); ++u) if (d.p[static_cast<size_t>(v * 48 + u)] != Icone::VUOTO) { const int a = x + 10 + u, b = y + 8 + v; if (a >= 0 && a < LARGO && b >= 0 && b < ALTO) t.pixel(a, b, tinta(GRIGIO, 15)); }
  }
  f.piccolo.disegna(t, x + 68, y + 8, "OBIETTIVO", SPENTO);
  f.piccolo.disegna(t, x + w - 10, y + 8, coda_.size() > 1 ? "e altri " + std::to_string(coda_.size() - 1) : std::string(nome_metallo(g)), coda_.size() > 1 ? SPENTO : tinta_metallo(g), Allinea::destra);
  f.grande.disegna(t, x + 68, y + (righe == 2 ? 19 : 22), nome, tinta_metallo(g), Allinea::sinistra, NERO);
  a_capo(t, f.piccolo, x + 68, y + (righe == 2 ? 38 : 44), cosa, testo, CHIARO, 11);
}

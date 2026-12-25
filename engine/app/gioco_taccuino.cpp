// Il taccuino: chi si è visto passando, animali e velivoli. Di chi non si è ancora incontrato si vede solo la sagoma.
#include <algorithm>
#include <cmath>
#include <map>

#include "cornici.hpp"
#include "gioco_schermo_registro.hpp"
#include "grafica/vita.hpp"

using namespace nucleo;
using namespace grafica;
using namespace cornici;

namespace {
constexpr int COLONNE = 7, RIGHE = 5, CX = 24, CY = 62, CW = 86, CH = 84, SX = 640, SW = 296;
constexpr const char* TERRE[5] = {"deserto", "tropici", "montagna", "città", "campagna"};
const char* nota(const std::string& k) {
  static const std::map<std::string, const char*> N = {
      {"cavallo", "Corre in branco e scarta di lato appena sente un motore. Chi lo vede bere ha tempo da perdere."},
      {"bufalo", "Corna da un metro e mezzo per parte. Si sposta con calma, e solo se ne ha voglia."},
      {"coyote", "Di giorno dorme all'ombra dei cactus. Di notte gira attorno ai falò, in cerca di panini."},
      {"lepre", "Quaranta all'ora in tre balzi. Sta ferma finché può, poi non la prendi più."},
      {"corridore", "Vola male e corre benissimo. Contro un'auto, sul primo metro, vince lui."},
      {"avvoltoio", "Gira sopra le curve più difficili. Non è cattiveria: ha imparato dove conviene aspettare."},
      {"fenicottero", "Rosa per quello che mangia. Si alza in volo tutto insieme, come un applauso."},
      {"gabbiano", "Ruba patatine ai tifosi da generazioni. Sul bagnato lo trovi in mezzo alla strada."},
      {"ara", "Vive in coppia e litiga ad alta voce. Il rosso delle auto non lo impressiona."},
      {"tartaruga", "Dieci centimetri al secondo, ma non ha mai avuto un incidente."},
      {"iguana", "Prende il sole sulle pietre calde. L'asfalto le piacerebbe, se ci passasse meno gente."},
      {"delfino", "Salta fuori quando gli pare. Guarda verso il mare, dove la strada costeggia l'acqua."},
      {"stambecco", "Sta dove le auto non arrivano, e da lì guarda le auto che non ci arrivano."},
      {"mucca", "La senti prima di vederla: ognuna ha il suo campanaccio, e nessuno è accordato."},
      {"marmotta", "Una fa la guardia in piedi e fischia. Quando ti accorgi di lei, le altre sono già sottoterra."},
      {"cervo", "Esce al limite del bosco, all'alba e di notte. Scappa per primo, quasi da cinquanta metri."},
      {"volpe", "Passa rasente i cespugli e si ferma a guardare. Pare che abbia capito le traiettorie."},
      {"sanbernardo", "Aspetta i dispersi con la botticella al collo. Dopo certe uscite di strada serve."},
      {"aquila", "Due metri di ali, tenute ferme. Usa le stesse correnti dei parapendii, e le usa meglio."},
      {"piccione", "Padrone di ogni piazza. Si scansa all'ultimo, e solo di quanto basta."},
      {"cane", "Abbaia alle ruote e non sa perché. Il suo padrone è fra il pubblico, e fa finta di niente."},
      {"gatto", "Attraversa solo quando ha deciso lui. Di notte ne vedi gli occhi, poi più niente."},
      {"corvo", "Riconosce le facce e forse anche le targhe. Porta via i bulloni lucidi."},
      {"pecora", "Va dove vanno le altre. Le altre, di solito, vanno dalla parte sbagliata."},
      {"maiale", "Più sveglio di quanto dica il nome. Il fango a bordo pista è tutto suo."},
      {"gallina", "Alla domanda del perché attraversi la strada, non ha mai risposto."},
      {"oca", "Fa la guardia alla cascina meglio del cane. Non indietreggia: soffia."},
      {"cicogna", "Torna ogni primavera allo stesso camino. Cammina nei campi come se contasse i passi."},
      {"rondine", "Vola a un palmo da terra quando sta per piovere. Vale più di un bollettino."},
      {"mongolfiera", "Va dove vuole il vento, e chi c'è sopra lo sa. Col brutto tempo resta a terra."},
      {"dirigibile", "Riprende la corsa dall'alto senza fretta. È lungo quanto un treno e pesa quanto un gatto grasso."},
      {"aereo", "Un biplano che traina una scritta. Chi legge troppo a lungo finisce fuori strada."},
      {"elicottero", "È quello della televisione: segue te. Di notte vedi solo la luce rossa che lampeggia."},
      {"parapendio", "Si lancia dalla cima e scende in un'ora. Tu scendi in un minuto, ma vedi meno."},
      {"aquilone", "Il filo arriva a qualcuno del pubblico. Se scappa via, sai a chi restituirlo."}};
  const auto i = N.find(k);
  return i == N.end() ? "" : i->second;
}
struct Ritratti { std::map<size_t, std::vector<Giro>> v; const std::vector<Giro>& di(size_t i) {      // si disegnano la prima volta che servono
  auto& q = v[i];
  if (q.empty()) {
    const Avvistabile& a = avvistabili()[i];
    if (a.volo >= 0) q = velo(static_cast<Volo>(a.volo), static_cast<std::uint32_t>(i * 77 + 3));
    else { auto an = alleva(static_cast<Specie>(a.specie), static_cast<std::uint32_t>(i * 31 + 5)); auto& w = an.atti[static_cast<size_t>(a.chiave == "delfino" || a.chiave == "avvoltoio" || a.chiave == "aquila" || a.chiave == "rondine" ? Fare::vola : Fare::cammina)]; q = w.empty() ? an.atti[0] : w; }
  }
  return q;
} };
Ritratti& ritratti() { static Ritratti r; return r; }
// dentro un riquadro, con i pixel tutti uguali: ingrandita di un numero intero, o rimpicciolita se non ci sta
void ritrai(Tela& t, const Figurina& f, int x, int y, int w, int h, bool noto) {
  int x1 = f.w, x2 = -1, y1 = f.h, y2 = -1;        // il ritaglio ha un margine attorno: qui non serve
  for (int j = 0; j < f.h; ++j) for (int i = 0; i < f.w; ++i) if (f.mip[0][static_cast<size_t>(j * f.w + i)]) { x1 = std::min(x1, i); x2 = std::max(x2, i); y1 = std::min(y1, j); y2 = std::max(y2, j); }
  if (x2 < x1) return;
  const int fw = x2 - x1 + 1, fh = y2 - y1 + 1;
  const double k0 = std::min(static_cast<double>(w) / fw, static_cast<double>(h) / fh), k = k0 >= 1 ? std::floor(k0) : k0;
  const int l = static_cast<int>(fw * k), a = static_cast<int>(fh * k), x0 = x + (w - l) / 2, y0 = y + h - a;
  for (int j = 0; j < a; ++j) for (int i = 0; i < l; ++i) if (const auto c = f.mip[0][static_cast<size_t>((y1 + static_cast<int>(j / k)) * f.w + x1 + static_cast<int>(i / k))]) t.pixel(x0 + i, y0 + j, noto ? c : tinta(GRIGIO, 1));
}
}  // namespace

void SchermoRegistro::terre(const Strati& dati) {
  dove_vive_.assign(avvistabili().size(), 0);
  for (int s = 0; s < 5; ++s) try { const auto v = abitano(dati, s); for (size_t i = 0; i < v.size(); ++i) if (v[i]) dove_vive_[i] |= 1u << s; } catch (const std::exception&) {}
}

void SchermoRegistro::passo_taccuino(const Tasti& t) {
  const int n = static_cast<int>(avvistabili().size());
  int k = bestia_;
  if (t.sinistra && k % COLONNE) --k;
  if (t.destra && k % COLONNE < COLONNE - 1 && k + 1 < n) ++k;
  if (t.su && k >= COLONNE) k -= COLONNE;
  if (t.giu && k + COLONNE < n) k += COLONNE;
  if (t.mouse.premuto) for (int i = 0; i < n; ++i) if (const int x = CX + i % COLONNE * CW, y = CY + i / COLONNE * CH; t.mouse.x >= x && t.mouse.x < x + CW && t.mouse.y >= y && t.mouse.y < y + CH) k = i;
  bestia_ = k;
}

void SchermoRegistro::disegna_taccuino(Tela& t) {
  const auto& v = avvistabili();
  lastra(t, CX - 6, CY - 4, CW * COLONNE + 8, CH * RIGHE + 8);
  int noti = 0;
  for (size_t i = 0; i < v.size(); ++i) {
    const int x = CX + static_cast<int>(i) % COLONNE * CW, y = CY + static_cast<int>(i) / COLONNE * CH;
    const double quanti = c("avvistati/specie:" + v[i].chiave);
    const bool noto = quanti > 0, q = static_cast<int>(i) == bestia_;
    noti += noto;
    t.rettangolo(x + 2, y + 2, CW - 6, CH - 6, tinta(v[i].volo >= 0 ? BLU : VERDE, noto ? 4 : 2));
    if (q) t.cornice(x + 1, y + 1, CW - 4, CH - 4, tinta(ARANCIO, std::fmod(tempo_, 0.8) < 0.4 ? 13 : 9));
    const auto& g = ritratti().di(i);
    ritrai(t, g[0][1].f, x + 8, y + 7, CW - 18, CH - 28, noto);
    if (noto) f_.piccolo.disegna(t, x + CW - 8, y + CH - 17, std::to_string(static_cast<long long>(quanti)), CHIARO, Allinea::destra, NERO);
  }
  const Avvistabile& a = v[static_cast<size_t>(bestia_)];
  const double quanti = c("avvistati/specie:" + a.chiave);
  const bool noto = quanti > 0;
  lastra(t, SX, CY - 4, SW, CH * RIGHE + 8);
  t.sfuma(SX + 10, CY + 8, SW - 20, 180, a.volo >= 0 ? BLU : VERDE, noto ? 9 : 3, noto ? 4 : 1.5);
  const auto& g = ritratti().di(static_cast<size_t>(bestia_));
  ritrai(t, g[static_cast<size_t>(tempo_ * 6) % g.size()][(1 + static_cast<size_t>(tempo_ * 0.35)) & 7].f, SX + 24, CY + 18, SW - 48, 160, noto);      // gira su se stesso, piano
  int y = CY + 200;
  f_.grande.disegna(t, SX + SW / 2, y, noto ? a.nome : "Mai visto", noto ? ORO : SPENTO, Allinea::centro, NERO);
  y = a_capo(t, f_.medio, SX + 16, y + 30, noto ? nota(a.chiave) : "Qui resta solo una sagoma. Per riempirla bisogna incontrarlo in corsa, e avere il tempo di guardarlo.", SW - 32, noto ? BIANCO : CHIARO, 17) + 12;
  f_.piccolo.disegna(t, SX + 16, y, "Dove", SPENTO);
  int x = SX + 60;
  const unsigned dove = static_cast<size_t>(bestia_) < dove_vive_.size() ? dove_vive_[static_cast<size_t>(bestia_)] : 0;
  for (int s = 0; s < 5; ++s) if (dove >> s & 1) { f_.piccolo.disegna(t, x, y, TERRE[s], CHIARO); x += f_.piccolo.misura(Testi::di(TERRE[s])) + 10; }
  if (noto) { f_.piccolo.disegna(t, SX + 16, y + 18, "Avvistamenti", SPENTO); f_.piccolo.disegna(t, SX + SW - 16, y + 18, std::to_string(static_cast<long long>(quanti)), CHIARO, Allinea::destra); }
  const auto riga = [&](const char* che, const std::string& k, int yy) { f_.piccolo.disegna(t, SX + 16, yy, che, SPENTO); f_.piccolo.disegna(t, SX + SW - 16, yy, std::to_string(static_cast<long long>(c(k))), CHIARO, Allinea::destra); };
  const int giu = CY + CH * RIGHE - 76;
  t.rettangolo(SX + 16, giu - 6, SW - 32, 1, tinta(GRIGIO, 5));
  f_.piccolo.disegna(t, SX + 16, giu, "Abitanti conosciuti", SPENTO); f_.piccolo.disegna(t, SX + SW - 16, giu, std::to_string(noti) + " su " + std::to_string(v.size()), ORO, Allinea::destra);
  riga("Applausi presi", "applausi", giu + 16); riga("Ovazioni", "ovazioni", giu + 32); riga("Oggetti buttati all'aria", "abbattuti", giu + 48);
}

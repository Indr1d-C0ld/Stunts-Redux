#include "grafica/corredo.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>

#include "nucleo/stile.hpp"

namespace grafica {

using namespace nucleo;
using Che = VoceVeste::Che;
using Reparto = VoceVeste::Reparto;

const std::vector<ColoreFisso>& colori_fissi() {
  static const std::vector<ColoreFisso> C = {
      {"bianco", "bianco", {GRIGIO, 13.4f}}, {"avorio", "avorio", {LEGNO, 14.2f}}, {"perla", "grigio perla", {GRIGIO, 10.6f}}, {"grigio", "grigio", {GRIGIO, 7.0f}}, {"antracite", "antracite", {GRIGIO, 4.0f}}, {"nero", "nero", {GRIGIO, 1.8f}},
      {"granata", "granata", {ROSSO, 5.0f}}, {"rosso", "rosso", {ROSSO, 8.4f}}, {"corallo", "corallo", {ROSSO, 11.4f}}, {"arancio", "arancio", {ARANCIO, 7.8f}}, {"ocra", "ocra", {ARANCIO, 9.6f}}, {"giallo", "giallo", {ARANCIO, 11.8f}},
      {"verde_bosco", "verde bosco", {VERDE, 4.4f}}, {"verde", "verde", {VERDE, 7.2f}}, {"prato", "verde prato", {VERDE, 10.4f}}, {"petrolio", "petrolio", {VETRO, 5.0f}}, {"ghiaccio", "ghiaccio", {VETRO, 11.4f}},
      {"notte", "blu notte", {BLU, 3.4f}}, {"blu", "blu", {BLU, 6.6f}}, {"azzurro", "azzurro", {BLU, 10.4f}}, {"viola", "viola", {ROSA, 4.6f}}, {"fucsia", "fucsia", {ROSA, 7.6f}}, {"rosa", "rosa", {ROSA, 10.6f}},
      {"cioccolato", "cioccolato", {LEGNO, 4.4f}}, {"cuoio", "cuoio", {LEGNO, 8.0f}}, {"sabbia", "sabbia", {LEGNO, 11.6f}}};
  return C;
}
const ColoreFisso* colore_fisso(const std::string& id) { for (const auto& c : colori_fissi()) if (id == c.id) return &c; return nullptr; }

const std::vector<Scelta>& finiture() { static const std::vector<Scelta> V = {{"", "lucida"}, {"metallizzata", "metallizzata"}, {"perlata", "perlata"}, {"cangiante", "cangiante"}, {"satinata", "satinata"}, {"opaca", "opaca"}, {"cromata", "cromata"}}; return V; }
const std::vector<Scelta>& livree() {
  static const std::vector<Scelta> V = {{"nessuna", "tinta unita"}, {"strisce", "doppia striscia"}, {"sfalsata", "striscia sfalsata"}, {"filetti", "filetti"}, {"fascia", "fascia laterale"}, {"bicolore", "bicolore"}, {"tetto", "cofano e tetto"}, {"cuneo", "cuneo"},
      {"diagonali", "barre diagonali"}, {"frecce", "frecce"}, {"tramonto", "tramonto"}, {"fulmine", "fulmine"}, {"scacchi", "scacchi"}, {"fiamme", "fiamme"}, {"mezza", "metà e metà"}, {"testacoda", "muso e coda"},
      {"mimetica", "mimetica"}, {"abbaglio", "abbaglio"}, {"esagoni", "esagoni"}, {"pennellate", "pennellate"}, {"schizzi", "schizzi"}, {"tigre", "tigre"}};
  return V;
}
const std::vector<Scelta>& cerchi_comuni() {
  static const std::vector<Scelta> V = {{"stella 5", "cinque razze"}, {"doppie 5", "cinque razze doppie"}, {"tre 3", "tre razze"}, {"stella 6", "sei razze"}, {"razze 10", "dieci razze"}, {"razze 16", "a raggiera"}, {"fori 5", "cinque fori"}, {"fori 8", "otto fori"}, {"rete 14", "a rete"}, {"turbina 15", "a turbina"}, {"lama 7", "sette lame"}, {"petali 5", "cinque petali"}, {"piena 12", "copri razze"}};
  return V;
}
const std::vector<Scelta>& vetri_possibili() { static const std::vector<Scelta> V = {{"", "di serie"}, {"chiari", "chiari"}, {"fume", "fumé"}, {"scuri", "scuri"}, {"neri", "neri"}, {"argento", "a specchio, argento"}, {"oro", "a specchio, oro"}, {"blu", "a specchio, blu"}}; return V; }
const std::vector<Scelta>& targhe_possibili() { static const std::vector<Scelta> V = {{"", "di serie"}, {"bianca", "bianca"}, {"nera", "nera"}, {"gialla", "gialla"}, {"europea", "con la banda blu"}, {"notte", "blu con cifre gialle"}, {"verde", "bianca e verde"}, {"prova", "prova, rossa"}}; return V; }

namespace {
std::string rifila(const std::string& s) { const auto a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r"); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }
std::vector<std::string> spezza(const std::string& s) { std::vector<std::string> v; std::istringstream i(s); std::string t; while (std::getline(i, t, '|')) v.push_back(rifila(t)); return v; }
bool sigla(const std::string& s) { return !s.empty() && s.size() <= 16 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; }); }
template <class V> bool ha(const V& v, const std::string& id) { return std::any_of(v.begin(), v.end(), [&](const auto& q) { return q.id == id; }); }
}  // namespace

Corredo Corredo::leggi(const std::string& file) {
  std::ifstream f(file);
  if (!f) throw std::runtime_error("corredo mancante: " + file);
  Corredo c;
  c.file = file;
  std::string r;
  int n = 0;
  enum { FUORI, LIVREA, ACCESSORIO } dove = FUORI;
  const auto guai = [&](const std::string& m) { return std::runtime_error(file + ":" + std::to_string(n) + ": " + m); };
  const auto fisso = [&](const std::string& q) { if (!colore_fisso(q)) throw guai("colore sconosciuto: " + q.substr(0, 24)); return q; };
  while (std::getline(f, r)) {
    ++n;
    if (r.size() > 2000 || n > 4000) throw guai("troppo lungo per essere un corredo");
    r = rifila(r);
    if (r.empty() || r[0] == '#') continue;
    const auto sp = r.find_first_of(" \t");
    const std::string k = r.substr(0, sp), resto = sp == std::string::npos ? "" : rifila(r.substr(sp));
    if (k == "fine") { if (dove == FUORI) throw guai("fine: qui non c'era niente di aperto"); if (dove == ACCESSORIO && c.accessori.back().posizioni.size() < 2) throw guai("un accessorio vuole almeno una posizione"); dove = FUORI; continue; }
    if (dove == LIVREA) {
      auto& p = c.livree.back();
      while (p.da + static_cast<int>(p.righe.size()) < n) p.righe.push_back("");      // le righe vuote contano: servono a dire dove sta un errore
      if (p.righe.size() >= 200) throw guai("più di 200 righe");
      p.righe.push_back(r);
      continue;
    }
    if (dove == ACCESSORIO) {
      auto& a = c.accessori.back();
      if (k == "posizione") { if (resto.empty() || a.posizioni.size() >= 9) throw guai("posizione: serve un nome, e al massimo otto per accessorio"); a.posizioni.push_back({std::to_string(a.posizioni.size()), resto, {}, n + 1}); continue; }
      if (a.posizioni.size() < 2) throw guai("prima ci vuole una riga posizione");
      auto& p = a.posizioni.back();
      while (p.da + static_cast<int>(p.righe.size()) < n) p.righe.push_back("");
      if (p.righe.size() >= 200) throw guai("più di 200 righe");
      p.righe.push_back(r);
      continue;
    }
    const auto v = spezza(resto);
    const auto numeri = [&](size_t quanti) { std::istringstream i(resto); i.imbue(std::locale::classic()); std::vector<double> d; double x; while (i >> x) d.push_back(x); if (d.size() != quanti || !i.eof()) throw guai(k + ": servono " + std::to_string(quanti) + " numeri"); for (const double q : d) if (!std::isfinite(q) || std::fabs(q) > 12) throw guai(k + ": fuori misura, le quote sono in metri"); return d; };
    if (k == "tinta") {
      if (v.size() < 2 || v[0].empty() || v[0].size() > 32) throw guai("tinta: nome | #rrggbb | finitura | riflesso");
      static const std::set<std::string> NOMI = {"rosso", "bianco", "nero", "argento", "giallo", "blu", "verde"};
      if (!e_tinta(v[1]) && !NOMI.count(v[1])) throw guai("un colore si scrive #rrggbb, non " + v[1].substr(0, 20));
      TintaSua t{v[0], v[1], v.size() > 2 && v[2] != "lucida" ? v[2] : "", v.size() > 3 ? v[3] : ""};
      if (!t.finitura.empty() && !ha(finiture(), t.finitura)) throw guai("finitura sconosciuta: " + t.finitura.substr(0, 24));
      if (!t.riflesso.empty() && !e_tinta(t.riflesso)) throw guai("un colore si scrive #rrggbb, non " + t.riflesso.substr(0, 20));
      if (c.tinte.size() >= 14) throw guai("al massimo quattordici tinte");
      c.tinte.push_back(t);
    } else if (k == "cerchi") {
      if (v.size() != 3 || !sigla(v[0]) || v[1].empty()) throw guai("cerchi: sigla | nome | tipo razze chiaro");
      if (ha(c.cerchi, v[0]) || c.cerchi.size() >= 12) throw guai("cerchi: sigla già usata, o più di dodici");
      c.cerchi.push_back({v[0], v[1], v[2]});
    } else if (k == "livrea") {
      if (v.size() != 2 || !sigla(v[0]) || v[1].empty() || ha(c.livree, v[0]) || c.livree.size() >= 16) throw guai("livrea: sigla | nome, con una sigla nuova; al massimo sedici");
      c.livree.push_back({v[0], v[1], {}, n + 1}); dove = LIVREA;
    } else if (k == "accessorio") {
      if (v.size() < 2 || v.size() > 3 || !sigla(v[0]) || v[1].empty() || ha(c.accessori, v[0]) || c.accessori.size() >= 8) throw guai("accessorio: sigla | nome | com'è di serie, con una sigla nuova; al massimo otto");
      c.accessori.push_back({v[0], v[1], {{"", v.size() > 2 && !v[2].empty() ? v[2] : "senza", {}, 0}}}); dove = ACCESSORIO;
    } else if (k == "pronta") {
      if (v.size() != 4 || !sigla(v[0]) || v[1].empty()) throw guai("pronta: sigla | nome | nota | voce=valore ...");
      if (c.pronte.size() >= 16) throw guai("al massimo sedici vesti pronte");
      c.pronte.push_back({v[0], v[1], v[2], veste_da_parole(v[3])});
    } else if (k == "seconda") c.seconda = fisso(resto);
    else if (k == "terza") c.terza = fisso(resto);
    else if (k == "casco") { std::istringstream i(resto); std::string a, b; i >> a >> b; c.casco = fisso(a); if (!b.empty()) c.fascia = fisso(b); }
    else if (k == "tuta") c.tuta = fisso(resto);
    else if (k == "senza_targa") c.targa = false;
    else if (k == "numero_lato" || k == "numero_sopra" || k == "scritta_lato" || k == "scritta_coda") { const auto d = numeri(3); if (d[2] < 0.02 || d[2] > 0.6) throw guai(k + ": la grandezza va da 2 a 60 centimetri"); (k == "numero_lato" ? c.numero_lato : k == "numero_sopra" ? c.numero_sopra : k == "scritta_lato" ? c.scritta_lato : c.scritta_coda) = Posto{d[0], d[1], d[2]}; }
    else throw guai("parola non capita: " + k.substr(0, 24));
  }
  if (dove != FUORI) throw guai("manca fine");
  return c;
}

std::shared_ptr<const Corredo> Corredo::di(const Strati& dati, const std::string& corpo) {
  const std::string f = "vesti/" + corpo + ".txt";
  return std::make_shared<const Corredo>(dati.ha(f) ? leggi(dati.file(f)) : Corredo{});
}

std::vector<VoceVeste> voci_veste(const Scheda& s, const Corredo& c, const Veste& a) {
  std::vector<VoceVeste> v;
  const bool aperta = s.categoria == "monoposto";
  const auto colori = [](const char* serie, bool tinta = false, bool fibra = false) {
    std::vector<Scelta> q{{"", serie}};
    if (tinta) q.push_back({"tinta", "come la carrozzeria"});
    if (fibra) q.push_back({"fibra", "fibra di carbonio"});
    for (const auto& k : colori_fissi()) q.push_back({k.id, k.nome});
    return q;
  };
  const auto metti = [&](Reparto r, const std::string& id, const std::string& nome, Che che, std::vector<Scelta> fra, const std::string& guarda, const std::string& piu, int lettere = 0) { v.push_back({id, nome, piu, r, che, std::move(fra), lettere, guarda}); };
  // ---- vernice
  metti(Reparto::vernice, "tinta", "tinta", Che::tinta, {}, "", "Le tinte di fabbrica, oppure una tua: colore, quanto è viva e quanto è chiara.");
  metti(Reparto::vernice, "finitura", "finitura", Che::scelta, finiture(), "", "Lucida riflette il cielo; metallizzata ha la grana; perlata e cangiante cambiano colore dove prendono luce; satinata e opaca non fanno specchio; cromata fa solo quello.");
  if (a.di("finitura") == "perlata" || a.di("finitura") == "cangiante") metti(Reparto::vernice, "riflesso", "secondo colore del riflesso", Che::tinta, {}, "", "Perlata: il colore dei punti in luce. Cangiante: quello delle parti viste di taglio.");
  metti(Reparto::vernice, "specchi", "specchietti", Che::colore, colori("come la carrozzeria", false, true), "lato", "La calotta degli specchietti.");
  metti(Reparto::vernice, "ali", "ali e spoiler", Che::colore, colori("di serie", true, true), "coda", "Tutto ciò che sporge in coda, e le ali davanti di chi le ha.");
  // ---- livrea
  std::vector<Scelta> l{{"", "di serie"}};
  for (const auto& q : c.livree) l.push_back({"sua." + q.id, q.nome});
  for (const auto& q : livree()) l.push_back(q);
  metti(Reparto::livrea, "livrea", "disegno", Che::scelta, l, "", "I primi sono pensati per quest'auto; gli altri si adattano a tutte.");
  metti(Reparto::livrea, "seconda", "secondo colore", Che::colore, colori("di serie"), "", "Il colore principale del disegno.");
  metti(Reparto::livrea, "terza", "terzo colore", Che::colore, colori("di serie"), "", "I filetti, i bordi, il tono di mezzo.");
  if (!aperta) metti(Reparto::livrea, "parasole", "fascia sul parabrezza", Che::colore, [&] { auto q = colori("senza"); return q; }(), "muso", "Una striscia in cima al parabrezza. Da dentro non toglie la vista.");
  metti(Reparto::livrea, "scritta", "scritta", Che::testo, {}, a.di("scritta_dove") == "parasole" ? "muso" : a.di("scritta_dove") == "coda" ? "coda" : "lato", "Fino a quattordici lettere: un nome, una squadra, un motto.", 14);
  if (!a.di("scritta").empty()) {
    std::vector<Scelta> d{{"", "sui fianchi"}, {"coda", "in coda"}};
    if (!aperta) d.push_back({"parasole", "sul parabrezza"});
    metti(Reparto::livrea, "scritta_dove", "dove sta la scritta", Che::scelta, d, a.di("scritta_dove") == "parasole" ? "muso" : a.di("scritta_dove") == "coda" ? "coda" : "lato", "Sui fianchi si legge da tutte e due le parti.");
    metti(Reparto::livrea, "scritta_colore", "colore della scritta", Che::colore, colori("come il secondo"), "", "Meglio se stacca dal fondo.");
  }
  // ---- numero
  metti(Reparto::numero, "numero", "numero", Che::cifre, {}, "lato", "Fino a tre cifre. Vuoto: nessun numero, o quello di serie delle auto da corsa.", 3);
  if (!a.di("numero").empty()) {
    metti(Reparto::numero, "numero_dove", "dove", Che::scelta, {{"", "fianchi e cofano"}, {"fianchi", "solo sui fianchi"}, {"cofano", "solo sul cofano"}}, "", "Sul cofano si legge da davanti.");
    metti(Reparto::numero, "tabella", "tabella", Che::scelta, {{"", "tonda"}, {"quadra", "quadrata"}, {"stondata", "ad angoli tondi"}, {"rombo", "a rombo"}, {"anello", "tonda col bordo"}, {"nessuna", "senza"}}, "lato", "Il fondo su cui è scritto il numero.");
    metti(Reparto::numero, "carattere", "carattere", Che::scelta, {{"", "da corsa"}, {"corsivo", "inclinato"}, {"grosso", "grosso"}, {"sottile", "sottile"}, {"contorno", "col contorno"}}, "lato", "Come sono fatte le cifre.");
    metti(Reparto::numero, "numero_colore", "colore del numero", Che::colore, colori("nero"), "lato", "Nero su bianco si legge da lontano; il resto è gusto.");
    if (a.di("tabella") != "nessuna" || a.di("carattere") == "contorno") metti(Reparto::numero, "tabella_colore", "colore della tabella", Che::colore, colori("bianco"), "lato", "Il fondo.");
  }
  // ---- ruote
  std::vector<Scelta> k{{"", "di serie"}};
  for (const auto& q : c.cerchi) k.push_back({"sua." + q.id, q.nome});
  for (const auto& q : cerchi_comuni()) k.push_back(q);
  metti(Reparto::ruote, "cerchi", "cerchi", Che::scelta, k, "ruota", "I primi sono i suoi, di allora o dei preparatori. Cambia il disegno: misure e pesi restano quelli.");
  metti(Reparto::ruote, "cerchi_colore", "colore dei cerchi", Che::colore, colori("di serie", true), "ruota", "Il colore delle razze.");
  metti(Reparto::ruote, "bordo", "bordo del cerchio", Che::scelta, {{"", "di serie"}, {"lucido", "tornito lucido"}, {"secondo", "del secondo colore"}, {"unito", "come le razze"}}, "ruota", "Il labbro esterno del cerchio.");
  metti(Reparto::ruote, "gomme", "fianco delle gomme", Che::scelta, {{"", "di serie"}, {"scritte", "scritte bianche"}, {"gialle", "scritte gialle"}, {"banda", "banda bianca"}, {"rosso", "filo rosso"}, {"giallo", "filo giallo"}}, "ruota", "È solo colore: la mescola si sceglie nell'assetto.");
  // ---- vetri, luci e targa
  if (!aperta) {
    metti(Reparto::vetri, "vetri", "vetri", Che::scelta, vetri_possibili(), "lato", "Quanto si vede dentro. Dal posto di guida non cambia niente.");
    metti(Reparto::vetri, "fari", "luce dei fari", Che::scelta, {{"", "bianca"}, {"gialli", "gialla, alla francese"}}, "muso", "Le lenti. La luce sulla strada arriva lontano uguale.");
  }
  if (c.targa) {
    metti(Reparto::vetri, "targa", "targa", Che::testo, {}, "coda", "Fino a nove fra lettere, cifre e trattini.", 9);
    metti(Reparto::vetri, "targa_stile", "stile della targa", Che::scelta, targhe_possibili(), "coda", "Fondo e colore delle lettere.");
  }
  // ---- dentro
  if (!aperta) {
    metti(Reparto::dentro, "interno", "plancia e porte", Che::colore, colori("di serie"), "dentro", "Si vede dai finestrini, e dal posto di guida.");
    metti(Reparto::dentro, "sedili", "sedili", Che::colore, colori("di serie"), "dentro", "Il rivestimento.");
  }
  metti(Reparto::dentro, "volante", "corona del volante", Che::colore, colori("di serie"), aperta ? "sopra" : "dentro", "Si vede dal posto di guida.");
  metti(Reparto::dentro, "casco", "casco", Che::colore, colori("di serie"), "pilota", "Quello di chi guida: si vede in corsa e nei replay.");
  metti(Reparto::dentro, "casco_fascia", "striscia del casco", Che::colore, colori("di serie"), "pilota", "La riga al centro del casco.");
  metti(Reparto::dentro, "tuta", "tuta", Che::colore, colori("di serie"), "pilota", "Le maniche si vedono anche dal posto di guida.");
  metti(Reparto::dentro, "guanti", "guanti", Che::colore, colori("di serie"), "pilota", "Si vedono dal posto di guida.");
  // ---- suoi
  for (const auto& q : c.accessori) { std::vector<Scelta> p; for (const auto& e : q.posizioni) p.push_back({e.id, e.nome}); metti(Reparto::sua, "pezzo." + q.id, q.nome, Che::scelta, p, "", "Solo per quest'auto. È un accessorio da vedere: peso e aria restano gli stessi."); }
  return v;
}

std::string detto_valore(const VoceVeste& v, const std::string& x) {
  if (v.che == Che::testo || v.che == Che::cifre) return x.empty() ? (v.id == "targa" ? "di serie" : v.id == "numero" ? "nessuno" : "nessuna") : x;
  if (v.che == Che::tinta) return x.empty() ? "di serie" : x;
  for (const auto& s : v.fra) if (s.id == x) return s.nome;
  return x;
}

Veste ripulita(const Scheda& s, const Corredo& c, const Veste& v) {
  Veste o;
  for (int giro = 0; giro < 2; ++giro)             // due volte: certe voci compaiono solo dopo che un'altra è stata scelta
    for (const auto& q : voci_veste(s, c, o)) {
      const std::string& x = v.di(q.id);
      if (x.empty()) continue;
      bool va = false;
      if (q.che == Che::tinta) { static const std::set<std::string> NOMI = {"rosso", "bianco", "nero", "argento", "giallo", "blu", "verde"}; va = e_tinta(x) || (q.id == "tinta" && NOMI.count(x)); }
      else if (q.che == Che::cifre) va = x.size() <= static_cast<size_t>(q.lettere) && x.find_first_not_of("0123456789") == std::string::npos;
      else if (q.che == Che::testo) va = x.size() <= static_cast<size_t>(q.lettere) && x.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-" + std::string(q.id == "scritta" ? " .!'&" : "")) == std::string::npos;
      else va = std::any_of(q.fra.begin(), q.fra.end(), [&](const Scelta& w) { return w.id == x; });
      if (va) o.metti(q.id, x);
    }
  return o;
}

Veste veste_a_caso(const Scheda& s, const Corredo& c, unsigned seme) {
  unsigned k = 0;
  const auto caso = [&](size_t n) { return static_cast<size_t>((sorte(seme, ++k, 77) + 1) / 2 * static_cast<double>(n) * 0.999999); };
  const auto forse = [&](double p) { return (sorte(seme, ++k, 78) + 1) / 2 < p; };
  Veste a;
  // tre colori che stanno bene insieme: il secondo stacca in chiarezza, il terzo è un neutro o un accento
  static const std::vector<std::array<const char*, 3>> TERNE = {{"#b80c18", "bianco", "nero"}, {"#0f2a6a", "bianco", "rosso"}, {"#e6e6e2", "rosso", "notte"}, {"#e6e6e2", "azzurro", "notte"}, {"#14161c", "giallo", "arancio"}, {"#14161c", "granata", "perla"}, {"#0c4a30", "giallo", "bianco"}, {"#d86a10", "azzurro", "bianco"}, {"#7ab4d8", "arancio", "notte"}, {"#e8b818", "nero", "bianco"}, {"#5a1f6e", "fucsia", "ghiaccio"}, {"#d8c8a0", "granata", "cioccolato"}, {"#28504e", "sabbia", "arancio"}, {"#6c7480", "arancio", "nero"}, {"#c8d0d4", "petrolio", "corallo"}, {"#a01838", "sabbia", "nero"}, {"#1c5ab8", "giallo", "bianco"}, {"#305a28", "sabbia", "nero"}};
  const auto& t = TERNE[caso(TERNE.size())];
  a.metti("tinta", !c.tinte.empty() && forse(0.35) ? c.tinte[caso(c.tinte.size())].colore : t[0]); a.metti("seconda", t[1]); a.metti("terza", t[2]);
  static const char* const FIN[] = {"", "", "", "metallizzata", "metallizzata", "perlata", "satinata", "opaca"};
  a.metti("finitura", FIN[caso(8)]);
  const size_t sue = c.livree.size(), n = sue * 2 + livree().size(), i = caso(n);
  a.metti("livrea", i < sue * 2 ? "sua." + c.livree[i / 2].id : livree()[i - sue * 2].id);
  if (forse(0.6)) { a.metti("numero", std::to_string(1 + caso(99))); static const char* const TAB[] = {"", "", "quadra", "stondata", "anello", "nessuna"}; a.metti("tabella", TAB[caso(6)]); if (a.di("tabella") == "nessuna") { a.metti("numero_colore", t[1]); a.metti("carattere", "contorno"); } }
  if (forse(0.6)) { const size_t m = c.cerchi.size() + cerchi_comuni().size(), j = caso(m); a.metti("cerchi", j < c.cerchi.size() ? "sua." + c.cerchi[j].id : cerchi_comuni()[j - c.cerchi.size()].id); }
  static const char* const CC[] = {"", "", "bianco", "nero", "antracite", "ocra", "perla", ""};
  a.metti("cerchi_colore", CC[caso(8)]);
  if (forse(0.25)) a.metti("cerchi_colore", t[1]);
  if (forse(0.3)) a.metti("vetri", "fume");
  if (forse(0.3)) a.metti("casco", t[1]);
  if (forse(0.3)) a.metti("casco_fascia", t[2]);
  if (forse(0.25)) a.metti("gomme", "scritte");
  for (const auto& q : c.accessori) if (forse(0.3)) a.metti("pezzo." + q.id, q.posizioni[1 + caso(q.posizioni.size() - 1)].id);
  return ripulita(s, c, a);
}

}  // namespace grafica

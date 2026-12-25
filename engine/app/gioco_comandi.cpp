#include "gioco_comandi.hpp"

#include <algorithm>
#include <cmath>

#include "cornici.hpp"
#include "disegno_pad.hpp"

using namespace comandi;
using namespace cornici;

namespace {
constexpr const char* PAGINE[] = {"PROFILO", "TASTI", "LEVETTE E PEDALI", "VIBRAZIONE"};
constexpr int QUANTE = 4;
enum { R_PAD, R_SCHEMA, R_TARA, R_NUOVO, R_LIBRERIA, R_CONFERMA, R_LUCE, R_INSEGNA, R_PROFILO };
std::string cento(double v) { return std::to_string(static_cast<int>(std::lround(v * 100))) + "%"; }
bool uguali(const Profilo& a, int schema) { Profilo b = a; b.schema(schema); return a.legami == b.legami; }
}  // namespace

SchermoComandi::SchermoComandi(Banco& b, const Caratteri& f) : b_(b), f_(f), p_(b.libreria.trova("muta")) { if (Profilo* q = b_.profilo()) p_ = b_.libreria.trova(q->id); }

int SchermoComandi::righe() const { return pagina_ == 0 ? R_PROFILO : pagina_ == 1 ? static_cast<int>(AZIONI) : pagina_ == 2 ? 11 : 6; }

void SchermoComandi::scegli(size_t i) {
  p_ = i;
  if (b_.attivo >= 0) { auto& d = b_.pad[static_cast<size_t>(b_.attivo)]; d.profilo = i; b_.libreria.ricorda(d.chiave, p().id); }
}
void SchermoComandi::salva() { if (sporco_) { b_.libreria.salva(p()); sporco_ = false; } }

void SchermoComandi::cambia(int verso) {
  Profilo& q = p();
  const auto muovi = [&](double& v, double passo, double a, double b) { const double prima = v; v = std::clamp(std::round((v + verso * passo) / passo) * passo, a, b); sporco_ |= v != prima; };
  if (pagina_ == 0) {
    if (riga_ == R_PAD) { salva(); const size_t n = b_.libreria.profili().size(); scegli((p_ + n + static_cast<size_t>(verso + static_cast<int>(n))) % n); }
    else if (riga_ == R_SCHEMA) { int ora = -1; for (int i = 0; i < SCHEMI; ++i) if (uguali(q, i)) ora = i; q.schema(ora < 0 ? 0 : ora + verso); sporco_ = true; }
    else if (riga_ == R_CONFERMA) { q.conferma_a_est = !q.conferma_a_est; sporco_ = true; }
    else if (riga_ == R_LUCE) { q.spia_giri = !q.spia_giri; sporco_ = true; }
  } else if (pagina_ == 1) colonna_ = verso > 0 ? 1 : 0;
  else if (pagina_ == 2) {
    Risposta* r[] = {&q.sterzo, &q.sterzo, &q.sterzo, nullptr, &q.gas, &q.gas, &q.gas, &q.freno, &q.freno, &q.freno, nullptr};
    if (riga_ == 3) muovi(q.prontezza, 1, 0, 20);
    else if (riga_ == 10) { q.grilletti_a_scatto = !q.grilletti_a_scatto; sporco_ = true; }
    else { const int k = riga_ < 3 ? riga_ : (riga_ - 4) % 3; Risposta& s = *r[riga_]; if (k == 0) muovi(s.morta, 0.01, 0, 0.45); else if (k == 1) muovi(s.piena, 0.01, 0.55, 1); else muovi(s.curva, 0.05, 0, 0.95); }
  } else if (riga_ < 5) { double* v[] = {&q.vibra, &q.vibra_motore, &q.vibra_fondo, &q.vibra_gomme, &q.vibra_urti}; muovi(*v[riga_], 0.05, 0, 1); b_.prova = {static_cast<float>(*v[riga_] * q.vibra), static_cast<float>(*v[riga_] * q.vibra * 0.6), 0, 0}; b_.prova_t = 0.25; }
}

void SchermoComandi::esegui() {
  const auto di = [&](const std::string& s) { avviso_ = s; avviso_t_ = 4; };
  if (pagina_ == 0) switch (riga_) {
    case R_TARA: if (b_.attivo < 0) di("collega un gamepad per tararlo"); else { taratura_ = 1; taratura_t_ = 0; misura_ = {}; } break;
    case R_NUOVO: salva(); scegli(b_.libreria.copia(p_)); di("creato " + p().nome); break;
    case R_LIBRERIA: if (p().mio) { sporco_ = false; const std::string n = p().nome; p_ = b_.libreria.ripristina(p_); scegli(p_); b_.riassegna = true; di(n + ": rimesso com'era"); } else di("è già quello di libreria"); break;
    case R_INSEGNA: if (b_.attivo < 0) di("collega un gamepad per insegnare i suoi tasti"); else { lezione_ = true; corso_ = {}; } break;
    default: cambia(1);
  }
  else if (pagina_ == 1) { if (b_.attivo < 0) di("collega un gamepad per scegliere il tasto"); else { ascolta_ = true; libero_ = false; ascolto_t_ = 0; } }
  else if (pagina_ == 2) { if (riga_ == 10) cambia(1); }
  else if (riga_ == 5) { b_.prova = {static_cast<float>(p().vibra), static_cast<float>(p().vibra), 0.6f, 0.6f}; b_.prova_t = 0.8; di(b_.attivo < 0 ? "nessun gamepad collegato" : b_.pad[static_cast<size_t>(b_.attivo)].vibra ? "vibra" : "questo gamepad, collegato così, non dichiara la vibrazione"); }
}

bool SchermoComandi::passo(const Tasti& t, double dt) {
  tempo_ += dt; avviso_t_ = std::max(0.0, avviso_t_ - dt);
  if (b_.attivo >= 0) { const size_t suo = b_.pad[static_cast<size_t>(b_.attivo)].profilo; if (suo != p_ && !sporco_) p_ = suo; }
  lettore_.aggiorna(b_.stato, p(), dt);
  const bool esc = t.battuto("Escape");
  if (lezione_) {
    if (b_.attivo < 0 || esc) { lezione_ = false; return true; }
    if (t.battuto("Space")) corso_.salta();
    corso_.ascolta(b_.grezzo);
    if (corso_.finita()) {
      lezione_ = false;
      auto& d = b_.pad[static_cast<size_t>(b_.attivo)];
      if (corso_.basta()) { b_.nuove_mappe.push_back(corso_.mappa(d.chiave, d.nome)); avviso_ = "imparato: il gioco se lo ricorderà"; } else avviso_ = "servono almeno A, B e la leva sinistra";
      avviso_t_ = 5;
    }
    return true;
  }
  if (taratura_) {
    taratura_t_ += dt;
    if (esc || b_.attivo < 0) { taratura_ = 0; return true; }
    if (taratura_ == 1) { if (taratura_t_ > 0.6) misura_.fermo(b_.stato); if (taratura_t_ > 3) { taratura_ = 2; taratura_t_ = 0; } }
    else { misura_.muovi(b_.stato); if ((misura_.completa() && taratura_t_ > 6) || t.conferma) { misura_.applica(p()); sporco_ = true; salva(); taratura_ = 0; avviso_ = "tarato: zona morta " + cento(p().sterzo.morta) + ", corsa piena a " + cento(p().sterzo.piena); avviso_t_ = 6; } }
    return true;
  }
  if (ascolta_) {
    ascolto_t_ += dt;
    if (esc || ascolto_t_ > 7 || b_.attivo < 0) { ascolta_ = false; return true; }
    Fonte f = Fonte::nessuna;
    float forte = 0.6f;
    for (size_t i = 1; i < FONTI; ++i) if (b_.stato.v[i] > forte) { forte = b_.stato.v[i]; f = static_cast<Fonte>(i); }
    if (!libero_) { libero_ = f == Fonte::nessuna; return true; }
    if (f == Fonte::nessuna) return true;
    p().lega(static_cast<Azione>(riga_), colonna_, f);
    sporco_ = true; ascolta_ = false;
    avviso_ = std::string(nome(static_cast<Azione>(riga_))) + ": " + scritta(f, p().famiglia); avviso_t_ = 3;
    return true;
  }
  const int n = righe();
  if (t.battuto("Tab") || t.battuto("PageDown") || t.colpo(Fonte::rb)) { pagina_ = (pagina_ + 1) % QUANTE; riga_ = colonna_ = 0; salva(); }
  else if (t.battuto("PageUp") || t.colpo(Fonte::lb)) { pagina_ = (pagina_ + QUANTE - 1) % QUANTE; riga_ = colonna_ = 0; salva(); }
  else if (t.su) riga_ = (riga_ + n - 1) % n;
  else if (t.giu) riga_ = (riga_ + 1) % n;
  else if (t.sinistra) cambia(-1);
  else if (t.destra) cambia(1);
  else if (pagina_ == 1 && (t.battuto("Delete") || t.battuto("Backspace") || t.colpo(Fonte::ovest))) { p().lega(static_cast<Azione>(riga_), colonna_, Fonte::nessuna); sporco_ = true; }
  else if (t.conferma) esegui();
  else if (t.indietro) {
    if (const auto s = p().scoperte(); !s.empty()) { avviso_ = std::string("manca un tasto per: ") + nome(s[0]); avviso_t_ = 4; pagina_ = 1; riga_ = static_cast<int>(s[0]); return true; }
    salva();
    return false;
  }
  return true;
}

void SchermoComandi::disegna(Tela& t) const {
  const Profilo& q = p();
  t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.6, 0.8);
  f_.titolo.disegna(t, 32, 16, "COMANDI DEL GAMEPAD", ORO, Allinea::sinistra, NERO);
  const Dispositivo* d = b_.attivo >= 0 ? &b_.pad[static_cast<size_t>(b_.attivo)] : nullptr;
  std::string stato = d ? (d->conosciuto ? d->nome : d->nome + ": tasti da insegnare") : "nessun gamepad collegato";
  if (d && d->senza_fili) stato += ", senza fili";
  if (d && d->batteria >= 0) stato += ", batteria " + std::to_string(d->batteria) + "%";
  f_.medio.disegna(t, LARGO - 32, 24, stato, d ? (d->batteria >= 0 && d->batteria < 15 ? tinta(ROSSO, 12) : BIANCO) : SPENTO, Allinea::destra);
  int x = 24;
  for (int i = 0; i < QUANTE; ++i) { const int w = f_.medio.misura(PAGINE[i]) + 22; t.rettangolo(x, 50, w, 21, i == pagina_ ? tinta(ARANCIO, 5) : tinta(GRIGIO, 2)); f_.medio.disegna(t, x + 11, 55, PAGINE[i], i == pagina_ ? BIANCO : SPENTO); x += w + 4; }
  lastra(t, 24, 74, 466, 420);
  int y = 84;
  const int passo = pagina_ == 1 ? 18 : 25;
  const auto riga = [&](int i, const std::string& n, const std::string& v, bool frecce, double barra = -1) {
    const bool scelta = i == riga_;
    if (scelta) t.rettangolo(32, y - 3, 450, passo - 2, tinta(ARANCIO, 4));
    f_.medio.disegna(t, 42, y + (passo - 20) / 2, n, scelta ? BIANCO : CHIARO);
    if (barra >= 0) { t.rettangolo(250, y + 5, 150, 8, tinta(GRIGIO, 2)); for (int k = 0; k < static_cast<int>(150 * std::clamp(barra, 0.0, 1.0)); ++k) t.rettangolo(250 + k, y + 5, 1, 8, tinta(ARANCIO, 6 + k * 6 / 150)); }
    f_.medio.disegna(t, 470, y + (passo - 20) / 2, frecce && scelta ? "< " + v + " >" : v, scelta ? BIANCO : CHIARO, Allinea::destra);
    y += passo;
  };
  if (pagina_ == 0) {
    int s = -1; for (int i = 0; i < SCHEMI; ++i) if (uguali(q, i)) s = i;
    riga(R_PAD, "Gamepad", q.nome, true); riga(R_SCHEMA, "Schema dei comandi", s < 0 ? "personale" : nome_schema(s), true);
    riga(R_TARA, "Taratura guidata", "", false); riga(R_NUOVO, "Fanne un profilo nuovo", "", false); riga(R_LIBRERIA, "Torna a quello di libreria", q.mio ? "modificato" : "è l'originale", false);
    riga(R_CONFERMA, "Conferma nei menu con", scritta(q.conferma_a_est ? Fonte::est : Fonte::sud, q.famiglia), true); riga(R_LUCE, "Luce del pad come contagiri", q.spia_giri ? "sì" : "no", true); riga(R_INSEGNA, "Insegna i tasti di un pad sconosciuto", "", false);
    y += 10;
    static constexpr const char* DETTO[] = {"Pedali sui grilletti, freno a mano sotto il pollice. Il più preciso.", "Accelera e frena coi tasti, come nelle sale giochi; i grilletti restano per dosare.", "Una leva sterza, l'altra accelera e frena: utile se i grilletti non si dosano.", "Tutto scambiato di mano: sterza la leva destra."};
    y = a_capo(t, f_.medio, 42, y, s < 0 ? "Schema personale: i tasti sono stati cambiati uno a uno." : DETTO[s], 430, CHIARO, 17) + 8;
    if (!q.note.empty()) y = a_capo(t, f_.medio, 42, y, q.note, 430, ORO, 17) + 8;
    f_.piccolo.disegna(t, 42, 462, "I profili sono file di testo: " + std::string(q.mio ? "il tuo sta nella cartella gamepad accanto ai primati" : "data/gamepad/" + q.id + ".txt"), SPENTO);
    f_.piccolo.disegna(t, 42, 476, "Il gioco ricorda quale profilo hai scelto per ogni gamepad.", SPENTO);
  } else if (pagina_ == 1) {
    for (size_t i = 0; i < AZIONI; ++i) {
      const auto a = static_cast<Azione>(i);
      const bool scelta = static_cast<int>(i) == riga_;
      if (scelta) t.rettangolo(32, y - 3, 450, passo - 1, tinta(ARANCIO, 4));
      f_.medio.disegna(t, 42, y, nome(a), scelta ? BIANCO : CHIARO);
      for (int c = 0; c < 2; ++c) {
        const int cx = 222 + c * 130;
        if (scelta && c == colonna_) t.rettangolo(cx - 4, y - 2, 126, passo - 3, tinta(ARANCIO, ascolta_ && std::fmod(tempo_, 0.4) < 0.2 ? 10 : 7));
        const Fonte f = q.di(a)[static_cast<size_t>(c)];
        f_.medio.disegna(t, cx, y, scelta && c == colonna_ && ascolta_ ? "premi..." : scritta(f, q.famiglia), f == Fonte::nessuna ? SPENTO : b_.stato.di(f) > 0.5f ? ORO : BIANCO);
      }
      y += passo;
    }
  } else if (pagina_ == 2) {
    const std::pair<const char*, const Risposta*> tre[] = {{"Sterzo", &q.sterzo}, {"Gas", &q.gas}, {"Freno", &q.freno}};
    int i = 0;
    for (const auto& [n, r] : tre) {
      riga(i++, std::string(n) + ": zona morta", cento(r->morta), true, r->morta / 0.45); riga(i++, std::string(n) + ": corsa piena a", cento(r->piena), true, (r->piena - 0.55) / 0.45); riga(i++, std::string(n) + ": dolcezza al centro", cento(r->curva), true, r->curva / 0.95);
      if (i == 3) riga(i++, "Sterzo: prontezza", q.prontezza > 0 ? virgola(q.prontezza, 0) + " corse/s" : "immediata", true, q.prontezza / 20);
    }
    riga(10, "Grilletti", q.grilletti_a_scatto ? "a scatto" : "si dosano", true);
    y += 8;
    static constexpr const char* AIUTO[] = {"Quanto si muove la leva prima che le ruote girino. Più bassa è, più il centro è vivo; troppo bassa, l'auto tira da sola.", "A quanta corsa si arriva a tutto sterzo.", "Quanto è dolce lo sterzo vicino al centro: a zero è lineare.", "Quanto in fretta lo sterzo segue la leva. Le mani vere arrivano a circa due giri di volante al secondo."};
    a_capo(t, f_.medio, 42, y, riga_ < 4 ? AIUTO[riga_] : riga_ == 10 ? "A scatto: gas e freno salgono a tempo, come con la tastiera. Serve ai pad con grilletti tutto o niente." : riga_ < 7 ? "Il gas si dosa: in uscita di curva mezzo grilletto vale più di tutto." : "Il freno si dosa: poco prima del bloccaggio si ferma meglio.", 430, SPENTO, 17);
  } else {
    const std::pair<const char*, double> v[] = {{"Forza generale", q.vibra}, {"Motore, limitatore, cambiate", q.vibra_motore}, {"Fondo e gomme a terra", q.vibra_fondo}, {"Perdita di aderenza", q.vibra_gomme}, {"Urti e lamiere", q.vibra_urti}};
    for (int i = 0; i < 5; ++i) riga(i, v[i].first, cento(v[i].second), true, v[i].second);
    riga(5, "Prova la vibrazione", "", false);
    y += 10;
    a_capo(t, f_.medio, 42, y, "La vibrazione nasce dalla fisica: la ghiaia trema quando la ruota la morde, il limitatore ronza, una gomma sgonfia batte a ogni giro. Sui pad che hanno motori nei grilletti, la ruota che blocca si sente sotto il dito che frena e quella che pattina sotto il gas.", 430, SPENTO, 17);
  }
  // a destra il gamepad, vivo
  const Fonte sc = pagina_ == 1 ? q.di(static_cast<Azione>(riga_))[0] : Fonte::nessuna, al = pagina_ == 1 ? q.di(static_cast<Azione>(riga_))[1] : Fonte::nessuna;
  lastra(t, 502, 50, 434, 312);
  disegna_pad(t, f_, 719, 218, q.famiglia, b_.stato, sc, al, tempo_);
  f_.medio.disegna(t, 719, 338, q.nome, CHIARO, Allinea::centro, NERO);
  lastra(t, 502, 368, 434, 126);
  const auto barra = [&](int yy, const char* n, double grezza, double esce, bool doppia) {
    f_.medio.disegna(t, 518, yy, n, CHIARO);
    const int bx = 578, bw = 216;
    t.rettangolo(bx, yy + 1, bw, 11, tinta(GRIGIO, 1));
    if (doppia) { const int m = bx + bw / 2, w = static_cast<int>(std::fabs(esce) * bw / 2); t.rettangolo(esce > 0 ? m : m - w, yy + 1, w, 11, tinta(ARANCIO, 10)); t.rettangolo(m, yy - 1, 1, 15, tinta(GRIGIO, 9)); t.rettangolo(m + static_cast<int>(grezza * bw / 2) - 1, yy - 2, 3, 17, tinta(GRIGIO, 14)); }
    else { t.rettangolo(bx, yy + 1, static_cast<int>(esce * bw), 11, tinta(ARANCIO, 10)); t.rettangolo(bx + static_cast<int>(grezza * (bw - 2)), yy - 2, 3, 17, tinta(GRIGIO, 14)); }
  };
  const double ls = Lettore::forza(b_.stato, q, Azione::sterza_dx) - Lettore::forza(b_.stato, q, Azione::sterza_sx);
  barra(382, "sterzo", ls, lettore_.sterzo, true); barra(408, "gas", Lettore::forza(b_.stato, q, Azione::gas), lettore_.gas, false); barra(434, "freno", Lettore::forza(b_.stato, q, Azione::freno), lettore_.freno, false);
  f_.piccolo.disegna(t, 518, 462, "barra bianca: il comando", SPENTO); f_.piccolo.disegna(t, 518, 475, "arancio: che cosa arriva all'auto", SPENTO);
  {                                                // la curva di risposta
    const Risposta& r = pagina_ == 2 && riga_ >= 7 && riga_ < 10 ? q.freno : pagina_ == 2 && riga_ >= 4 && riga_ < 7 ? q.gas : q.sterzo;
    const double ora = &r == &q.freno ? Lettore::forza(b_.stato, q, Azione::freno) : &r == &q.gas ? Lettore::forza(b_.stato, q, Azione::gas) : std::fabs(ls);
    const int gx = 818, gy = 480, l = 100;
    t.rettangolo(gx, gy - l, l, l, tinta(GRIGIO, 1)); t.cornice(gx - 1, gy - l - 1, l + 2, l + 2, tinta(GRIGIO, 6));
    for (int i = 1; i < 4; ++i) { t.rettangolo(gx + i * 25, gy - l, 1, l, tinta(GRIGIO, 3)); t.rettangolo(gx, gy - i * 25, l, 1, tinta(GRIGIO, 3)); }
    double prima = 0;
    for (int i = 0; i < l; ++i) { const double v = r.di((i + 0.5) / l) * (l - 2); t.linea(gx + i, gy - 1 - prima, gx + i, gy - 1 - v, tinta(ARANCIO, 12), 2); prima = v; }
    t.disco(gx + ora * (l - 1), gy - 1 - r.di(ora) * (l - 2), 3.4, BIANCO);
  }
  const auto pannello = [&](const std::string& a, const std::string& b, const std::string& c, double pieno) {
    lastra(t, 180, 190, 600, 150); t.cornice(180, 190, 600, 150, tinta(ARANCIO, 9));
    f_.grande.disegna(t, 480, 208, a, ORO, Allinea::centro, NERO); f_.medio.disegna(t, 480, 246, b, BIANCO, Allinea::centro); f_.medio.disegna(t, 480, 268, c, CHIARO, Allinea::centro);
    if (pieno >= 0) { t.rettangolo(280, 300, 400, 10, tinta(GRIGIO, 2)); t.rettangolo(280, 300, static_cast<int>(400 * std::clamp(pieno, 0.0, 1.0)), 10, tinta(ARANCIO, 11)); }
  };
  if (taratura_ == 1) pannello("Appoggia il gamepad e non toccarlo", "Misuro dove stanno le levette e i grilletti da fermi.", "", taratura_t_ / 3);
  else if (taratura_ == 2) pannello("Gira le levette fino in fondo, poi premi i grilletti", misura_.completa() ? "Fatto: ancora un giro per sicurezza." : std::string("manca: ") + (std::min(misura_.fondo_sx, misura_.fondo_dx) <= 0.7f ? "levette a destra e a sinistra" : misura_.lt <= 0.7f ? "grilletto sinistro" : "grilletto destro"), "INVIO per finire adesso, ESC per rinunciare", (std::min(1.0f, misura_.fondo_sx) + std::min(1.0f, misura_.fondo_dx) + std::min(1.0f, misura_.lt) + std::min(1.0f, misura_.rt)) / 4);
  else if (lezione_) pannello("Premi " + std::string(corso_.domanda()), "comando " + std::to_string(corso_.passo() + 1) + " di " + std::to_string(Lezione::quanti()), "SPAZIO se non c'è, ESC per smettere", static_cast<double>(corso_.passo()) / Lezione::quanti());
  const auto manca = q.scoperte();
  const std::string sotto = ascolta_ ? "premi il comando per: " + std::string(nome(static_cast<Azione>(riga_))) + "     ESC: rinuncia"
                            : pagina_ == 1 ? "TAB o dorsali: pagina     frecce: scegli     " + scritte(b_.in_uso ? &q : nullptr).conferma + ": assegna     CANC o " + scritta(Fonte::ovest, q.famiglia) + ": togli     " + scritte(b_.in_uso ? &q : nullptr).indietro + ": fatto"
                                           : std::string(b_.in_uso ? "dorsali: pagina     croce: riga e valore     " : "TAB o dorsali: pagina     su e giù: riga     sinistra e destra: cambia     ") + scritte(b_.in_uso ? &q : nullptr).conferma + ": esegui     " + scritte(b_.in_uso ? &q : nullptr).indietro + ": fatto";
  f_.piccolo.disegna(t, LARGO / 2, 520, sotto, CHIARO, Allinea::centro);
  if (avviso_t_ > 0) f_.medio.disegna(t, LARGO / 2, 501, avviso_, ORO, Allinea::centro, NERO);
  else if (!manca.empty()) f_.medio.disegna(t, LARGO / 2, 501, std::string("manca un tasto per: ") + nome(manca[0]), tinta(ROSSO, 12), Allinea::centro, NERO);
}

#include "gioco_impostazioni.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

#include "cornici.hpp"
#include "piattaforma/quadro.hpp"

using namespace grafica;
using namespace cornici;
using comandi::Fonte;

namespace impostazioni {
namespace {
const std::vector<const char*> SINO = {"no", "sì"};
constexpr const char* CENTO = "%";
}  // namespace

const std::vector<Riga>& righe() {
  static const std::vector<Riga> R = {
    // ---- video
    {V::intero, "video.intero", 0, "Schermo intero", "Il gioco occupa tutto lo schermo, senza bordi né barre. Si cambia anche giocando, con F11 o Alt e Invio.", 0, 1, 1, 0, "", SINO},
    {V::monitor, "video.monitor", 0, "Schermo", "Su quale schermo sta il gioco, se ce n'è più d'uno.", 0, 8, 1, 0, "", {}},
    {V::misura, "video.misura", 0, "Finestra", "Quanto è grande la finestra quando il gioco non è a schermo intero. Automatica: la più grande che lascia un po' di margine.", 0, 4, 1, 0, "", {"automatica", "960 x 540", "1440 x 810", "1920 x 1080", "ingrandita"}},
    {V::quadro, "video.quadro", 0, "Riempimento", "In proporzione: l'immagine riempie quanto può restando larga 16 e alta 9. Stirata: riempie tutto, anche a costo di deformarsi. A multipli interi: ogni pixel è grande uguale agli altri, con una cornice nera attorno.", 0, 2, 1, 0, "", {"in proporzione", "stirata su tutto", "a multipli interi"}},
    {V::punti, "video.punti", 0, "Pixel", "Puliti: bordi netti e tutti uguali, a qualunque grandezza. Netti: nessuna sfumatura, ma fuori dai multipli interi qualche riga viene più grossa. Morbidi: tutto sfumato, come su un vecchio televisore.", 0, 2, 1, 0, "", {"puliti", "netti", "morbidi"}},
    {V::righe, "video.righe", 0, "Righe del monitor", "Le righe scure fra una riga e l'altra di un monitor a tubo. Servono almeno tre pixel dello schermo ogni due del gioco: in una finestra più piccola non si vedono.", 0, 2, 1, 0, "", {"no", "leggere", "marcate"}},
    {V::vsync, "video.vsync", 0, "Sincronia verticale", "I quadri aspettano lo schermo: niente strappi nell'immagine. Senza, i comandi rispondono un soffio prima.", 0, 1, 1, 1, "", SINO},
    {V::limite, "video.limite", 0, "Quadri al secondo", "Un limite tiene il computer più fresco e silenzioso. La fisica fa sempre gli stessi passi, quanti che siano i quadri.", 0, 5, 1, 0, "", {"senza limite", "30", "60", "75", "120", "144"}},
    {V::luce, "video.luce", 0, "Luminosità", "Quanto è chiara l'immagine. Per le gare di notte su uno schermo scuro.", 50, 150, 5, 100, CENTO, {}},
    {V::contrasto, "video.contrasto", 0, "Contrasto", "La distanza fra i chiari e gli scuri.", 50, 150, 5, 100, CENTO, {}},
    {V::saturazione, "video.saturazione", 0, "Saturazione", "Quanto sono accesi i colori: a zero il gioco è in bianco e nero.", 0, 200, 5, 100, CENTO, {}},
    {V::gamma, "video.gamma", 0, "Gamma", "Schiarisce o scurisce i toni di mezzo, lasciando fermi il bianco e il nero.", 50, 200, 5, 100, CENTO, {}},
    {V::occhi, "video.occhi", 0, "Colori più distinguibili", "Per chi confonde certi colori: sposta le differenze dove si vedono. Aiuta con le spie, le note del navigatore e le barre verdi e rosse.", 0, 3, 1, 0, "", {"no", "rosso debole", "verde debole", "blu debole"}},
    {V::fumo, "video.fumo", 0, "Fumo, polvere e spruzzi", "Meno nuvole: si vede meglio la strada, e il computer fatica meno. Il fumo di un guasto si vede sempre.", 0, 2, 1, 1, "", {"poco", "normale", "tanto"}},
    {V::contaquadri, "video.contaquadri", 0, "Conta dei quadri", "In un angolo, quanti quadri al secondo si disegnano e in quanto tempo.", 0, 1, 1, 0, "", SINO},
    // ---- audio
    {V::generale, "audio.generale", 1, "Volume generale", "Tutto insieme. Cambiando una voce di questa pagina si sente un assaggio del suo suono.", 0, 100, 5, 100, CENTO, {}},
    {V::motore, "audio.motore", 1, "Motore e scarico", "Il motore della propria auto, col turbo se c'è.", 0, 150, 5, 100, CENTO, {}},
    {V::gomme, "audio.gomme", 1, "Gomme e strada", "Lo stridio quando si è al limite, il rotolio, la ghiaia. Dice quanta presa resta: conviene sentirlo bene.", 0, 150, 5, 100, CENTO, {}},
    {V::vento, "audio.vento", 1, "Vento", "L'aria contro l'auto, sempre più forte con la velocità.", 0, 150, 5, 100, CENTO, {}},
    {V::urti, "audio.urti", 1, "Urti e guasti", "Botte, vetri, lamiera che striscia, vapore, gomme a terra.", 0, 150, 5, 100, CENTO, {}},
    {V::pioggia, "audio.pioggia", 1, "Pioggia e tuoni", "La pioggia sul tetto, l'acqua sotto le ruote, i tergicristalli e i tuoni.", 0, 150, 5, 100, CENTO, {}},
    {V::folla, "audio.folla", 1, "Pubblico e natura", "La gente, gli animali, il mare, la città: ciò che vive attorno alla pista.", 0, 150, 5, 100, CENTO, {}},
    {V::rivale, "audio.rivale", 1, "L'altra auto", "Il motore di chi corre contro: dice dov'è anche quando non si vede.", 0, 150, 5, 100, CENTO, {}},
    {V::squilli, "audio.squilli", 1, "Squillo degli obiettivi", "Le campanelle quando si raggiunge un obiettivo.", 0, 150, 5, 100, CENTO, {}},
    {V::stereo, "audio.stereo", 1, "Stereo", "L'altra auto si sente dalla sua parte. Senza, tutto esce uguale da destra e da sinistra: per chi sente da un orecchio solo, o ascolta da un solo altoparlante.", 0, 1, 1, 1, "", SINO},
    {V::sfondo, "audio.sfondo", 1, "Anche in secondo piano", "Il suono continua quando si passa a un'altra finestra.", 0, 1, 1, 0, "", SINO},
    // ---- comandi
    {V::gamepad, "", 2, "Gamepad", "Profili pronti e propri, ogni tasto, levette, pedali e vibrazione. Si apre la sua schermata.", 0, 0, 1, 0, "", {}, true},
    {V::prontezza, "tastiera.sterzo", 2, "Tastiera: volante", "Con che prontezza gira il volante quando si tiene premuta una freccia. Più lento è più dolce, più svelto è più nervoso. Cambia le mani, non l'auto.", 30, 200, 5, 100, CENTO, {}},
    {V::ritorno, "tastiera.ritorno", 2, "Tastiera: ritorno al centro", "Con che prontezza il volante si raddrizza quando si lascia la freccia, o si passa all'altra.", 30, 200, 5, 100, CENTO, {}},
    {V::pedali, "tastiera.pedali", 2, "Tastiera: pedali", "In quanto tempo gas e freno arrivano a fondo corsa. Più lento aiuta a non far pattinare le ruote.", 30, 200, 5, 100, CENTO, {}},
    // ---- strumenti
    {V::strumenti, "strumenti.tutti", 3, "Strumenti sullo schermo", "Tutti insieme. Spenti resta solo la strada, e il cruscotto dell'auto. Le voci qui sotto decidono che cosa si vede quando sono accesi.", 0, 1, 1, 1, "", SINO},
    {V::cronometro, "strumenti.cronometro", 3, "Cronometro", "Il tempo, le penalità e il migliore da battere. In campionato, anche il posto.", 0, 1, 1, 1, "", SINO},
    {V::mappa, "strumenti.mappa", 3, "Mappa", "La pista dall'alto e quanta ne è stata fatta.", 0, 1, 1, 1, "", SINO},
    {V::note, "strumenti.note", 3, "Navigatore", "Le note su curve, salti e acrobazie, con la velocità giusta per affrontarli.", 0, 1, 1, 1, "", SINO},
    {V::tachimetro, "strumenti.tachimetro", 3, "Contagiri e velocità", "Nelle viste da fuori: giri, marcia e velocità. Dal posto di guida si legge il cruscotto.", 0, 1, 1, 1, "", SINO},
    {V::spinte, "strumenti.spinte", 3, "Accelerazioni", "Il cerchio che mostra dove spinge l'auto, e con quanti g.", 0, 1, 1, 1, "", SINO},
    {V::guasti, "strumenti.guasti", 3, "Stato dei danni", "La sagoma dell'auto coi pezzi colorati, e la notizia di ciò che si rompe.", 0, 1, 1, 1, "", SINO},
    {V::cielo, "strumenti.cielo", 3, "Tempo e fondo", "Pioggia, nebbia e quanta presa c'è: solo quando il tempo non è bello.", 0, 1, 1, 1, "", SINO},
    {V::distacco, "strumenti.distacco", 3, "Distacco", "Quanto si è avanti o indietro rispetto all'avversario o al fantasma.", 0, 1, 1, 1, "", SINO},
    {V::radio, "strumenti.radio", 3, "Radio dell'avversario", "Il suo volto e ciò che dice.", 0, 1, 1, 1, "", SINO},
    {V::frecce, "strumenti.frecce", 3, "Frecce ai lati", "Avvertono quando l'altra auto è accanto e non si vede.", 0, 1, 1, 1, "", SINO},
    {V::spettacolo, "strumenti.spettacolo", 3, "Spettacolo", "Le acrobazie riconosciute dalla giuria, la serie aperta e i punti. Senza, si contano lo stesso: medaglie e primati si leggono nella scelta della pista.", 0, 1, 1, 1, "", SINO},
    {V::specchio, "strumenti.specchio", 3, "Specchietto", "Spento resta grigio, e il computer disegna una scena sola invece di due.", 0, 1, 1, 1, "", SINO},
    {V::annunci, "strumenti.annunci", 3, "Obiettivi raggiunti", "La notizia che scende dall'alto. Senza, gli obiettivi si guadagnano lo stesso e si leggono nel registro.", 0, 2, 1, 2, "", {"no", "solo nei menu", "sempre"}},
    // ---- viste
    {V::vista, "vista.quale", 4, "Vista", "Da dove si guida. È sempre l'ultima usata: in gara si cambia con i tasti da F1 a F5.", 0, 4, 1, 0, "", {"dal posto di guida", "da dietro", "dal cofano", "da bordo pista", "dall'elicottero"}},
    {V::campo, "vista.campo", 4, "Campo visivo", "Quanto mondo entra nel quadro. Più largo: si vede di più ai lati e sembra di andare più forte. Più stretto: la strada lontana è più vicina.", -20, 25, 1, 0, "gradi", {}},
    {V::testa, "vista.testa", 4, "Movimento della testa", "Dal posto di guida la testa segue accelerazioni e buche. A zero resta ferma: per chi soffre il mal d'auto.", 0, 200, 10, 100, CENTO, {}},
    {V::distanza, "vista.distanza", 4, "Da dietro: distanza", "Quanto è lontana la telecamera che insegue l'auto.", 60, 200, 5, 100, CENTO, {}},
    {V::quota, "vista.quota", 4, "Da dietro: altezza", "Quanto è alta la telecamera che insegue l'auto.", 50, 200, 5, 100, CENTO, {}},
    // ---- gioco
    {V::velocita, "gioco.velocita", 5, "Velocità di gioco", "Quanto corre il tempo. La fisica è sempre la stessa, passo per passo: cambia solo quanto se ne ha per pensare. Sotto il 100% i tempi si tengono a parte, e obiettivi e sfide non contano; dal 100% in su è una corsa vera. In campionato non si scende sotto il 100%.", 30, 200, 5, 100, CENTO, {}},
    {V::lingua, "", 5, "Lingua", "L'italiano è del gioco; le altre sono mod di parole, che si accendono e si spengono da qui. Chi vuole ne scrive una nuova: la guida è nella schermata Mod.", 0, 40, 1, 0, "", {}},
    {V::danni, "", 5, "Danni", "Quanto si rompe l'auto. Spenti: niente. Solo a vista: si ammacca, ma va come prima. Ridotti: la meccanica perdona di più. Reali: ogni colpo ha le sue conseguenze.", 0, 3, 1, 3, "", {"spenti", "solo a vista", "ridotti", "reali"}},
    {V::vita, "", 5, "Pubblico e animali", "Quanta gente e quanti animali ci sono attorno alla pista. Meno ce n'è, meno lavora il computer.", 0, 2, 1, 2, "", {"nessuno", "pochi", "tutti"}},
    {V::fantasma, "", 5, "Fantasma", "Contro quale propria corsa si gira quando si è da soli.", 0, 2, 1, 1, "", {"nessuno", "la mia migliore con quest'auto", "la migliore su quella pista"}},
    {V::cambio, "aiuti.cambio", 5, "Cambio automatico", "Le marce salgono e scendono da sole. Nelle undici auto il cambio è quello vero: a mano si va più forte.", 0, 1, 1, 1, "", SINO},
    {V::abs, "aiuti.abs", 5, "Antibloccaggio dei freni", "Le ruote non si bloccano nemmeno frenando a fondo, anche sulle auto che non ce l'hanno.", 0, 1, 1, 1, "", SINO},
    {V::trazione, "aiuti.trazione", 5, "Controllo della trazione", "Toglie gas quando le ruote pattinano.", 0, 1, 1, 1, "", SINO},
    {V::sterzo, "aiuti.sterzo", 5, "Sterzo assistito", "Alza il volante quando le gomme davanti non tengono più, e tiene la strada negli avvitamenti.", 0, 1, 1, 1, "", SINO},
    {V::rimetti, "gioco.rimetti", 5, "Dopo un incidente", "Se aspettare la conferma o tornare in pista da soli. La penalità è la stessa.", 0, 2, 1, 0, "", {"si aspetta la conferma", "in pista dopo 2 secondi", "in pista dopo 4 secondi"}},
    {V::pausa, "gioco.pausa", 5, "Pausa da sola", "Se si passa a un'altra finestra mentre si guida, il gioco si ferma.", 0, 1, 1, 1, "", SINO},
    {V::mod, "", 5, "Mod", "Auto, piloti, piste, colori e parole fatti da altri o da sé. Si apre la loro schermata.", 0, 0, 1, 0, "", {}, true},
  };
  return R;
}
const Riga& riga(V v) { static const std::array<size_t, QUANTE> I = [] { std::array<size_t, QUANTE> a{}; for (size_t i = 0; i < righe().size(); ++i) a[static_cast<size_t>(righe()[i].v)] = i; return a; }(); return righe()[I[static_cast<size_t>(v)]]; }

const std::array<Azione, TASTI>& azioni() {
  static const std::array<Azione, TASTI> A = {{
    {T::sinistra, "sinistra", "Sterza a sinistra", "", "Left", "A"}, {T::destra, "destra", "Sterza a destra", "", "Right", "D"},
    {T::gas, "gas", "Gas", "", "Up", "W"}, {T::freno, "freno", "Freno", "Da fermi, tenendolo premuto, si va in retromarcia.", "Down", "S"},
    {T::mano, "mano", "Freno a mano", "Blocca le ruote dietro: per girarsi in poco spazio.", "Space", ""},
    {T::marcia_su, "marcia_su", "Marcia su", "Serve col cambio manuale.", "X", "E"}, {T::marcia_giu, "marcia_giu", "Marcia giù", "Serve col cambio manuale.", "Z", "Q"},
    {T::rimetti, "rimetti", "Rimetti in pista", "Costa cinque secondi.", "R", "Backspace"},
    {T::vista, "vista", "Vista successiva", "Da F1 a F5 si sceglie direttamente.", "C", ""},
    {T::dietro, "dietro", "Guarda dietro", "", "V", ""}, {T::guarda_sx, "guarda_sinistra", "Guarda a sinistra", "", ",", ""}, {T::guarda_dx, "guarda_destra", "Guarda a destra", "", ".", ""},
    {T::pausa, "pausa", "Pausa", "Anche Esc.", "P", "Pause"},
    {T::rivedi, "rivedi", "Rivedi la corsa", "Apre il replay: dagli ultimi secondi, o dall'inizio se la corsa è finita.", "T", ""},
    {T::danni, "danni", "Scheda dei danni e telemetria", "", "G", ""}, {T::dati, "strumenti", "Strumenti sullo schermo", "", "H", ""}, {T::note, "note", "Navigatore", "", "N", ""}, {T::specchio, "specchietto", "Specchietto", "", "B", ""},
    {T::fantasma, "fantasma", "Fantasma", "Lo mostra o lo nasconde.", "F", ""},
    {T::piano, "piano", "Rallenta il gioco", "Dieci per cento alla volta. Sotto il 100% i tempi si tengono a parte.", "Keypad -", "["}, {T::svelto, "svelto", "Accelera il gioco", "Dieci per cento alla volta.", "Keypad +", "]"},
    {T::cambio, "cambio", "Cambio automatico", "Lo accende o lo spegne.", "F6", ""}, {T::abs, "abs", "Antibloccaggio dei freni", "Lo accende o lo spegne.", "F7", ""}, {T::trazione, "trazione", "Controllo della trazione", "Lo accende o lo spegne.", "F8", ""}, {T::sterzo, "sterzo", "Sterzo assistito", "Lo accende o lo spegne.", "F9", ""},
    {T::muto, "muto", "Muto", "", "M", ""}, {T::schermo, "schermo", "Schermo intero", "Vale in tutto il gioco. Anche Alt e Invio.", "F11", ""}, {T::quadro, "riempimento", "Riempimento dello schermo", "Passa da un modo all'altro. Vale in tutto il gioco.", "F10", ""}, {T::foto, "fotografia", "Fotografia", "Salva il quadro nella cartella del gioco. Vale in tutto il gioco.", "F12", ""},
  }};
  return A;
}
bool riservato(const std::string& t) { static constexpr const char* R[] = {"Escape", "Return", "Keypad Enter", "F1", "F2", "F3", "F4", "F5"}; return std::any_of(std::begin(R), std::end(R), [&](const char* q) { return t == q; }); }
std::string detto(const std::string& t) {
  static const std::map<std::string, std::string> N = {{"Up", "Su"}, {"Down", "Giù"}, {"Left", "Sinistra"}, {"Right", "Destra"}, {"Space", "Spazio"}, {"Return", "Invio"}, {"Escape", "Esc"}, {"Left Shift", "Maiusc sin."}, {"Right Shift", "Maiusc des."}, {"Left Ctrl", "Ctrl sin."}, {"Right Ctrl", "Ctrl des."}, {"Left Alt", "Alt"}, {"Right Alt", "AltGr"},
    {"CapsLock", "Bloc Maiusc"}, {"Delete", "Canc"}, {"Insert", "Ins"}, {"Home", "Inizio"}, {"End", "Fine"}, {"PageUp", "PagSu"}, {"PageDown", "PagGiù"}, {"Pause", "Pausa"}, {"PrintScreen", "Stamp"}, {"ScrollLock", "Bloc Scorr"}};
  if (const auto i = N.find(t); i != N.end()) return i->second;
  if (t.rfind("Keypad ", 0) == 0) return "Tn " + t.substr(7);
  return t;
}

void Tastiera::serie() { for (const auto& a : azioni()) k[static_cast<size_t>(a.t)] = {a.primo, a.secondo}; }
T Tastiera::metti(T t, size_t c, const std::string& tasto) {
  T di_chi = T::quante;
  if (!tasto.empty()) for (size_t i = 0; i < TASTI; ++i) for (size_t j = 0; j < 2; ++j) if (k[i][j] == tasto && !(i == static_cast<size_t>(t) && j == c)) { k[i][j].clear(); if (i != static_cast<size_t>(t)) di_chi = static_cast<T>(i); }
  k[static_cast<size_t>(t)][c & 1] = tasto;
  return di_chi;
}

Valori::Valori() { for (const auto& r : righe()) v[static_cast<size_t>(r.v)] = r.serie; }
void Valori::metti(V x, int n) { const auto& r = riga(x); v[static_cast<size_t>(x)] = std::clamp(n, r.da, r.a); }
bool Valori::leggi(const std::string& l) {
  if (l.rfind("tasto.", 0) == 0) {
    std::istringstream i(l.substr(6));
    std::string chi, a, b;
    std::getline(i, chi, '\t'); std::getline(i, a, '\t'); std::getline(i, b, '\t');
    for (const auto& q : azioni()) if (chi == q.chiave) {
      auto& k = tasti.k[static_cast<size_t>(q.t)];
      k = {riservato(a) || a.size() > 32 ? "" : a, riservato(b) || b.size() > 32 ? "" : b};
      return true;
    }
    return false;
  }
  std::istringstream i(l);
  std::string k; int n = 0;
  if (!(i >> k >> n)) return false;
  for (const auto& r : righe()) if (*r.chiave && k == r.chiave) { metti(r.v, n); return true; }
  return false;
}
std::string Valori::scrivi() const {
  std::ostringstream o;
  for (const auto& r : righe()) if (*r.chiave) o << r.chiave << ' ' << di(r.v) << '\n';
  for (const auto& a : azioni()) o << "tasto." << a.chiave << '\t' << tasti.di(a.t)[0] << '\t' << tasti.di(a.t)[1] << '\n';
  return o.str();
}

}  // namespace impostazioni

using namespace impostazioni;

namespace {
constexpr int X = 24, Y = 84, W = 572, RIGHE = 14, PASSO_Y = 27, H = RIGHE * PASSO_Y + 12, DX = 606, DW = 330;      // l'elenco, e a destra la spiegazione
constexpr int VX = X + 292, VW = 262;              // dove stanno i valori
constexpr int LX = 24, LY = 50, LH = 26, LW = 912 / static_cast<int>(PAGINE.size());
}  // namespace

SchermoImpostazioni::SchermoImpostazioni(const Caratteri& f, comandi::Banco& b, Mondo m) : f_(f), banco_(b), m_(std::move(m)) { componi(); }

void SchermoImpostazioni::apri(int p) { if (p >= 0) pagina_ = p % static_cast<int>(PAGINE.size()); voce_ = 0; ascolta_ = sicuro_ = trascina_ = false; avviso_t_ = 0; componi(); }

void SchermoImpostazioni::componi() {
  linee_.clear();
  for (size_t i = 0; i < righe().size(); ++i) if (righe()[i].pagina == pagina_) linee_.push_back({Che::voce, static_cast<int>(i), ""});
  if (pagina_ == 2) {
    const auto gruppo = [&](const char* n, T da, T a) { linee_.push_back({Che::titolo, 0, n}); for (int i = static_cast<int>(da); i <= static_cast<int>(a); ++i) linee_.push_back({Che::tasto, i, ""}); };
    gruppo("TASTI PER GUIDARE", T::sinistra, T::rimetti); gruppo("TASTI PER GUARDARE", T::vista, T::guarda_dx); gruppo("TASTI IN CORSA", T::pausa, T::svelto); gruppo("AIUTI E SCHERMO", T::cambio, T::foto);
  }
  linee_.push_back({Che::pagina_serie, 0, "Rimetti questa pagina com'era"});
  linee_.push_back({Che::tutto_serie, 0, "Rimetti tutto com'era"});
  voce_ = std::clamp(voce_, 0, static_cast<int>(linee_.size()) - 1);
}
bool SchermoImpostazioni::scegli(V v) { pagina_ = riga(v).pagina; componi(); for (size_t i = 0; i < linee_.size(); ++i) if (linee_[i].che == Che::voce && righe()[static_cast<size_t>(linee_[i].indice)].v == v) { voce_ = static_cast<int>(i); return true; } return false; }
bool SchermoImpostazioni::scegli(T q) { pagina_ = 2; componi(); for (size_t i = 0; i < linee_.size(); ++i) if (linee_[i].che == Che::tasto && linee_[i].indice == static_cast<int>(q)) { voce_ = static_cast<int>(i); return true; } return false; }

void SchermoImpostazioni::sposta(int verso) { const int n = static_cast<int>(linee_.size()); do voce_ = (voce_ + verso + n) % n; while (qui().che == Che::titolo); sicuro_ = false; }
void SchermoImpostazioni::volta(int verso) { const int n = static_cast<int>(PAGINE.size()); pagina_ = (pagina_ + verso + n) % n; voce_ = 0; colonna_ = 0; sicuro_ = false; componi(); }
int SchermoImpostazioni::prima() const { return std::clamp(voce_ - RIGHE / 2, 0, std::max(0, static_cast<int>(linee_.size()) - RIGHE)); }

int SchermoImpostazioni::massimo(const Riga& r) const { if (m_.scelte) if (const auto s = m_.scelte(r.v); !s.empty()) return static_cast<int>(s.size()) - 1; return r.a; }
std::string SchermoImpostazioni::valore(const Riga& r, int v) const {
  if (r.azione) return "apri";
  if (*r.unita) return (v > 0 && r.da < 0 ? "+" : "") + std::to_string(v) + (r.unita[0] == '%' ? "" : " ") + r.unita;
  if (m_.scelte) if (const auto s = m_.scelte(r.v); !s.empty()) return s[static_cast<size_t>(std::clamp(v, 0, static_cast<int>(s.size()) - 1))];
  return v >= 0 && v < static_cast<int>(r.scelte.size()) ? r.scelte[static_cast<size_t>(v)] : std::to_string(v);
}
std::string SchermoImpostazioni::nome_di(const std::string& t) const {
  if (t.empty()) return "-";
  const std::string mio = detto(t);
  if (mio != t || !m_.nome_tasto) return mio;      // lettere e segni dipendono dalla tastiera che si ha
  const std::string s = m_.nome_tasto(t);
  return s.empty() ? mio : s;
}

void SchermoImpostazioni::metti(int n) {
  const Riga& r = righe()[static_cast<size_t>(qui().indice)];
  if (r.azione) return;
  if (const std::string p = m_.fermo ? m_.fermo(r.v) : ""; !p.empty()) { di(p); return; }
  n = std::clamp(n, r.da, massimo(r));
  if (n != m_.leggi(r.v)) m_.imposta(r.v, n);
}
void SchermoImpostazioni::cambia(int verso) {
  const Linea& l = qui();
  if (l.che == Che::tasto) { colonna_ = verso > 0 ? 1 : 0; return; }
  if (l.che != Che::voce) return;
  const Riga& r = righe()[static_cast<size_t>(l.indice)];
  const int ora = m_.leggi(r.v), a = massimo(r);
  if (*r.unita) metti(ora + verso * r.passo);
  else metti(ora + verso > a ? r.da : ora + verso < r.da ? a : ora + verso);
}
void SchermoImpostazioni::riporta(const Linea& l) {
  if (l.che == Che::tasto) { for (size_t c = 0; c < 2; ++c) m_.tasti->metti(static_cast<T>(l.indice), c, c ? azioni()[static_cast<size_t>(l.indice)].secondo : azioni()[static_cast<size_t>(l.indice)].primo); m_.tasti_cambiati(); return; }
  if (l.che != Che::voce) return;
  const Riga& r = righe()[static_cast<size_t>(l.indice)];
  if (r.azione || (m_.fermo && !m_.fermo(r.v).empty())) return;
  if (m_.leggi(r.v) != r.serie) m_.imposta(r.v, r.serie);
}

void SchermoImpostazioni::conferma(Esito& e) {
  const Linea l = qui();
  switch (l.che) {
    case Che::voce: {
      const Riga& r = righe()[static_cast<size_t>(l.indice)];
      if (r.azione) { if (const std::string p = m_.fermo ? m_.fermo(r.v) : ""; !p.empty()) di(p); else e = r.v == V::mod ? Esito::mod : Esito::gamepad; }
      else if (!*r.unita) cambia(1);
      break;
    }
    case Che::tasto: if (banco_.in_uso) di("serve la tastiera: Invio, poi il tasto nuovo"); else ascolta_ = true; break;
    case Che::pagina_serie:
      for (const auto& q : linee_) if (q.che == Che::voce) riporta(q);
      if (pagina_ == 2) { m_.tasti->serie(); m_.tasti_cambiati(); }
      di("questa pagina è com'era all'inizio");
      break;
    case Che::tutto_serie:
      if (!sicuro_) { sicuro_ = true; di("sicuro? Conferma ancora una volta"); break; }
      sicuro_ = false;
      for (const auto& r : righe()) riporta({Che::voce, static_cast<int>(&r - righe().data()), ""});
      m_.tasti->serie(); m_.tasti_cambiati();
      di("tutto è com'era all'inizio");
      break;
    case Che::titolo: break;
  }
}

SchermoImpostazioni::Esito SchermoImpostazioni::passo(const Tasti& t, double dt) {
  tempo_ += dt; avviso_t_ = std::max(0.0, avviso_t_ - dt);
  Esito e = Esito::resta;
  if (ascolta_) {                                  // il prossimo tasto è quello giusto
    if (t.colpo(Fonte::est) || t.mouse.premuto) { ascolta_ = false; return e; }
    if (t.battuti.empty()) return e;
    const std::string k = t.battuti.front();
    const T q = static_cast<T>(qui().indice);
    if (k == "Escape") { ascolta_ = false; return e; }
    if (k == "Delete") { ascolta_ = false; m_.tasti->metti(q, colonna_, ""); m_.tasti_cambiati(); di("tolto"); return e; }
    if (riservato(k)) { di(detto(k) + " serve al gioco: sceglierne un altro"); return e; }
    ascolta_ = false;
    const T di_chi = m_.tasti->metti(q, colonna_, k);
    m_.tasti_cambiati();
    di(di_chi == T::quante ? nome_di(k) + ": fatto" : nome_di(k) + " prima serviva a: " + azioni()[static_cast<size_t>(di_chi)].nome);
    return e;
  }
  const auto sopra = [&](int x, int y, int w, int h) { return t.mouse.x >= x && t.mouse.x < x + w && t.mouse.y >= y && t.mouse.y < y + h; };
  if (t.su) sposta(-1);
  if (t.giu) sposta(1);
  if (t.battuto("PageUp") || t.colpo(Fonte::lb) || (t.maiusc && t.battuto("Tab"))) volta(-1);
  else if (t.battuto("PageDown") || t.colpo(Fonte::rb) || t.battuto("Tab")) volta(1);
  else if (t.sinistra) cambia(-1);
  else if (t.destra) cambia(1);
  else if (t.battuto("Delete") || t.colpo(Fonte::back)) { riporta(qui()); }
  if (t.mouse.rotella) { const int v = std::clamp(voce_ - t.mouse.rotella, 0, static_cast<int>(linee_.size()) - 1); if (linee_[static_cast<size_t>(v)].che == Che::titolo) sposta(t.mouse.rotella > 0 ? -2 : 2); else voce_ = v; }
  if (!t.mouse.tenuto) trascina_ = false;
  bool clic = false;
  if (t.mouse.premuto) {
    for (int i = 0; i < static_cast<int>(PAGINE.size()); ++i) if (sopra(LX + i * LW, LY, LW - 4, LH) && i != pagina_) { volta(i - pagina_); return e; }
    const int da = prima();
    for (int i = 0; i < RIGHE && da + i < static_cast<int>(linee_.size()); ++i) if (sopra(X + 6, Y + 6 + i * PASSO_Y, W - 12, PASSO_Y) && linee_[static_cast<size_t>(da + i)].che != Che::titolo) {
      if (voce_ != da + i) sicuro_ = false;
      const int yy = Y + 6 + i * PASSO_Y;
      voce_ = da + i;
      const Linea& l = qui();
      if (l.che == Che::voce) {
        const Riga& r = righe()[static_cast<size_t>(l.indice)];
        if (r.azione) clic = true;
        else if (sopra(VX - 24, yy, 24, PASSO_Y)) cambia(-1);
        else if (sopra(VX + VW, yy, 26, PASSO_Y)) cambia(1);
        else if (*r.unita && sopra(VX, yy, VW, PASSO_Y)) trascina_ = true;
        else if (sopra(VX, yy, VW, PASSO_Y)) cambia(1);
      } else if (l.che == Che::tasto) { if (t.mouse.x >= VX) { colonna_ = t.mouse.x < VX + VW / 2 ? 0 : 1; clic = true; } } else clic = true;
      break;
    }
  }
  if (trascina_ && qui().che == Che::voce) { const Riga& r = righe()[static_cast<size_t>(qui().indice)]; const double q = std::clamp((t.mouse.x - VX - 8) / static_cast<double>(VW - 86), 0.0, 1.0); metti(r.da + static_cast<int>(std::lround(q * (r.a - r.da) / r.passo)) * r.passo); }
  if (t.conferma || clic) conferma(e);
  else if (t.indietro) e = Esito::esci;
  return e;
}

// ---- disegno -------------------------------------------------------------------------------------------------------
// Una figura accanto alla spiegazione: com'è messa l'immagine nello schermo, i colori ritoccati, dove sta la telecamera.
void SchermoImpostazioni::figura(Tela& t, const Riga& r, int x, int y, int w) const {
  const auto leggi = [&](V v) { return m_.leggi(v); };
  if (r.v == V::quadro || r.v == V::punti || r.v == V::righe || r.v == V::intero || r.v == V::misura) {
    const int mw = 224, mh = 140, mx = x + (w - mw) / 2;                    // un monitor 16:10, dove i tre modi si distinguono
    t.rettangolo(mx - 7, y - 7, mw + 14, mh + 14, tinta(GRIGIO, 3)); t.cornice(mx - 7, y - 7, mw + 14, mh + 14, tinta(GRIGIO, 7)); t.rettangolo(mx, y, mw, mh, NERO);
    t.rettangolo(mx + mw / 2 - 14, y + mh + 7, 28, 9, tinta(GRIGIO, 4)); t.rettangolo(mx + mw / 2 - 40, y + mh + 16, 80, 4, tinta(GRIGIO, 6));
    const bool tutto = r.v == V::quadro || leggi(V::intero) || leggi(V::misura) == 4;      // i modi di riempire si vedono a schermo intero
    const int fw = tutto ? mw : 168, fh = tutto ? mh : 95, fx = mx + (mw - fw) / 2, fy = y + (mh - fh) / 2;
    if (!tutto) t.cornice(fx - 1, fy - 1, fw + 2, fh + 2, tinta(GRIGIO, 9));
    double sx = fw / 160.0, sy = fh / 90.0;
    const int modo = leggi(V::quadro);
    if (modo != Quadro::stirata) sx = sy = std::min(sx, sy);
    if (modo == Quadro::intera) sx = sy = std::floor(sx);
    const int iw = static_cast<int>(160 * sx), ih = static_cast<int>(90 * sy), ix = fx + (fw - iw) / 2, iy = fy + (fh - ih) / 2;
    for (int j = 0; j < ih; ++j) for (int i = 0; i < iw; ++i) {
      const double u = i / static_cast<double>(iw) * 160 - 80, v = j / static_cast<double>(ih) * 90 - 38;
      std::uint8_t c = v < 0 ? tono(CIELO, static_cast<float>(12 + v * 0.10), i, j) : tono(PRATO, static_cast<float>(5 + v * 0.08), i, j);
      if (v >= 0 && std::fabs(u) < 4 + v * 1.3) c = tono(GRIGIO, static_cast<float>(5 + v * 0.05), i, j);
      if (v >= 0 && std::fabs(u) < 0.5 + v * 0.05 && static_cast<int>(200 / (v + 4)) % 3 == 0) c = tinta(GRIGIO, 14);
      if (v > 22 && v < 44 && std::fabs(u) < 17 - (v < 30 ? 5 : 0)) c = v < 30 ? tinta(VETRO, 5) : tinta(ROSSO, 9);
      if (v > 40 && v < 48 && std::fabs(std::fabs(u) - 12) < 4) c = NERO;
      if (leggi(V::righe) && j % 3 == 2) c = static_cast<std::uint8_t>((c & 0xF0) | std::max(0, (c & 15) - (leggi(V::righe) == 2 ? 5 : 2)));
      t.riga(iy + j)[ix + i] = c;
    }
  } else if (r.v == V::luce || r.v == V::contrasto || r.v == V::saturazione || r.v == V::gamma || r.v == V::occhi) {
    static constexpr Rampa Q[] = {GRIGIO, ROSSO, ARANCIO, VERDE, BLU, ROSA};
    for (int a = 0; a < 6; ++a) for (int l = 0; l < 16; ++l) t.rettangolo(x + 8 + l * (w - 16) / 16, y + a * 22, (w - 16) / 16, 20, tinta(Q[a], l));
    f_.piccolo.disegna(t, x + w / 2, y + 140, "le caselle a sinistra devono appena distinguersi dal nero", SPENTO, Allinea::centro);
  } else if (r.v == V::campo || r.v == V::distanza || r.v == V::quota) {      // dall'alto il cono, di lato la telecamera
    const double cx = x + w / 2.0, cy = y + 120;
    if (r.v == V::campo) {
      const double a = (80 + leggi(V::campo)) * nucleo::PI / 360;
      t.poligono({{cx, cy}, {cx - std::sin(a) * 128, cy - std::cos(a) * 128}, {cx, cy - 140.0}, {cx + std::sin(a) * 128, cy - std::cos(a) * 128}}, tinta(VETRO, 4));
      t.rettangolo(static_cast<int>(cx) - 11, static_cast<int>(cy) - 18, 22, 44, tinta(ROSSO, 8)); t.rettangolo(static_cast<int>(cx) - 9, static_cast<int>(cy) - 6, 18, 18, tinta(VETRO, 6));
    } else {
      const double d = 80 * leggi(V::distanza) / 100.0, q = 30 * leggi(V::quota) / 100.0, ax = x + w - 90.0, ay = y + 118;
      t.rettangolo(x + 10, static_cast<int>(ay) + 13, w - 20, 2, tinta(GRIGIO, 7));
      t.linea(ax - 10 - d, ay - q - 8, ax + 10, ay - 8, tinta(VETRO, 8), 1);
      t.rettangolo(static_cast<int>(ax) - 20, static_cast<int>(ay) - 6, 52, 13, tinta(ROSSO, 9)); t.rettangolo(static_cast<int>(ax) - 8, static_cast<int>(ay) - 15, 24, 9, tinta(VETRO, 7)); t.disco(ax - 10, ay + 8, 6, NERO); t.disco(ax + 22, ay + 8, 6, NERO);
      t.rettangolo(static_cast<int>(ax - 22 - d), static_cast<int>(ay - q) - 14, 14, 11, tinta(GRIGIO, 11)); t.rettangolo(static_cast<int>(ax - 9 - d), static_cast<int>(ay - q) - 11, 5, 5, tinta(VETRO, 11));
    }
  } else if (r.v == V::velocita) {
    const double cx = x + w / 2.0, cy = y + 66;
    t.disco(cx, cy, 58, tinta(GRIGIO, 2)); t.anello(cx, cy, 55, 58, tinta(GRIGIO, 8));
    for (int i = 0; i < 12; ++i) { const double a = i * nucleo::PI / 6; t.linea(cx + std::sin(a) * 46, cy - std::cos(a) * 46, cx + std::sin(a) * 52, cy - std::cos(a) * 52, tinta(GRIGIO, 11), 2); }
    const double a = std::fmod(tempo_ * leggi(V::velocita) / 100.0, 4) * nucleo::PI / 2;      // un giro ogni quattro secondi veri, al cento per cento
    t.linea(cx, cy, cx + std::sin(a) * 42, cy - std::cos(a) * 42, ORO, 3); t.disco(cx, cy, 4, ORO);
  }
}

void SchermoImpostazioni::disegna(Tela& t, const Scritte& sc) const {
  t.sfuma(0, 0, LARGO, ALTO, GRIGIO, 2.6, 0.8);
  f_.titolo.disegna(t, 32, 16, "IMPOSTAZIONI", ORO, Allinea::sinistra, NERO);
  for (int i = 0; i < static_cast<int>(PAGINE.size()); ++i) {
    const int x = LX + i * LW;
    t.rettangolo(x, LY, LW - 4, LH, NERO); t.sfuma(x + 1, LY + 1, LW - 6, LH - 2, i == pagina_ ? ARANCIO : GRIGIO, i == pagina_ ? 6 : 4, i == pagina_ ? 4 : 2.4);
    f_.medio.disegna(t, x + (LW - 4) / 2, LY + 8, PAGINE[static_cast<size_t>(i)], i == pagina_ ? BIANCO : CHIARO, Allinea::centro);
  }
  lastra(t, X, Y, W, H);
  const int n = static_cast<int>(linee_.size()), da = prima();
  for (int i = 0; i < RIGHE && da + i < n; ++i) {
    const Linea& l = linee_[static_cast<size_t>(da + i)];
    const int y = Y + 6 + i * PASSO_Y;
    const bool q = da + i == voce_;
    if (l.che == Che::titolo) { f_.piccolo.disegna(t, X + 16, y + 12, l.testo, ORO); t.rettangolo(X + 16, y + 23, W - 32, 1, tinta(GRIGIO, 5)); continue; }
    if (q) t.rettangolo(X + 6, y, W - 12, PASSO_Y - 2, tinta(ARANCIO, 5));
    if (l.che == Che::tasto) {
      f_.medio.disegna(t, X + 18, y + 8, azioni()[static_cast<size_t>(l.indice)].nome, q ? BIANCO : CHIARO);
      for (size_t c = 0; c < 2; ++c) {
        const int bx = VX + static_cast<int>(c) * (VW / 2), bw = VW / 2 - 6;
        const bool qui_ = q && colonna_ == c;
        const std::string& k = m_.tasti->di(static_cast<T>(l.indice))[c];
        t.rettangolo(bx, y + 3, bw, 20, NERO); t.sfuma(bx + 1, y + 4, bw - 2, 18, GRIGIO, k.empty() ? 2 : 5, k.empty() ? 1.4 : 3);
        if (qui_) t.cornice(bx, y + 3, bw, 20, ORO);
        f_.medio.disegna(t, bx + bw / 2, y + 8, qui_ && ascolta_ ? (static_cast<int>(tempo_ * 3) % 2 ? "premi..." : "") : nome_di(k), k.empty() ? SPENTO : BIANCO, Allinea::centro);
      }
      continue;
    }
    if (l.che != Che::voce) { f_.medio.disegna(t, X + 18, y + 8, l.testo, q ? BIANCO : SPENTO); continue; }
    const Riga& r = righe()[static_cast<size_t>(l.indice)];
    const bool fermo = m_.fermo && !m_.fermo(r.v).empty();
    const int v = r.azione ? 0 : m_.leggi(r.v);
    f_.medio.disegna(t, X + 18, y + 8, r.nome, fermo ? SPENTO : q ? BIANCO : CHIARO);
    const std::uint8_t c = fermo ? SPENTO : !r.azione && v != r.serie ? ORO : BIANCO;      // in arancio ciò che si è cambiato
    if (*r.unita) {
      const int bw = VW - 86, pieno = static_cast<int>(std::lround((bw - 2) * (v - r.da) / static_cast<double>(r.a - r.da))), zero = static_cast<int>(std::lround((bw - 2) * (r.serie - r.da) / static_cast<double>(r.a - r.da)));
      t.rettangolo(VX + 8, y + 8, bw, 10, NERO); t.sfuma(VX + 9, y + 9, std::max(1, pieno), 8, fermo ? GRIGIO : ARANCIO, 11, 7); t.rettangolo(VX + 9 + std::min(zero, bw - 3), y + 5, 1, 16, tinta(GRIGIO, 9));
      t.rettangolo(VX + 6 + pieno, y + 4, 5, 18, NERO); t.rettangolo(VX + 7 + pieno, y + 5, 3, 16, tinta(GRIGIO, 14));
      f_.medio.disegna(t, VX + VW - 4, y + 8, valore(r, v), c, Allinea::destra);
    } else f_.medio.disegna(t, VX + VW / 2, y + 8, valore(r, v), c, Allinea::centro);
    if (q && !r.azione && !fermo) { const double yy = y + 12.5; t.poligono({{VX - 16.0, yy}, {VX - 7.0, yy - 6}, {VX - 7.0, yy + 6}}, ORO); t.poligono({{VX + VW + 16.0, yy}, {VX + VW + 7.0, yy - 6}, {VX + VW + 7.0, yy + 6}}, ORO); }
  }
  if (da > 0) t.poligono({{X + W / 2 - 5.0, Y + 6.0}, {X + W / 2 + 5.0, Y + 6.0}, {X + W / 2 + 0.0, Y + 1.0}}, ORO);
  if (da + RIGHE < n) t.poligono({{X + W / 2 - 5.0, Y + H - 6.0}, {X + W / 2 + 5.0, Y + H - 6.0}, {X + W / 2 + 0.0, Y + H - 1.0}}, ORO);
  // a destra: che cosa fa, com'era all'inizio, e una figura quando serve
  lastra(t, DX, Y, DW, H);
  const Linea& l = qui();
  int y = Y + 14;
  if (l.che == Che::voce) {
    const Riga& r = righe()[static_cast<size_t>(l.indice)];
    y = a_capo(t, f_.grande, DX + 18, y, r.nome, DW - 34, ORO, 20) + 6;
    y = a_capo(t, f_.medio, DX + 18, y, r.spiega, DW - 34, CHIARO, 17) + 8;
    if (const std::string p = m_.fermo ? m_.fermo(r.v) : ""; !p.empty()) y = a_capo(t, f_.medio, DX + 18, y, p, DW - 34, tinta(ROSSO, 12), 17) + 8;
    else if (!r.azione) { f_.piccolo.disegna(t, DX + 18, y, "all'inizio: " + valore(r, r.serie), SPENTO); y += 24; }
    if (y < Y + H - 178) figura(t, r, DX + 18, Y + H - 172, DW - 36);
  } else if (l.che == Che::tasto) {
    const Azione& a = azioni()[static_cast<size_t>(l.indice)];
    y = a_capo(t, f_.grande, DX + 18, y, a.nome, DW - 34, ORO, 20) + 6;
    if (*a.spiega) y = a_capo(t, f_.medio, DX + 18, y, a.spiega, DW - 34, CHIARO, 17) + 8;
    y = a_capo(t, f_.medio, DX + 18, y, ascolta_ ? "Premi il tasto nuovo. Canc lo lascia vuoto, Esc non cambia niente." : "Due tasti per ogni comando. Destra e sinistra scelgono quale, Invio lo cambia. Se il tasto serviva ad altro, passa a questo.", DW - 34, ascolta_ ? BIANCO : CHIARO, 17) + 8;
    f_.piccolo.disegna(t, DX + 18, y, std::string("all'inizio: ") + nome_di(a.primo) + (*a.secondo ? "  " + nome_di(a.secondo) : ""), SPENTO);
  } else a_capo(t, f_.medio, DX + 18, y, l.che == Che::pagina_serie ? "Ogni voce di questa pagina torna al valore di partenza. Le altre pagine non cambiano." : "Tutte le impostazioni, i tasti e gli aiuti tornano come la prima volta. Tempi, replay, piste, assetti e mod non si toccano.", DW - 34, CHIARO, 17);
  const auto fam = [&](Fonte f) { return banco_.profilo() ? comandi::scritta(f, banco_.profilo()->famiglia) : std::string("?"); };
  if (avviso_t_ > 0) f_.medio.disegna(t, LARGO / 2, 490, avviso_, ORO, Allinea::centro, NERO);
  f_.piccolo.disegna(t, LARGO / 2, 512, sc.frecce + ": scegli e cambia     " + (sc.pad ? fam(Fonte::lb) + " " + fam(Fonte::rb) : std::string("PagSu PagGiù")) + ": pagina     " + sc.conferma + ": conferma     " + (sc.pad ? fam(Fonte::back) : std::string("Canc")) + ": com'era     " + sc.indietro + ": indietro", CHIARO, Allinea::centro);
}

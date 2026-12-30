// Stunts: finestra, tastiera, gamepad e suono attorno al gioco.
//   stunts                                   menu
//   stunts --pista DEFAULT --auto COUN       subito in gara
//   --avversario SV --auto-avversario AUDI   contro uno dei sei (BR OP JS CC HW SV); senza la seconda, stessa auto
//   --demo              guida il pilota automatico       --vista 0..4     vista iniziale
//   --editor [NOME]     apre il cantiere, con una pista o vuoto      --replay FILE   rivede una corsa registrata
//   --mouse "x,y[,s|d|g|r|R] ..."  muove il mouse simulato, uno ogni mezzo secondo (s clic, d destro, g tiene premuto, r lascia)
//   --mod [FILE]        apre la schermata delle mod, magari per installare FILE      --senza-mod   questa volta non ne usa nessuna
//   --controlla-mod P   controlla una cartella o un pacco e dice che cosa non va, senza aprire la finestra
//   --impacchetta CARTELLA [FILE.stuntsmod]    controlla una mod e ne fa un pacco
//   --raccogli-testi F  scrive in F tutte le frasi che il gioco mostra, da tradurre
//   --secondi N         chiude dopo N secondi            --foto FILE.bmp  salva l'ultimo quadro
//   --finestra LxA      apre la finestra di quella misura    --foto-finestra FILE.bmp   salva la finestra com'è sullo schermo, bordi e righe compresi
//   --tasti "Down Return ..."   preme quei tasti, uno ogni mezzo secondo (nomi di SDL; "-" aspetta; ^S: con Ctrl; +R: con Maiusc; 'parola scrive): serve alle prove
//   --pad-finto "sud - lx+=0.8 -lx+ ..."    collega un gamepad simulato (un Muta) e lo muove, un comando ogni mezzo secondo
#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

#include "dita.hpp"
#include "gioco.hpp"
#include "gioco_mod.hpp"
#include "grafica/testi.hpp"
#include "nucleo/misure.hpp"
#include "nucleo/salva.hpp"
#include "pad.hpp"
#include "piattaforma/finestra.hpp"
#include "piattaforma/suono.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {
struct Opzioni { nucleo::Meteo cielo; bool dato = false, sorpresa = false; std::string pista, auto_ = "COUN", foto, pilota, auto_sua, replay; std::string foto_finestra, finestra;      // per le prove: la finestra larga LxA, e la sua immagine alla fine
  std::vector<std::string> tasti, finto, topo; std::string editor; bool cantiere = false, demo = false, mod = false, senza_mod = false; std::string file_mod, testi; double secondi = 0; int vista = -1; };

// Dove stanno i file: dove dice la variabile, se c'è; accanto al programma, nei pacchetti che si estraggono e basta; dove li ha messi chi ha compilato.
std::string cartella(const char* variabile, const char* accanto, const char* riserva) {
  if (const char* v = std::getenv(variabile); v && *v) return v;
  std::error_code e;
  if (const char* b = SDL_GetBasePath(); b && *accanto) if (const std::string q = std::string(b) + accanto; std::filesystem::is_directory(q, e)) return q;
  return riserva;
}
// I TRK del 1990 non vengono col gioco: chi li ha li mette in <casa>/piste_1990, che si crea da sola.
std::string originali(const std::string& casa) {
  const std::string q = cartella("STUNTS_PISTE", "", STUNTS_PISTE);
  std::error_code e;
  if (casa.empty() || std::filesystem::is_directory(q, e)) return q;
  std::filesystem::create_directories(casa + "piste_1990", e);
  return casa + "piste_1990";
}

// Il gioco è già aperto: due insieme, sugli stessi file, si cancellerebbero i tempi a vicenda. Vero se si vuole andare avanti senza salvare.
// La lingua scelta qui non si sa ancora: si dice in tutte e due.
bool senza_salvare() {
  static constexpr SDL_MessageBoxButtonData TASTI[] = {{SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT | SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Chiudi / Close"}, {0, 1, "Gioca senza salvare / Play without saving"}};
  const SDL_MessageBoxData d{SDL_MESSAGEBOX_INFORMATION, nullptr, "Stunts Redux", "Il gioco è già aperto in un'altra finestra.\nQui si può giocare, ma senza i propri tempi, piste, mod e impostazioni, e niente si salva.\n\nThe game is already open in another window.\nYou can play here, but without your own times, tracks, mods and settings, and nothing is saved.", 2, TASTI, nullptr};
  int q = 0;
  return SDL_ShowMessageBox(&d, &q) && q == 1;
}

// Per chi fa le mod: lo stesso controllo del gioco, da riga di comando. 0 se va bene.
int controlla(const std::string& dati, const std::string& comprese, const std::string& percorso, const std::string& pacco, bool impacchetta) {
  namespace fs = std::filesystem;
  const fs::path prov = fs::temp_directory_path() / ("stunts-mod-" + std::to_string(SDL_GetPerformanceCounter()));      // una casa di passaggio: quella di chi gioca non si tocca
  int esito = 1;
  try {
    Catalogo c(dati, comprese, prov.string());
    // le mod installate da chi gioca possono servire a questa: si guardano dove sono
    const auto e = c.esamina(fs::absolute(percorso).lexically_normal().string());
    const Mod& m = e.mod;
    std::printf("%s %s (%s) di %s, licenza %s\n%s, %zu file, %zu byte\n", m.carta.nome.c_str(), m.carta.versione.c_str(), m.carta.id.c_str(), m.carta.autore.c_str(), m.carta.licenza.c_str(), m.riassunto().c_str(), m.file, m.byte);
    for (const auto& q : m.cose) if (!q.copre.empty()) std::printf("  al posto di quello del gioco: %s %s\n", q.tipo.c_str(), q.titolo.c_str());
    for (const auto& q : e.lasciati) std::printf("  lasciato fuori %s\n", q.c_str());
    for (const auto& q : m.avvisi) std::printf("  avviso: %s\n", q.c_str());
    for (const auto& q : m.errori) std::printf("  ERRORE: %s\n", q.c_str());
    if (m.errori.empty()) for (const auto& q : m.cose) if (q.tipo == "auto") {        // le prove strumentali, accanto a ciò che la scheda promette
      const nucleo::Scheda s = nucleo::leggi_scheda(m.cartella + "/auto/" + q.nome + ".toml");
      const nucleo::Misure v = nucleo::misura(s);
      std::printf("  %s, misurata (e attesa): 0-100 in %.1f s (%.1f), massima %.0f km/h (%.0f), 400 metri in %.1f s (%.1f), da 100 a 0 in %.0f m (%.0f), di lato %.2f g (%.2f)\n", q.nome.c_str(), v.zero_cento, s.attese.zero_cento, v.velocita_massima, s.attese.velocita_massima, v.quattrocento, s.attese.quattrocento, v.frenata_100, s.attese.frenata_100, v.laterale, s.attese.laterale);
    }
    if (!m.perche.empty()) std::printf("  attenzione: %s\n", m.perche.c_str());
    esito = m.errori.empty() ? 0 : 1;
    std::printf("%s\n", esito ? "così il gioco la terrebbe spenta" : "va bene");
    if (!esito && impacchetta) {
      const std::string id = c.installa(e, false);
      const std::string f = c.esporta(static_cast<size_t>(c.trova(id)));
      const std::string dove = pacco.empty() ? fs::path(f).filename().string() : pacco;
      fs::copy_file(f, dove, fs::copy_options::overwrite_existing);
      std::printf("scritto %s\n", dove.c_str());
    } else c.annulla(e);
  } catch (const std::exception& e) { std::printf("  ERRORE: %s\n", e.what()); esito = 1; }
  std::error_code x;
  fs::remove_all(prov, x);
  return esito;
}
}  // namespace

constexpr const char* AIUTO = R"(Stunts Redux, simulatore di guida acrobatica

  --pista NOME [--auto SIGLA] [--avversario SIGLA] [--auto-avversario SIGLA] [--demo] [--vista 0-4]
                              subito in pista
  --tempo CHE                 sereno, nuvoloso, nebbia, pioviggine, pioggia, temporale, asciuga, scroscio, neve, sabbia, sorpresa
  --ora QUALE                 alba, giorno, tramonto, notte
  --editor [PISTA]            apre il cantiere delle piste
  --replay FILE.replay        rivede una corsa registrata

  --mod [FILE.stuntsmod]      apre la schermata Mod, o propone di installare il file
  --senza-mod                 parte con tutte le mod ferme
  --controlla-mod COSA        controlla una cartella o un pacco: errori con file e riga; delle auto misura le prestazioni
  --impacchetta CARTELLA [FILE.stuntsmod]
                              controlla e scrive il pacco da dare agli altri
  --raccogli-testi FILE       giocando, scrive nel file le frasi mostrate che nessuna traduzione copre

La guida per chi fa le mod: docs/MOD.md
)";

int main(int n, char** a) try {
#ifdef _WIN32
  // su Windows il gioco non ha una console sua: se lo si avvia da un terminale, le risposte vanno lì
  if (GetFileType(GetStdHandle(STD_OUTPUT_HANDLE)) == FILE_TYPE_UNKNOWN && AttachConsole(ATTACH_PARENT_PROCESS)) { std::freopen("CONOUT$", "w", stdout); std::freopen("CONOUT$", "w", stderr); SetConsoleOutputCP(CP_UTF8); }
#endif
  SDL_SetAppMetadata("Stunts Redux", STUNTS_VERSIONE, "it.melchior.stunts");
  Opzioni o;
  for (int i = 1; i < n; ++i) {
    const std::string k = a[i];
    const auto prossimo = [&] { if (++i >= n) throw std::runtime_error("manca un valore dopo " + k); return std::string(a[i]); };
    if (k == "--aiuto" || k == "--help" || k == "-h") { std::fputs(AIUTO, stdout); return 0; }
    if (k == "--pista") o.pista = prossimo(); else if (k == "--auto") o.auto_ = prossimo(); else if (k == "--avversario") o.pilota = prossimo(); else if (k == "--auto-avversario") o.auto_sua = prossimo(); else if (k == "--foto-finestra") o.foto_finestra = prossimo(); else if (k == "--finestra") o.finestra = prossimo(); else if (k == "--foto") o.foto = prossimo(); else if (k == "--demo") o.demo = true;
    else if (k == "--tempo") { const std::string q = prossimo(); if (q == "sorpresa") o.sorpresa = true; else if (!nucleo::leggi(q, o.cielo.che)) throw std::runtime_error("--tempo: non conosco \"" + q + "\"; vedi --aiuto"); o.dato = true; }
    else if (k == "--ora") { const std::string q = prossimo(); if (!nucleo::leggi(q, o.cielo.ora)) throw std::runtime_error("--ora: non conosco \"" + q + "\"; vedi --aiuto"); o.dato = true; }
    else if (k == "--tasti") { std::istringstream l(prossimo()); std::string q; while (l >> q) o.tasti.push_back(q); }
    else if (k == "--pad-finto") { std::istringstream l(prossimo()); std::string q; while (l >> q) o.finto.push_back(q); }
    else if (k == "--mouse") { std::istringstream l(prossimo()); std::string q; while (l >> q) o.topo.push_back(q); }
    else if (k == "--replay") o.replay = prossimo();
    else if (k == "--editor") { o.cantiere = true; if (i + 1 < n && a[i + 1][0] != '-') o.editor = a[++i]; }
    else if (k == "--mod") { o.mod = true; if (i + 1 < n && a[i + 1][0] != '-') o.file_mod = a[++i]; }
    else if (k == "--senza-mod") o.senza_mod = true; else if (k == "--raccogli-testi") o.testi = prossimo();
    else if (k == "--controlla-mod") return controlla(cartella("STUNTS_DATI", "data", STUNTS_DATI), cartella("STUNTS_MOD", "mod", STUNTS_MOD), prossimo(), "", false);
    else if (k == "--impacchetta") { const std::string c = prossimo(); return controlla(cartella("STUNTS_DATI", "data", STUNTS_DATI), cartella("STUNTS_MOD", "mod", STUNTS_MOD), c, i + 1 < n ? a[i + 1] : "", true); }
    else if (k == "--secondi") o.secondi = std::stod(prossimo()); else if (k == "--vista") o.vista = std::stoi(prossimo());
    else { std::fprintf(stderr, "opzione sconosciuta: %s (l'elenco è in --aiuto)\n", k.c_str()); return 2; }
  }
  Finestra finestra("Stunts");
  std::string casa;
  if (char* p = SDL_GetPrefPath("melchior", "stunts")) { casa = p; SDL_free(p); }
  std::unique_ptr<nucleo::Serratura> chiave;       // un gioco alla volta sugli stessi dati
  if (!casa.empty()) {
    chiave = std::make_unique<nucleo::Serratura>(casa);
    if (chiave->occupata()) {
      std::fputs("stunts: il gioco è già aperto\n", stderr);
      if (o.secondi > 0) return 3;                 // sono prove, non c'è nessuno a rispondere
      if (!senza_salvare()) return 0;
      casa.clear();
    }
  }
  const std::string dati = cartella("STUNTS_DATI", "data", STUNTS_DATI);
  comandi::Banco banco(dati + "/gamepad", casa.empty() ? "" : casa + "gamepad");
  std::mutex file_m; std::vector<std::string> file;            // scelti dal dialogo del sistema, che risponde quando vuole
  Servizi servizi;
  servizi.copia = [](const std::string& s) { SDL_SetClipboardText(s.c_str()); };
  servizi.incolla = [] { std::string s; if (char* p = SDL_GetClipboardText()) { s = p; SDL_free(p); } return s; };
  servizi.apri_cartella = [](const std::string& c) {
    std::string q = c;
#ifdef _WIN32
    for (auto& x : q) if (x == '\\') x = '/';       // file:///C:/Users/...
    q.insert(0, "/");
#endif
    SDL_OpenURL(("file://" + q).c_str());
  };
  servizi.schermi = [] { return Finestra::monitor(); };
  servizi.nome_tasto = [](const std::string& nt) -> std::string { const auto c = SDL_GetScancodeFromName(nt.c_str()); const char* q = c == SDL_SCANCODE_UNKNOWN ? "" : SDL_GetKeyName(SDL_GetKeyFromScancode(c, SDL_KMOD_NONE, false)); return q ? q : ""; };
  servizi.scrittura = [&](bool si) { if (si) SDL_StartTextInput(finestra.sdl()); else SDL_StopTextInput(finestra.sdl()); };
  struct Scelta { std::mutex* m; std::vector<std::string>* f; } scelta{&file_m, &file};
  static constexpr auto SCELTI = [](void* io, const char* const* quali, int) { auto& q = *static_cast<Scelta*>(io); if (!quali) { SDL_Log("dialogo: %s", SDL_GetError()); return; } const std::lock_guard l(*q.m); for (; *quali; ++quali) q.f->emplace_back(*quali); };
  servizi.scegli_file = [&] {
    static constexpr SDL_DialogFileFilter TIPI[] = {{"Piste di Stunts", "trk;TRK;pista"}, {"Tutti i file", "*"}};
    SDL_ShowOpenFileDialog(SCELTI, &scelta, finestra.sdl(), TIPI, 2, nullptr, true);
  };
  servizi.scegli_mod = [&] {
    static constexpr SDL_DialogFileFilter TIPI[] = {{"Mod di Stunts", "stuntsmod;zip"}, {"Tutti i file", "*"}};
    SDL_ShowOpenFileDialog(SCELTI, &scelta, finestra.sdl(), TIPI, 2, nullptr, false);
  };
  if (!o.testi.empty()) grafica::Testi::raccogli(o.testi);
  Gioco gioco(dati, originali(casa), casa.empty() ? "" : casa + "primati.txt", &banco, servizi, {cartella("STUNTS_MOD", "mod", STUNTS_MOD), o.senza_mod});
  if (o.dato) gioco.cielo(o.cielo, o.sorpresa);
  Suono suono;
  bool muto = false, davanti = true;
  std::array<std::array<SDL_Scancode, 2>, impostazioni::TASTI> tastiera{};      // quella di chi gioca, e quella di partenza: nei menu valgono i tasti di sempre
  static const impostazioni::Tastiera DI_SERIE;
  int giro_scelte = 0;
  double assaggio = 0;                             // s: dopo aver toccato un volume se ne sente un po'
  impostazioni::V che_assaggio = impostazioni::V::quante;
  if (o.mod) gioco.apri_mod(o.file_mod.empty() ? "" : std::filesystem::absolute(o.file_mod).string());
  else if (!o.replay.empty()) gioco.guarda(std::filesystem::absolute(o.replay).string());
  else if (o.cantiere) gioco.costruisci(o.editor); else if (!o.pista.empty()) gioco.parti(o.pista, o.auto_, o.demo, o.pilota, o.auto_sua);

  grafica::Tela tela;
  Pad pad(banco);
  comandi::Lettore lettore;
  comandi::Tremito tremito;
  Dita dita;
  if (!o.finto.empty() && Pad::finto("shanwan Android GamePad", 0x2563, 0x0526) < 0) SDL_Log("gamepad simulato: %s", SDL_GetError());
  std::array<bool, comandi::FONTI> era_giu{};
  double ripeti_t = 0; int ripeti = 0;             // croce o leva tenute premute nei menu
  size_t mossi = 0, topi = 0;
  int topo_x = -1, topo_y = -1; bool topo_giu = false;
  bool vivo = true, cursore = true;
  double fermo_topo = 0;
  const auto applica = [&] {                       // le impostazioni a finestra, suono e mani
    using impostazioni::V;
    const auto& q = gioco.scelte();
    Finestra::Scelte s;
    s.modo = q.di(V::quadro); s.punti = q.di(V::punti); s.righe = q.di(V::righe); s.monitor = q.di(V::monitor); s.misura = q.di(V::misura); s.intero = q.si(V::intero); s.vsync = q.si(V::vsync);
    s.colori = {q.cento(V::luce), q.cento(V::contrasto), q.cento(V::saturazione), q.cento(V::gamma), q.di(V::occhi)};
    finestra.scegli(s);
    suono.volumi({q.volume(V::generale), q.volume(V::rivale), q.volume(V::squilli), q.si(V::stereo), {q.volume(V::motore), q.volume(V::gomme), q.volume(V::vento), q.volume(V::urti), q.volume(V::pioggia), q.volume(V::folla)}});
    dita.prontezza = q.cento(V::prontezza); dita.ritorno = q.cento(V::ritorno); dita.pedali = q.cento(V::pedali);
    for (size_t i = 0; i < impostazioni::TASTI; ++i) for (size_t c = 0; c < 2; ++c) { const std::string& nt = q.tasti.k[i][c]; tastiera[i][c] = nt.empty() ? SDL_SCANCODE_UNKNOWN : SDL_GetScancodeFromName(nt.c_str()); }
    const V v = gioco.appena_cambiata();
    if (giro_scelte && gioco.dove() == Gioco::Dove::impostazioni && v >= V::generale && v <= V::stereo) { assaggio = 1.3; che_assaggio = v; if (v == V::squilli) suono.suona(squillo(1)); }
    giro_scelte = gioco.giro_scelte();
  };
  applica();
  finestra.mostra();
  if (int l = 0, a = 0; std::sscanf(o.finestra.c_str(), "%dx%d", &l, &a) == 2 && l > 0 && a > 0) SDL_SetWindowSize(finestra.sdl(), l, a);
  Uint64 prima = SDL_GetTicksNS();
  const Uint64 inizio = prima;
  int quadri = 0;
  double peggiore = 0, lavoro = 0;
  size_t premuti = 0;
  while (vivo && gioco.dove() != Gioco::Dove::fine) {
    const Uint64 ora = SDL_GetTicksNS();
    const double dt = std::min(0.1, static_cast<double>(ora - prima) * 1e-9);
    prima = ora;
    Tasti t;
    if (o.vista >= 0 && gioco.dove() == Gioco::Dove::gara) { t.vista = o.vista; o.vista = -1; }
    SDL_Event e;
    if (premuti < o.tasti.size() && static_cast<double>(ora - inizio) * 1e-9 > 0.5 * static_cast<double>(premuti + 1)) {
      const std::string& q = o.tasti[premuti++];
      if (q[0] == '\'') { SDL_Event f{}; f.type = SDL_EVENT_TEXT_INPUT; f.text.text = q.c_str() + 1; SDL_PushEvent(&f); }
      else if (q != "-") { const bool ctrl = q.size() > 1 && q[0] == '^', maiusc = q.size() > 1 && q[0] == '+'; SDL_Event f{}; f.type = SDL_EVENT_KEY_DOWN; f.key.scancode = SDL_GetScancodeFromName(q.c_str() + (ctrl || maiusc)); f.key.mod = static_cast<SDL_Keymod>(ctrl ? SDL_KMOD_LCTRL : maiusc ? SDL_KMOD_LSHIFT : 0); f.key.down = true; SDL_PushEvent(&f); }
    }
    if (mossi < o.finto.size() && static_cast<double>(ora - inizio) * 1e-9 > 0.5 * static_cast<double>(mossi + 1)) { const std::string& q = o.finto[mossi++]; if (q != "-") Pad::finto_muovi(0, q); }
    bool scatta = false;
    const bool in_gara = gioco.dove() == Gioco::Dove::gara;
    using impostazioni::T;
    const auto e_il = [&](T q, SDL_Scancode c) { const auto& s = tastiera[static_cast<size_t>(q)]; return in_gara ? c != SDL_SCANCODE_UNKNOWN && (s[0] == c || s[1] == c) : DI_SERIE.usa(q, SDL_GetScancodeName(c)); };
    const auto sempre = [&](T q, SDL_Scancode c) { const auto& s = tastiera[static_cast<size_t>(q)]; return c != SDL_SCANCODE_UNKNOWN && (s[0] == c || s[1] == c) && !(gioco.schermo_impostazioni() && gioco.dove() == Gioco::Dove::impostazioni && gioco.schermo_impostazioni()->ascolta()); };
    t.mappati = true;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT) vivo = false;
      else if (e.type == SDL_EVENT_JOYSTICK_ADDED || e.type == SDL_EVENT_JOYSTICK_REMOVED) { if (pad.evento(e)) t.pausa = in_gara; }      // staccato mentre si guida: pausa
      else if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) { davanti = false; if (o.secondi <= 0 && gioco.scelte().si(impostazioni::V::pausa)) t.pausa = in_gara; }
      else if (e.type == SDL_EVENT_WINDOW_FOCUS_GAINED) davanti = true;
      else if (e.type == SDL_EVENT_WINDOW_LEAVE_FULLSCREEN && finestra.intero()) { finestra.uscita_da_intero(); gioco.imposta(impostazioni::V::intero, 0); }
      else if (e.type == SDL_EVENT_TEXT_INPUT) t.testo += e.text.text;
      else if (e.type == SDL_EVENT_DROP_FILE && e.drop.data) t.file.emplace_back(e.drop.data);
      else if (e.type == SDL_EVENT_MOUSE_WHEEL) t.mouse.rotella += e.wheel.y > 0 ? 1 : e.wheel.y < 0 ? -1 : 0;
      else if (e.type == SDL_EVENT_MOUSE_MOTION) { t.mouse.mosso = true; t.mouse.dx += static_cast<int>(e.motion.xrel); t.mouse.dy += static_cast<int>(e.motion.yrel); }
      else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) { if (e.button.button == SDL_BUTTON_LEFT) t.mouse.premuto = true; else if (e.button.button == SDL_BUTTON_RIGHT) t.mouse.destro = true; }
      else if (e.type == SDL_EVENT_MOUSE_BUTTON_UP && e.button.button == SDL_BUTTON_LEFT) t.mouse.lasciato = true;
      else if (e.type == SDL_EVENT_KEY_DOWN && (!e.key.repeat || !in_gara)) {
        banco.in_uso = false;
        t.battuti.emplace_back(SDL_GetScancodeName(e.key.scancode));
        t.ctrl = (e.key.mod & SDL_KMOD_CTRL) != 0; t.maiusc = (e.key.mod & SDL_KMOD_SHIFT) != 0;
        if (e.key.repeat && e.key.scancode != SDL_SCANCODE_UP && e.key.scancode != SDL_SCANCODE_DOWN && e.key.scancode != SDL_SCANCODE_LEFT && e.key.scancode != SDL_SCANCODE_RIGHT) { if (e.key.scancode != SDL_SCANCODE_BACKSPACE) t.battuti.pop_back(); continue; }
        if (gioco.scrive() && e.key.scancode != SDL_SCANCODE_RETURN && e.key.scancode != SDL_SCANCODE_KP_ENTER && e.key.scancode != SDL_SCANCODE_ESCAPE && e.key.scancode < SDL_SCANCODE_F1) continue;
        const SDL_Scancode c = e.key.scancode;
        switch (c) {                               // i tasti dei menu sono fissi; quelli di guida li sceglie chi gioca
          case SDL_SCANCODE_UP: t.su = true; break;
          case SDL_SCANCODE_DOWN: t.giu = true; break;
          case SDL_SCANCODE_LEFT: t.sinistra = true; break;
          case SDL_SCANCODE_RIGHT: t.destra = true; break;
          case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: if (e.key.mod & SDL_KMOD_ALT) gioco.imposta(impostazioni::V::intero, !finestra.intero()); else t.conferma = true; break;
          case SDL_SCANCODE_ESCAPE: t.indietro = true; break;
          case SDL_SCANCODE_F1: case SDL_SCANCODE_F2: case SDL_SCANCODE_F3: case SDL_SCANCODE_F4: case SDL_SCANCODE_F5: t.vista = static_cast<int>(c - SDL_SCANCODE_F1); break;
          default: break;
        }
        t.pausa |= e_il(T::pausa, c); t.rimetti |= e_il(T::rimetti, c); t.informazioni |= e_il(T::dati, c); t.note |= e_il(T::note, c); t.danni |= e_il(T::danni, c); t.specchio |= e_il(T::specchio, c);
        t.cambio_auto |= e_il(T::cambio, c); t.abs |= e_il(T::abs, c); t.trazione |= e_il(T::trazione, c); t.sterzo |= e_il(T::sterzo, c);
        t.rivedi |= e_il(T::rivedi, c); t.fantasma |= e_il(T::fantasma, c);
        if (e_il(T::vista, c)) t.vista = 9;
        if (e_il(T::marcia_su, c)) t.guida.cambio = 1; else if (e_il(T::marcia_giu, c)) t.guida.cambio = -1;
        if (e_il(T::piano, c)) t.ritmo = -1; else if (e_il(T::svelto, c)) t.ritmo = 1;
        if (sempre(T::schermo, c)) gioco.imposta(impostazioni::V::intero, !finestra.intero());
        if (sempre(T::quadro, c)) gioco.imposta(impostazioni::V::quadro, (gioco.valore(impostazioni::V::quadro) + 1) % 3);
        if (sempre(T::foto, c)) scatta = true;
        if (sempre(T::muto, c)) muto = !muto;
      }
    }
    { const std::lock_guard l(file_m); for (auto& q : file) t.file.push_back(std::move(q)); file.clear(); }
    {                                              // il puntatore, in pixel della tela
      float mx = 0, my = 0;
      const auto b = SDL_GetMouseState(&mx, &my);
      finestra.su_tela(mx, my, t.mouse.x, t.mouse.y);
      t.mouse.tenuto = (b & SDL_BUTTON_LMASK) != 0; t.mouse.destro_tenuto = (b & SDL_BUTTON_RMASK) != 0; t.mouse.medio_tenuto = (b & SDL_BUTTON_MMASK) != 0;
      if (!o.topo.empty()) {                       // il mouse delle prove
        if (topi < o.topo.size() && static_cast<double>(ora - inizio) * 1e-9 > 0.5 * static_cast<double>(topi + 1)) {
          const std::string& q = o.topo[topi++]; char c = 0; int x = 0, y = 0;
          if (std::sscanf(q.c_str(), "%d,%d,%c", &x, &y, &c) >= 2) { t.mouse.dx = x - topo_x; t.mouse.dy = y - topo_y; topo_x = x; topo_y = y; t.mouse.mosso = true; if (c == 's' || c == 'g') t.mouse.premuto = true; if (c == 's' || c == 'r') t.mouse.lasciato = true; if (c == 'd') t.mouse.destro = true; if (c == 'g') topo_giu = true; if (c == 'r') topo_giu = false; }
        }
        t.mouse.x = topo_x; t.mouse.y = topo_y; t.mouse.tenuto = topo_giu;
      }
    }
    // tastiera: i tasti sono tutto o niente, quindi pedali e volante si muovono come li muoverebbe una persona
    const bool* k = SDL_GetKeyboardState(nullptr);
    const auto giu_il = [&](T q) { const auto& s = tastiera[static_cast<size_t>(q)]; return (s[0] != SDL_SCANCODE_UNKNOWN && k[s[0]]) || (s[1] != SDL_SCANCODE_UNKNOWN && k[s[1]]); };
    const bool sx = giu_il(T::sinistra), dx = giu_il(T::destra), su = giu_il(T::gas), giu = giu_il(T::freno);
    if (sx || dx || su || giu) banco.in_uso = false;
    pad.leggi();
    if (const comandi::Profilo* p = banco.profilo()) {
      using comandi::Azione; using comandi::Fonte;
      const comandi::Colpi c = lettore.aggiorna(banco.stato, *p, dt);
      if (lettore.toccato) banco.in_uso = true;
      for (size_t i = 1; i < comandi::FONTI; ++i) { const bool ora_ = banco.stato.v[i] > (era_giu[i] ? 0.35f : 0.55f); t.pad[i] = ora_ && !era_giu[i]; era_giu[i] = ora_; }
      if (in_gara) {
        t.rimetti |= c.di(Azione::rimetti); t.danni |= c.di(Azione::danni); t.note |= c.di(Azione::note); t.specchio |= c.di(Azione::specchio); t.informazioni |= c.di(Azione::dati);
        t.cambio_auto |= c.di(Azione::cambio_auto); t.abs |= c.di(Azione::abs); t.trazione |= c.di(Azione::trazione); t.sterzo |= c.di(Azione::sterzo_aiuto);
        if (c.di(Azione::vista)) t.vista = 9;
        if (c.di(Azione::marcia_su)) t.guida.cambio = 1; else if (c.di(Azione::marcia_giu)) t.guida.cambio = -1;
        if (gioco.gara() && gioco.gara()->fase == nucleo::Fase::arrivo) t.indietro |= t.colpo(p->conferma_a_est ? Fonte::sud : Fonte::est);
      } else {
        t.indietro |= t.colpo(p->conferma_a_est ? Fonte::sud : Fonte::est);
        t.danni |= c.di(Azione::danni);
        // croce e leva sinistra muovono i menu, e ripetono se si tiene premuto; nella schermata dei comandi solo la croce, perché lì le levette si provano
        const bool prova_leve = gioco.dove() == Gioco::Dove::comandi;
        const auto v = [&](Fonte tasto, Fonte leva) { return banco.stato.di(tasto) > 0.5f || (!prova_leve && banco.stato.di(leva) > 0.6f); };
        const int dir = v(Fonte::su, Fonte::ly_meno) ? 1 : v(Fonte::giu, Fonte::ly_piu) ? 2 : v(Fonte::sinistra, Fonte::lx_meno) ? 3 : v(Fonte::destra, Fonte::lx_piu) ? 4 : 0;
        ripeti_t -= dt;
        if (dir && (dir != ripeti || ripeti_t <= 0)) { (dir == 1 ? t.su : dir == 2 ? t.giu : dir == 3 ? t.sinistra : t.destra) = true; ripeti_t = dir != ripeti ? 0.38 : 0.085; }
        ripeti = dir;
      }
      t.pausa |= c.di(Azione::pausa); scatta |= c.di(Azione::fotografia);
      t.conferma |= t.colpo(p->conferma_a_est ? Fonte::est : Fonte::sud);
    }
    if (banco.in_uso) { dita.sterzo = lettore.sterzo; dita.gas = lettore.gas; dita.freno = lettore.freno; t.guida.freno_mano = lettore.mano > 0; t.sguardo = lettore.sguardo; }
    else dita.premi(sx, dx, su, giu, dt);
    t.guida.sterzo = dita.sterzo; t.guida.gas = dita.gas; t.guida.freno = dita.freno;
    t.guida.freno_mano = t.guida.freno_mano || giu_il(T::mano);
    if (in_gara && giu_il(T::dietro)) t.sguardo = nucleo::PI; else if (in_gara && giu_il(T::guarda_sx)) t.sguardo = -1.4; else if (in_gara && giu_il(T::guarda_dx)) t.sguardo = 1.4;

    const auto era = gioco.dove();
    gioco.passo(t, dt);
    if (gioco.giro_scelte() != giro_scelte) applica();
    assaggio = gioco.dove() == Gioco::Dove::impostazioni ? assaggio - dt : 0;
    suono.muto(muto || (!davanti && !gioco.scelte().si(impostazioni::V::sfondo)));
    if (const int m = gioco.squillo(); m >= 0) suono.suona(squillo(m));
    const nucleo::Gara *mia = gioco.seguita(), *sua = gioco.altra();      // in un replay si può seguire l'altro
    if (gioco.auto_cambiata()) suono.motore(mia ? mia->auto_.scheda() : gioco.scheda(), sua ? &sua->auto_.scheda() : mia ? nullptr : &gioco.scheda());
    comandi::Vibrazione vibra;
    const bool guida = gioco.dove() == Gioco::Dove::gara;
    if (gioco.suona() && mia) {
      Suoni s = Suoni::da(mia->auto_, gioco.dentro()); s.urto = std::max(s.urto, static_cast<float>(std::min(1.0, gioco.urto() * 0.12)));
      gioco.intorno(s);
      suono.aggiorna(s, sua ? Altrui::da(mia->auto_, sua->auto_, gioco.dentro()) : Altrui{});
      const double limite = mia->auto_.scheda().mot.limitatore;
      if (const comandi::Profilo* p = banco.profilo(); p && guida) { if (banco.in_uso) vibra = tremito.di(s, *p, t.guida.freno, t.guida.gas, limite, dt); if (p->spia_giri) pad.contagiri(s.giri, limite, true); }
    } else if (assaggio > 0 && che_assaggio != impostazioni::V::squilli) {      // il suono della voce che si sta regolando, da solo o quasi
      using impostazioni::V;
      const double lim = gioco.scheda().mot.limitatore;
      Suoni s; s.dentro = false; s.acceso = true;
      Altrui lei;
      const auto rombo = [&](Suoni& q) { q.giri = static_cast<float>(lim * (0.45 + 0.25 * (1.3 - assaggio))); q.gas = 0.8f; q.turbo = 0.7f; };
      if (che_assaggio == V::motore || che_assaggio == V::generale) rombo(s);
      else if (che_assaggio == V::gomme) { s.stridio = 0.8f; s.rotolio = 0.5f; }
      else if (che_assaggio == V::vento) s.vento = 0.9f;
      else if (che_assaggio == V::urti) { if (assaggio > 1.2) { s.urto = 0.7f; s.vetro = 0.5f; } }
      else if (che_assaggio == V::pioggia) { s.pioggia = 0.8f; s.schizzi = 0.4f; }
      else if (che_assaggio == V::folla) { s.folla = 0.9f; s.applauso = 0.8f; }
      else { rombo(lei.s); lei.s.dentro = false; lei.volume = 0.8f; lei.lato = assaggio > 0.65 ? -1.0f : 1.0f; }
      suono.aggiorna(s, lei);
    } else { suono.zitto(); pad.contagiri(0, 1, false); }
    // guardando un replay il puntatore si nasconde da solo, se non lo si muove
    fermo_topo = t.mouse.mosso || t.mouse.premuto ? 0 : fermo_topo + dt;
    if (banco.prova_t > 0) { banco.prova_t -= dt; vibra = banco.prova; }
    pad.trema(vibra, dt);
    if (const bool mostra = gioco.dove() == Gioco::Dove::replay ? fermo_topo < 2 : gioco.dove() != Gioco::Dove::gara; mostra != cursore) { cursore = mostra; if (mostra) SDL_ShowCursor(); else SDL_HideCursor(); }
    gioco.disegna(tela);
    if (scatta) {
      const std::string f = casa.empty() ? "" : file_foto(casa, Registro::adesso());
      const bool fatta = !f.empty() && salva_bmp(f, tela, gioco.tavolozza());
      if (fatta) SDL_Log("fotografia: %s", f.c_str());
      gioco.fotografata(fatta);
    }
    const double ms = static_cast<double>(SDL_GetTicksNS() - ora) * 1e-6;
    finestra.presenta(tela, gioco.tavolozza(), gioco.luce());
    if (gioco.dove() == Gioco::Dove::gara && era == Gioco::Dove::gara) { ++quadri; lavoro += ms; peggiore = std::max(peggiore, ms); }
    if (const int q = gioco.scelte().di(impostazioni::V::limite)) {      // non più di tanti quadri al secondo
      static constexpr Uint64 Q[] = {0, 30, 60, 75, 120, 144};
      if (const Uint64 dura = 1000000000ull / Q[q], fatto = SDL_GetTicksNS() - ora; fatto < dura) SDL_DelayPrecise(dura - fatto);
    }
    if (o.secondi > 0 && static_cast<double>(SDL_GetTicksNS() - inizio) * 1e-9 > o.secondi) vivo = false;
  }
  if (!o.testi.empty()) grafica::Testi::raccogli("");
  if (!o.foto_finestra.empty()) { finestra.fotografa(o.foto_finestra); finestra.presenta(tela, gioco.tavolozza()); }
  if (!o.foto.empty() && !salva_bmp(o.foto, tela, gioco.tavolozza())) throw std::runtime_error("non riesco a scrivere " + o.foto);
  if (o.secondi > 0 && quadri) std::printf("%d quadri di gara, lavoro medio %.1f ms, peggiore %.1f ms, suono %s\n", quadri, lavoro / quadri, peggiore, suono.attivo() ? "attivo" : "assente");
  return 0;
} catch (const std::exception& e) {
  std::fprintf(stderr, "stunts: %s\n", e.what());
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Stunts", e.what(), nullptr);
  return 1;
}

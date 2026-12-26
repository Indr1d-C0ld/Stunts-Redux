#include "gioco_mod.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>
#include <stdexcept>

#include "comandi.hpp"
#include "gioco_archivio.hpp"
#include "grafica/abitacolo.hpp"
#include "grafica/carrozzeria.hpp"
#include "grafica/icone.hpp"
#include "grafica/ritratto.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/testi.hpp"
#include "grafica/vita.hpp"
#include "nucleo/collaudo.hpp"
#include "nucleo/campionato.hpp"
#include "nucleo/scuola.hpp"
#include "nucleo/obiettivi.hpp"
#include "nucleo/spettacolo.hpp"
#include "nucleo/stile.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
constexpr size_t MAX_FILE = 2000, MAX_UNO = 8u << 20, MAX_TUTTI = 64u << 20;
constexpr const char* ESTENSIONE = ".stuntsmod";
std::string minuscolo(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32); return s; }
bool ammesso(const std::string& nome) { const std::string e = minuscolo(fs::path(nome).extension().string()); for (const char* k : {".toml", ".txt", ".trk", ".pista", ".bmp", ".fnt", ".md"}) if (e == k) return true; return false; }

std::string leggi(const std::string& file, size_t massimo = MAX_UNO) {
  std::error_code e;
  const auto n = fs::file_size(file, e);
  if (e || n > massimo) throw std::runtime_error(fs::path(file).filename().string() + (e ? ": non si legge" : ": è troppo grande"));
  std::ifstream f(file, std::ios::binary);
  return {std::istreambuf_iterator<char>(f), {}};
}
void scrivi(const std::string& file, const std::string& dati) {
  std::error_code e;
  fs::create_directories(fs::path(file).parent_path(), e);
  const std::string prov = file + ".nuovo";
  { std::ofstream f(prov, std::ios::binary); f.write(dati.data(), static_cast<std::streamsize>(dati.size())); f.flush(); if (!f) throw std::runtime_error("non riesco a scrivere " + file); }
  fs::rename(prov, file, e);
  if (e) throw std::runtime_error("non riesco a scrivere " + file);
}
struct Trovato { std::string nome; size_t byte; long long ora; };
// i file di una mod, senza seguire collegamenti e senza cartelle nascoste
std::vector<Trovato> file_di(const std::string& cartella, std::vector<std::string>* scartati = nullptr) {
  std::vector<Trovato> v;
  std::error_code e;
  size_t tutti = 0;
  for (fs::recursive_directory_iterator i(cartella, e), fine; !e && i != fine; i.increment(e)) {
    const std::string n = i->path().lexically_relative(cartella).generic_string();
    if (i->is_symlink(e)) { if (scartati) scartati->push_back(n + ": è un collegamento, non lo seguo"); i.disable_recursion_pending(); continue; }
    if (i->path().filename().string()[0] == '.') { i.disable_recursion_pending(); continue; }
    if (i->is_directory(e)) { if (i.depth() > 4) throw std::runtime_error("cartelle troppo profonde: " + n); continue; }
    if (!i->is_regular_file(e)) continue;
    const auto b = static_cast<size_t>(i->file_size(e));
    if (!ammesso(n) || !percorso_sicuro(n)) { if (scartati) scartati->push_back(n + ": non è un tipo di file che il gioco usa"); continue; }
    if (b > MAX_UNO) throw std::runtime_error(n + ": è troppo grande, il massimo è " + std::to_string(MAX_UNO >> 20) + " MB");
    if ((tutti += b) > MAX_TUTTI || v.size() >= MAX_FILE) throw std::runtime_error("è troppo grande: il massimo è " + std::to_string(MAX_TUTTI >> 20) + " MB e " + std::to_string(MAX_FILE) + " file");
    v.push_back({n, b, static_cast<long long>(i->last_write_time(e).time_since_epoch().count())});
  }
  std::sort(v.begin(), v.end(), [](const Trovato& a, const Trovato& b) { return a.nome < b.nome; });
  return v;
}
std::string firma_di(const std::string& cartella) {
  std::string s = cartella + "|";
  try { for (const auto& f : file_di(cartella)) s += f.nome + " " + std::to_string(f.byte) + " " + std::to_string(f.ora) + "\n"; } catch (const std::exception& e) { s += e.what(); }
  return std::to_string(impronta(s));
}
std::string relativo(const std::string& cartella, std::string m) { for (size_t p; (p = m.find(cartella + "/")) != std::string::npos;) m.erase(p, cartella.size() + 1); return m; }
struct Genere { const char *cartella, *tipo, *uno, *tanti; };
constexpr Genere CATEGORIE[] = {{"auto", "auto", "auto", "auto"}, {"forme", "forma", "carrozzeria", "carrozzerie"}, {"cruscotti", "cruscotto", "cruscotto", "cruscotti"}, {"piloti", "pilota", "pilota", "piloti"}, {"piloti/ritratti", "ritratto", "ritratto", "ritratti"},
                                   {"piste", "pista", "pista", "piste"}, {"stampi", "stampo", "stampo", "stampi"}, {"gamepad", "gamepad", "gamepad", "gamepad"}, {"scenari", "scenario", "scenario", "scenari"}, {"vita", "vita", "elenco di abitanti", "elenchi di abitanti"}, {"testi", "testi", "traduzione", "traduzioni"}, {"caratteri", "carattere", "carattere", "caratteri"},
                                   {"obiettivi", "obiettivi", "elenco di obiettivi", "elenchi di obiettivi"}, {"icone", "icone", "elenco di disegni", "elenchi di disegni"}, {"campionati", "campionato", "campionato", "campionati"}, {"guida", "guida", "pagina di guida", "pagine di guida"}, {"vesti", "veste", "corredo di vesti", "corredi di vesti"}, {"spettacolo", "spettacolo", "listino dello spettacolo", "listini dello spettacolo"}, {"scuola", "scuola", "elenco di lezioni", "elenchi di lezioni"}};
}  // namespace

std::string Mod::riassunto() const {
  std::string s;
  for (const auto& c : CATEGORIE) if (const size_t n = quante(c.tipo)) s += (s.empty() ? "" : ", ") + std::to_string(n) + " " + (n == 1 ? c.uno : c.tanti);
  return !s.empty() ? s : vista ? "vuota" : "non controllata";
}

// ---- controllo -----------------------------------------------------------------------------------------------------
void Catalogo::controlla(Mod& m, const Strati& sotto) {
  m.cose.clear(); m.errori.clear(); m.avvisi.clear(); m.file = m.byte = 0;
  std::vector<Trovato> f;
  std::vector<std::string> scartati;
  try { f = file_di(m.cartella, &scartati); } catch (const std::exception& e) { m.errori.push_back(e.what()); return; }
  for (const auto& s : scartati) m.avvisi.push_back(s);
  for (const auto& a : m.carta.avvisi) m.avvisi.push_back(relativo(m.cartella, a));
  Strati qui = sotto;
  qui.sopra(m.carta.id, m.cartella);
  static const grafica::Caratteri* caratteri = nullptr;      // servono a dipingere i cruscotti: una volta per tutte
  static std::string di_chi;
  if (!caratteri || di_chi != sotto.base()) { static grafica::Caratteri c = grafica::Caratteri::carica(Strati(sotto.base())); c = grafica::Caratteri::carica(Strati(sotto.base())); caratteri = &c; di_chi = sotto.base(); }
  const auto errore = [&](const std::string& s) { if (m.errori.size() < 40) m.errori.push_back(relativo(m.cartella, s)); };
  const auto avviso = [&](const std::string& s) { if (m.avvisi.size() < 40) m.avvisi.push_back(relativo(m.cartella, s)); };
  const Scheda* prova = nullptr;                             // un'auto qualunque del gioco, per provare forme e cruscotti sciolti
  static std::vector<Scheda> garage; static std::string di_garage;
  if (di_garage != sotto.base()) { garage = leggi_garage(Strati(sotto.base())); di_garage = sotto.base(); }
  if (!garage.empty()) prova = &garage.front();
  std::set<std::string> provate;                             // forme e cruscotti già passati insieme alla loro auto
  std::set<std::string> nomi;

  // le varianti: ognuna si controlla sopra la mod, come se fosse stata scelta
  std::set<std::string> varianti;
  for (const auto& o : m.carta.opzioni) for (const auto& v : o.cartelle) if (!v.empty() && varianti.insert(v).second) {
    if (std::none_of(f.begin(), f.end(), [&](const Trovato& w) { return w.nome.rfind("varianti/" + v + "/", 0) == 0; })) { errore("[opzioni." + o.chiave + "]: la cartella varianti/" + v + " non c'è o è vuota"); continue; }
    Mod q;
    q.carta.id = m.carta.id; q.cartella = m.cartella + "/varianti/" + v;
    controlla(q, qui);
    for (const auto& e : q.errori) errore("varianti/" + v + "/" + e);
    for (const auto& e : q.avvisi) avviso("varianti/" + v + "/" + e);
  }

  for (const auto& w : f) {
    ++m.file; m.byte += w.byte;
    if (w.nome.rfind("varianti/", 0) == 0) { const std::string v = w.nome.substr(9, w.nome.find('/', 9) - 9); if (varianti.insert(v).second) avviso("varianti/" + v + ": nessuna opzione la usa"); nomi.insert(minuscolo(w.nome)); continue; }
    if (!nomi.insert(minuscolo(w.nome)).second) errore(w.nome + ": c'è due volte, con maiuscole diverse: su Windows sarebbero lo stesso file");
    const fs::path p(w.nome);
    const std::string dove = p.parent_path().generic_string(), n = p.stem().string(), est = minuscolo(p.extension().string()), file = m.cartella + "/" + w.nome;
    if (dove.empty()) { if (w.nome != "mod.toml" && w.nome != "anteprima.bmp" && est != ".md" && est != ".txt") avviso(w.nome + ": qui in cima il gioco non lo guarda"); if (w.nome == "anteprima.bmp") try { grafica::Immagine::bmp(file); } catch (const std::exception& e) { avviso(e.what()); } continue; }
    Mod::Cosa c;
    c.nome = n; c.titolo = n;
    const auto copre = [&](const std::string& r) { if (sotto.ha(r)) { const std::string di = sotto.di(r); c.copre = di.empty() ? "il gioco" : di; } };
    try {
      if (dove == "auto" && est == ".toml") {
        c.tipo = "auto";
        std::vector<std::string> note;
        const Scheda s = leggi_scheda(file, &note);
        for (const auto& a : note) avviso(a);
        if (s.id != n) throw std::runtime_error(w.nome + ": il codice dentro è " + s.id + ": il file deve chiamarsi " + s.id + ".toml");
        c.titolo = s.nome;
        for (const auto& [che, di] : {std::pair<std::string, std::string>{"forme/", s.corpo}, {"cruscotti/", s.plancia}}) if (!qui.ha(che + di + ".txt")) throw std::runtime_error(w.nome + ": manca " + che + di + ".txt; oppure in [aspetto] si può scrivere " + (che == "forme/" ? "corpo" : "cruscotto") + " = \"COUN\" e usare quello di un'altra auto");
        { const grafica::Carrozzeria k(s, qui.file("forme/" + s.corpo + ".txt"), {}, false, grafica::Corredo::di(qui, s.corpo)); (void)k; } provate.insert("forme/" + s.corpo);
        { const grafica::Abitacolo k(s, qui.file("cruscotti/" + s.plancia + ".txt"), *caratteri); (void)k; } provate.insert("cruscotti/" + s.plancia);
        if (const std::string g = collauda(s); !g.empty()) throw std::runtime_error(w.nome + ": al collaudo, " + g);
      } else if (dove == "forme" && est == ".txt") {
        c.tipo = "forma";
        if (qui.ha("auto/" + n + ".toml") || !prova) {}      // si prova con la sua auto, qui sotto
        else avviso(w.nome + ": nessuna auto si chiama " + n);
      } else if (dove == "cruscotti" && est == ".txt") {
        c.tipo = "cruscotto";
        if (!qui.ha("auto/" + n + ".toml")) avviso(w.nome + ": nessuna auto si chiama " + n);
      } else if (dove == "piloti" && est == ".toml") {
        c.tipo = "pilota";
        const Stile s = leggi_stile(file);
        if (s.id != n) throw std::runtime_error(w.nome + ": la sigla dentro è " + s.id + ": il file deve chiamarsi " + s.id + ".toml");
        c.titolo = s.nome;
        if (!qui.ha("piloti/ritratti/" + n + "_grande.bmp")) avviso(w.nome + ": non ha un ritratto (piloti/ritratti/" + n + "_grande.bmp)");
      } else if (dove == "piloti/ritratti" && est == ".bmp") {
        c.tipo = "ritratto";
        const auto i = grafica::Immagine::bmp(file);
        const bool grande = n.size() > 7 && n.substr(n.size() - 7) == "_grande";
        bool noto = grande;
        for (const char* k : {"_neutro", "_lieto", "_cupo"}) if (n.size() > std::char_traits<char>::length(k) && n.substr(n.size() - std::char_traits<char>::length(k)) == k) noto = true;
        if (!noto) avviso(w.nome + ": un ritratto si chiama SIGLA_grande, SIGLA_neutro, SIGLA_lieto o SIGLA_cupo");
        else if (grande ? i.w > 260 || i.h > 300 : i.w > 80 || i.h > 100) throw std::runtime_error(w.nome + ": " + std::to_string(i.w) + "×" + std::to_string(i.h) + " è troppo grande; " + (grande ? "il ritratto grande è di 224×280" : "quello piccolo è di 72×88"));
      } else if (dove == "piste" && (est == ".trk" || est == ".pista")) {
        c.tipo = "pista";
        const Bozza b = Archivio::apri(file);
        if (!b.titolo.empty()) c.titolo = b.titolo;
      } else if (dove == "piste" && est == ".txt") { if (!fs::exists(m.cartella + "/piste/" + n + ".TRK") && !fs::exists(m.cartella + "/piste/" + n + ".trk")) avviso(w.nome + ": è la scheda di una pista che non c'è"); continue; }
      else if (dove == "stampi" && est == ".txt") {
        c.tipo = "stampo";
        Ritaglio r;
        if (!Ritaglio::leggi(leggi(file, 256 * 1024), r)) throw std::runtime_error(w.nome + ": non è uno stampo che si capisca");
        if (!r.nome.empty()) c.titolo = r.nome;
      } else if (dove == "gamepad" && est == ".txt") {
        c.tipo = "gamepad";
        const auto q = comandi::leggi_profilo(leggi(file, 256 * 1024), n);
        c.titolo = q.nome;
        if (!q.scoperte().empty()) avviso(w.nome + ": a qualche comando necessario non è legato niente");
      } else if (dove == "scenari" && est == ".txt") {
        c.tipo = "scenario";
        if (const int q = grafica::numero_scenario(n); q < 0) throw std::runtime_error(w.nome + ": gli scenari sono deserto, tropicale, alpino, citta e campagna");
        else { if (n == "citta") c.titolo = "città"; grafica::prova_scenario(file); c.copre = "il gioco"; const std::string sopra = sotto.di("scenari/" + n + ".txt"); if (!sopra.empty()) c.copre = sopra; }
      } else if (dove == "vita" && est == ".txt") {
        c.tipo = "vita";
        if (const int q = grafica::numero_scenario(n); q < 0) throw std::runtime_error(w.nome + ": gli scenari sono deserto, tropicale, alpino, citta e campagna");
        const auto a = grafica::Abitanti::leggi(file);
        c.titolo = (n == "citta" ? "città" : n) + ", " + std::to_string(a.gente.size()) + " vestiti e " + std::to_string(a.animali.size()) + " animali";
      } else if (dove == "testi" && est == ".txt") { c.tipo = "testi"; c.titolo = n + ", " + std::to_string(grafica::Testi::leggi(file).size()) + " frasi"; }
      else if (dove == "guida" && est == ".txt") c.tipo = "guida";
      else if (dove == "caratteri" && est == ".fnt") {
        c.tipo = "carattere";
        if (std::none_of(std::begin(grafica::Caratteri::FILE), std::end(grafica::Caratteri::FILE), [&](const char* k) { return w.nome == std::string("caratteri/") + k; })) throw std::runtime_error(w.nome + ": non è il nome di un carattere del gioco");
        const auto k = grafica::Carattere::carica(file);
        for (char32_t l = U'0'; l <= U'Z'; ++l) if (((l <= U'9') || l >= U'A') && !k.ha(l)) throw std::runtime_error(w.nome + ": gli mancano lettere o cifre");
      } else if (dove == "obiettivi" && est == ".txt") { c.tipo = "obiettivi"; Obiettivi::prova(file, m.carta.id); }      // i disegni si guardano in fondo, quando si sa che ci sono tutti
      else if (dove == "campionati" && est == ".txt") {
        c.tipo = "campionato";
        const Campionato k = leggi_campionato(leggi(file, 64 * 1024), n, w.nome);
        c.titolo = k.titolo + ", " + std::to_string(k.tappe.size()) + (k.tappe.size() == 1 ? " tappa" : " tappe");
        static const TempiRivali note = TempiRivali::leggi(sotto.base() + "/tempi/rivali.txt");      // i nomi delle piste del gioco
        const auto c_e_auto = [&](const std::string& a) { return qui.ha("auto/" + a + ".toml"); };
        for (const auto& t : k.tappe) {
          if (!t.auto_.empty() && !c_e_auto(t.auto_)) errore(w.nome + ": non c'è nessuna auto " + t.auto_);
          bool c_e = std::any_of(note.per_pista.begin(), note.per_pista.end(), [&](const auto& q) { return minuscolo(q.first) == minuscolo(t.pista); });
          for (const auto& q : f) c_e |= q.nome.rfind("piste/", 0) == 0 && minuscolo(fs::path(q.nome).stem().string()) == minuscolo(t.pista);
          if (!c_e) avviso(w.nome + ": la pista " + t.pista + " non è né del gioco né di questa mod: chi non ce l'ha non può correre");
        }
        for (const auto& a : k.auto_) if (!c_e_auto(a)) errore(w.nome + ": non c'è nessuna auto " + a);
        for (const auto& [chi, a] : k.sue) { if (!c_e_auto(a)) errore(w.nome + ": non c'è nessuna auto " + a); if (!qui.ha("piloti/" + chi + ".toml") && !qui.ha("piloti/" + chi + ".txt")) avviso(w.nome + ": non c'è nessun avversario " + chi); }
        if (const std::string d = grafica::Icone(qui).difetto(k.icona); !d.empty()) errore(w.nome + ": icona: " + d);
      }
      else if (dove == "vesti" && est == ".txt") {
        c.tipo = "veste";
        const auto k = grafica::Corredo::leggi(file);
        if (!qui.ha("forme/" + n + ".txt")) avviso(w.nome + ": nessuna carrozzeria si chiama " + n);
        else {                                     // ogni livrea, cerchio, accessorio e veste pronta si dipinge davvero
          const Scheda s = qui.ha("auto/" + n + ".toml") ? leggi_scheda(qui.file("auto/" + n + ".toml")) : prova ? *prova : throw std::runtime_error("manca l'auto");
          c.titolo = s.breve + ", " + std::to_string(k.pronte.size()) + (k.pronte.size() == 1 ? " veste pronta" : " vesti pronte");
          const auto co = std::make_shared<const grafica::Corredo>(k);
          const auto dipingi = [&](const Veste& a) { const grafica::Carrozzeria q(vestita(s, a), qui.file("forme/" + n + ".txt"), {}, false, co); (void)q; };
          size_t molte = 0;
          for (const auto& q : k.livree) if (++molte <= 12) { Veste a; a.metti("livrea", "sua." + q.id); dipingi(a); }
          molte = 0;
          for (const auto& q : k.cerchi) if (++molte <= 16) { Veste a; a.metti("cerchi", "sua." + q.id); dipingi(a); }
          for (const auto& q : k.accessori) for (const auto& e : q.posizioni) if (!e.id.empty() && ++molte <= 40) { Veste a; a.metti("pezzo." + q.id, e.id); dipingi(a); }
          for (const auto& q : k.pronte) if (const Veste a = grafica::ripulita(s, k, q.veste); a.v.size() < q.veste.v.size()) for (const auto& [voce, valore] : q.veste.v) if (a.di(voce).empty()) avviso(w.nome + ": la veste " + q.nome + " chiede " + voce + " = " + valore + ", che quest'auto non ha");
        }
      }
      else if (dove == "spettacolo" && est == ".txt") {
        c.tipo = "spettacolo"; c.titolo = "listino dello spettacolo";
        if (n != "listino") throw std::runtime_error(w.nome + ": il gioco legge solo spettacolo/listino.txt");
        for (const auto& [a, q] : Listino::leggi(file).firme) if (!qui.ha("auto/" + a + ".toml")) avviso(w.nome + ": non c'è nessuna auto " + a);
      }
      else if (dove == "scuola" && est == ".txt") {      // le lezioni: si leggono, e si guarda che auto, pista e avversario ci siano
        c.tipo = "scuola";
        const Scuola s = Scuola::prova(file, m.carta.id);
        const size_t quante = s.lezioni().size();
        c.titolo = quante == 1 ? "una lezione" : std::to_string(quante) + " lezioni";
        for (const auto& l : s.lezioni()) {
          if (Scuola::pista(qui, l.pista).empty()) throw std::runtime_error(w.nome + ": " + l.chiave + ": non c'è nessuna pista " + l.pista);
          for (const auto& a : {l.auto_, l.sua}) if (!a.empty() && !qui.ha("auto/" + a + ".toml")) throw std::runtime_error(w.nome + ": " + l.chiave + ": non c'è nessuna auto " + a);
          if (!l.rivale.empty() && !qui.ha("piloti/" + l.rivale + ".toml")) throw std::runtime_error(w.nome + ": " + l.chiave + ": non c'è nessun avversario " + l.rivale);
          if (!Percorso::traccia(Pista::leggi(Scuola::pista(qui, l.pista))).chiuso) throw std::runtime_error(w.nome + ": " + l.chiave + ": la pista " + l.pista + " non si chiude");
        }
      }
      else if (dove == "scuola/piste" && est == ".trk") { (void)Archivio::apri(file); continue; }      // le usano le lezioni: fra le piste da scegliere non si vedono
      else if (dove == "scuola/piste" && est == ".txt") continue;
      else if (dove == "icone" && est == ".txt") { c.tipo = "icone"; grafica::Icone::prova(file); }
      else if ((dove == "icone" || dove.rfind("icone/", 0) == 0) && est == ".bmp") { grafica::Immagine::bmp(file); continue; }      // le usa la riga "immagine" di un oggetto
      else { avviso(w.nome + ": il gioco non guarda qui"); continue; }
      if (c.tipo != "scenario" && c.tipo != "obiettivi" && c.tipo != "icone") copre(w.nome);
    } catch (const std::exception& e) { errore(std::string(e.what()).find(w.nome) == std::string::npos ? w.nome + ": " + e.what() : e.what()); }
    m.cose.push_back(c);
  }
  // forme e cruscotti senza la scheda accanto: si provano con l'auto a cui sono destinati
  for (const auto& c : m.cose) if (c.tipo == "forma" || c.tipo == "cruscotto") {
    const std::string r = (c.tipo == "forma" ? "forme/" : "cruscotti/") + c.nome;
    if (provate.count(r)) continue;
    try {
      const Scheda s = qui.ha("auto/" + c.nome + ".toml") ? leggi_scheda(qui.file("auto/" + c.nome + ".toml")) : prova ? *prova : throw std::runtime_error("manca l'auto");
      if (c.tipo == "forma") { const grafica::Carrozzeria k(s, qui.file(r + ".txt")); (void)k; } else { const grafica::Abitacolo k(s, qui.file(r + ".txt"), *caratteri); (void)k; }
    } catch (const std::exception& e) { if (std::string(e.what()).find(r) != std::string::npos) errore(e.what()); }
  }
  // gli obiettivi: categoria conosciuta e un disegno che si riesca a fare, per ognuno
  if (m.errori.empty() && std::any_of(m.cose.begin(), m.cose.end(), [](const Mod::Cosa& c) { return c.tipo == "obiettivi" || c.tipo == "icone"; })) try {
    const Obiettivi ob(qui);
    grafica::Icone ic(qui);
    size_t quanti = 0;
    for (const auto& k : ob.categorie()) if (k.origine == m.carta.id) {
      if (!grafica::Medaglia::forma_nota(k.forma)) errore("obiettivi: categoria " + k.chiave + ": forma sconosciuta: " + k.forma);
      if (!grafica::Medaglia::trama_nota(k.trama)) errore("obiettivi: categoria " + k.chiave + ": trama sconosciuta: " + k.trama);
      if (grafica::Medaglia::rampa(k.smalto) < 0) errore("obiettivi: categoria " + k.chiave + ": smalto sconosciuto: " + k.smalto);
    }
    for (const auto& o : ob.tutti()) if (o.origine == m.carta.id) for (size_t i = 0; i < o.quanti(); ++i) {
      if (++quanti > 400) { errore("obiettivi: al massimo 400 traguardi"); break; }
      if (const std::string d = ic.difetto(o.icone[i]); !d.empty()) errore("obiettivi: " + o.id(i) + ": icona: " + d);
      else if (m.errori.empty()) ic.icona(o.icone[i], grafica::Medaglia{});
    }
    for (auto& c : m.cose) if (c.tipo == "obiettivi") c.titolo = c.nome + ", " + std::to_string(quanti) + " traguardi";
  } catch (const std::exception& e) { errore(e.what()); }
  if (m.cose.empty() && m.errori.empty()) m.avvisi.push_back("non contiene ancora niente che il gioco usi");
}

// ---- catalogo ------------------------------------------------------------------------------------------------------
Catalogo::Catalogo(std::string base, std::string comprese, std::string casa, bool spente) : base_(std::move(base)), comprese_(std::move(comprese)), casa_(std::move(casa)), spente_(spente), strati_(base_) {
  while (casa_.size() > 1 && casa_.back() == '/') casa_.pop_back();
  std::error_code e;
  if (scrivibile() && fs::is_regular_file(cartella() + "/in_carico.txt", e)) {
    std::ifstream f(cartella() + "/in_carico.txt");
    std::string come, che; f >> come >> std::ws; std::getline(f, che);
    if (come == "controllo") colpevole_ = che;     // si sa quale: si ferma solo lei
    else prudenza_ = "L'ultima volta il gioco si è interrotto mentre caricava " + (che.empty() ? "le mod" : che) + ": per prudenza ora le mod sono tutte ferme. Accenderne o spegnerne una le rimette in moto.";
    scampato();
  }
  rileggi();
  if (!colpevole_.empty()) { scrivi_ordine(); if (const int i = trova(colpevole_); i >= 0) prudenza_ = "L'ultima volta il gioco si è interrotto mentre controllava " + m_[static_cast<size_t>(i)].carta.nome + ": questa mod resta sospesa."; }
}
int Catalogo::trova(const std::string& id) const { for (size_t i = 0; i < m_.size(); ++i) if (m_[i].carta.id == id) return static_cast<int>(i); return -1; }

void Catalogo::rileggi() {
  std::vector<Mod> v;
  for (const bool compresa : {false, true}) {
    const std::string dove = compresa ? comprese_ : cartella();
    if (dove.empty()) continue;
    std::error_code e;
    std::vector<fs::path> c;
    for (fs::directory_iterator i(dove, e), fine; !e && i != fine; i.increment(e)) if (i->is_directory(e) && !i->is_symlink(e) && i->path().filename().string()[0] != '.' && i->path().filename() != "cestino") c.push_back(i->path());
    std::sort(c.begin(), c.end());
    for (const auto& p : c) {
      Mod m;
      m.cartella = p.string(); m.compresa = compresa;
      const std::string nome = p.filename().string();
      if (!fs::is_regular_file(p / "mod.toml", e)) { if (compresa) continue; m.carta.id = minuscolo(nome); m.carta.nome = nome; m.errori.push_back("manca mod.toml, la carta d'identità della mod"); }
      else try { m.carta = leggi_carta((p / "mod.toml").string()); } catch (const std::exception& x) { m.carta.id = minuscolo(nome); m.carta.nome = nome; m.errori.push_back(relativo(m.cartella, x.what())); }
      if (const auto era = std::find_if(v.begin(), v.end(), [&](const Mod& q) { return q.carta.id == m.carta.id; }); era != v.end()) {
        if (compresa) continue;                    // chi gioca ha la sua versione di una mod compresa: vale quella
        m.errori.assign(1, "c'è già una mod con la sigla " + m.carta.id + ", nella cartella " + fs::path(era->cartella).filename().string());
        m.carta.id += "-" + impronta_breve(m.cartella);
      }
      v.push_back(std::move(m));
    }
  }
  m_ = std::move(v);
  leggi_ordine(); leggi_scelte();
  risolvi();
  firma_.clear(); cambiati_i_file();
}

bool Catalogo::cambiati_i_file() {
  std::string f;
  std::error_code e;
  for (const auto& m : m_) f += firma_di(m.cartella);
  for (const std::string& d : {cartella(), comprese_}) if (!d.empty()) for (fs::directory_iterator i(d, e), fine; !e && i != fine; i.increment(e)) if (i->is_directory(e) && i->path().filename().string()[0] != '.') f += i->path().filename().string() + ";";
  if (f == firma_) return false;
  firma_ = f;
  return true;
}

void Catalogo::leggi_ordine() {
  std::vector<std::pair<std::string, bool>> o;
  std::set<std::string> sospese;
  if (scrivibile()) { std::ifstream f(cartella() + "/ordine.txt"); std::string s, id; while (f >> s >> id) if ((s == "+" || s == "-" || s == "!") && o.size() < 4000) { o.emplace_back(id, s == "+"); if (s == "!") sospese.insert(id); } }
  std::vector<Mod> v;
  for (const auto& [id, si] : o) for (auto& m : m_) if (m.carta.id == id && !m.cartella.empty()) { m.accesa = si; v.push_back(std::move(m)); m.cartella.clear(); m.carta.id.clear(); }
  for (const bool compresa : {true, false}) for (auto& m : m_) if (!m.cartella.empty() && m.compresa == compresa) { m.nuova = !compresa; v.push_back(std::move(m)); m.cartella.clear(); }
  m_ = std::move(v);
  for (auto& m : m_) if (sospese.count(m.carta.id) || (!colpevole_.empty() && m.carta.id == colpevole_)) { m.sospesa = true; m.accesa = false; }
}
void Catalogo::scrivi_ordine() const {
  if (!scrivibile()) return;
  std::string s;
  for (const auto& m : m_) s += std::string(m.sospesa ? "! " : m.accesa ? "+ " : "- ") + m.carta.id + "\n";
  try { scrivi(cartella() + "/ordine.txt", s); } catch (const std::exception&) {}
}

// Chi è attiva davvero: accesa, sana, con ciò che richiede acceso e sano, e senza chi non sopporta. Chi è richiesta sta sempre sotto chi la richiede.
void Catalogo::risolvi() {
  const Strati fondo(base_);
  ++giro_;
  // ogni mod si controlla sopra il gioco e ciò che richiede, accesa o no: gli errori si vedono anche prima di accenderla
  for (auto& m : m_) {
    if (!m.errori.empty() && m.cose.empty() && !fs::is_regular_file(m.cartella + "/mod.toml")) continue;
    Strati s = fondo;
    std::string f = firma_di(m.cartella);
    for (const auto& [id, v] : m.carta.richiede) if (const int i = trova(id); i >= 0) { s.sopra(id, m_[static_cast<size_t>(i)].cartella); f += firma_di(m_[static_cast<size_t>(i)].cartella); }
    if (!m.errori.empty() || m.sospesa || spente_) continue;               // la carta stessa non si legge, oppure non si vuole rischiare
    m.vista = true;
    if (const auto i = memoria_.find(f); i != memoria_.end()) { m.cose = i->second.cose; m.errori = i->second.errori; m.avvisi = i->second.avvisi; m.file = i->second.file; m.byte = i->second.byte; continue; }
    scrivi_rischio("controllo " + m.carta.id);
    controlla(m, s);
    scampato();
    if (memoria_.size() > 200) memoria_.clear();
    memoria_[f] = {m.cose, m.errori, m.avvisi, m.file, m.byte};
  }
  for (auto& m : m_) {
    m.attiva = m.accesa; m.perche.clear();
    if (m.sospesa) { m.attiva = false; m.perche = "sospesa: il gioco si è interrotto mentre la controllava"; }
    else if (!m.errori.empty()) { m.attiva = false; m.perche = "ha degli errori"; }
    else if (!m.carta.gioco.empty() && confronta_versioni(STUNTS_VERSIONE, m.carta.gioco) < 0) { m.attiva = false; m.perche = "vuole la versione " + m.carta.gioco + " del gioco, questa è la " + STUNTS_VERSIONE; }
    else if (spente_) { m.attiva = false; m.perche = "il gioco è partito senza mod"; }
    else if (!prudenza_.empty() && colpevole_.empty()) { m.attiva = false; m.perche = "ferma per prudenza"; }
  }
  for (bool ancora = true; ancora;) {
    ancora = false;
    for (auto& m : m_) if (m.attiva) {
      const auto ferma = [&](const std::string& p) { m.attiva = false; m.perche = p; ancora = true; };
      for (const auto& [id, v] : m.carta.richiede) {
        const int i = trova(id);
        if (i < 0) { ferma("le serve " + id + " " + v + ", che non c'è"); break; }
        const Mod& q = m_[static_cast<size_t>(i)];
        if (confronta_versioni(q.carta.versione, v) < 0) { ferma("le serve " + q.carta.nome + " " + v + ", ma c'è la " + q.carta.versione); break; }
        if (!q.attiva) { ferma("le serve " + q.carta.nome + ", che è " + (q.accesa ? "ferma" : "spenta")); break; }
      }
      if (!m.attiva) continue;
      for (const auto& q : m_) if (q.attiva && &q != &m && (std::count(m.carta.esclude.begin(), m.carta.esclude.end(), q.carta.id) || std::count(q.carta.esclude.begin(), q.carta.esclude.end(), m.carta.id)) && &q < &m) { ferma("non va d'accordo con " + q.carta.nome); break; }
    }
  }
  // gli strati, nell'ordine scelto, ma con le richieste sotto; un giro vizioso resta fuori
  strati_ = fondo;
  std::set<std::string> messe;
  for (bool ancora = true; ancora;) {
    ancora = false;
    for (auto& m : m_) if (m.attiva && !messe.count(m.carta.id) && std::all_of(m.carta.richiede.begin(), m.carta.richiede.end(), [&](const auto& r) { return messe.count(r.first) != 0; })) {
      for (auto& c : m.cose) { const Genere* k = nullptr; for (const auto& w : CATEGORIE) if (c.tipo == w.tipo) k = &w;       // chi copre chi dipende da che cosa è acceso
        if (!k || c.tipo == "pista" || c.tipo == "testi" || c.tipo == "obiettivi" || c.tipo == "icone" || c.tipo == "guida" || c.tipo == "scuola") continue;      // questi si aggiungono, non coprono
        for (const char* est : {".toml", ".txt", ".bmp", ".fnt"}) if (const std::string r = std::string(k->cartella) + "/" + c.nome + est; strati_.ha(r)) { const std::string di = strati_.di(r); c.copre = di.empty() ? "il gioco" : di; } }
      strati_.sopra(m.carta.id, m.cartella);
      for (size_t o = 0; o < m.carta.opzioni.size() && o < m.scelte.size(); ++o) if (const auto& v = m.carta.opzioni[o].cartelle[static_cast<size_t>(m.scelte[o])]; !v.empty()) strati_.sopra(m.carta.id, m.cartella + "/varianti/" + v);
      messe.insert(m.carta.id); ancora = true;
      break;
    }
  }
  for (auto& m : m_) if (m.attiva && !messe.count(m.carta.id)) { m.attiva = false; m.perche = "le mod che si richiedono a vicenda non possono partire"; }
  for (auto& m : m_) for (auto& c : m.cose) {      // e chi, alla fine, è stata coperta da un'altra
    c.coperta.clear();
    if (!m.attiva || c.tipo == "testi" || c.tipo == "obiettivi" || c.tipo == "icone" || c.tipo == "scenario") continue;
    for (const auto& w : CATEGORIE) if (c.tipo == w.tipo) for (const char* est : {".toml", ".txt", ".bmp", ".fnt", ".pista", ".TRK"}) if (const std::string r = std::string(w.cartella) + "/" + c.nome + est; fs::exists(m.cartella + "/" + r)) if (const std::string di = strati_.di(r); di != m.carta.id) if (const int i = trova(di); i >= 0) c.coperta = m_[static_cast<size_t>(i)].carta.nome;
  }
}

// ---- opzioni, gruppi, cestino --------------------------------------------------------------------------------------
void Catalogo::leggi_scelte() {
  scelte_.clear(); gruppi_.clear();
  if (scrivibile()) {
    { std::ifstream f(cartella() + "/opzioni.txt"); std::string id, k; int n = 0; while (f >> id >> k >> n) if (scelte_.size() < 4000) scelte_[id + " " + k] = n; }
    std::ifstream f(cartella() + "/gruppi.txt");
    for (std::string r; std::getline(f, r);) {
      if (!r.empty() && r.back() == '\r') r.pop_back();
      if (r.rfind("gruppo ", 0) == 0 && gruppi_.size() < 40) gruppi_.push_back({r.substr(7), {}});
      else if (!gruppi_.empty() && r.size() > 2 && (r[0] == '+' || r[0] == '-') && r[1] == ' ' && gruppi_.back().mod.size() < 4000) gruppi_.back().mod.emplace_back(r.substr(2), r[0] == '+');
    }
  }
  for (auto& m : m_) {
    m.scelte.clear();
    for (const auto& o : m.carta.opzioni) { const auto i = scelte_.find(m.carta.id + " " + o.chiave); m.scelte.push_back(i != scelte_.end() && i->second >= 0 && i->second < static_cast<int>(o.scelte.size()) ? i->second : 0); }
  }
}
void Catalogo::scegli_opzione(size_t i, size_t quale, int n) {
  if (i >= m_.size() || quale >= m_[i].scelte.size()) return;
  Mod& m = m_[i];
  const auto& o = m.carta.opzioni[quale];
  const int q = static_cast<int>(o.scelte.size());
  m.scelte[quale] = ((n % q) + q) % q;
  scelte_[m.carta.id + " " + o.chiave] = m.scelte[quale];
  if (scrivibile()) { std::string s; for (const auto& [k, v] : scelte_) s += k + " " + std::to_string(v) + "\n"; try { scrivi(cartella() + "/opzioni.txt", s); } catch (const std::exception&) {} }
  risolvi();
}
void Catalogo::scrivi_gruppi() const {
  if (!scrivibile()) return;
  std::string s;
  for (const auto& g : gruppi_) { s += "gruppo " + g.nome + "\n"; for (const auto& [id, si] : g.mod) s += std::string(si ? "+ " : "- ") + id + "\n"; }
  scrivi(cartella() + "/gruppi.txt", s);
}
bool Catalogo::salva_gruppo(const std::string& nome) {
  if (nome.empty() || !scrivibile()) return false;
  auto g = std::find_if(gruppi_.begin(), gruppi_.end(), [&](const Gruppo& q) { return q.nome == nome; });
  if (g == gruppi_.end()) { if (gruppi_.size() >= 40) return false; g = gruppi_.insert(gruppi_.end(), {nome, {}}); }
  g->mod.clear();
  for (const auto& m : m_) g->mod.emplace_back(m.carta.id, m.accesa);
  scrivi_gruppi();
  return true;
}
std::string Catalogo::usa_gruppo(size_t g) {
  if (g >= gruppi_.size()) return "";
  prudenza_.clear();
  const Gruppo q = gruppi_[g];
  std::vector<Mod> v;
  std::string manca;
  for (const auto& [id, si] : q.mod) {
    const int i = trova(id);
    if (i < 0) { if (si) manca += (manca.empty() ? "" : ", ") + id; continue; }
    Mod& m = m_[static_cast<size_t>(i)];
    m.accesa = si && !m.sospesa;
    v.push_back(std::move(m)); m = Mod{};
  }
  for (auto& m : m_) if (!m.cartella.empty()) { m.accesa = false; v.push_back(std::move(m)); }
  m_ = std::move(v);
  risolvi(); scrivi_ordine();
  const size_t n = attive();
  return q.nome + ": " + (n == 1 ? std::string("una mod in uso") : std::to_string(n) + " mod in uso") + (manca.empty() ? "" : "; non ci sono più: " + manca);
}
void Catalogo::togli_gruppo(size_t g) { if (g < gruppi_.size()) { gruppi_.erase(gruppi_.begin() + static_cast<std::ptrdiff_t>(g)); scrivi_gruppi(); } }

std::vector<Catalogo::Buttata> Catalogo::cestino() const {
  std::vector<Buttata> v;
  std::error_code e;
  if (scrivibile()) for (fs::directory_iterator i(cartella() + "/cestino", e), fine; !e && i != fine && v.size() < 500; i.increment(e)) {
    if (!i->is_directory(e) || i->is_symlink(e) || !fs::is_regular_file(i->path() / "mod.toml", e)) continue;
    Buttata b;
    b.cartella = i->path().string();
    const std::string n = i->path().filename().string();      // sigla-secondi, o sigla-secondi-2
    for (size_t p = n.find('-'); p != std::string::npos; p = n.find('-', p + 1)) if (n.size() >= p + 11 && std::all_of(n.begin() + static_cast<std::ptrdiff_t>(p) + 1, n.begin() + static_cast<std::ptrdiff_t>(p) + 11, [](char c) { return c >= '0' && c <= '9'; })) b.quando = std::stoll(n.substr(p + 1, 10));
    try { const CartaMod c = leggi_carta((i->path() / "mod.toml").string()); b.id = c.id; b.nome = c.nome; b.versione = c.versione; } catch (const std::exception&) { continue; }      // se la carta non si legge non si saprebbe con che nome rimetterla
    v.push_back(b);
  }
  std::sort(v.begin(), v.end(), [](const Buttata& a, const Buttata& b) { return a.quando != b.quando ? a.quando > b.quando : a.cartella > b.cartella; });
  return v;
}
std::string Catalogo::riprendi(const Buttata& b) {
  std::error_code e;
  if (const int i = trova(b.id); i >= 0 && !m_[static_cast<size_t>(i)].compresa) throw std::runtime_error("c'è già " + m_[static_cast<size_t>(i)].carta.nome + " " + m_[static_cast<size_t>(i)].carta.versione + ": prima va tolta");
  if (fs::exists(cartella() + "/" + b.id, e)) throw std::runtime_error("c'è già una cartella " + b.id);
  fs::rename(b.cartella, cartella() + "/" + b.id, e);
  if (e) throw std::runtime_error("non riesco a riprenderla dal cestino");
  rileggi(); scrivi_ordine();
  return b.id;
}

std::string Catalogo::in_uso() const { std::string s; for (size_t i = 1; i < strati_.tutti().size(); ++i) s += strati_.tutti()[i].id + firma_di(strati_.tutti()[i].cartella); return s; }

std::string Catalogo::accendi(size_t i, bool si) {
  prudenza_.clear();
  Mod& m = m_[i];
  if (m.sospesa) { m.sospesa = false; colpevole_.clear(); }
  std::string detto = m.carta.nome + (si ? ": accesa" : ": spenta");
  m.accesa = si; m.nuova = false;
  if (si) {
    std::set<std::string> viste{m.carta.id};
    std::vector<std::string> coda{m.carta.id};
    while (!coda.empty()) {                        // ciò che le serve si accende con lei
      const int q = trova(coda.back()); coda.pop_back();
      if (q < 0) continue;
      for (const auto& [id, v] : m_[static_cast<size_t>(q)].carta.richiede) if (viste.insert(id).second) { coda.push_back(id); if (const int k = trova(id); k >= 0 && !m_[static_cast<size_t>(k)].accesa) { m_[static_cast<size_t>(k)].accesa = true; detto += ", con " + m_[static_cast<size_t>(k)].carta.nome; } }
    }
  }
  const std::string id = m.carta.id;
  risolvi(); scrivi_ordine();
  if (const int q = trova(id); si && q >= 0 && !m_[static_cast<size_t>(q)].attiva) return m_[static_cast<size_t>(q)].carta.nome + ": " + m_[static_cast<size_t>(q)].perche;
  return detto;
}
void Catalogo::sposta(size_t i, int verso) {
  const auto j = static_cast<std::ptrdiff_t>(i) + verso;
  if (j < 0 || j >= static_cast<std::ptrdiff_t>(m_.size())) return;
  std::swap(m_[i], m_[static_cast<size_t>(j)]);
  risolvi(); scrivi_ordine();
}

std::string Catalogo::in_cestino(const std::string& c) const {
  std::error_code e;
  const std::string radice = cartella() + "/cestino/" + fs::path(c).filename().string() + "-" + std::to_string(std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count());
  std::string dove = radice;
  for (int i = 2; fs::exists(dove, e); ++i) dove = radice + "-" + std::to_string(i);
  fs::create_directories(cartella() + "/cestino", e);
  fs::rename(c, dove, e);
  if (e) throw std::runtime_error("non riesco a spostare nel cestino " + fs::path(c).filename().string());
  return dove;
}
bool Catalogo::cestina(size_t i) {
  if (i >= m_.size() || m_[i].compresa || !scrivibile()) return false;
  in_cestino(m_[i].cartella);
  rileggi(); scrivi_ordine();
  return true;
}

std::string Catalogo::esporta(size_t i) const {
  if (!scrivibile()) throw std::runtime_error("qui non si può salvare");
  const Mod& m = m_.at(i);
  if (!m.errori.empty()) throw std::runtime_error("prima vanno corretti gli errori: " + m.errori.front());
  Pacco p;
  for (const auto& f : file_di(m.cartella)) p.voci.push_back({m.carta.id + "/" + f.nome, leggi(m.cartella + "/" + f.nome)});      // dentro una cartella: chi lo apre a mano non sparge file in giro
  const std::string dove = casa_ + "/esportate/" + m.carta.id + "-" + m.carta.versione + ESTENSIONE;
  scrivi(dove, p.zip());
  return dove;
}

// ---- installare ----------------------------------------------------------------------------------------------------
Catalogo::Esame Catalogo::esamina(const std::string& percorso) {
  if (!scrivibile()) throw std::runtime_error("qui non si può salvare");
  Esame e;
  std::vector<Pacco::Voce> voci;
  std::error_code x;
  if (fs::is_directory(percorso, x)) for (const auto& f : file_di(percorso, &e.lasciati)) voci.push_back({f.nome, leggi(percorso + "/" + f.nome)});
  else voci = Pacco::apri(leggi(percorso, MAX_TUTTI)).voci;
  std::string radice; size_t carte = 0;
  for (const auto& v : voci) if (fs::path(v.nome).filename() == "mod.toml") { ++carte; radice = v.nome.substr(0, v.nome.size() - 8); }
  if (!carte) throw std::runtime_error("non è una mod: manca mod.toml");
  if (carte > 1) throw std::runtime_error("ci sono " + std::to_string(carte) + " mod in un file solo: vanno installate una alla volta");
  e.attesa = cartella() + "/.attesa-" + impronta_breve(percorso + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  try {
    for (const auto& v : voci) {
      if (v.nome.rfind(radice, 0) != 0) { e.lasciati.push_back(v.nome + ": è fuori dalla cartella della mod"); continue; }
      const std::string n = v.nome.substr(radice.size());
      if (!percorso_sicuro(n)) throw std::runtime_error("nome di file non ammesso: " + n.substr(0, 60));
      if (!ammesso(n) || n[0] == '.' || n.find("/.") != std::string::npos) { e.lasciati.push_back(n + ": non è un tipo di file che il gioco usa"); continue; }
      scrivi(e.attesa + "/" + n, v.dati);
    }
    e.mod.cartella = e.attesa;
    try { e.mod.carta = leggi_carta(e.attesa + "/mod.toml"); } catch (const std::exception& w) { throw std::runtime_error(relativo(e.attesa, w.what())); }
    Strati s{base_};
    for (const auto& [id, v] : e.mod.carta.richiede) {
      const int i = trova(id);
      if (i >= 0) s.sopra(id, m_[static_cast<size_t>(i)].cartella);
      if (i < 0 || confronta_versioni(m_[static_cast<size_t>(i)].carta.versione, v) < 0) e.mod.perche = "le serve " + id + " " + v + (i < 0 ? ", che non c'è" : ", ma c'è la " + m_[static_cast<size_t>(i)].carta.versione);
    }
    controlla(e.mod, s);
    if (const int i = trova(e.mod.carta.id); i >= 0) e.prima = m_[static_cast<size_t>(i)].carta.versione;
  } catch (...) { annulla(e); throw; }
  return e;
}
void Catalogo::annulla(const Esame& e) const {                // si toglie solo ciò che ha scritto l'esame, e solo se è davvero una cartella d'attesa
  if (scrivibile() && e.attesa.rfind(cartella() + "/.attesa-", 0) == 0) { std::error_code x; fs::remove_all(e.attesa, x); }
}
std::string Catalogo::installa(const Esame& e, bool accesa) {
  const std::string id = e.mod.carta.id, dove = cartella() + "/" + id;
  if (!sigla_mod(id)) throw std::runtime_error("sigla non valida");
  std::error_code x;
  bool era = accesa;
  std::string vecchia;
  if (const int i = trova(id); i >= 0) { era = accesa || m_[static_cast<size_t>(i)].accesa; if (!m_[static_cast<size_t>(i)].compresa) vecchia = m_[static_cast<size_t>(i)].cartella; }
  if (!vecchia.empty()) vecchia = in_cestino(vecchia);       // la versione di prima resta nel cestino
  else if (fs::exists(dove, x)) in_cestino(dove);
  fs::rename(e.attesa, dove, x);
  if (x) throw std::runtime_error("non riesco a scrivere " + dove);
  rileggi();
  if (const int i = trova(id); i >= 0) { if (era) accendi(static_cast<size_t>(i), true); else { m_[static_cast<size_t>(i)].nuova = false; scrivi_ordine(); } }
  return id;
}

// ---- prudenza ------------------------------------------------------------------------------------------------------
void Catalogo::scrivi_rischio(const std::string& s) const { if (scrivibile()) try { scrivi(cartella() + "/in_carico.txt", s + "\n"); } catch (const std::exception&) {} }
void Catalogo::rischio(const std::string& che) const { if (attive()) scrivi_rischio("uso " + che); }
void Catalogo::scampato() const { std::error_code e; if (scrivibile()) fs::remove(cartella() + "/in_carico.txt", e); }

// ---- creare --------------------------------------------------------------------------------------------------------
std::string Catalogo::crea(const Ricetta& r) {
  if (!scrivibile()) throw std::runtime_error("qui non si può salvare");
  std::string id = r.dentro, cart;
  const std::string nome = r.nome.empty() ? "La mia mod" : r.nome;
  if (id.empty()) {
    for (const char c : minuscolo(Archivio::nome_di_file(nome))) if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) id += c; else if (!id.empty() && id.back() != '-') id += '-';
    id = id.substr(0, 24);
    while (!id.empty() && id.back() == '-') id.pop_back();
    if (id.size() < 2) id = "mia-mod";
    const std::string radice = id;
    std::error_code e;
    for (int i = 2; trova(id) >= 0 || fs::exists(cartella() + "/" + id, e); ++i) id = radice + "-" + std::to_string(i);
    cart = cartella() + "/" + id;
  } else {
    const int i = trova(id);
    if (i < 0 || m_[static_cast<size_t>(i)].compresa) throw std::runtime_error("si può aggiungere solo a una mod propria");
    cart = m_[static_cast<size_t>(i)].cartella;
  }
  const Strati& s = strati_;
  std::vector<std::pair<std::string, std::string>> file;     // prima si prepara tutto, poi si scrive
  std::string dice;
  const auto riga = [](std::string& t, const std::string& chiave, const std::string& valore) {      // cambia una riga "chiave = ..." di un TOML lasciando il commento
    for (size_t p = 0; p < t.size();) {
      const size_t f = std::min(t.find('\n', p), t.size());
      if (t.compare(p, chiave.size(), chiave) == 0 && (t[p + chiave.size()] == ' ' || t[p + chiave.size()] == '=')) {
        const size_t v = t.find('"', p), w = v < f ? t.find('"', v + 1) : std::string::npos;
        if (v < f && w < f) { t.replace(v, w - v + 1, "\"" + valore + "\""); return; }
      }
      p = f + 1;
    }
  };
  std::string pulito;                                        // il nome come può stare fra virgolette
  for (const char c : nome) if (c != '"' && c != '\\' && static_cast<unsigned char>(c) >= 32) pulito += c;
  const auto codice = [&](size_t lungo, const std::string& cartella_, const std::string& riserva) {
    std::string c;
    for (const char k : Archivio::nome_di_file(nome)) if (((k >= 'A' && k <= 'Z') || (k >= '0' && k <= '9')) && c.size() < lungo) c += k;
    if (c.empty()) c = riserva;
    const std::string radice = c;
    for (int i = 2; s.ha(cartella_ + "/" + c + ".toml") || fs::exists(cart + "/" + cartella_ + "/" + c + ".toml"); ++i) { const std::string k = std::to_string(i); c = radice.substr(0, lungo - std::min(lungo - 1, k.size())) + k; }
    return c;
  };
  if (r.tipo == "auto") {
    const std::string f = "auto/" + r.da + ".toml";
    if (!s.ha(f)) throw std::runtime_error("non c'è nessuna auto " + r.da);
    const Scheda a = leggi_scheda(s.file(f));
    const std::string c = codice(4, "auto", "AUTO");
    std::string t = leggi(s.file(f));
    riga(t, "id", c); riga(t, "nome", pulito.substr(0, 60)); riga(t, "breve", pulito.substr(0, 18)); riga(t, "corpo", c); riga(t, "cruscotto", c);
    file = {{"auto/" + c + ".toml", t}, {"forme/" + c + ".txt", leggi(s.file("forme/" + a.corpo + ".txt"))}, {"cruscotti/" + c + ".txt", leggi(s.file("cruscotti/" + a.plancia + ".txt"))}};
    dice = "auto/" + c + ".toml: motore, massa, gomme, danni. forme/" + c + ".txt: la carrozzeria. cruscotti/" + c + ".txt: il posto di guida. Copia di " + a.nome + ".";
  } else if (r.tipo == "pilota") {
    const std::string f = "piloti/" + r.da + ".toml";
    if (!s.ha(f)) throw std::runtime_error("non c'è nessun pilota " + r.da);
    const std::string c = codice(4, "piloti", "PIL");
    std::string t = leggi(s.file(f));
    riga(t, "id", c); riga(t, "nome", pulito.substr(0, 48));
    file = {{"piloti/" + c + ".toml", t}};
    for (const char* q : {"_grande", "_neutro", "_lieto", "_cupo"}) if (const std::string b = "piloti/ritratti/" + r.da + q + ".bmp"; s.ha(b)) file.emplace_back("piloti/ritratti/" + c + q + ".bmp", leggi(s.file(b)));
    dice = "piloti/" + c + ".toml: come guida e che cosa dice. piloti/ritratti: il volto, quattro BMP a 256 colori.";
  } else if (r.tipo == "pista") {
    Bozza b = Archivio::apri(r.da);
    const std::string c = Archivio::nome_di_file(b.titolo.empty() ? fs::path(r.da).stem().string() : b.titolo);
    if (b.autore.empty()) b.autore = r.autore;
    file = {{"piste/" + c + ".pista", Archivio::documento(b)}};
    dice = "piste/" + c + ".pista: la pista, in un file di testo.";
  } else if (r.tipo == "scenario") {
    const int q = grafica::numero_scenario(r.da);
    if (q < 0) throw std::runtime_error("non c'è nessuno scenario " + r.da);
    file = {{"scenari/" + r.da + ".txt", grafica::testo_scenario(q)}};
    dice = "scenari/" + r.da + ".txt: colori, luce e cielo.";
  } else if (r.tipo == "vita") {
    const int q = grafica::numero_scenario(r.da);
    if (q < 0) throw std::runtime_error("non c'è nessuno scenario " + r.da);
    file = {{grafica::file_vita(q), leggi(s.file(grafica::file_vita(q)), 256 * 1024)}};
    dice = std::string(grafica::file_vita(q)) + ": pubblico, commissari, animali, mezzi e cielo.";
  } else if (r.tipo == "testi") {
    file = {{"testi/" + id + ".txt", "# Una riga per frase: ORIGINALE = TRADUZIONE. {1}, {2} stanno al posto di ciò che cambia.\n# L'elenco delle frasi del gioco si ottiene con: stunts --raccogli-testi frasi.txt\nGarage e piste = Garage e piste\n"}};
    dice = "testi/" + id + ".txt: le parole del gioco, da tradurre o cambiare.";
  } else if (r.tipo == "file") {
    std::string d;
    if (r.da.rfind("scenari/", 0) == 0 && !s.ha(r.da)) { const int q = grafica::numero_scenario(fs::path(r.da).stem().string()); if (q < 0) throw std::runtime_error("non c'è " + r.da); d = grafica::testo_scenario(q); }
    else { if (!percorso_sicuro(r.da) || !ammesso(r.da) || !s.ha(r.da)) throw std::runtime_error("non c'è " + r.da); d = leggi(s.file(r.da)); }
    file = {{r.da, d}};
    dice = r.da + ": prende il posto di quello del gioco finché la mod è accesa.";
  } else if (r.tipo != "niente") throw std::runtime_error("non so creare " + r.tipo);
  for (const auto& [n, d] : file) if (fs::exists(cart + "/" + n)) throw std::runtime_error(n + " c'è già in questa mod");
  if (r.dentro.empty()) {
    CartaMod c;
    c.id = id; c.nome = pulito.substr(0, 48); c.autore = r.autore.empty() ? "chi gioca" : r.autore.substr(0, 48); c.versione = "0.1"; c.licenza = "CC-BY-4.0";
    c.descrizione = "Cominciata dal gioco: qui si racconta che cosa cambia.";
    file.emplace_back("mod.toml", scrivi_carta(c));
    file.emplace_back("LEGGIMI.txt", nome + "\n\nUna mod per Stunts: solo dati, da cambiare con un editor di testo qualunque. Il gioco rilegge i file da solo quando si torna alla schermata Mod.\nLa guida con tutti i formati: docs/MOD.md nella cartella del gioco.\n\n" + dice + "\n");
  }
  for (const auto& [n, d] : file) scrivi(cart + "/" + n, d);
  rileggi();
  if (const int i = trova(id); i >= 0) accendi(static_cast<size_t>(i), true);
  return id;
}

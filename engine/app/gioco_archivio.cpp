#include "gioco_archivio.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>
#include <stdexcept>

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
constexpr std::uintmax_t MASSIMO = 256 * 1024;                // nessun file di pista è più grande: il resto si rifiuta senza leggerlo
std::string maiuscolo(std::string s) { for (auto& c : s) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32); return s; }
std::string leggi_tutto(const std::string& file) {
  std::error_code e;
  const auto n = fs::file_size(file, e);
  if (e) throw std::runtime_error("non riesco a leggere " + fs::path(file).filename().string());
  if (n > MASSIMO) throw std::runtime_error(fs::path(file).filename().string() + " è troppo grande per essere una pista");
  std::ifstream f(file, std::ios::binary);
  return {std::istreambuf_iterator<char>(f), {}};
}
void scrivi(const std::string& file, const std::string& dati) {                   // prima accanto, poi al suo posto: un'interruzione non lascia un file a metà
  std::error_code e;
  fs::create_directories(fs::path(file).parent_path(), e);
  const std::string prov = file + ".nuovo";
  { std::ofstream f(prov, std::ios::binary); f.write(dati.data(), static_cast<std::streamsize>(dati.size())); f.flush(); if (!f) throw std::runtime_error("non riesco a scrivere " + file); }
  fs::rename(prov, file, e);
  if (e) throw std::runtime_error("non riesco a scrivere " + file);
}
std::string byte(const Bozza& b) { const auto d = b.trk(); return {d.begin(), d.end()}; }
std::vector<fs::path> file_di(const std::string& cartella, const std::string& estensione) {
  std::vector<fs::path> v;
  std::error_code e;
  for (fs::directory_iterator i(cartella, e), fine; !e && i != fine; i.increment(e)) if (i->is_regular_file(e) && maiuscolo(i->path().extension().string()) == estensione) v.push_back(i->path());
  std::sort(v.begin(), v.end());
  return v;
}
}  // namespace

Archivio::Archivio(std::string originali, std::string casa, std::string stampi, std::string nostre) : originali_(std::move(originali)), casa_(std::move(casa)), cartella_stampi_(std::move(stampi)), nostre_(std::move(nostre)) { rileggi(); }

void Archivio::rileggi() {
  voci_.clear(); stampi_.clear();
  if (scrivibile()) for (const auto& p : file_di(cartella(), ".TRK")) {
    try {
      const Bozza b = apri(p.string());
      const std::string n = p.stem().string();
      char k[16]; std::snprintf(k, sizeof k, "@%08x", b.firma());
      std::string chiave = n; for (auto& c : chiave) if (c == ' ') c = '_';
      voci_.push_back({p.string(), n, b.titolo.empty() ? n : b.titolo, b.autore, chiave + k, true, b.tempo_autore, b.auto_autore, "", false, ""});
    } catch (const std::exception&) {}             // un file rovinato non deve togliere di mezzo gli altri
  }
  for (const auto& m : mod_) for (const char* tipo : {".TRK", ".PISTA"}) for (const auto& p : file_di(m.cartella + "/piste", tipo)) try {
    const Bozza b = apri(p.string());
    const std::string n = p.stem().string();
    char k[16]; std::snprintf(k, sizeof k, "@%08x", b.firma());
    std::string chiave = n; for (auto& c : chiave) if (c == ' ') c = '_';                            // la stessa chiave che avrebbe fra le proprie: i tempi seguono la pista
    voci_.push_back({p.string(), m.id + "/" + n, b.titolo.empty() ? n : b.titolo, b.autore, chiave + k, false, b.tempo_autore, b.auto_autore, m.id, false, ""});
  } catch (const std::exception&) {}
  for (const auto& f : Pista::elenco(nostre_)) try { const std::string n = fs::path(f).stem().string(); const Bozza b = apri(f); voci_.push_back({f, n, b.titolo.empty() ? n : b.titolo, b.autore, n, false, 0, "", "", true, b.note}); } catch (const std::exception&) {}
  for (const auto& f : Pista::elenco(originali_)) { const std::string n = fs::path(f).stem().string(); if (trova(n) < 0 || !voci_[static_cast<size_t>(trova(n))].nostra) voci_.push_back({f, n, n, "", n, false, 0, "", "", false, ""}); }
  std::vector<std::pair<std::string, bool>> dove;
  if (scrivibile()) dove.emplace_back(casa_ + "/stampi", true);
  for (const auto& m : mod_) dove.emplace_back(m.cartella + "/stampi", false);
  dove.emplace_back(cartella_stampi_, false);
  for (const auto& [cart, mio] : dove) {
    for (const auto& p : file_di(cart, ".TXT")) try { Stampo s; if (Ritaglio::leggi(leggi_tutto(p.string()), s.r)) { if (s.r.nome.empty()) s.r.nome = p.stem().string(); s.file = p.string(); s.mio = mio; stampi_.push_back(std::move(s)); } } catch (const std::exception&) {}
  }
}

int Archivio::trova(const std::string& nome) const { const std::string m = maiuscolo(nome); for (size_t i = 0; i < voci_.size(); ++i) if (maiuscolo(voci_[i].nome) == m) return static_cast<int>(i); return -1; }

Bozza Archivio::apri(const std::string& file) {
  const std::string d = leggi_tutto(file);
  if (d.size() < 4000 && maiuscolo(fs::path(file).extension().string()) == ".TRK") {
    Bozza b = Bozza::da_trk({d.begin(), d.end()});
    const std::string s = fs::path(file).replace_extension(".txt").string();
    std::error_code e;
    if (fs::is_regular_file(s, e)) try { const Bozza t = b; b.leggi_scheda(leggi_tutto(s)); b.celle = t.celle; b.terreni = t.terreni; b.scenario = t.scenario; } catch (const std::exception&) {}
    return b;
  }
  Bozza b;
  if (Bozza::da_codice(d, b)) { b.leggi_scheda(d); return b; }
  if (d.size() == 1802) return Bozza::da_trk({d.begin(), d.end()});
  throw std::runtime_error(fs::path(file).filename().string() + ": non è una pista di Stunts");
}

std::string Archivio::nome_di_file(const std::string& titolo, size_t lungo) {
  std::string n;
  for (size_t i = 0; i < titolo.size() && n.size() < lungo; ++i) {
    const auto c = static_cast<unsigned char>(titolo[i]);
    if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_') n += static_cast<char>(c);
    else if (c == 0xC3 && i + 1 < titolo.size()) {             // le accentate più comuni perdono l'accento
      const int k = static_cast<unsigned char>(titolo[++i]) & 0x1F;
      n += k <= 5 ? 'A' : k >= 8 && k <= 11 ? 'E' : k >= 12 && k <= 15 ? 'I' : k >= 18 && k <= 22 ? 'O' : k >= 25 && k <= 28 ? 'U' : '_';
    }
    else if (c == ' ' || c == '.' || c == '\'') { if (!n.empty() && n.back() != '_') n += '_'; }
  }
  while (!n.empty() && n.back() == '_') n.pop_back();
  n = maiuscolo(n);
  for (const char* riservato : {"CON", "PRN", "AUX", "NUL"}) if (n == riservato) n += "_1";       // nomi che DOS e Windows non accettano
  return n.empty() ? "PISTA" : n;
}
std::string Archivio::nome_libero(const std::string& nome) const {
  std::string n = nome;
  for (int i = 2; trova(n) >= 0; ++i) { const std::string k = "_" + std::to_string(i); n = nome.substr(0, 24 - k.size()) + k; }
  return n;
}

void Archivio::in_cestino(const std::string& file) const {
  std::error_code e;
  if (!fs::exists(file, e)) return;
  const std::string c = cartella() + "/cestino";
  fs::create_directories(c, e);
  const auto ora = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
  const fs::path p(file);
  fs::rename(p, fs::path(c) / (p.stem().string() + "-" + std::to_string(ora) + p.extension().string()), e);
}

std::string Archivio::salva(Bozza& b, const std::string& nome) {
  if (!scrivibile()) throw std::runtime_error("qui non si può salvare");
  const std::string n = nome_di_file(nome), f = cartella() + "/" + n + ".TRK";
  if (const int i = trova(n); i >= 0 && !voci_[static_cast<size_t>(i)].mia) throw std::runtime_error(n + " è il nome di una pista del gioco: scegline un altro");
  std::error_code e;
  if (fs::exists(f, e)) { bool uguale = false; try { uguale = apri(f).firma() == b.firma(); } catch (const std::exception&) {} if (!uguale) { fs::create_directories(cartella() + "/cestino", e); fs::copy_file(f, cartella() + "/cestino/" + n + "-prima.TRK", fs::copy_options::overwrite_existing, e); } }      // la versione di prima resta nel cestino
  scrivi(f, byte(b));
  scrivi(cartella() + "/" + n + ".txt", b.scheda());
  b.salvata();
  rileggi();
  return f;
}
bool Archivio::cestina(const std::string& nome) {
  const int i = trova(nome);
  if (i < 0 || !voci_[static_cast<size_t>(i)].mia) return false;
  const std::string f = voci_[static_cast<size_t>(i)].file;
  in_cestino(f); in_cestino(fs::path(f).replace_extension(".txt").string());
  rileggi();
  return true;
}

std::string Archivio::documento(const Bozza& b) {
  return "# Una pista per Stunts. Per provarla: nell'editor, Importa; oppure trascina questo file sulla finestra del gioco.\n# È un file di testo: si può anche copiare e incollare in un messaggio.\n" + b.scheda() + "codice " + b.codice() + "\n";
}
std::string Archivio::esporta(const Bozza& b, const std::string& nome) {
  if (!scrivibile()) throw std::runtime_error("qui non si può salvare");
  const std::string n = nome_di_file(nome), c = cartella_esportate();
  std::string dos;                                 // il gioco del 1990 accetta otto lettere
  for (const char x : n) if (dos.size() < 8 && x != '-') dos += x;
  scrivi(c + "/" + (dos.empty() ? "PISTA" : dos) + ".TRK", byte(b));
  scrivi(c + "/" + n + ".pista", documento(b));
  return c;
}
std::string Archivio::importa_file(const std::string& file) {
  Bozza b = apri(file);
  std::string n = nome_di_file(fs::path(file).stem().string());
  if (b.titolo.empty()) b.titolo = fs::path(file).stem().string();
  for (const auto& v : voci_) if (v.mia) try { if (apri(v.file).firma() == b.firma()) return v.nome; } catch (const std::exception&) {}       // c'è già, identica
  n = nome_libero(n);
  salva(b, n);
  return n;
}
std::string Archivio::importa_testo(const std::string& testo) {
  Bozza b;
  if (!Bozza::da_codice(testo, b)) throw std::runtime_error("negli appunti non c'è il codice di una pista");
  b.leggi_scheda(testo);
  for (const auto& v : voci_) if (v.mia) try { if (apri(v.file).firma() == b.firma()) return v.nome; } catch (const std::exception&) {}
  const std::string n = nome_libero(nome_di_file(b.titolo));
  salva(b, n);
  return n;
}

void Archivio::ricovera(const Bozza& b, const std::string& nome) { if (scrivibile()) try { scrivi(casa_ + "/editor_in_corso.pista", "file " + nome + "\n" + documento(b)); } catch (const std::exception&) {} }
std::optional<std::pair<std::string, Bozza>> Archivio::ricoverata() const {
  const std::string f = casa_ + "/editor_in_corso.pista";
  std::error_code e;
  if (!scrivibile() || !fs::is_regular_file(f, e)) return std::nullopt;
  try {
    const std::string d = leggi_tutto(f);
    Bozza b;
    if (!Bozza::da_codice(d, b)) return std::nullopt;
    b.leggi_scheda(d);
    std::string n;
    if (d.rfind("file ", 0) == 0) n = d.substr(5, d.find('\n') - 5);
    return std::pair{n, b};
  } catch (const std::exception&) { return std::nullopt; }
}
void Archivio::dimentica() { std::error_code e; if (scrivibile()) fs::remove(casa_ + "/editor_in_corso.pista", e); }

bool Archivio::salva_stampo(Ritaglio r, const std::string& nome) {
  if (!scrivibile()) return false;
  r.nome = nome;
  std::string n = nome_di_file(nome);
  std::error_code e;
  for (int i = 2; fs::exists(casa_ + "/stampi/" + n + ".txt", e); ++i) n = nome_di_file(nome).substr(0, 20) + "_" + std::to_string(i);
  try { scrivi(casa_ + "/stampi/" + n + ".txt", r.testo()); } catch (const std::exception&) { return false; }
  rileggi();
  return true;
}
bool Archivio::cestina_stampo(size_t i) {
  if (i >= stampi_.size() || !stampi_[i].mio) return false;
  in_cestino(stampi_[i].file);
  rileggi();
  return true;
}

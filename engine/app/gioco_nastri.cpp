#include "gioco_nastri.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include "gioco_archivio.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
constexpr std::uintmax_t MASSIMO = 24u << 20;
std::string tutto(const std::string& file) {
  std::error_code e;
  const auto n = fs::file_size(file, e);
  if (e) throw std::runtime_error("non si legge " + fs::path(file).filename().string());
  if (n > MASSIMO) throw std::runtime_error(fs::path(file).filename().string() + " è troppo grande per essere un replay");
  std::ifstream f(file, std::ios::binary);
  std::string s{std::istreambuf_iterator<char>(f), {}};
  if (!f && s.empty()) throw std::runtime_error("non si legge " + fs::path(file).filename().string());
  return s;
}
// Della corsa si vuole sapere solo di chi è e in quanto tempo: si leggono la coda dell'archivio e la sua carta, e il resto resta sul disco.
CartaReplay solo_carta(const std::string& file, std::uintmax_t peso) {
  constexpr size_t CODA = 4096;
  if (peso <= CODA * 4 || peso > MASSIMO) return Replay::solo_carta(tutto(file));
  std::string z(static_cast<size_t>(peso), '\0');
  std::ifstream f(file, std::ios::binary);
  const auto prendi = [&](size_t da, size_t quanti) { f.seekg(static_cast<std::streamoff>(da)); f.read(z.data() + da, static_cast<std::streamsize>(quanti)); return static_cast<bool>(f); };
  const size_t inizio = z.size() - CODA;
  if (!prendi(0, 4) || !prendi(inizio, CODA)) return Replay::solo_carta(tutto(file));
  const auto u32 = [&](size_t o) { std::uint32_t v = 0; for (size_t i = 0; i < 4; ++i) v |= static_cast<std::uint32_t>(static_cast<unsigned char>(z[o + i])) << (8 * i); return static_cast<size_t>(v); };
  for (size_t k = z.find("gara.txt", inizio); k != std::string::npos; k = z.find("gara.txt", k + 1)) {
    if (k < inizio + 46 || z.compare(k - 46, 4, "PK\x01\x02") != 0) continue;
    const size_t dove = u32(k - 46 + 42), quanti = u32(k - 46 + 20) + 128;
    if (dove >= z.size() || !prendi(dove, std::min(quanti, z.size() - dove))) break;
    return Replay::solo_carta(z);
  }
  return Replay::solo_carta(tutto(file));
}
void scrivi(const std::string& file, const std::string& dati) {                // prima accanto, poi si scambia: un'interruzione non lascia un file a metà
  std::error_code e;
  fs::create_directories(fs::path(file).parent_path(), e);
  const std::string prov = file + ".nuovo";
  { std::ofstream f(prov, std::ios::binary); f.write(dati.data(), static_cast<std::streamsize>(dati.size())); if (!f.flush()) throw std::runtime_error("non si riesce a scrivere " + fs::path(file).filename().string()); }
  fs::rename(prov, file, e);
  if (e) throw std::runtime_error("non si riesce a scrivere " + fs::path(file).filename().string());
}
std::string per_file(const std::string& s) {       // le chiavi dei primati contengono segni che certi dischi non accettano
  std::string n;
  for (const char c : s) n += (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_' ? std::string(1, c) : c == '*' ? "+assetto" : c == '~' ? "+mod" : c == '@' || c == '%' ? "+" : "_";
  return n;
}
}  // namespace

Replay Nastri::leggi(const std::string& file) { return Replay::leggi(tutto(file)); }

void Nastri::rileggi() {
  aspetta();
  voci_.clear();
  if (casa_.empty()) return;
  std::vector<std::pair<std::int64_t, Voce>> v;
  for (const bool primati : {false, true}) {
    std::error_code e;
    for (fs::directory_iterator i(cartella() + (primati ? "/primati" : ""), e), fine; !e && i != fine && v.size() < 4000; i.increment(e)) {
      std::error_code x;
      if (i->path().extension() != ".replay" || !i->is_regular_file(x)) continue;
      const std::string f = i->path().string();
      if (const Letto& l = leggi_carta(f); l.bene) v.emplace_back(l.quando, Voce{f, l.carta, primati, l.peso});      // uno rovinato non toglie di mezzo gli altri
    }
  }
  std::stable_sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
  for (auto& [q, x] : v) voci_.push_back(std::move(x));
}

const Nastri::Letto& Nastri::leggi_carta(const std::string& f) {
  std::error_code e, x;
  const auto peso = fs::file_size(f, e);
  const auto quando = static_cast<std::int64_t>(fs::last_write_time(f, x).time_since_epoch().count());
  Letto& l = letti_[f];
  if (e || x) { l = {}; return l; }
  if (l.peso == peso && l.quando == quando) return l;
  l = {peso, quando, false, {}};
  try { l.carta = solo_carta(f, peso); l.bene = true; } catch (const std::exception&) {}
  return l;
}
const CartaReplay* Nastri::carta(const std::string& f) { if (f.empty()) return nullptr; if (in_scrittura_.count(f)) aspetta(); const Letto& l = leggi_carta(f); return l.bene ? &l.carta : nullptr; }

int Nastri::trova(const std::string& file) const { for (size_t i = 0; i < voci_.size(); ++i) if (voci_[i].file == file) return static_cast<int>(i); return -1; }
std::string Nastri::primato(const std::string& pista, const std::string& chiave) const { return casa_.empty() ? "" : cartella() + "/primati/" + per_file(pista) + "__" + per_file(chiave) + ".replay"; }
double Nastri::tempo(const std::string& file) {
  if (const auto i = in_scrittura_.find(file); i != in_scrittura_.end()) return i->second;
  const CartaReplay* c = carta(file);
  return c ? c->tempo : 0;
}
std::string Nastri::migliore(const std::string& pista) {
  std::string m; double t = 0;
  if (casa_.empty()) return m;
  aspetta();
  const std::string inizio = per_file(pista) + "__";
  std::error_code e;
  for (fs::directory_iterator i(cartella() + "/primati", e), fine; !e && i != fine; i.increment(e)) {
    if (i->path().extension() != ".replay" || i->path().filename().string().rfind(inizio, 0) != 0) continue;
    const std::string f = i->path().string();
    if (const CartaReplay* c = carta(f); c && c->chiave_primato() == pista && c->tempo > 0 && (t == 0 || c->tempo < t)) { t = c->tempo; m = f; }
  }
  return m;
}

bool Nastri::conserva(std::shared_ptr<const Replay> r) {
  if (casa_.empty() || r->carta.tempo <= 0) return false;
  const std::string f = primato(r->carta.chiave_primato(), r->carta.chiave_auto);
  if (const double era = tempo(f); era > 0 && era <= r->carta.tempo) return false;
  aspetta();                                       // due scritture sullo stesso file non si accavallano
  in_scrittura_[f] = r->carta.tempo;
  scrive_.push_back(std::async(std::launch::async, [r = std::move(r), f] { try { scrivi(f, r->file()); } catch (const std::exception&) {} }));      // disco pieno o protetto: si gioca lo stesso
  return true;
}

std::string Nastri::libero(const std::string& nome) const {
  std::string q = nome;
  for (size_t i = 1; i + 1 < q.size(); ++i) if ((q[i] == ':' || q[i] == '.') && std::isdigit(static_cast<unsigned char>(q[i - 1])) && std::isdigit(static_cast<unsigned char>(q[i + 1]))) q[i] = '-';      // 4:30.47 si legge ancora: 4-30-47
  const std::string base = Archivio::nome_di_file(q, 60);
  std::error_code e;
  std::string f = cartella() + "/" + base + ".replay";
  for (int i = 2; fs::exists(f, e) && i < 10000; ++i) f = cartella() + "/" + base + "_" + std::to_string(i) + ".replay";
  return f;
}
std::string Nastri::salva(Replay r, const std::string& nome) {
  if (casa_.empty()) throw std::runtime_error("qui non si può salvare");
  r.carta.nome = nome;
  const std::string f = libero(nome);
  scrivi(f, r.file());
  rileggi();
  return f;
}
std::string Nastri::importa(const std::string& file) {
  Replay r = leggi(file);
  std::error_code e;
  const fs::path p(file);
  if (!casa_.empty() && (fs::equivalent(p.parent_path(), cartella(), e) || fs::equivalent(p.parent_path(), cartella() + "/primati", e))) return file;      // è già dei nostri
  const std::string byte = r.file();
  for (const auto& v : voci_) if (!v.primato && v.carta.impronta == r.carta.impronta && v.carta.pista == r.carta.pista) return v.file;      // c'è già
  return salva(std::move(r), r.carta.nome.empty() ? p.stem().string() : r.carta.nome);
}
std::string Nastri::rinomina(size_t i, const std::string& nome) {
  if (i >= voci_.size() || voci_[i].primato || nome.empty()) return "";
  Replay r = leggi(voci_[i].file);
  const std::string era = voci_[i].file, f = salva(std::move(r), nome);
  std::error_code e;
  fs::remove(era, e);                              // la stessa registrazione è appena stata riscritta col nome nuovo
  rileggi();
  return f;
}
bool Nastri::cestina(size_t i) {
  if (i >= voci_.size()) return false;
  aspetta();
  const fs::path f(voci_[i].file), c = fs::path(cartella()) / "cestino";
  std::error_code e;
  fs::create_directories(c, e);
  fs::path dove = c / f.filename();
  for (int k = 2; fs::exists(dove, e) && k < 10000; ++k) dove = c / (f.stem().string() + "_" + std::to_string(k) + ".replay");
  fs::rename(f, dove, e);
  const bool fatto = !e;
  rileggi();
  return fatto;
}

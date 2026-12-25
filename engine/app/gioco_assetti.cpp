#include "gioco_assetti.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include "gioco_archivio.hpp"

using namespace nucleo;
namespace fs = std::filesystem;

namespace {
std::string tutto(const std::string& file) {
  std::ifstream f(file, std::ios::binary);
  if (!f) throw std::runtime_error("non si legge " + file);
  std::string s(20001, '\0');
  f.read(s.data(), static_cast<std::streamsize>(s.size()));
  s.resize(static_cast<size_t>(f.gcount()));
  return s;
}
void scrivi(const std::string& file, const std::string& testo) {      // prima accanto, poi si scambia
  std::error_code e;
  fs::create_directories(fs::path(file).parent_path(), e);
  const std::string prov = file + ".nuovo";
  { std::ofstream f(prov, std::ios::binary); f << testo; if (!f.flush()) throw std::runtime_error("non si riesce a scrivere " + file); }
  fs::rename(prov, file, e);
  if (e) throw std::runtime_error("non si riesce a scrivere " + file);
}
bool nel_cestino(const std::string& casa, const std::string& file) {
  std::error_code e;
  const fs::path c = fs::path(casa) / "assetti" / "cestino", f(file);
  fs::create_directories(c, e);
  const std::string base = f.parent_path().filename().string() + "_" + f.stem().string();
  fs::path dove = c / (base + ".txt");
  for (int i = 2; fs::exists(dove, e) && i < 1000; ++i) dove = c / (base + "_" + std::to_string(i) + ".txt");
  fs::rename(f, dove, e);
  return !e;
}
}  // namespace

const Assetti::Montato& Assetti::su(const Scheda& s) {
  if (const auto i = m_.find(s.id); i != m_.end()) return i->second;
  Montato m;
  if (!casa_.empty()) {
    const std::string f = cartella(s) + "/in_uso.txt";
    std::error_code e;
    if (fs::exists(f, e)) try { auto q = leggi_assetto(tutto(f), s, f); m = {std::move(q.a), std::move(q.nome)}; } catch (const std::exception&) { m = {}; }      // rovinato: si riparte di serie
  }
  return m_[s.id] = std::move(m);
}

void Assetti::monta(const Scheda& s, const Assetto& a, const std::string& da) {
  Montato m{entro(s, a), da};
  if (m.a.di_serie()) m.da.clear();
  m_[s.id] = m;
  if (casa_.empty()) return;
  const std::string f = cartella(s) + "/in_uso.txt";
  std::error_code e;
  if (m.a.di_serie()) { fs::remove(f, e); return; }
  try { scrivi(f, scrivi_assetto(s, {m.da, s.id, "", m.a, {}})); } catch (const std::exception&) {}      // disco pieno o protetto: si gioca lo stesso
}

std::string Assetti::nome(const Scheda& s) {
  const Montato m = su(s);
  if (m.a.di_serie()) return "di serie";
  for (const auto& q : elenco(s)) if (q.di != Di::primato && q.a == m.a) return q.nome;
  return m.da.empty() ? "su misura" : m.da + ", ritoccato";
}

std::vector<Assetti::Fatto> Assetti::elenco(const Scheda& s) const {
  std::vector<Fatto> v;
  for (const auto& p : s.officina.pronti) v.push_back({p.nome, p.nota, "", da_misure(s, {p.voci.begin(), p.voci.end()}), Di::casa});
  if (casa_.empty()) return v;
  for (const auto& [sotto, di] : {std::pair<const char*, Di>{"", Di::mio}, {"/primati", Di::primato}}) {
    std::vector<fs::path> file;
    std::error_code e;
    for (fs::directory_iterator i(cartella(s) + sotto, e), fine; !e && i != fine && file.size() < 300; i.increment(e)) if (i->path().extension() == ".txt" && i->path().filename() != "in_uso.txt") file.push_back(i->path());
    std::sort(file.begin(), file.end());
    for (const auto& f : file) try { auto q = leggi_assetto(tutto(f.string()), s, f.string()); v.push_back({q.nome.empty() ? f.stem().string() : q.nome, q.nota, f.string(), std::move(q.a), di}); } catch (const std::exception&) {}
  }
  return v;
}

std::string Assetti::salva(const Scheda& s, const std::string& nome, const Assetto& a, const std::string& nota) {
  if (casa_.empty()) throw std::runtime_error("qui non si può salvare");
  const std::string base = Archivio::nome_di_file(nome);
  if (base.empty() || nome.empty()) throw std::runtime_error("serve un nome");
  const std::string f = cartella(s) + "/" + (base == "in_uso" || base == "IN_USO" ? base + "_" : base) + ".txt";
  std::error_code e;
  if (fs::exists(f, e)) nel_cestino(casa_, f);
  scrivi(f, scrivi_assetto(s, {nome, s.id, nota, a, {}}));
  monta(s, a, nome);
  return f;
}

bool Assetti::cestina(const Fatto& f) const { return !casa_.empty() && f.di != Di::casa && !f.file.empty() && nel_cestino(casa_, f.file); }

void Assetti::primato(const Scheda& s, const std::string& pista, const std::string& titolo, const Assetto& a, const std::string& tempo) const {
  if (casa_.empty()) return;
  try { scrivi(cartella(s) + "/primati/" + Archivio::nome_di_file(pista) + ".txt", scrivi_assetto(s, {titolo, s.id, "Il tuo tempo migliore: " + tempo, a, {}})); } catch (const std::exception&) {}
}

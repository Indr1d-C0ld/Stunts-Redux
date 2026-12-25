#include "gioco_vesti.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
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
  const fs::path c = fs::path(casa) / "vesti" / "cestino", f(file);
  fs::create_directories(c, e);
  const std::string base = f.parent_path().filename().string() + "_" + f.stem().string();
  fs::path dove = c / (base + ".txt");
  for (int i = 2; fs::exists(dove, e) && i < 1000; ++i) dove = c / (base + "_" + std::to_string(i) + ".txt");
  fs::rename(f, dove, e);
  return !e;
}
}  // namespace

const Vesti::Addosso& Vesti::su(const Scheda& s) {
  if (const auto i = m_.find(s.id); i != m_.end()) return i->second;
  Addosso m;
  if (!casa_.empty()) {
    const std::string f = cartella(s) + "/in_uso.txt";
    std::error_code e;
    if (fs::exists(f, e)) try { auto q = leggi_veste(tutto(f), f); m = {std::move(q.a), std::move(q.nome)}; } catch (const std::exception&) { m = {}; }      // rovinata: si riparte di serie
  }
  return m_[s.id] = std::move(m);
}

void Vesti::indossa(const Scheda& s, const Veste& a, const std::string& da) {
  m_[s.id] = {a, a.di_serie() ? "" : da};
  if (casa_.empty()) return;
  const std::string f = cartella(s) + "/in_uso.txt";
  std::error_code e;
  if (a.di_serie()) { fs::remove(f, e); return; }
  try { scrivi(f, scrivi_veste({da, s.id, "", a})); } catch (const std::exception&) {}      // disco pieno o protetto: si gioca lo stesso
}

std::string Vesti::nome(const Scheda& s, const grafica::Corredo& c, const Veste& a, const std::string& da) const {
  if (a.di_serie()) return "di serie";
  for (const auto& q : elenco(s, c)) if (q.a == a) return q.nome;
  return da.empty() ? "su misura" : da + ", ritoccata";
}
std::string Vesti::nome(const Scheda& s, const grafica::Corredo& c) { const Addosso q = su(s); return nome(s, c, q.a, q.da); }

std::vector<Vesti::Fatta> Vesti::elenco(const Scheda& s, const grafica::Corredo& c) const {
  std::vector<Fatta> v;
  for (const auto& p : c.pronte) v.push_back({p.nome, p.nota, "", p.veste, true});
  if (casa_.empty()) return v;
  std::vector<fs::path> file;
  std::error_code e;
  for (fs::directory_iterator i(cartella(s), e), fine; !e && i != fine && file.size() < 300; i.increment(e)) if (i->path().extension() == ".txt" && i->path().filename() != "in_uso.txt") file.push_back(i->path());
  std::sort(file.begin(), file.end());
  for (const auto& f : file) try { auto q = leggi_veste(tutto(f.string()), f.string()); v.push_back({q.nome.empty() ? f.stem().string() : q.nome, q.nota, f.string(), grafica::ripulita(s, c, q.a), false}); } catch (const std::exception&) {}
  return v;
}

std::string Vesti::salva(const Scheda& s, const std::string& nome, const Veste& a) {
  if (casa_.empty()) throw std::runtime_error("qui non si può salvare");
  const std::string base = Archivio::nome_di_file(nome);
  if (base.empty() || nome.empty()) throw std::runtime_error("serve un nome");
  const std::string f = cartella(s) + "/" + (base == "in_uso" || base == "IN_USO" ? base + "_" : base) + ".txt";
  std::error_code e;
  if (fs::exists(f, e)) nel_cestino(casa_, f);
  scrivi(f, scrivi_veste({nome, s.id, "", a}));
  indossa(s, a, nome);
  return f;
}

bool Vesti::cestina(const Fatta& f) const { return !casa_.empty() && !f.casa && !f.file.empty() && nel_cestino(casa_, f.file); }
bool Vesti::riponi(const Scheda& s) {
  std::error_code e;
  const std::string f = cartella(s) + "/in_uso.txt";
  return !casa_.empty() && fs::exists(f, e) && nel_cestino(casa_, f);
}

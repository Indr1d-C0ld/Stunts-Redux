#include "nucleo/salva.hpp"

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <io.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace nucleo {
namespace {
std::FILE* apri(const fs::path& p, bool in_coda) {
#ifdef _WIN32
  return _wfopen(p.c_str(), in_coda ? L"ab" : L"wb");
#else
  return std::fopen(p.c_str(), in_coda ? "ab" : "wb");
#endif
}
// Scrive e chiude. Un disco pieno si scopre anche solo svuotando il buffer o chiudendo: si guarda ogni passo.
bool scrivi_e_chiudi(std::FILE* f, const std::string& dati, Disco d) {
  bool bene = std::fwrite(dati.data(), 1, dati.size(), f) == dati.size();
  bene = std::fflush(f) == 0 && bene;
  if (bene && d == Disco::aspetta) {
#ifdef _WIN32
    bene = _commit(_fileno(f)) == 0;
#else
    bene = ::fsync(::fileno(f)) == 0 || errno == EINVAL || errno == ENOTSUP;      // certi dischi di rete non lo sanno fare
#endif
  }
  return std::fclose(f) == 0 && bene;
}
void crea_cartella(const fs::path& p) { std::error_code e; if (p.has_parent_path()) fs::create_directories(p.parent_path(), e); }
}  // namespace

bool salva_file(const std::string& file, const std::string& dati, Disco d) {
  const fs::path p(file), prov(file + ".nuovo");
  crea_cartella(p);
  std::FILE* f = apri(prov, false);
  if (!f) return false;
  std::error_code e, x;
  if (scrivi_e_chiudi(f, dati, d)) { fs::rename(prov, p, e); if (!e) return true; }
  fs::remove(prov, x);
  return false;
}
void salva_o_lancia(const std::string& file, const std::string& dati, Disco d) {
  if (!salva_file(file, dati, d)) throw std::runtime_error("non si riesce a scrivere " + fs::path(file).filename().string());
}

bool aggiungi_riga(const std::string& file, const std::string& riga) {
  const fs::path p(file);
  crea_cartella(p);
  std::error_code e, x;
  const auto quanti = fs::file_size(p, e);
  const bool nuovo = static_cast<bool>(e);
  std::string dati = riga + "\n";
  if (!nuovo && quanti > 0) {
    std::ifstream f(p, std::ios::binary);
    char c = '\n';
    f.seekg(-1, std::ios::end);
    if (f.get(c) && c != '\n') dati.insert(0, 1, '\n');
  }
  std::FILE* f = apri(p, true);
  if (!f) return false;
  if (scrivi_e_chiudi(f, dati, Disco::aspetta)) return true;
  if (nuovo) fs::remove(p, x); else fs::resize_file(p, quanti, x);
  return false;
}

std::vector<std::string> leggi_righe(const std::string& file, const std::function<bool(const std::string&)>& capita) {
  std::vector<std::string> altre;
  std::ifstream f(file, std::ios::binary);
  for (std::string r; std::getline(f, r);) {
    if (!r.empty() && r.back() == '\r') r.pop_back();
    if (r.empty() || capita(r)) continue;
    bool testo = r.size() <= 400;                  // spazzatura binaria e righe smisurate non vale la pena di portarsele dietro
    for (const char c : r) testo = testo && (static_cast<unsigned char>(c) >= 32 || c == '\t') && c != 127;
    if (testo && altre.size() < 500) altre.push_back(std::move(r));
  }
  return altre;
}
std::string in_fondo(const std::vector<std::string>& righe) { std::string s; for (const auto& r : righe) s += r + "\n"; return s; }
std::string ultima_parola(std::string& r) {
  const size_t b = r.find_last_not_of(" \t");
  if (b == std::string::npos) { r.clear(); return ""; }
  const size_t a = r.find_last_of(" \t", b);
  const std::string p = r.substr(a == std::string::npos ? 0 : a + 1, a == std::string::npos ? b + 1 : b - a);
  const size_t resto = a == std::string::npos ? a : r.find_last_not_of(" \t", a);
  r.resize(resto == std::string::npos ? 0 : resto + 1);
  return p;
}
bool numero_vero(const std::string& s, double& x) {
  char* fine = nullptr;
  if (s.empty() || !((s[0] >= '0' && s[0] <= '9') || s[0] == '-' || s[0] == '.')) return false;
  const double v = std::strtod(s.c_str(), &fine);
  if (*fine || !std::isfinite(v)) return false;
  x = v;
  return true;
}
bool numero_intero(const std::string& s, int& n) {
  double v = 0;
  if (!numero_vero(s, v) || v != std::floor(v) || std::fabs(v) > std::numeric_limits<int>::max()) return false;
  n = static_cast<int>(v);
  return true;
}

#ifdef _WIN32
Serratura::Serratura(const std::string& cartella) {      // aperto senza condividerlo: finché il gioco vive nessun altro può farlo
  crea_cartella(fs::path(cartella) / "x");
  HANDLE h = CreateFileW((fs::path(cartella) / ".aperto").c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_HIDDEN | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
  if (h == INVALID_HANDLE_VALUE) occupata_ = GetLastError() == ERROR_SHARING_VIOLATION; else h_ = h;
}
Serratura::~Serratura() { if (h_) CloseHandle(h_); }
#else
Serratura::Serratura(const std::string& cartella) {
  crea_cartella(fs::path(cartella) / "x");
  h_ = ::open((fs::path(cartella) / ".aperto").c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0644);      // chi il gioco apre (il gestore dei file) non deve ereditarla
  if (h_ >= 0 && ::flock(h_, LOCK_EX | LOCK_NB) != 0) { occupata_ = errno == EWOULDBLOCK; ::close(h_); h_ = -1; }
}
Serratura::~Serratura() { if (h_ >= 0) ::close(h_); }
#endif

}  // namespace nucleo

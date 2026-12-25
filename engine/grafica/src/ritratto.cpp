#include "grafica/ritratto.hpp"

#include <set>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace grafica {

Immagine Immagine::bmp(const std::string& file) {
  std::ifstream f(file, std::ios::binary);
  std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(f)), {});
  const auto guaio = [&](const char* c) { throw std::runtime_error(file + ": " + c); };
  const auto u32 = [&](size_t o) { return static_cast<std::uint32_t>(b[o] | (b[o + 1] << 8) | (b[o + 2] << 16) | (static_cast<std::uint32_t>(b[o + 3]) << 24)); };
  if (b.size() < 54 + 1024 || b[0] != 'B' || b[1] != 'M') guaio("non è un BMP");
  if (b[28] != 8 || u32(30) != 0) guaio("servono 256 colori senza compressione");
  Immagine m;
  m.w = static_cast<int>(u32(18)); m.h = static_cast<int>(u32(22));
  const size_t off = u32(10), inizio = 14 + u32(14), riga = (static_cast<size_t>(std::max(0, m.w)) + 3) / 4 * 4;
  if (m.w < 1 || m.h < 1 || m.w > 2000 || m.h > 2000 || inizio + 1024 > b.size() || off + riga * static_cast<size_t>(m.h) > b.size()) guaio("misure sbagliate");
  for (size_t i = 0; i < 256; ++i) m.rgb[i] = u32(inizio + i * 4) & 0xffffff;
  m.p.resize(static_cast<size_t>(m.w) * static_cast<size_t>(m.h));
  for (int y = 0; y < m.h; ++y) std::copy_n(b.begin() + static_cast<std::ptrdiff_t>(off + riga * static_cast<size_t>(m.h - 1 - y)), m.w, m.p.begin() + static_cast<std::ptrdiff_t>(y) * m.w);
  return m;
}

void Immagine::disegna(Tela& t, int x, int y, int da_y, int righe) const {
  const int n = righe < 0 ? h - da_y : std::min(righe, h - da_y);
  for (int j = 0; j < n; ++j) for (int i = 0; i < w; ++i) if (const auto c = p[static_cast<size_t>((j + da_y) * w + i)]) t.pixel(x + i, y + j, c);
}

Album::Album(const std::string& cartella, const std::vector<std::string>& sigle) {
  for (const auto& s : sigle)
    for (const char* q : {"_grande", "_neutro", "_lieto", "_cupo"})
      if (const std::string f = cartella + "/" + s + q + ".bmp"; std::filesystem::exists(f)) foto_[s + q] = Immagine::bmp(f);
}

Album::Album(const nucleo::Strati& dati, const std::vector<std::string>& sigle) {
  for (const auto& s : sigle)
    for (const char* q : {"_grande", "_neutro", "_lieto", "_cupo"})
      if (const std::string f = "piloti/ritratti/" + s + q + ".bmp"; dati.ha(f)) foto_[s + q] = Immagine::bmp(dati.file(f));
}

Livrea livrea_di(const std::vector<std::string>& colori, const std::string& preso) {
  const auto trova = [](const std::string& c) -> Livrea {
    if (c == "giallo") return {ARANCIO, 11.2f};
    if (c == "verde") return {VERDE, 7.4f};
    if (c == "argento") return {GRIGIO, 9.6f};
    if (c == "blu") return {BLU, 7.4f};
    if (c == "rosso") return {ROSSO, 8.4f};
    if (c == "rosa") return {ROSA, 10.4f};
    if (c == "viola") return {ROSA, 4.6f};
    if (c == "nero") return {GRIGIO, 1.8f};
    return {GRIGIO, 13.0f};
  };
  static const std::set<std::string> NOMI = {"giallo", "verde", "argento", "blu", "rosso", "rosa", "viola", "nero", "bianco"};
  const std::string gia = preso.empty() || NOMI.count(preso) ? preso : nome_vicino(preso);      // una tinta qualunque vale per quella che le somiglia di più
  for (const auto& c : colori) if (c != gia) return trova(c);
  return trova("bianco");
}

}  // namespace grafica

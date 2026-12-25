#pragma once
// Lastre, insegne e scritte comuni a tutte le schermate dei menu.
#include <algorithm>
#include <cstdio>
#include <string>

#include "grafica/caratteri.hpp"
#include "grafica/tavolozza.hpp"
#include "grafica/tela.hpp"
#include "grafica/testi.hpp"

namespace cornici {
using namespace grafica;

inline constexpr std::uint8_t BIANCO = tinta(GRIGIO, 15), CHIARO = tinta(GRIGIO, 12), SPENTO = tinta(GRIGIO, 8), NERO = tinta(GRIGIO, 0), ORO = tinta(ARANCIO, 12);

inline void lastra(Tela& t, int x, int y, int w, int h) {
  for (int j = std::max(0, y); j < std::min(ALTO, y + h); ++j)
    for (int i = std::max(0, x); i < std::min(LARGO, x + w); ++i) { auto& c = t.riga(j)[i]; c = tono(GRIGIO, 0.8f + static_cast<float>(c & 15) * 0.10f, i, j); }
  t.rettangolo(x, y, w, 1, tinta(GRIGIO, 6)); t.rettangolo(x, y + h - 1, w, 1, tinta(GRIGIO, 0)); t.rettangolo(x, y, 3, h, tinta(ARANCIO, 9));
}
// lettere grandi: il carattere da 24 ingrandito, con sfumatura e bordo
inline void insegna(Tela& t, const Carattere& f, int cx, int y, const std::string& s, int k, Rampa r) {
  static Tela b;
  b.pulisci(0);
  const int w = f.misura(s), h = 26;
  f.disegna(b, 4, 4, s, 1);
  const int x0 = cx - w * k / 2;
  const auto su = [&](int i, int j) { return i >= 0 && j >= 0 && b.leggi(i + 4, j + 4) == 1; };
  for (int j = -k; j < (h + 1) * k; ++j)
    for (int i = -k; i < (w + 1) * k; ++i) {
      const int a = (i + k) / k - 1, c = (j + k) / k - 1;
      const int px = x0 + i, py = y + j;
      if (su(a, c)) t.pixel(px, py, tono(r, static_cast<float>(14.5 - 8.0 * j / (h * k) + ((j / 2) % 3 == 0 ? -0.8 : 0)), px, py));
      else if (su(a - 1, c - 1) || su(a - 1, c) || su(a, c - 1) || su(a + 1, c) || su(a, c + 1)) t.pixel(px, py, NERO);
    }
}
inline std::string maiuscole(std::string s) { for (auto& c : s) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32); return s; }
inline std::string virgola(double v, int n) { char b[32]; std::snprintf(b, sizeof b, "%.*f", n, v); std::string s = b; for (auto& c : s) if (c == '.') c = ','; return s; }

// spezza una frase in righe che stanno in `largo`
inline int a_capo(Tela& t, const Carattere& f, int x, int y, const std::string& frase, int largo, std::uint8_t colore, int passo) {
  const std::string s = Testi::di(frase);          // prima si traduce tutta, poi si spezza
  const Testi::Fatto fatto;
  std::string riga, parola;
  const auto scrivi = [&] { f.disegna(t, x, y, riga, colore); y += passo; riga.clear(); };
  for (size_t i = 0; i <= s.size(); ++i) {
    if (i < s.size() && s[i] != ' ' && s[i] != '\n') { parola += s[i]; continue; }
    const std::string prova = riga.empty() ? parola : riga + " " + parola;
    if (!riga.empty() && f.misura(prova) > largo) { scrivi(); riga = parola; } else riga = prova;
    parola.clear();
    if (i < s.size() && s[i] == '\n') scrivi();
  }
  if (!riga.empty()) scrivi();
  return y;
}

}  // namespace cornici

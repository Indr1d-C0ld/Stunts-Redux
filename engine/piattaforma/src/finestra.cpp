#include "piattaforma/finestra.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>

using grafica::ALTO;
using grafica::LARGO;

namespace {
[[noreturn]] void guaio(const char* cosa) { throw std::runtime_error(std::string(cosa) + ": " + SDL_GetError()); }
}  // namespace

Finestra::Finestra(const std::string& titolo) : argb_(static_cast<size_t>(LARGO) * ALTO) {
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) guaio("SDL_Init");
  SDL_Rect area{0, 0, LARGO * 2, ALTO * 2};
  SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area);
  const int scala = std::max(1, std::min(area.w / LARGO, (area.h - 40) / ALTO));
  finestra_ = SDL_CreateWindow(titolo.c_str(), LARGO * scala, ALTO * scala, SDL_WINDOW_RESIZABLE);
  if (!finestra_) guaio("SDL_CreateWindow");
  SDL_SetWindowMinimumSize(finestra_, LARGO, ALTO);
  disegno_ = SDL_CreateRenderer(finestra_, nullptr);
  if (!disegno_) guaio("SDL_CreateRenderer");
  SDL_SetRenderVSync(disegno_, 1);
  trama_ = SDL_CreateTexture(disegno_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, LARGO, ALTO);
  if (!trama_) guaio("SDL_CreateTexture");
  SDL_SetTextureScaleMode(trama_, SDL_SCALEMODE_NEAREST);
}

Finestra::~Finestra() {
  if (doppia_) SDL_DestroyTexture(doppia_);
  if (trama_) SDL_DestroyTexture(trama_);
  if (disegno_) SDL_DestroyRenderer(disegno_);
  if (finestra_) SDL_DestroyWindow(finestra_);
  SDL_Quit();
}

void Finestra::schermo_intero(bool si) {
  if (SDL_SetWindowFullscreen(finestra_, si)) intero_ = si;
}

void Finestra::su_tela(float fx, float fy, int& x, int& y) const {
  float rx = fx, ry = fy;
  SDL_RenderCoordinatesFromWindow(disegno_, fx, fy, &rx, &ry);
  x = static_cast<int>(std::floor((rx - x0_) / scala_)); y = static_cast<int>(std::floor((ry - y0_) / scala_));
}

void Finestra::presenta(const grafica::Tela& t, const grafica::Tavolozza& p, double luce) {
  std::uint32_t lut[256];
  const auto k = static_cast<std::uint32_t>(std::clamp(luce, 0.0, 1.0) * 256);
  for (size_t i = 0; i < 256; ++i) {
    const std::uint32_t c = p.rgb[i];
    lut[i] = 0xff000000u | ((((c >> 16) & 255) * k >> 8) << 16) | ((((c >> 8) & 255) * k >> 8) << 8) | ((c & 255) * k >> 8);
  }
  const std::uint8_t* s = t.dati();
  for (size_t i = 0; i < argb_.size(); ++i) argb_[i] = lut[s[i]];
  SDL_UpdateTexture(trama_, nullptr, argb_.data(), LARGO * 4);
  int w = 0, h = 0;
  SDL_GetCurrentRenderOutputSize(disegno_, &w, &h);
  SDL_SetRenderDrawColor(disegno_, 0, 0, 0, 255);
  SDL_RenderClear(disegno_);
  const float esatta = std::min(static_cast<float>(w) / LARGO, static_cast<float>(h) / ALTO);
  const int intera = std::max(1, static_cast<int>(esatta));
  const float scala = nitida_ ? static_cast<float>(intera) : esatta;
  const SDL_FRect dove{(static_cast<float>(w) - LARGO * scala) / 2, (static_cast<float>(h) - ALTO * scala) / 2, LARGO * scala, ALTO * scala};
  x0_ = dove.x; y0_ = dove.y; scala_ = scala;
  if (nitida_ || esatta <= 1) SDL_RenderTexture(disegno_, trama_, nullptr, &dove);
  else {                                           // prima al multiplo intero, nitida, poi lineare fino al bordo
    if (!doppia_) {
      doppia_ = SDL_CreateTexture(disegno_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, LARGO * 3, ALTO * 3);
      if (doppia_) SDL_SetTextureScaleMode(doppia_, SDL_SCALEMODE_LINEAR);
    }
    if (doppia_ && SDL_SetRenderTarget(disegno_, doppia_)) {
      SDL_RenderTexture(disegno_, trama_, nullptr, nullptr);
      SDL_SetRenderTarget(disegno_, nullptr);
      SDL_RenderTexture(disegno_, doppia_, nullptr, &dove);
    } else SDL_RenderTexture(disegno_, trama_, nullptr, &dove);
  }
  SDL_RenderPresent(disegno_);
}

void salva_bmp(const std::string& file, const grafica::Tela& t, const grafica::Tavolozza& p) {
  std::ofstream f(file, std::ios::binary);
  if (!f) throw std::runtime_error("non riesco a scrivere " + file);
  constexpr std::uint32_t off = 54 + 1024, dim = off + LARGO * ALTO;
  std::uint8_t h[54]{};
  const auto p32 = [&](int o, std::uint32_t v) { for (int i = 0; i < 4; ++i) h[o + i] = static_cast<std::uint8_t>(v >> (8 * i)); };
  h[0] = 'B'; h[1] = 'M'; p32(2, dim); p32(10, off); p32(14, 40); p32(18, LARGO); p32(22, ALTO); h[26] = 1; h[28] = 8; p32(34, LARGO * ALTO); p32(46, 256);
  f.write(reinterpret_cast<const char*>(h), 54);
  for (const auto c : p.rgb) { const char q[4] = {static_cast<char>(c), static_cast<char>(c >> 8), static_cast<char>(c >> 16), 0}; f.write(q, 4); }
  for (int y = ALTO - 1; y >= 0; --y) f.write(reinterpret_cast<const char*>(t.riga(y)), LARGO);
}

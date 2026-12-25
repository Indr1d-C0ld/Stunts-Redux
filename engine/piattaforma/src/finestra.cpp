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
  finestra_ = SDL_CreateWindow(titolo.c_str(), LARGO, ALTO, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
  if (!finestra_) guaio("SDL_CreateWindow");
  SDL_SetWindowMinimumSize(finestra_, LARGO / 2, ALTO / 2);
  misura();
  disegno_ = SDL_CreateRenderer(finestra_, nullptr);
  if (!disegno_) guaio("SDL_CreateRenderer");
  SDL_SetRenderVSync(disegno_, 1);
  trama_ = SDL_CreateTexture(disegno_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, LARGO, ALTO);
  if (!trama_) guaio("SDL_CreateTexture");
  SDL_SetTextureScaleMode(trama_, SDL_SCALEMODE_NEAREST);
}

bool Finestra::Scelte::operator==(const Scelte& a) const { return modo == a.modo && punti == a.punti && righe == a.righe && monitor == a.monitor && misura == a.misura && intero == a.intero && vsync == a.vsync && colori.luce == a.colori.luce && colori.contrasto == a.colori.contrasto && colori.saturazione == a.colori.saturazione && colori.gamma == a.colori.gamma && colori.occhi == a.colori.occhi; }

std::vector<std::string> Finestra::monitor() {
  std::vector<std::string> v;
  int n = 0;
  if (SDL_DisplayID* d = SDL_GetDisplays(&n)) { for (int i = 0; i < n; ++i) { const char* s = SDL_GetDisplayName(d[i]); v.emplace_back(s && *s ? s : "schermo " + std::to_string(i + 1)); } SDL_free(d); }
  return v;
}

// La finestra, sullo schermo scelto: quella che ci sta con un po' di margine, o una misura precisa.
void Finestra::misura() {
  SDL_DisplayID dove = s_.monitor ? 0 : SDL_GetDisplayForWindow(finestra_);
  int n = 0;
  if (SDL_DisplayID* d = SDL_GetDisplays(&n)) { if (s_.monitor > 0 && s_.monitor <= n) dove = d[s_.monitor - 1]; SDL_free(d); }
  if (!dove) dove = SDL_GetPrimaryDisplay();
  SDL_Rect area{0, 0, LARGO * 2, ALTO * 2};
  SDL_GetDisplayUsableBounds(dove, &area);
  static constexpr double M[] = {0, 1, 1.5, 2};
  double k = s_.misura > 0 && s_.misura < 4 ? M[s_.misura] : std::floor(std::min(area.w / static_cast<double>(LARGO), (area.h - 40) / static_cast<double>(ALTO)) * 0.92 * 4) / 4;
  k = std::max(0.5, k);
  SDL_RestoreWindow(finestra_);
  SDL_SetWindowSize(finestra_, static_cast<int>(LARGO * k), static_cast<int>(ALTO * k));
  SDL_SetWindowPosition(finestra_, static_cast<int>(SDL_WINDOWPOS_CENTERED_DISPLAY(dove)), static_cast<int>(SDL_WINDOWPOS_CENTERED_DISPLAY(dove)));
  if (s_.misura == 4) SDL_MaximizeWindow(finestra_);
}

void Finestra::scegli(const Scelte& s) {
  const Scelte era = s_;
  s_ = s;
  const bool altrove = era.monitor != s.monitor, altra = era.misura != s.misura;
  if (era.vsync != s.vsync) SDL_SetRenderVSync(disegno_, s.vsync ? 1 : 0);
  if (altrove || altra) {
    if (intero_ && altrove) { SDL_SetWindowFullscreen(finestra_, false); SDL_SyncWindow(finestra_); intero_ = false; }
    if (!intero_) { misura(); if (s.intero) SDL_SyncWindow(finestra_); }
  }
  if (s.intero != intero_) { schermo_intero(s.intero); if (!s.intero && altra) misura(); }
}

Finestra::~Finestra() {
  if (doppia_) SDL_DestroyTexture(doppia_);
  if (trama_) SDL_DestroyTexture(trama_);
  if (disegno_) SDL_DestroyRenderer(disegno_);
  if (finestra_) SDL_DestroyWindow(finestra_);
  SDL_Quit();
}

void Finestra::mostra() { SDL_ShowWindow(finestra_); }

void Finestra::schermo_intero(bool si) {
  if (SDL_SetWindowFullscreen(finestra_, si)) intero_ = si;
}

void Finestra::su_tela(float fx, float fy, int& x, int& y) const {
  float rx = fx, ry = fy;
  SDL_RenderCoordinatesFromWindow(disegno_, fx, fy, &rx, &ry);
  q_.su_tela(rx, ry, x, y);
}

void Finestra::presenta(const grafica::Tela& t, const grafica::Tavolozza& p, double luce) {
  std::uint32_t lut[256];
  const auto k = static_cast<std::uint32_t>(std::clamp(luce, 0.0, 1.0) * 256);
  for (size_t i = 0; i < 256; ++i) {
    const std::uint32_t c = s_.colori.di(p.rgb[i]);
    lut[i] = 0xff000000u | ((((c >> 16) & 255) * k >> 8) << 16) | ((((c >> 8) & 255) * k >> 8) << 8) | ((c & 255) * k >> 8);
  }
  const std::uint8_t* s = t.dati();
  for (size_t i = 0; i < argb_.size(); ++i) argb_[i] = lut[s[i]];
  SDL_UpdateTexture(trama_, nullptr, argb_.data(), LARGO * 4);
  int w = 0, h = 0;
  SDL_GetCurrentRenderOutputSize(disegno_, &w, &h);
  SDL_SetRenderDrawColor(disegno_, 0, 0, 0, 255);
  SDL_RenderClear(disegno_);
  q_ = Quadro::disponi(w, h, s_.modo);
  const SDL_FRect dove{q_.x, q_.y, LARGO * q_.sx, ALTO * q_.sy};
  const bool esatta = q_.sx == q_.sy && q_.sx == std::floor(q_.sx);
  SDL_SetTextureScaleMode(trama_, s_.punti == Quadro::morbidi || (s_.punti == Quadro::puliti && q_.sx < 1) ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
  if (s_.punti != Quadro::puliti || esatta || q_.sx < 1) SDL_RenderTexture(disegno_, trama_, nullptr, &dove);
  else {                                           // prima al multiplo intero, nitida, poi lineare fino al bordo: ogni pixel resta grande uguale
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
  if (s_.righe && q_.sy >= 1.5f) {                 // il buio fra una riga e l'altra di un monitor a tubo
    static std::vector<SDL_FRect> r(ALTO);
    for (int j = 0; j < ALTO; ++j) r[static_cast<size_t>(j)] = {dove.x, q_.y + (static_cast<float>(j) + 0.66f) * q_.sy, dove.w, q_.sy * 0.34f};
    SDL_SetRenderDrawBlendMode(disegno_, SDL_BLENDMODE_BLEND); SDL_SetRenderDrawColor(disegno_, 0, 0, 0, s_.righe == 2 ? 130 : 60);
    SDL_RenderFillRects(disegno_, r.data(), ALTO);
    SDL_SetRenderDrawBlendMode(disegno_, SDL_BLENDMODE_NONE);
  }
  if (!foto_.empty()) { if (SDL_Surface* s = SDL_RenderReadPixels(disegno_, nullptr)) { SDL_SaveBMP(s, foto_.c_str()); SDL_DestroySurface(s); } foto_.clear(); }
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

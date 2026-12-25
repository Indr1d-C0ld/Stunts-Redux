#include "piattaforma/suono.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>

Suono::Suono() {
  if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) { SDL_Log("audio non disponibile: %s", SDL_GetError()); return; }
  const SDL_AudioSpec s{SDL_AUDIO_F32, 2, Sintesi::FREQUENZA};
  flusso_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &s, reinterpret_cast<SDL_AudioStreamCallback>(&Suono::riempi), this);
  if (!flusso_) { SDL_Log("audio non disponibile: %s", SDL_GetError()); return; }
  SDL_ResumeAudioStreamDevice(flusso_);
}
Suono::~Suono() { if (flusso_) SDL_DestroyAudioStream(flusso_); }

void Suono::motore(const nucleo::Scheda& s, const nucleo::Scheda* altra) {
  auto n = std::make_unique<Sintesi>(s);
  auto m = altra ? std::make_unique<Sintesi>(*altra) : nullptr;
  std::lock_guard l(m_);
  sintesi_ = std::move(n); seconda_ = std::move(m); stato_ = {}; altra_ = {}; if (sintesi_) sintesi_->misto = v_.misto; if (seconda_) seconda_->misto = v_.misto; suona_ = false; sinistra_ = destra_ = 0;
}
void Suono::aggiorna(const Suoni& s, const Altrui& altra) {
  std::lock_guard l(m_);
  const float urto = std::max(stato_.urto, s.urto), tuono = std::max(stato_.tuono, s.tuono);          // un urto dura un attimo: non va perso fra due riempimenti
  stato_ = s; stato_.urto = urto; stato_.tuono = tuono; altra_ = altra; suona_ = true;
}
void Suono::volumi(const Volumi& v) { std::lock_guard l(m_); v_ = v; if (sintesi_) sintesi_->misto = v.misto; if (seconda_) seconda_->misto = v.misto; }
void Suono::suona(std::vector<float> s) { std::lock_guard l(m_); una_ = std::move(s); una_da_ = 0; }
void Suono::zitto() { std::lock_guard l(m_); suona_ = false; }

void Suono::riempi(void* io, SDL_AudioStream* f, int serve, int) {
  auto& s = *static_cast<Suono*>(io);
  std::array<float, 512> b, c;
  std::array<float, 1024> due;
  while (serve > 0) {
    const int n = std::min<int>(static_cast<int>(b.size()), serve / 8 + 1);
    {
      std::lock_guard l(s.m_);
      const bool vivo = s.suona_ || s.volume_ > 0.001f;
      if (s.sintesi_ && vivo) { s.sintesi_->riempi(b.data(), n, s.stato_); s.stato_.urto = s.stato_.tuono = 0; } else std::fill_n(b.data(), n, 0.0f);
      const bool sente = s.seconda_ && vivo && (s.altra_.volume > 0.004f || s.sinistra_ + s.destra_ > 0.004f);
      if (sente) s.seconda_->riempi(c.data(), n, s.altra_.s); else std::fill_n(c.data(), n, 0.0f);
      const float meta = s.suona_ && !s.muto_ ? 1.0f : 0.0f;
      const float lato = s.v_.stereo ? s.altra_.lato : 0.0f, forte = s.altra_.volume * s.v_.rivale, tutto = s.v_.generale;
      const float vs = forte * std::sqrt(0.5f * (1 - 0.8f * lato)) * 1.414f, vd = forte * std::sqrt(0.5f * (1 + 0.8f * lato)) * 1.414f;
      for (int i = 0; i < n; ++i) {
        const auto k = static_cast<size_t>(i);
        s.volume_ += (meta - s.volume_) * 0.0006f; s.sinistra_ += (vs - s.sinistra_) * 0.0015f; s.destra_ += (vd - s.destra_) * 0.0015f;
        const float mia = b[k] * (sente ? 0.86f : 1.0f);
        const float una = s.una_da_ < s.una_.size() ? s.una_[s.una_da_++] * (s.muto_ ? 0.0f : 0.7f * s.v_.squilli) : 0.0f;
        due[k * 2] = std::clamp(((mia + c[k] * s.sinistra_) * s.volume_ + una) * tutto, -1.0f, 1.0f);
        due[k * 2 + 1] = std::clamp(((mia + c[k] * s.destra_) * s.volume_ + una) * tutto, -1.0f, 1.0f);
      }
    }
    SDL_PutAudioStreamData(f, due.data(), n * 8);
    serve -= n * 8;
  }
}

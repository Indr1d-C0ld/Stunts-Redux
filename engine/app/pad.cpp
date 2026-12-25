#include "pad.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <string>

using namespace comandi;

namespace {
constexpr std::pair<SDL_GamepadButton, Fonte> TASTI[] = {
    {SDL_GAMEPAD_BUTTON_SOUTH, Fonte::sud}, {SDL_GAMEPAD_BUTTON_EAST, Fonte::est}, {SDL_GAMEPAD_BUTTON_WEST, Fonte::ovest}, {SDL_GAMEPAD_BUTTON_NORTH, Fonte::nord}, {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, Fonte::lb},
    {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, Fonte::rb}, {SDL_GAMEPAD_BUTTON_LEFT_STICK, Fonte::ls}, {SDL_GAMEPAD_BUTTON_RIGHT_STICK, Fonte::rs}, {SDL_GAMEPAD_BUTTON_BACK, Fonte::back}, {SDL_GAMEPAD_BUTTON_START, Fonte::start},
    {SDL_GAMEPAD_BUTTON_GUIDE, Fonte::home}, {SDL_GAMEPAD_BUTTON_DPAD_UP, Fonte::su}, {SDL_GAMEPAD_BUTTON_DPAD_DOWN, Fonte::giu}, {SDL_GAMEPAD_BUTTON_DPAD_LEFT, Fonte::sinistra}, {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, Fonte::destra},
    {SDL_GAMEPAD_BUTTON_MISC1, Fonte::extra}, {SDL_GAMEPAD_BUTTON_RIGHT_PADDLE1, Fonte::p1}, {SDL_GAMEPAD_BUTTON_LEFT_PADDLE1, Fonte::p2}, {SDL_GAMEPAD_BUTTON_RIGHT_PADDLE2, Fonte::p3}, {SDL_GAMEPAD_BUTTON_LEFT_PADDLE2, Fonte::p4}, {SDL_GAMEPAD_BUTTON_TOUCHPAD, Fonte::touch}};

const char* tipo(SDL_GamepadType t) {
  switch (t) {
    case SDL_GAMEPAD_TYPE_XBOX360: return "xbox360";
    case SDL_GAMEPAD_TYPE_XBOXONE: return "xboxone";
    case SDL_GAMEPAD_TYPE_PS3: return "ps3";
    case SDL_GAMEPAD_TYPE_PS4: return "ps4";
    case SDL_GAMEPAD_TYPE_PS5: return "ps5";
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO: case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return "switchpro";
    default: return "generico";
  }
}
std::string guid(SDL_Joystick* j) { char s[40]{}; SDL_GUIDToString(SDL_GetJoystickGUID(j), s, sizeof s); return s; }
}  // namespace

Pad::Pad(Banco& b) : b_(b) {
  for (const auto& p : b_.libreria.profili()) for (const auto& m : p.mappe) if (SDL_AddGamepadMapping(m.c_str()) < 0) SDL_Log("mappa rifiutata in %s: %s", p.id.c_str(), SDL_GetError());
  for (const auto& m : b_.libreria.mappe()) SDL_AddGamepadMapping(m.c_str());
}
Pad::~Pad() { while (!v_.empty()) chiudi(v_.size() - 1); }

void Pad::apri(std::uint32_t id) {
  for (const auto& u : v_) if (u.id == id) return;
  Uno u{id, nullptr, nullptr};
  Dispositivo d;
  if (SDL_IsGamepad(id)) { u.g = SDL_OpenGamepad(id); if (u.g) u.j = SDL_GetGamepadJoystick(u.g); }
  else u.j = SDL_OpenJoystick(id);
  if (!u.j) { SDL_Log("gamepad non aperto: %s", SDL_GetError()); return; }
  const char* n = SDL_GetJoystickName(u.j);
  d.nome = n ? n : "Gamepad"; d.chiave = guid(u.j); d.conosciuto = u.g != nullptr;
  d.fornitore = SDL_GetJoystickVendor(u.j); d.prodotto = SDL_GetJoystickProduct(u.j);
  d.tipo = u.g ? tipo(SDL_GetGamepadType(u.g)) : "generico";
  d.senza_fili = SDL_GetJoystickConnectionState(u.j) == SDL_JOYSTICK_CONNECTION_WIRELESS;
  const SDL_PropertiesID q = SDL_GetJoystickProperties(u.j);
  d.vibra = SDL_GetBooleanProperty(q, SDL_PROP_JOYSTICK_CAP_RUMBLE_BOOLEAN, false);
  d.luce = SDL_GetBooleanProperty(q, SDL_PROP_JOYSTICK_CAP_RGB_LED_BOOLEAN, false);
  d.profilo = b_.libreria.per(d.chiave, d.fornitore, d.prodotto, d.nome, d.tipo);
  v_.push_back(u); b_.pad.push_back(d);
  if (b_.attivo < 0 || (d.conosciuto && !b_.pad[static_cast<size_t>(b_.attivo)].conosciuto)) b_.attivo = static_cast<int>(v_.size()) - 1;
  SDL_Log("gamepad: %s (%04x:%04x), profilo %s%s", d.nome.c_str(), d.fornitore, d.prodotto, b_.libreria.profili()[d.profilo].nome.c_str(), d.conosciuto ? "" : ", tasti da insegnare");
}

void Pad::chiudi(size_t i) {
  if (v_[i].g) SDL_CloseGamepad(v_[i].g); else SDL_CloseJoystick(v_[i].j);
  v_.erase(v_.begin() + static_cast<long>(i)); b_.pad.erase(b_.pad.begin() + static_cast<long>(i));
  if (b_.attivo == static_cast<int>(i)) b_.attivo = v_.empty() ? -1 : 0; else if (b_.attivo > static_cast<int>(i)) --b_.attivo;
}

bool Pad::evento(const SDL_Event& e) {
  if (e.type == SDL_EVENT_JOYSTICK_ADDED) apri(e.jdevice.which);
  else if (e.type == SDL_EVENT_JOYSTICK_REMOVED)
    for (size_t i = 0; i < v_.size(); ++i) if (v_[i].id == e.jdevice.which) {
      const bool mio = static_cast<int>(i) == b_.attivo && b_.in_uso;
      chiudi(i);
      if (mio) b_.in_uso = false;
      return mio;
    }
  return false;
}

StatoPad Pad::stato(const Uno& u) const {
  StatoPad s;
  if (!u.g) return s;
  for (const auto& [t, f] : TASTI) s.di(f) = SDL_GetGamepadButton(u.g, t) ? 1.0f : 0.0f;
  const auto asse = [&](SDL_GamepadAxis a) { return std::clamp(static_cast<float>(SDL_GetGamepadAxis(u.g, a)) / 32767.0f, -1.0f, 1.0f); };
  const auto leva = [&](SDL_GamepadAxis a, Fonte meno, Fonte piu) { const float v = asse(a); s.di(meno) = std::max(0.0f, -v); s.di(piu) = std::max(0.0f, v); };
  leva(SDL_GAMEPAD_AXIS_LEFTX, Fonte::lx_meno, Fonte::lx_piu); leva(SDL_GAMEPAD_AXIS_LEFTY, Fonte::ly_meno, Fonte::ly_piu);
  leva(SDL_GAMEPAD_AXIS_RIGHTX, Fonte::rx_meno, Fonte::rx_piu); leva(SDL_GAMEPAD_AXIS_RIGHTY, Fonte::ry_meno, Fonte::ry_piu);
  s.di(Fonte::lt) = std::max(0.0f, asse(SDL_GAMEPAD_AXIS_LEFT_TRIGGER)); s.di(Fonte::rt) = std::max(0.0f, asse(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER));
  return s;
}

void Pad::consegna() {
  for (const auto& m : b_.nuove_mappe) { SDL_AddGamepadMapping(m.c_str()); b_.libreria.mappa(m); }
  if (!b_.nuove_mappe.empty()) {                   // chi era un joystick qualunque ora è un gamepad: si riapre
    b_.nuove_mappe.clear();
    std::vector<std::uint32_t> da_rifare;
    for (size_t i = v_.size(); i-- > 0;) if (!v_[i].g && SDL_IsGamepad(v_[i].id)) { da_rifare.push_back(v_[i].id); chiudi(i); }
    for (const auto id : da_rifare) apri(id);
  }
  if (b_.riassegna) { b_.riassegna = false; for (auto& d : b_.pad) d.profilo = b_.libreria.per(d.chiave, d.fornitore, d.prodotto, d.nome, d.tipo); }
}

void Pad::leggi() {
  consegna();
  for (size_t i = 0; i < v_.size(); ++i) {
    if (static_cast<int>(i) == b_.attivo || !v_[i].g) continue;
    const StatoPad s = stato(v_[i]);
    for (size_t k = 1; k < FONTI; ++k) if (s.v[k] > 0.6f) { b_.attivo = static_cast<int>(i); break; }
  }
  if (b_.attivo < 0) { b_.stato = {}; b_.grezzo = {}; return; }
  const Uno& u = v_[static_cast<size_t>(b_.attivo)];
  b_.stato = stato(u);
  Grezzo& g = b_.grezzo;
  g.tasti.resize(static_cast<size_t>(std::max(0, SDL_GetNumJoystickButtons(u.j)))); g.assi.resize(static_cast<size_t>(std::max(0, SDL_GetNumJoystickAxes(u.j)))); g.cappelli.resize(static_cast<size_t>(std::max(0, SDL_GetNumJoystickHats(u.j))));
  for (size_t i = 0; i < g.tasti.size(); ++i) g.tasti[i] = SDL_GetJoystickButton(u.j, static_cast<int>(i));
  for (size_t i = 0; i < g.assi.size(); ++i) g.assi[i] = static_cast<float>(SDL_GetJoystickAxis(u.j, static_cast<int>(i))) / 32767.0f;
  for (size_t i = 0; i < g.cappelli.size(); ++i) g.cappelli[i] = SDL_GetJoystickHat(u.j, static_cast<int>(i));
}

void Pad::trema(const Vibrazione& v, double dt) {
  da_ += dt; batteria_ -= dt;
  if (b_.attivo < 0) return;
  const Uno& u = v_[static_cast<size_t>(b_.attivo)];
  if (batteria_ <= 0) { batteria_ = 10; int p = -1; const auto q = SDL_GetJoystickPowerInfo(u.j, &p); b_.pad[static_cast<size_t>(b_.attivo)].batteria = q == SDL_POWERSTATE_ERROR || q == SDL_POWERSTATE_UNKNOWN ? -1 : p; }
  const auto lontane = [](float a, float b) { return std::fabs(a - b) > 0.04f; };
  const bool cambia = lontane(v.grave, ultima_.grave) || lontane(v.acuta, ultima_.acuta) || lontane(v.grilletto_sx, ultima_.grilletto_sx) || lontane(v.grilletto_dx, ultima_.grilletto_dx);
  const bool viva = v.grave > 0.02f || v.acuta > 0.02f;
  if (!(cambia && da_ > 0.016) && !(viva && da_ > 0.10)) return;                   // via radio non si scrive a ogni quadro
  const auto w = [](float x) { return static_cast<Uint16>(std::clamp(x, 0.0f, 1.0f) * 65535); };
  SDL_RumbleJoystick(u.j, w(v.grave), w(v.acuta), viva ? 200 : 0);
  if (v.grilletto_sx > 0 || v.grilletto_dx > 0 || ultima_.grilletto_sx > 0 || ultima_.grilletto_dx > 0) SDL_RumbleJoystickTriggers(u.j, w(v.grilletto_sx), w(v.grilletto_dx), 200);
  ultima_ = v; da_ = 0;
}

void Pad::contagiri(double giri, double limite, bool acceso) {
  if (b_.attivo < 0 || !b_.pad[static_cast<size_t>(b_.attivo)].luce) return;
  const double q = giri / std::max(1.0, limite);
  const int c = !acceso ? 0 : q > 0.96 ? 3 : q > 0.85 ? 2 : 1;
  if (c == colore_) return;
  colore_ = c;
  static constexpr Uint8 rgb[4][3] = {{0, 20, 60}, {0, 90, 10}, {150, 90, 0}, {200, 0, 0}};
  SDL_SetJoystickLED(v_[static_cast<size_t>(b_.attivo)].j, rgb[c][0], rgb[c][1], rgb[c][2]);
}

// ---- un gamepad simulato -------------------------------------------------------------------------------------------
namespace { SDL_Joystick* finto_j = nullptr; }
int Pad::finto(const char* nome, unsigned fornitore, unsigned prodotto) {
  SDL_VirtualJoystickDesc d;
  SDL_INIT_INTERFACE(&d);
  d.type = SDL_JOYSTICK_TYPE_GAMEPAD; d.vendor_id = static_cast<Uint16>(fornitore); d.product_id = static_cast<Uint16>(prodotto);
  d.naxes = SDL_GAMEPAD_AXIS_COUNT; d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT; d.name = nome;
  const SDL_JoystickID id = SDL_AttachVirtualJoystick(&d);
  if (!id) return -1;
  finto_j = SDL_OpenJoystick(id);
  if (finto_j) { SDL_SetJoystickVirtualAxis(finto_j, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768); SDL_SetJoystickVirtualAxis(finto_j, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768); }
  return finto_j ? static_cast<int>(id) : -1;
}
void Pad::finto_muovi(int, const std::string& comando) {
  if (!finto_j) return;
  const bool su = comando[0] == '-';
  const size_t u = comando.find('=');
  const std::string n = comando.substr(su ? 1 : 0, u == std::string::npos ? u : u - (su ? 1 : 0));
  const float v = su ? 0 : u == std::string::npos ? 1 : std::stof(comando.substr(u + 1));
  for (const auto& [t, f] : TASTI) if (n == sigla(f)) SDL_SetJoystickVirtualButton(finto_j, t, v > 0.5f);
  const auto asse = [&](Fonte meno, Fonte piu, int a) { if (n == sigla(meno)) SDL_SetJoystickVirtualAxis(finto_j, a, static_cast<Sint16>(-32767 * v)); if (n == sigla(piu)) SDL_SetJoystickVirtualAxis(finto_j, a, static_cast<Sint16>(32767 * v)); };
  asse(Fonte::lx_meno, Fonte::lx_piu, SDL_GAMEPAD_AXIS_LEFTX); asse(Fonte::ly_meno, Fonte::ly_piu, SDL_GAMEPAD_AXIS_LEFTY); asse(Fonte::rx_meno, Fonte::rx_piu, SDL_GAMEPAD_AXIS_RIGHTX); asse(Fonte::ry_meno, Fonte::ry_piu, SDL_GAMEPAD_AXIS_RIGHTY);
  if (n == "lt") SDL_SetJoystickVirtualAxis(finto_j, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, static_cast<Sint16>(-32768 + 65535 * v));
  if (n == "rt") SDL_SetJoystickVirtualAxis(finto_j, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, static_cast<Sint16>(-32768 + 65535 * v));
}

#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

// IDs are stored in the save and in the low nibble of recorded held items.
enum Weapon {
  WP_FISTS, WP_BAT, WP_PISTOL, WP_SMG, WP_RIFLE, WP_RPG,
  WP_GLIMMER, WP_SNOWDAY, WP_TAFFY, WP_NEON, WP_KITE, WP_N
};
static constexpr int WP_QUICK_N = WP_RPG + 1;
static_assert(WP_FISTS == 0 && WP_SMG == 3 && WP_RPG == 5 && WP_GLIMMER == 6 &&
              WP_SNOWDAY == 7 && WP_TAFFY == 8 && WP_NEON == 9 && WP_KITE == 10 && WP_N <= 16,
              "Keep career and replay item IDs stable");

namespace StreetKit {
constexpr float TAU = 6.28318530718f, SLICE = TAU / WP_N, POINTER_LIMIT = 136.f;
struct Item { const char *name, *category, *description; unsigned color; int refill, grant; float cooldown; };
inline constexpr Item catalog[WP_N] = {
  {"Barest Knuckles","UNARMED","Always in your pocket.",0xffc64a,0,0,0.f},
  {"Wooden Bat","HANDHELD","A familiar face on the block.",0xffb76b,1,0,0.f},
  {"Pistol","CLASSIC","A single tap at a time.",0xffb86f,34,120,.20f},
  {"Submachine Gun","CLASSIC","Hold to fire.",0xff9f6b,90,300,.085f},
  {"Switchback Rifle","CLASSIC","Hold to fire.",0x79efcd,64,180,.155f},
  {"Comet RPG","CLASSIC","Spin up the Comet.",0xff7c61,4,12,1.10f},
  {"Glimmer Pop","PARTY / CONFETTI","Confetti staggers nearby NPCs.",0xffb5fb,16,48,.50f},
  {"Snowday","UTILITY / COOL DOWN","Slows NPCs. Refills stamina.",0x8be4ff,10,30,2.15f},
  {"Taffy Relay","UTILITY / SPRINT","Spring-back and sprint boost.",0xfda5d3,8,24,2.25f},
  {"Neon Stencil","STYLE / LIGHT TRAIL","Leaves ribbons as you run.",0xa6f879,12,36,1.15f},
  {"Kite Signal","STYLE / SKY LANTERN","A sky lantern at this spot.",0xffcf5a,6,18,1.85f}
};
inline constexpr bool gadget(int slot) { return slot >= WP_GLIMMER && slot < WP_N; }
inline constexpr bool classicRanged(int slot) { return slot >= WP_PISTOL && slot <= WP_RPG; }
inline constexpr bool charges(int slot) { return classicRanged(slot) || gadget(slot); }
inline constexpr int quickSlot(int offset) { return offset >= 0 && offset < WP_QUICK_N ? offset : -1; }
inline constexpr float angle(int i) { return -TAU * .25f + SLICE * i; }
inline int sector(float x, float y, float dead) {
  if (!std::isfinite(x) || !std::isfinite(y) || x*x + y*y < dead*dead) return -1;
  return static_cast<int>(std::floor((std::atan2(y, x) + TAU * 1.25f) / SLICE + .5f)) % WP_N;
}
struct Controls {
  bool eligible, keyboard, shoulder, connected, confirm, cancel;
  int cycle;
  float dx, dy, sx, sy;
};
struct Wheel {
  bool active = false, previousHold = false, padOwner = false, padCursor = false;
  int hovered = WP_FISTS;
  float x = 0, y = 0;
  struct Result { bool spent = false, opened = false; int equip = -1; };
  static bool owned(const bool (&has)[WP_N], int id) { return id >= 0 && id < WP_N && has[id]; }
  int stepOwned(const bool (&has)[WP_N], int d) const {
    int i = hovered;
    for (int k = 0; k < WP_N; ++k) {
      i = (i + WP_N + (d > 0 ? 1 : -1)) % WP_N;
      if (owned(has, i)) return i;
    }
    return WP_FISTS;
  }
  Result update(const Controls &in, int equipped, const bool (&has)[WP_N]) {
    const bool held = in.keyboard || in.shoulder;
    const bool pressed = held && !previousHold;
    previousHold = held;
    Result out;
    if (!in.eligible || (active && padOwner && !in.connected && !in.keyboard)) {
      out.spent = active;
      active = false;
      return out;
    }
    if (!active && !pressed) return out;
    out.spent = true;
    if (!active) {
      active = out.opened = true;
      padOwner = in.shoulder && !in.keyboard;
      padCursor = padOwner;
      hovered = owned(has, equipped) ? equipped : WP_FISTS;
      x = y = 0;
    }
    if (in.cancel) { active = false; return out; }
    if (in.cycle) { hovered = stepOwned(has, in.cycle); x = y = 0; padCursor = false; }
    const int stick = sector(in.sx, in.sy, .38f);
    if (stick >= 0) {
      hovered = stick;
      x = in.sx * POINTER_LIMIT;
      y = in.sy * POINTER_LIMIT;
      padCursor = true;
    }
    if (in.dx != 0 || in.dy != 0) {
      if (padCursor) x = y = 0;
      padCursor = false;
      x += std::clamp(in.dx, -260.f, 260.f);
      y += std::clamp(in.dy, -260.f, 260.f);
      const float mag = std::hypot(x, y);
      if (mag > POINTER_LIMIT) { x *= POINTER_LIMIT / mag; y *= POINTER_LIMIT / mag; }
      const int mouse = sector(x, y, 15.f);
      if (mouse >= 0) hovered = mouse;
    }
    if (in.confirm || !held) {
      active = false;
      if (owned(has, hovered)) out.equip = hovered;
    }
    return out;
  }
};
// These are overlap zones and temporary crowd states in the arcade simulation,
// not classic shot, damage, vehicle or police mechanics.
enum Contact { NO_CONTACT, CONFETTI_STAGGER, POWDER_SLOW, CANDY_BOUNCE };
inline Contact contact(int slot, float x, float z, float height, float forwardX, float forwardZ) {
  if (std::abs(height)>1.05f) return NO_CONTACT;
  const float d2=x*x+z*z;
  const float front=x*forwardX+z*forwardZ;
  if (slot==WP_GLIMMER && d2<=3.35f*3.35f) return CONFETTI_STAGGER;
  if (slot==WP_SNOWDAY && d2<=6.5f*6.5f && front>=.58f*std::sqrt(d2)) return POWDER_SLOW;
  if (slot==WP_TAFFY && d2>.09f && d2<=5.2f*5.2f && front>=.72f*std::sqrt(d2)) return CANDY_BOUNCE;
  return NO_CONTACT;
}
inline constexpr float frostSpeed(float frostT) { return frostT > 0 ? .30f : 1.f; }

enum Marker { NO_MARKER, PLAYER_PIN, ACTIVE_GOAL };
inline constexpr Marker primaryMarker(bool goal, bool pin) {
  return goal ? ACTIVE_GOAL : pin ? PLAYER_PIN : NO_MARKER;
}
inline std::string distance(float dx, float dz) {
  const float d = std::hypot(dx, dz);
  if (!std::isfinite(d)) return {};
  char text[48];
  if (d >= 999.5f) std::snprintf(text, sizeof text, "%.2f km", d / 1000.f);
  else std::snprintf(text, sizeof text, "%.0f m", d);
  return text;
}
template <class T> int reserveWidth(const T *v, int n) {
  while (n > WP_SMG + 1 && v[n - 1] == 0) --n;
  // A v1 advanced arsenal stored both of its slots even when one was empty.
  return n == WP_RIFLE + 1 ? WP_QUICK_N : n;
}
}  // namespace StreetKit

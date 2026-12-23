// The wheel order is independent of the save slot numbers. The five
// retired county slots never appear as usable items.
struct Loadout {
  static constexpr int count = 9;
  inline static constexpr int order[] = {WP_FISTS, WP_BAT, WP_PISTOL, WP_MARSHAL, WP_SMG, WP_COACH, WP_RIFLE, WP_TURBINE, WP_RPG};
  inline static constexpr int symbols[] = {IC_FIST, IC_BAT, IC_PISTOL, IC_MARSHAL, IC_SMG, IC_COACH, IC_RIFLE, IC_TURBINE, IC_RPG};
  inline static constexpr const char *names[] = {"FISTS", "BAT", "PISTOL", "MARSHAL", "SMG", "COACH", "SWITCHBACK", "TURBINE", "COMET"};
  inline static constexpr const char *kind[] = {"BARE HANDS", "MELEE", "SIDEARM", "REVOLVER", "AUTOMATIC",
                                                "SHOTGUN",    "RIFLE", "ROTARY",  "LAUNCHER"};
  bool open = false, block = false;
  int pick = 0;
  vec2 cursor;
  static int sector(int w) {
    for (int i = 0; i < count; ++i)
      if (order[i] == w) return i;
    return 0;
  }
  inline static const float step = TAU / count;
  bool update(Input &k) {
    if (hero.mode != PM_FOOT || hero.busted || hero.dead || missions.talking()) {
      open = block = false;
      return false;
    }
    if (block) {
      if (k.down[K_HARD]) return true;
      block = false;
    }
    if (!k.down[K_HARD]) {
      if (!open) return false;
      if (hero.has[order[pick]]) {
        if (hero.weapon != order[pick]) snd.play(order[pick] >= WP_PISTOL ? SX_RELOAD : SX_CATCH, .52f);
        hero.weapon = order[pick];
      } else
        snd.play(SX_CLANK, .33f);
      open = false;
      return true;
    }
    if (!open) {
      cursor = {};
      pick = sector(hero.weapon);
      open = true;
    }
    if (k.hit[K_X]) {
      open = false;
      block = true;
      return true;
    }
    if (k.hit[K_LEFT] || k.hit[K_RIGHT]) {
      pick = (pick + (k.hit[K_RIGHT] ? 1 : count - 1)) % count;
      cursor = {};
    } else if (k.mx || k.my) {
      cursor = cursor + vec2{k.mx, k.my} * .79f;
      if (len(cursor) > 140) cursor = norm(cursor) * 140;
      if (len(cursor) > 13) {
        float a = atan2f(cursor.x, -cursor.y);
        pick = (int(floorf(a / step + .5f)) + count) % count;
      }
    }
    return true;
  }
  void paint() {
    vec2 c{ink.W * .5f, ink.H * .5f};
    float x = c.x, y = c.y;
    auto night = Ink::C(0x10121d), paper = Ink::C(0xfff6df), gold = Ink::C(0xffbf2f), muted = Ink::C(0x8e919b);
    ink.box(0, 0, ink.W, ink.H, 0, Ink::C(0x0b1020, .38f));
    ink.disc(x, y, 226, Ink::C(0x0c101b, .86f), 2, Ink::C(0xd0d5df, .45f));
    ink.disc(x, y, 115, night, 2, Ink::C(0x4c5567));
    for (int i = 0; i < count; ++i) {
      int w = order[i];
      bool on = pick == i, have = hero.has[w];
      float a = i * step - PI / 2;
      vec2 n{cosf(a), sinf(a)}, p = c + n * 170;
      auto fg = on ? night : have ? paper : muted;
      ink.arc(x, y, 170, 100, a - step * .482f, a + step * .482f, on ? gold : Ink::C(have ? 0x303847 : 0x202431, .94f));
      if (on || w == hero.weapon) ink.arc(x, y, 226, 5, a - step * .468f, a + step * .468f, on ? gold : paper);
      ink.icon(symbols[i], p.x, p.y - (w > 1 ? 8 : 0), i == 0 ? 40 : 54, fg);
      if (w > 1) {
        std::string rounds = !have ? "LOCKED" : sandbox.unlimitedAmmo ? "INF" : std::to_string(hero.ammo[w]);
        ink.text(FN_CAPS, 14, p.x, p.y + 23, fg, rounds, 0);
      }
    }
    int w = order[pick];
    ink.text(FN_DIN, 16, x, y - 47, gold, kind[pick], 0);
    ink.fit(FN_STEN, 32, x, y - 12, paper, names[pick], 187, 0);
    ink.box(x - 69, y + 11, 138, 2, 1, Ink::C(0x545e70));
    std::string detail = !hero.has[w]            ? "SAL'S SURPLUS"
                         : w <= WP_BAT           ? "READY"
                         : sandbox.unlimitedAmmo ? "UNLIMITED"
                                                 : std::to_string(hero.ammo[w]) + "   IN STOCK";
    ink.text(FN_DIN, 18, x, y + 39, hero.has[w] ? paper : gold, detail, 0);
    if (len(cursor) > 13) {
      auto p = c + norm(cursor) * 112;
      ink.disc(p.x, p.y, 7, paper, 2, night);
    }
    ink.box(x - 228, y + 250, 456, 34, 8, night);
    ink.text(FN_DIN, 16, x, y + 267, paper, "MOUSE / A D    Select       Release I    Equip       X    Cancel", 0);
  }
};
static Loadout wheelMenu;
// Cider Vale. Parcel coordinates are shared by both streaming passes.
void county(const Rect &t, bool fine) {
  using namespace Vale;
  MB m = mb();
  auto owns = [&](vec3 p) { return t.has(p.x, p.z); };
  auto rect = [&](float x, float z, float w, float d, float y, unsigned color, Mat mat = M_ASPHALT) {
    m.st = S(color, mat, .9f);
    m.quad({x - w, y, z + d}, {x + w, y, z + d}, {x + w, y, z - d}, {x - w, y, z - d});
  };
  auto golf = [](float x, float z) { return x < -2614 && x > -3064 && z > -420 && z < -112; };
  auto tint = [&](vec3 p, vec3 n) {
    vec2 a{p.x, p.z};
    float s = landNoise(.014f * p.x, .016f * p.z);
    vec3 col = lerp(rgb(0x46562c), rgb(0x9b9b4a), s);
    if (golf(p.x, p.z)) {
      col = rgb(0x304d28);
      if (fair(a)) col = rgb(0x567c3c) * (.93f + .1f * sinf(.4f * p.x + .17f * p.z));
      for (auto &h : course)
        if (len(a - h.flag) < 12) col = rgb(0x8eae59);
      // Sand is shaded per pixel to keep the rolled lip smooth at both mesh densities.
    } else if (p.y < 36.7f && pond(p.x, p.z) < 1.25f)
      return S(0xad9165, M_ROCK, .96f);
    else if (n.y < .92f)
      return S(0x807566, M_ROCK);
    return S(col, M_GRASS, .97f);
  };
  if (fine && t.meets(-3064, -2614, -420, -112))
    ground_mesh(t.x0, t.x1, t.z0, t.z1, 80, 80, Vale::height, tint);
  else
    ground_mesh(t.x0, t.x1, t.z0, t.z1, 40, 40, relief, tint);
  if (t.meets(-2840, -2480, 228, 556)) rect((t.x0 + t.x1) / 2, (t.z0 + t.z1) / 2, 80, 80, 35.6f, 0x366978, M_WATER);

  // Offset each shoulder and marking down to its own sample on the slope.
  for (const Vale::Street &e : Vale::plan().roads) {
    if (!t.meets(e.x0 - 12, e.x1 + 12, e.z0 - 12, e.z1 + 12)) continue;
    Way w(e.p);
    float h = e.width;
    for (int i = 0; i + 1 < (int)e.p.size(); ++i) {
      vec3 p = e.p[i], q = e.p[i + 1], mid = (p + q) * .5f;
      if (mid.x > -1960 || !owns(mid)) continue;
      auto off = [&](int j, float side, float lift) {
        auto v = w.off(j, side);
        return Vale::at(v.x, v.z, lift);
      };
      auto strip = [&](float a, float b, float y, unsigned c, Mat mat = M_ASPHALT) {
        m.st = S(c, mat, .92f);
        m.quad(off(i, b, y), off(i + 1, b, y), off(i + 1, a, y), off(i, a, y));
      };
      bool junction = w.d[i] < 8 || w.len_ - w.d[i + 1] < 8;
      bool rural = mid.z > -65 || mid.x < -2602 || mid.z < -910;
      float y = (fabsf(p.x - q.x) > fabsf(p.z - q.z) ? .046f : .056f);
      int slices = rural ? 6 : 2;
      for (int k = 0; k < slices; ++k) strip(h * (2.f * k / slices - 1), h * (2.f * (k + 1) / slices - 1), y, rural ? 0x524f4c : 0x434346);
      if (junction) continue;
      for (float s : {-1.f, 1.f}) {
        float a = s * (h + (rural ? .96f : 2.9f)), b = h * s;
        strip(std::min(a, b), std::max(a, b), .039f, rural ? 0x968873 : 0xa8a59c, rural ? M_ROOF : M_SIDEWALK);
        if (fine || h > 5) {
          strip(b - s * .42f - .06f, b - s * .42f + .06f, y + .014f, 0xdedbc8, M_PLAIN);
          if (h >= 4.5f || i % 3 == 0) strip(s * .13f - .065f, s * .13f + .065f, y + .014f, 0xf5c553, M_PLAIN);
        }
      }
      if (!fine) continue;
      if (!rural && (i == 3 || i + 5 == (int)e.p.size())) {
        for (int k = -3; k <= 3; ++k) strip(k - .27f, k + .27f, y + .018f, 0xe8e5d6, M_PLAIN);
      }
      if (i % 8 == 4) {
        vec3 a = off(i, h + 1.25f, 0);
        if (Vale::plan().verge(a, 2) > .72f) utility(a, atan2f(-w.s[i].z, -w.s[i].x), !rural || i % 24 == 4, i);
      }
      if (rural && i % 3 == 0) {
        vec3 a = off(i, -h - 1, 0);
        m.st = S(0xece7d9, M_PLAIN);
        m.box(a + vec3{0, .32f, 0}, {.055f, .44f, .055f});
        m.st = S(0xff9f30, M_GLOW, .5f, .22f);
        m.box(a + vec3{0, .65f, 0}, {.06f, .055f, .06f});
      }
    }
  }
  // Old commercial core and green, the foundry workers' cottages, then the orchards.
  for (int x : {-2200, -2360})
    for (int z : {-900, -760, -600, -440}) {
      if (!t.meets(x, x + 160, z, z + 160)) continue;
      bool club = x == -2200 && z == -600, shops = z == -760;
      if (shops) {
        mainStreet(t, {x + 143.f, 40, -749}, {-1, 0, 0}, {0, 0, -1}, 126, -x, fine);
        mainStreet(t, {x + 11.f, 40, -717}, {0, 0, 1}, {-1, 0, 0}, 95, -x + 3, fine);
        carPark(t, {x + 33.f, x + 139.f, -717, -689}, 40, .52f, -x, fine, {-713, -693});
        if (x == -2200)
          church(t, {-2118, 40, -653}, fine);
        else
          diner(t, {-2278, 40, -631}, fine);
      } else if (!club) {
        for (int s : {0, 1})
          for (int j = 0; j < 7; ++j) {
            vec3 p{x + 23.f + j * 19, 40, z + (s ? (z == -900 ? 128.f : 149.f) : 11.f)};
            if (owns(p)) lot(p, s ? PI / 2 : -PI / 2, 19, 33, -x + j * 101 - z + 13 * s, fine);
          }
        for (int j = 0; j < 9; ++j) {
          vec3 p{x + 18.f + j * 15, 40, z + 80.f + 8 * cosf(float(j))};
          if (owns(p)) grove(p.x, 40, p.z, 10 + j % 4, 0xa3582c, 127 * j + 16, fine);
        }
      }
    }
  gasStation(t, {-2000, 40, -795}, fine);
  motel(t, {-2490, 40, -802}, fine);
  carPark(t, {-2550, -2420, -787, -771}, 40, .37f, 120, fine, {-779});
  carPark(t, {-2186, -2154, -585, -458}, 40, .32f, 50, fine, {-572, -546, -488, -465});

  struct Board {
    float x, z, yaw;
    int id;
  };
  for (Board b : {Board{-1982, -771, PI / 2, 40},
                  {-2586, -751, PI / 2, 41},
                  {-2832, -451, PI / 2, 42},
                  {-2150, -451, PI / 2, 43},
                  {-2440, -449, PI / 2, 44},
                  {-2873, 853, PI / 2, 45},
                  {-2403, -267, PI / 2, 46},
                  {-2370, 449, 0, 48},
                  {-2635, 635, 0, 49},
                  {-2587, -426, 0, 50}}) {
    if (t.has(b.x, b.z)) poleSign(Vale::at(b.x, b.z), b.yaw, 5.6f, 1.8f, tSay[b.id], 1.4f, fine);
  }
  // Family farms with painted plank siding, crossbuck doors, silo and fenced paddocks.
  for (vec2 c : {vec2{-2480, -178}, {-2480, -359}, {-2480, -676}, {-2160, -178}}) {
    float x = c.x, z = c.y;
    if (!t.meets(x - 110, x + 110, z - 86, z + 86)) continue;
    if (owns({x, 0, z})) {
      shed(x - 13, x + 13, z - 8, z + 8, 40, 6.6f, 0x9a3f30, 0x555753, fine);
      m.st = S(0xbab9ad, M_CORRUGATE);
      m.cyl({x - 20, 40, z}, {x - 20, 55, z}, 4, 4, 18);
      m.st = S(0x596568, M_METAL, .42f);
      m.ball({x - 20, 55, z}, {4.06f, 2.4f, 4.06f}, 16, 8);
      if (fine) solid(SOL_CYL, {x - 20, 40, z}, {4, 0, 4}, 0, 40, 56, 56, SF_METAL);
      for (int j = 0; j < 8; ++j) m.cyl({x - 20, 41.f + j * 1.9f, z}, {x - 20, 41.08f + j * 1.9f, z}, 4.06f, 4.06f, 16, false);
      for (float f : {-1.f, 1.f}) {
        m.st = S(0x6d271d, M_WOOD);
        m.box({x, 42.28f, z + 8.07f * f}, {2.5f, 2.28f, .08f});
        m.st = S(0xf6e6c6, M_WOOD);
        for (float s : {-1.f, 1.f}) {
          m.box({x + 2.55f * s, 42.35f, z + 8.18f * f}, {.1f, 2.35f, .08f});
          strut(m, {x - 2.5f * s, 40, z + 8.18f * f}, {x + 2.5f * s, 44.55f, z + 8.18f * f}, .16f, .12f);
          m.box({x + 12.9f * s, 43.32f, z + 8.08f * f}, {.13f, 3.32f, .11f});
        }
        m.box({x, 44.68f, z + 8.18f * f}, {2.7f, .12f, .1f});
      }
      rect(x + 60, z, 48, 2.8f, 40.021f, 0x9e845c, M_ROOF);
      rect(x + 37, z - 12, 2.4f, 12, 40.022f, 0x9e845c, M_ROOF);
      house({x + 37, 40, z - 24}, PI / 2, int(-z * 3), fine);
    }
    for (int i = 0; i < 8; ++i)
      for (int j = 0; j < 5; ++j) {
        vec3 p{x - 96.f + i * 8, 40, z - 30.f + j * 14};
        if (owns(p)) grove(p.x, p.y, p.z, 5.5f + .2f * (i % 3), 0x889530, 113 * i + j, fine);
      }
    for (float a : {-42.f, 42.f})
      for (int i = -24; i < 22; ++i) {
        vec3 p{x + i * 4, 40, z + a};
        if (!owns(p)) continue;
        m.st = S(0x867159, M_WOOD);
        m.box(p + vec3{0, .6f, 0}, {.095f, .68f, .095f});
        for (float h : {.5f, 1.f}) m.box(p + vec3{2, h, 0}, {2, .075f, .05f});
        if (fine) solidBox(p - vec3{.1f, .1f, .1f}, p + vec3{4, 1.12f, .1f}, SF_WOOD, true);
      }
    for (int i = -23; i < 20; i++) {
      if (!t.has(x + i * 4, z + 54) || z < -600) continue;
      rect(x + i * 4, z + 54, 1.7f, 9, 40.013f, 0xb59950, M_GRASS);
      if (fine)
        for (int j = 0; j < 12; j++) {
          m.st = S((j + i) % 2 ? 0xa38a3e : 0xbe9a51, M_GRASS);
          m.box({x + 4 * i, 40.34f, z + 46 + j * 1.4f}, {1.4f, .35f, .59f});
        }
    }
  }
  // Hay lots and field margins soften the transition to the ridge roads.
  for (vec2 c : {vec2{-2480, -178}, {-2480, -359}, {-2480, -676}, {-2160, -178}}) {
    float x = c.x, z = c.y;
    if (!t.meets(x - 105, x + 102, z - 66, z + 66)) continue;
    if (t.has(x, z)) {
      rect(x, z + 18, 5, 10, 40.021f, 0x957551, M_ROOF);
      rect(x + 29, z + 21, 28, 3, 40.023f, 0xa98d62, M_ROOF);
      rect(x + 56, z + 12, 3, 10, 40.024f, 0xa98d62, M_ROOF);
      for (int i = 0; i < 8; i++) {
        vec3 a{x + 17.f + 2.25f * (i % 4), 40.94f + (i / 4) * 1.77f, z + 14};
        m.st = S(0xae8748, M_GRASS);
        m.cyl(a - vec3{0, 0, 1.2f}, a + vec3{0, 0, 1.2f}, .97f, .97f, 12);
        m.st = S(0xe4c986, M_ROOF);
        for (float u : {-.65f, .65f}) m.cyl(a + vec3{0, 0, u}, a + vec3{0, 0, u + .07f}, .984f, .984f, 12, false);
      }
      if (fine) {
        solidBox({x + 16, 40, z + 12.8f}, {x + 24.8f, 43.68f, z + 15.2f}, SF_WOOD);
        prop(PR_LAMP, {x + 7, 40, z + 11}, 0);
      }
    }
    for (int i = 0; i < 10; i++) {
      float u = x + 8.5f * i + 14;
      if (t.has(u, z + 38)) grove(u, 40, z + 38, 7 + i % 4, i % 2 ? 0xb87234 : 0x788333, int(-x) + i, fine);
    }
    for (int j = 0; j < 24; ++j) {
      vec3 p{x - 96.f + 8 * j, 40.35f, z - 51};
      if (!t.has(p.x, p.z)) continue;
      Rng r(j * 137 + 86);
      if (fine) foliage(m, p, {4.38f, .76f, 1.24f}, 42, r, .31f, .18f);
      if (j % 5 == 1) grove(p.x, 40, p.z, 10, 0x907736, j * 137, fine);
    }
  }
  // The woods open around the water and thin to a windbreak above the airport.
  for (int i = 0; i < 14; i++)
    for (int j = 0; j < 14; j++) {
      Rng r(int(t.x0 + 4000) * 5111 + int(t.z0 + 1300) * 73 + i * 14 + j);
      vec3 p = Vale::at(t.x0 + (i + r.f()) * 160 / 14, t.z0 + (j + r.f()) * 160 / 14);
      float x = p.x, z = p.z;
      if (p.y < 36 || Vale::plan().verge(p, 9) < 3.7f) continue;
      if (z < 0 && z > -1008 && x > -2608 && x < -2035) continue;
      if (z < -630 && z > -886 && x < -2640 && x > -3200) continue;
      if (z < -763 && z > -826 && x > -2040) continue;
      if (z > -597 && z < -425 && x < -2650 && x > -3020) continue;
      if (golf(x, z) && (fair({x, z}) || bunker({x, z}) || r.chance(.62f))) continue;
      if (Vale::reserved({x, z})) continue;
      float wild = landNoise(x * .018f, z * .018f);
      if (wild < .32f || r.chance(.19f)) {
        if (fine && r.chance(.53f)) foliage(m, p + vec3{0, .44f, 0}, {1.6f, .68f, 1.5f}, 30, r, .24f, .1f);
        continue;
      }
      float h = r.r(6, 12) + wild * 5;
      if (z > 480 && r.chance(.68f)) {
        m.st = S(0x463628, M_WOOD);
        m.cyl(p - vec3{0, .42f, 0}, p + vec3{0, h * .74f, 0}, .26f, .13f, 6, false);
        for (int k = 0; k < 4; k++) {
          m.st = S(k % 2 ? 0x2d4435 : 0x374f36, M_PLAIN);
          m.cyl(p + vec3{0, h * (.18f + .16f * k), 0}, p + vec3{0, h * (.55f + .16f * k), 0}, h * (.24f - .04f * k), .04f, 8);
        }
        if (fine)
          for (int j = 0; j < 15; ++j) {
            float a = j * 2.39f, scale = h * (1 - j * .044f);
            vec3 tip = p + vec3{cosf(a) * scale * .155f, h * (.243f + j * .041f), sinf(a) * scale * .155f};
            m.st = S(j % 3 == 0 ? 0x435936 : 0x304931, M_PLAIN);
            m.cyl(tip, tip + vec3{-cosf(a) * scale * .072f, scale * .21f, -sinf(a) * scale * .072f}, scale * .094f, .026f, 5, false);
          }
        if (fine) solid(SOL_CYL, p, {.23f, 0, .23f}, 0, p.y - .5f, p.y + 5, p.y + 5, SF_WOOD, true);
      } else
        grove(x, p.y, z, h, fall(r), int(-x + z * 2), fine);
    }
  // Trees along the sidewalks, local bus stops and a tree-lined clubhouse drive.
  for (float x : {-2352.f, -2208.f, -2192.f, -2048.f})
    for (int z = -875; z < -300; z += 19) {
      vec3 p{x, 40.f, z + .0f};
      if (!owns(p) || Vale::plan().verge(p) < 3) continue;
      grove(x, 40, z, 7.5f + .8f * (z & 3), z % 3 ? 0x8c973c : 0xc5711d, -z, fine);
      if (fine && z % 4 == 0) prop(PR_BENCH, p + vec3{0, 0, 3}, 0);
    }
  for (int j = 0; j < 20; j++) {
    float x = -2054.f - j * 15;
    for (float z : {-769.6f, -750.4f}) {
      vec3 p{x, 40, z};
      if (!owns(p) || fabsf(x + 2200) < 14 || fabsf(x + 2360) < 14) continue;
      if (fine) {
        prop(j % 4 == 0 ? PR_BENCH : PR_LAMP, p, z < -760 ? PI / 2 : -PI / 2);
        if (j % 5 == 1) prop(PR_HOTDOG, p + vec3{2, 0, 0}, 0);
      }
      if (z < -760) grove(x + 4, 40, z - 1.6f, 7, 0xb47627, j + 800, fine);
    }
  }
  for (int i = 0; i < 11; i++)
    for (int j = 0; j < 6; j++) {
      float x = -2410.f - i * 15, z = -919.f - j * 10;
      if (t.has(x, z) && Vale::plan().verge({x, 0, z}) > 6) grove(x, 40, z, 7, 0x899635, 7 * i + j, fine);
    }
  for (float z : {-470.f, -570.f})
    for (int i = 0; i < 16; i++) {
      float x = -2675.f - 20 * i;
      if (t.has(x, z) && fabsf(x + 2860) > 13 && fabsf(x + 2780) > 14) grove(x, terrainY(x, z), z, 12, 0x6a8a47, 123 + i, fine);
    }
  for (float x : {-2399.f, -2561.f, -2055.f, -2147.f}) {
    for (int i = 0; i < 16; ++i) {
      float z = -583 + i * 8.f;
      if (t.has(x, z) && fabsf(z + 510) > 7) grove(x, 40, z, 8.5f + (i % 3), i % 3 ? 0x768733 : 0xb7762d, int(-x) + i, fine);
    }
  }
  carPark(t, {-2551, -2510, -544, -477}, 40, .31f, 715, fine, {-529, -504, -482});
  landmarks(t, fine);
  venues(t, fine);
}
#include "landmarks.inc"
#include "venues.inc"

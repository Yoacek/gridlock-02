// The old western seam is x = -1960. Use the same triangle diagonal for
// tyres, footsteps, ball bounces and both levels of the terrain mesh.
namespace Vale {
constexpr float west = -3400, north = -1200, cell = 4;
float pond(float x, float z) {
  float a = (x + 2660 + .22f * (z - 392)) / 138, b = (z - 392) / 134;
  return sqrtf(a * a + b * b) + .064f * sinf(9 * a + 3 * b) + .045f * cosf(13 * b);
}
// Small graded clearings leave the approaches at their natural slope.
struct Clearing {
  float x, z, y, r;
};
constexpr Clearing camps[] = {{-2484, 380, 38.3f, 17}, {-2477, 425, 38.7f, 14}, {-2474, 460, 41.4f, 14}, {-2090, 350, 44.7f, 14},
                              {-2200, 725, 73.9f, 15}, {-2970, 531, 58.5f, 14}, {-2880, 840, 117, 18}};
float raw(float x, float z) {
  float rim = smooth(-1960, -2010, x) * smooth(-3400, -3320, x) * smooth(-1200, -1100, z) * smooth(1200, 1010, z);
  float field = smooth(-2580, -2640, x) * smooth(-555, -380, z);
  float wild = std::max(field, smooth(0, 200, z));
  float ridge = smooth(402, 873, z) * (48 + 11 * sinf(.015f * x) + 9 * cosf(.027f * z - .016f * x));
  float hummock = 9 * sinf(.011f * x + .003f * z) * cosf(.014f * z) + 2.4f * sinf(.032f * x + .006f * z);
  float land = NJ_Y + ridge + wild * (hummock + 7);
  float turf = smooth(-3090, -3058, x) * smooth(-2580, -2622, x) * smooth(-460, -412, z) * smooth(-75, -115, z);
  if (turf > 0) {
    float fair = 42.4f + 1.24f * sinf(x * .024f + z * .037f) + .87f * sinf(.042f * x - .018f * z);
    for (vec2 cup : {vec2{-2650, -305}, {-2955, -287}, {-2710, -165}}) {
      float d = len(vec2{x, z} - cup);
      fair = lerp(42.4f, fair, smooth(11, 38, d));
      for (float s : {-1.f, 1.f}) {
        vec2 v = vec2{x, z} - cup - vec2{s * 14, 9};
        fair -= .59f * smooth(80, 30, dot(v, v) + v.x * v.y * .87f);
      }
    }
    land = lerp(land, fair, turf);
  }
  float bowl = pond(x, z);
  float h = lerp(NJ_Y, lerp(32 + smooth(.58f, 1.3f, bowl) * 6, land, smooth(1, 1.65f, bowl)), rim);
  if (z > 300)
    for (auto &a : camps) {
      float d = len(vec2{x - a.x, z - a.z});
      h = lerp(h, a.y, smooth(a.r + 20, a.r, d));
    }
  return h;
}
// Sample the same heightfield for lane generation, tile rebuilds and physics.
float relief(float x, float z) {
  constexpr int nx = 361, nz = 601;
  struct Grid {
    float y[nz][nx];
    Grid() {
      for (int j = 0; j < nz; ++j)
        for (int i = 0; i < nx; ++i) y[j][i] = raw(west + i * cell, north + j * cell);
    }
  };
  static const Grid g;
  int i = int((x - west) / cell), j = int((z - north) / cell);
  if (i < 0 || j < 0 || i >= nx || j >= nz) return raw(x, z);
  return g.y[j][i];
}
float height(float x, float z) {
  const float a = floorf(x / cell) * cell, b = floorf(z / cell) * cell, u = (x - a) / cell, v = (z - b) / cell;
  return relief(a, b) * (1 - std::max(u, v)) + relief(a + cell, b + cell) * std::min(u, v) +
         (u > v ? relief(a + cell, b) * (u - v) : relief(a, b + cell) * (v - u));
}
vec3 at(float x, float z, float lift = 0) {
  return {x, height(x, z) + lift, z};
}
struct Street {
  const char *name;
  float width;
  std::vector<vec3> p;
  float x0 = 0, z0 = 2000, x1 = -4000, z1 = -2000;
};
struct Survey {
  std::vector<Street> roads;
  std::vector<std::vector<vec2>> trails = {
      {{-2360, 440}, {-2403, 418}, {-2435, 413}, {-2451, 401}, {-2484, 400}, {-2526, 400}},
      {{-2495, 400},
       {-2497, 430},
       {-2492, 470},
       {-2523, 493},
       {-2580, 515},
       {-2601, 532},
       {-2665, 551},
       {-2730, 540},
       {-2790, 505},
       {-2838, 481},
       {-2900, 470}},
      {{-2496, 400}, {-2501, 373}, {-2494, 345}, {-2521, 315}, {-2526, 289}, {-2580, 268}, {-2612, 242}, {-2670, 223}, {-2682, 195}},
      {{-2040, 355}, {-2066, 373}, {-2104, 370}, {-2121, 345}, {-2170, 327}, {-2186, 286}, {-2248, 253}, {-2295, 254}, {-2350, 221}},
      {{-2873, 622}, {-2909, 594}, {-2945, 565}, {-2965, 551}, {-3001, 543}, {-3030, 495}, {-3098, 495}, {-3167, 424}, {-3290, 415}},
      {{-2895, 888}, {-2890, 860}, {-2880, 840}, {-2906, 823}, {-2931, 795}, {-2891, 758}, {-2843, 756}, {-2819, 719}, {-2812, 661}, {-2765, 604}},
      {{-2370, 690}, {-2307, 699}, {-2299, 738}, {-2240, 775}, {-2200, 744}, {-2124, 776}, {-2114, 812}, {-2040, 861}}};
  Survey() {
    auto link = [this](const char *name, float hw, vec2 a, vec2 b, float bend = 0.f) {
      Street e{name, hw, {}};
      const int n = (int)ceilf(len(b - a) / 4);
      vec2 side = norm(vec2{b.y - a.y, a.x - b.x});
      for (int i = 0; i <= n; ++i) {
        float u = float(i) / n;
        vec2 q = i == 0 ? a : i == n ? b : a + (b - a) * u + side * (bend * .5f * (1 - cosf(TAU * u)));
        e.p.push_back(at(q.x, q.y));
        e.x0 = std::min(q.x, e.x0);
        e.x1 = std::max(q.x, e.x1);
        e.z0 = std::min(q.y, e.z0);
        e.z1 = std::max(q.y, e.z1);
      }
      roads.push_back(std::move(e));
    };
    auto row = [&](const char *name, int z, std::initializer_list<int> xs, float hw = 4.8f, float bend = 0.f) {
      int a = *xs.begin();
      for (int x : xs)
        if (a != x) {
          link(name, hw, {-float(a), float(z)}, {-float(x), float(z)}, bend);
          a = x;
          bend = -bend;
        }
    };
    auto col = [&](const char *name, int x, std::initializer_list<int> zs, float bend = 0.f) {
      int a = *zs.begin();
      for (int z : zs)
        if (a != z) {
          link(name, 4.35f, {-float(x), float(a)}, {-float(x), float(z)}, bend);
          a = z;
          bend = -bend;
        }
    };
    row("RIVERBEND PIKE", -1000, {2040, 2360, 2600, 3240}, 5, 30);
    row("HIGHWOOD AV", -900, {1740, 2040, 2200, 2360, 2600});
    row("FOUNDRY ST", -760, {1740, 2040, 2200, 2360, 2600}, 6.5f);
    row("CHAPEL ROW", -600, {2040, 2200, 2360, 2600, 2860, 3240});
    row("MILL ST", -440, {2040, 2200, 2360, 2600, 2860, 3080, 3240});
    row("LIBERTY PL", -280, {1740, 2040, 2200, 2360, 2600});
    row("MEADOW LN", -80, {2040, 2360, 2600, 3080, 3240}, 4.4f, 14);
    row("PERSHING RD", 200, {1740, 2040}, 4.8f);
    row("PERSHING RD", 200, {2040, 2360, 2870, 3240}, 5, -19);
    row("QUARRY CUT", 440, {2040, 2360}, 4, 31);
    row("SOUTH SPILLWAY", 620, {2040, 2360, 2650, 2870, 3240}, 4.3f, -19);
    row("SKYLINE DR", 916, {2040, 2360, 2650, 3060, 3240}, 4, 36);
    col("CANNERY RD", 2040, {-1000, -900, -760, -600, -440, -280, -80, 200, 440, 620, 916});
    col("VALE MAIN ST", 2200, {-900, -760, -600, -440, -280});
    col("ORCHARD ST", 2360, {-1000, -900, -760, -600, -440, -280, -80});
    col("EAST SHORE", 2360, {-80, 200, 440, 620, 916}, -27);
    col("COUNTY 16", 2600, {-1000, -900, -760, -600, -440, -280, -80});
    col("CLUBHOUSE WAY", 2860, {-600, -440});
    col("GREEN RD", 3080, {-440, -80});
    col("AIRPORT LOOP", 3240, {-1000, -600, -440, -80});
    col("ELK PASS", 3240, {-80, 200, 620, 916}, 42);
    col("CEDAR CREEK", 2870, {200, 620}, -35);
    col("RIDGE CLIMB", 2650, {620, 916}, 49);
    link("FERRY RD", 4.4f, {-2600, -80}, {-2870, 200}, -44);
    link("SAWMILL", 4.2f, {-3080, -80}, {-2870, 200}, 34);
    link("PINE SWITCH", 4.3f, {-2870, 620}, {-3060, 916}, -54);
    link("STILL HOLLOW", 3.9f, {-3240, 200}, {-2870, 620}, 48);
  }
  float verge(vec3 p, float cap = 40) const {
    for (auto &e : roads) {
      float d = cap + e.width;
      if (p.x < e.x0 - d || p.x > e.x1 + d || p.z < e.z0 - d || p.z > e.z1 + d) continue;
      for (vec3 q : e.p) cap = std::min(cap, len(vec2{p.x - q.x, p.z - q.z}) - e.width);
    }
    return cap;
  }
};
const Survey &plan() {
  static Survey s;
  return s;
}
struct Hole {
  vec2 tee, bend, flag;
};
constexpr Hole course[] = {
    {{-2880, -387}, {-2760, -369}, {-2650, -305}}, {{-2653, -254}, {-2820, -242}, {-2955, -287}}, {{-2998, -241}, {-2910, -159}, {-2710, -165}}};
bool bunker(vec2 p) {
  for (auto &h : course)
    for (float s : {-1.f, 1.f}) {
      vec2 d = p - h.flag - vec2{s * 14, 9};
      if (dot(d, d) + d.x * d.y * .87f < 55) return true;
    }
  return false;
}
float lineDist(vec2 p, vec2 a, vec2 b) {
  vec2 d = b - a;
  return len(p - a - d * sat(dot(d, p - a) / dot(d, d)));
}
bool reserved(vec2 p) {
  if (p.y < 130) return false;
  if (p.x > -2870 && p.x < -2720 && fabsf(p.y - (840 - (p.x + 2870) * .29f)) < 19) return true;
  for (auto &c : camps)
    if (len(p - vec2{c.x, c.z}) < c.r + 2) return true;
  for (auto &trail : plan().trails)
    for (size_t i = 1; i < trail.size(); ++i)
      if (lineDist(p, trail[i - 1], trail[i]) < 3.8f) return true;
  return false;
}
bool fair(vec2 p) {
  for (auto &h : course)
    if (std::min(lineDist(p, h.tee, h.bend), lineDist(p, h.bend, h.flag)) < 19 + 3 * cosf(.071f * p.x)) return true;
  return false;
}
} // namespace Vale
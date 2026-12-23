// Airframe coordinates follow the same +X nose convention as the cars.
// Each section gives longitudinal station, centreline, height and beam.
namespace Kite {
// The last four berths replace Kit's baked helicopters, including
// the carrier berth transformed out of its west-facing deck coordinates.
struct Berth {
  vec3 p;
  float yaw;
  int type;
};
const Berth field[] = {{{-3054, 40.035f, -760}, 0, 0},       {{-2755, 40.036f, -657}, PI / 2, 1},          {{-2818, 40.036f, -657}, PI / 2, 2},
                       {{-502, CURB + .02f, 948}, -1.6f, 2}, {{-525, CURB + .02f, 948}, -.6f, 3},          {{-548, CURB + .02f, 948}, 2.6f, 1},
                       {{-468, CURB, -16}, 2.4f, 4},         {{-488 - 214 * .12f, 15, 46 - 9.5f}, 2.2f, 4}};
constexpr int count = int(sizeof(field) / sizeof(*field));
struct Frame {
  Mesh hull, fan, tail;
  GpuMesh body, mainRotor, tailRotor;
  void make(int type) {
    bool plane = type == 0, law = type == 2;
    const unsigned cream = law ? 0xe8eced : plane ? 0xfff0cc : type == 4 ? 0x87907a : 0xf5eade;
    const unsigned stripe = law ? 0x162849 : plane ? 0xa82e26 : type == 3 ? 0x164477 : type == 4 ? 0x334434 : 0xc23821;
    auto metal = S(0x69717c, M_METAL, .24f), ink = S(0x141d2a, M_METAL, .37f), trim = S(stripe, M_METAL, .33f);
    MB b(&hull);
    auto ring = [&](float x, float y, float h, float w, unsigned c) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, rgb(c), M_METAL, .33f}; };
    auto seam = [&](std::vector<vec3> path, float radius, Finish f) {
      b.st = f;
      b.tube(path, radius, 7);
    };
    auto lamp = [&](vec3 p, unsigned c) {
      b.st = S(c, M_GLOW, .16f, 1.3f);
      b.ball(p, {.069f, .064f, .067f}, 8, 5);
    };
    auto foil = [&](float x, float y, float span, float chord, float sweep, float rise, bool fin) {
      for (int s : {-1, 1}) {
        if (fin && s < 0) continue;
        std::vector<Ring> air;
        for (float t : {0.f, .12f, .62f, .78f, .81f, .91f, .93f, .98f, 1.f}) {
          unsigned c = t > .92f || t > .77f && t < .8f ? stripe : cream;
          float w = chord * (1 - .28f * t) * (t == 1 ? .59f : 1.f);
          vec3 a{w, 0, 0}, d = fin ? vec3{0, 0, .065f} : vec3{0, w * .102f, 0};
          vec3 p{x - sweep * t, y + (fin ? span : rise) * t, fin ? 0 : s * span * t};
          air.push_back({p, a, d * float(fin ? 1 : -s), rgb(c) * .77f, M_PLAIN, .54f});
        }
        b.loft(air.data(), int(air.size()), 18, true, .71f);
        if (!fin) {
          seam({{x - .64f * chord - .42f * sweep, y + .42f * rise + .072f * chord, s * span * .42f},
                {x - .51f * chord - .94f * sweep, y + rise * .94f + .055f * chord, s * span * .94f}},
               .012f, ink);
          lamp({x - sweep, y + rise, s * span}, s > 0 ? 0x36ff64 : 0xff261e);
        } else
          lamp({x - sweep, y + span, 0}, 0xff2e16);
      }
    };
    std::vector<Ring> skin;
    if (plane) {
      Ring stations[] = {ring(2.31f, 1.35f, .34f, .39f, stripe),   ring(2.16f, 1.34f, .42f, .49f, stripe),  ring(1.28f, 1.33f, .49f, .62f, cream),
                         ring(.95f, 1.52f, .75f, .685f, cream),    ring(.36f, 1.59f, .86f, .73f, cream),    ring(-.62f, 1.61f, .81f, .71f, cream),
                         ring(-1.29f, 1.55f, .65f, .59f, cream),   ring(-2.10f, 1.46f, .38f, .405f, cream), ring(-3.7f, 1.49f, .218f, .23f, cream),
                         ring(-4.52f, 1.56f, .143f, .125f, stripe)};
      skin.assign(stations, stations + 10);
      b.loft(stations, 10, 24, true, .72f);
      foil(.07f, 2.426f, 5.62f, .95f, .27f, .26f, false);
      foil(-3.78f, 1.54f, 1.94f, .66f, .38f, .15f, false);
      foil(-3.75f, 1.52f, 1.52f, .65f, .58f, 0, true);
      b.st = ink;
      b.cyl({2.27f, 1.35f, 0}, {2.4f, 1.35f, 0}, .26f, .26f, 16);
      b.st = trim;
      b.cyl({2.38f, 1.35f, 0}, {2.72f, 1.35f, 0}, .22f, .022f, 18);
      for (float z : {0.f, -1.f, 1.f}) {
        float x = z == 0 ? 1.84f : -.36f;
        seam({{x + .12f, .99f, z * .36f}, {x, .31f, z * 1.14f}}, .055f, metal);
        vec3 p{x, .266f, z * 1.14f};
        b.st = ink;
        b.cyl(p - vec3{0, 0, .102f}, p + vec3{0, 0, .102f}, .262f, .262f, 16);
        b.st = metal;
        b.cyl(p - vec3{0, 0, .11f}, p + vec3{0, 0, .11f}, .137f, .137f, 14);
        b.st = trim;
        b.ball(p + vec3{0, .146f, 0}, {.4f, .168f, .17f}, 14, 7);
      }
    } else {
      Ring stations[] = {ring(2.65f, 1.21f, .2f, .25f, stripe),   ring(2.42f, 1.27f, .52f, .54f, stripe),  ring(1.82f, 1.34f, .79f, .84f, cream),
                         ring(.82f, 1.43f, .98f, 1.014f, cream),  ring(-.57f, 1.44f, 1.02f, .995f, cream), ring(-1.39f, 1.55f, .83f, .81f, stripe),
                         ring(-2.13f, 1.83f, .46f, .47f, stripe), ring(-2.7f, 1.95f, .29f, .30f, cream),   ring(-4.68f, 2.15f, .204f, .20f, cream),
                         ring(-5.4f, 2.21f, .18f, .155f, stripe), ring(-6.34f, 2.33f, .12f, .11f, stripe)};
      skin.assign(stations, stations + 11);
      b.loft(stations, 11, 26, true, .85f);
      foil(-5.66f, 2.24f, 1.47f, .48f, .64f, 0, true);
      foil(-4.82f, 2.18f, 1.33f, .46f, .32f, .11f, false);
      b.st = metal;
      b.cyl({0, 2.42f, 0}, {0, 3.04f, 0}, .1f, .073f, 14);
      for (int i = 0; i < 5; i++) {
        b.st = i % 2 ? ink : metal;
        float y = 2.75f + .065f * i;
        b.cyl({0, y, 0}, {0, y + .045f, 0}, .177f, .186f, 12);
      }
      b.st = metal;
      b.cyl({-6.02f, 2.61f, 0}, {-6.02f, 2.61f, .34f}, .1f, .068f, 12);
      b.st = ink;
      b.ball({1.91f, .525f, 0}, {.22f, .214f, .22f}, 16, 8);
      lamp({2.04f, .386f, 0}, 0xfffbe0);
    }
    for (float s : {-1.f, 1.f}) {
      float z = plane ? .74f : 1.034f, x = plane ? .77f : 1.13f;
      // Glaze the fuselage along its loft sections. Subdivide the windscreen
      // over the crown, so the nose cannot poke through the pane on oblique views.
      float pw = plane ? .72f : .85f;
      auto skinPoint = [&](float u, float v, float raised = .024f) {
        int j = 1;
        while (j + 1 < int(skin.size()) && skin[j].c.x > u) ++j;
        auto &a = skin[j - 1];
        auto &d = skin[j];
        float f = sat((a.c.x - u) / (a.c.x - d.c.x));
        auto curve = [&](float n) { return sgn(n) * powf(fabsf(n), pw); };
        float y = curve(cosf(v)), z = s * curve(sinf(v));
        return lerp(a.c, d.c, f) + lerp(a.a, d.a, f) * y + lerp(a.b, d.b, f) * z + vec3{0, y, z} * raised;
      };
      auto pane = [&](float top, float base, float back, float rear, float lo, float hi) {
        auto point = [&](float u, float v) { return skinPoint(lerp(lerp(top, base, v), lerp(back, rear, v), u), lerp(lo, hi, v)); };
        auto line = [&](float u, float v, float du, float dv) {
          std::vector<vec3> l;
          for (int i = 0; i <= 12; ++i) l.push_back(point(u + i * du / 12, v + i * dv / 12));
          seam(l, .022f, ink);
        };
        line(0, 0, 1, 0);
        line(0, 1, 1, 0);
        line(0, 0, 0, 1);
        line(1, 0, 0, 1);
        b.st = S(0x1b3447, M_METAL, .155f, 0, .4f);
        for (int i = 0; i < 12; i++)
          for (int j = 0; j < 12; j++) {
            float u = i / 12.f, v = j / 12.f;
            vec3 a = point(u, v), d = point(u + 1.f / 12, v), e = point(u + 1.f / 12, v + 1.f / 12), f = point(u, v + 1.f / 12);
            b.quad(a, d, e, f);
            b.quad(f, e, d, a);
          }
      };
      pane(plane ? 1.31f : 2.54f, plane ? 1.31f : 2.17f, x - .055f, x + .085f, .022f, plane ? .91f : 1.26f);
      pane(x - .12f, x + .01f, -.13f, -.13f, plane ? .54f : .61f, 1.51f);
      pane(-.22f, -.22f, plane ? -.91f : -1.07f, -1.23f, .69f, 1.47f);
      for (float u : {-.15f, x}) {
        std::vector<vec3> strip;
        for (int j = 0; j <= 8; j++) strip.push_back(skinPoint(u, 1.51f + .085f * j, .014f));
        seam(strip, .014f, ink);
      }
      seam({skinPoint(-.15f, 2.19f), skinPoint(x, 2.19f)}, .014f, ink);
      seam({skinPoint(.002f, 1.59f, .034f), skinPoint(.164f, 1.59f, .034f)}, .022f, metal);
      for (float a : {1.86f, 1.95f}) {
        std::vector<vec3> path;
        for (int j = 0; j <= 52; j++) path.push_back(skinPoint(lerp(x, plane ? -4.1f : -5.5f, j / 52.f), a, .012f));
        seam(path, a < 1.9f ? .041f : .017f, trim);
      }
      if (plane) {
        seam({{.36f, 1.04f, s * .58f}, {.48f, 2.56f, s * 3.63f}}, .044f, metal);
        seam({{.36f, 1.04f, s * .58f}, {-.51f, 2.56f, s * 3.63f}}, .028f, metal);
        for (int i = 0; i < 5; i++) {
          b.st = ink;
          b.box({1.48f + i * .095f, 1.38f, s * (.616f - i * .013f)}, {.018f, .117f, .023f});
        }
        lamp({2.3f, 1.38f, s * .28f}, 0xfffcef);
      } else {
        seam({{-1.85f, .072f, s * 1.15f}, {1.67f, .072f, s * 1.15f}, {2.17f, .26f, s * 1.15f}}, .071f, ink);
        for (float j : {-.98f, 1.09f}) seam({{j, .08f, s * 1.15f}, {j, .21f, s * .987f}, {j, .77f, s * .57f}}, .066f, metal);
        b.st = trim;
        b.ball({-.54f, 2.345f, .38f * s}, {1.31f, .387f, .356f}, 18, 9);
        b.st = ink;
        b.cyl({-1.38f, 2.41f, s * .4f}, {-1.99f, 2.41f, s * .4f}, .214f, .169f, 12);
        lamp({-.55f, 2.57f, s * .58f}, law ? (s < 0 ? 0x448aff : 0xff292e) : 0xffbe41);
        if (law) {
          b.st = S(0xffffff, M_SIGN, .45f);
          vec3 p{-.23f - .84f * s, .897f, s * 1.044f}, q = p + vec3{1.68f * s, 0, 0}, u{0, .34f, 0};
          b.quadUV(p, q, q + u, p + u, LawSigns::side);
        }
      }
    }
    auto rotor = [&](Mesh &mesh, vec3 axis, int count, float reach, float width) {
      MB m(&mesh);
      for (int j = 0; j < count; j++) {
        m.X = mQuat(qaxis(axis, j * TAU / count));
        m.st = metal;
        m.cyl({}, {0, reach * .25f, 0}, width * .32f, width * .23f, 8);
        m.st = ink;
        vec3 half{width, reach * .415f, width * .14f};
        if (axis.x) std::swap(half.x, half.z);
        m.box({0, reach * .54f, 0}, half);
        m.st = S(0xffbf32, M_METAL);
        half.y = reach * .032f;
        m.box({0, reach * .982f, 0}, half);
      }
    };
    if (plane)
      rotor(fan, {1, 0, 0}, 3, 1.07f, .076f);
    else {
      rotor(fan, {0, 0, 1}, 4, 5.48f, .143f);
      // The main disk lies in the local XZ plane.
      for (auto &v : fan.v) {
        std::swap(v.p.y, v.p.z);
        v.p.y = -v.p.y;
        std::swap(v.n.y, v.n.z);
        v.n.y = -v.n.y;
      }
      rotor(tail, {0, 0, 1}, 3, .83f, .066f);
    }
    body.upload(hull);
    mainRotor.upload(fan);
    if (!plane) tailRotor.upload(tail);
  }
};
static void show(int type, mat4 x, float angle) {
  static Frame frame[5];
  auto &g = frame[type];
  if (!g.body.n) g.make(type);
  R.inst(&g.body, x);
  if (!type)
    R.inst(&g.mainRotor, x * mTrans({2.374f, 1.35f, 0}) * mQuat(qaxis({1, 0, 0}, angle)));
  else {
    R.inst(&g.mainRotor, x * mTrans({0, 3.04f, 0}) * mYaw(angle));
    R.inst(&g.tailRotor, x * mTrans({-6.02f, 2.61f, .29f}) * mQuat(qaxis({0, 0, 1}, angle * 2.7f)));
  }
}
} // namespace Kite
// The single cab uses the Tamarack front clip and the same swept door
// geometry as the coupés. Continue the quarters all the way to the gate.
void pickup() {
  const auto &c = sh.d;
  Finish clad = S(0x32353a, M_PLAIN, .54f);
  inner = S(0x494947, M_PLAIN, .72f);
  seatF = S(0x827260, M_CLOTH, .88f);
  bool high = kind == VK_RIDGE;
  hasLid[1] = false;
  setHelm(.46f, .32f);
  hood(2.36f, 1.17f, c.bowF * .8f);
  float last = sh.uOf(2.24f), tail = sh.L - sh.uOf(-2.27f);
  fascia(o.body, false, 0, sh.uOf(2.16f), c.yF + .006f, {{0, .5f, .735f, .925f}, {.54f, last, .755f, .915f}}, paint);
  grille(0, .5f, .735f, .925f, 0, 5, high ? clad : chrome, .07f);
  surround(o.body, false, 0, .5f, .735f, .925f, .022f, chrome, .012f);
  headlamp(.54f, last, .755f, .915f, .09f, {{.65f, .835f, .064f}}, sh.uOf(2.40f), last);
  fascia(o.body, true, 0, sh.L - sh.uOf(-2.18f), c.yR + .006f, {{.8f, tail, .74f, 1.07f}}, paint);
  taillamp(.8f, tail, .86f, 1.07f, 0, 40);
  taillamp(.8f, tail, .80f, .855f, 1, 0);
  taillamp(.8f, tail, .74f, .795f, 2, 0);
  bumper(false, .38f, c.yF, .55f, .45f, .55f, high ? clad : chrome, .014f);
  bumper(true, .40f, c.yR, 0, 0, 0, chrome, .014f);
  side4(line(.985f, .995f), line(-.38f, -.38f), nullptr, line(-.40f, -.40f), 2.16f, -2.18f, clad);
  glasshouse({{{0, .06f, 0}, {2, -.34f, -.31f}, 0}}, .86f, .92f, trim, trim);
  seats({s.seat}, .64f);
  cockpit(1.08f, -.51f, 1.17f, .88f, inner, .48f);
  underside(.36f, 2.25f, -2.3f, .84f);
  exhaust(-2.40f, .40f, .55f, .034f);
  engineBay(1.12f, 2.28f, .74f, .48f, 1.08f, 8, 0x3a3c40);
  plates(.585f, .585f, VP_BUMP_R, .022f, .022f);
  mirrors(.80f, 1.24f, trim, {.08f, .108f, .13f});
  antenna({1.30f, 1.13f, .86f}, .70f, {-.3f, 1, 0});
  MB m(&o.body);
  m.st = clad;
  m.box({-1.49f, .665f, 0}, {.955f, .054f, .884f});
  m.box({-.556f, .91f, 0}, {.049f, .261f, .926f});
  m.box({-2.37f, .91f, 0}, {.084f, .235f, .838f});
  for (float a : {-1.f, 1.f}) {
    m.st = clad;
    m.box({-1.47f, .93f, .883f * a}, {.896f, .21f, .054f});
    m.box({-1.5f, .80f, .727f * a}, {.48f, .103f, .125f});
    m.st = paint;
    m.box({-1.43f, 1.128f, .91f * a}, {.908f, .022f, .058f});
    m.st = rubber;
    m.box({-1.43f, 1.158f, .91f * a}, {.906f, .013f, .056f});
    m.st = chrome;
    m.cyl({-.87f, .37f, 1.026f * a}, {.94f, .37f, 1.026f * a}, .049f, .049f, 10);
    for (float x : {-.75f, .83f}) m.cyl({x, .37f, .82f * a}, {x, .37f, 1.026f * a}, .035f, .035f, 7);
    if (high) {
      m.st = alu;
      m.tube({{-1.51f, 1.15f, a * .889f}, {-.78f, 1.76f, a * .77f}, {-.73f, 1.81f, a * .64f}, {-.73f, 1.81f, 0}}, .05f, 9);
      m.tube({{-.69f, 1.15f, a * .895f}, {-.73f, 1.77f, a * .75f}}, .047f, 8);
      for (float f : {.18f, .51f}) {
        m.st = trim;
        m.cyl({-.81f, 1.924f, a * f}, {-.674f, 1.924f, a * f}, .112f, .108f, 12);
        m.st = S(0xffe6a8, M_GLOW, .16f, .45f);
        m.cyl({-.673f, 1.924f, a * f}, {-.66f, 1.924f, a * f}, .093f, .088f, 12);
      }
    }
  }
  m.st = trim;
  m.box({-2.391f, 1.151f, 0}, {.065f, .018f, .821f});
  m.box({-2.451f, 1.009f, 0}, {.021f, .037f, .118f});
  m.st = chrome;
  m.box({-2.474f, 1.019f, 0}, {.005f, .009f, .098f});
  m.st = S(0xc42813, M_GLOW, .38f, .3f);
  m.box({-.495f, 1.725f, 0}, {.025f, .022f, .16f});
  if (hi) {
    m.st = S(0x202327, M_PLAIN, .75f);
    for (int i = -8; i <= 8; i++) m.box({-1.45f, .721f, i * .071f}, {.834f, .014f, .017f});
    flag(m, on(sh.L - .45f, .895f, .01f), .34f, .074f, CarSigns::badge[5]);
    for (float a : {-1.f, 1.f}) {
      m.st = chrome;
      m.tube({{-2.15f, 1.16f, .9f * a}, {-2.08f, 1.205f, .9f * a}, {-1.96f, 1.205f, .9f * a}, {-1.89f, 1.16f, .9f * a}}, .012f, 6);
      m.st = trim;
      m.box({-1.48f, .84f, .992f * a}, {.73f, .038f, .009f});
    }
  }
  if (!high) return;
  auto lift = [](Mesh &mesh) {
    for (auto &v : mesh.v) v.p.y += ridgeLift;
  };
  lift(o.body);
  lift(o.guts);
  for (auto &a : o.part) lift(a);
  for (auto &a : o.pane) lift(a);
  for (auto &a : o.dpane) lift(a);
  for (auto &a : o.lit) lift(a);
  for (auto &a : o.pivot) a.y += ridgeLift;
  for (auto &a : o.plate) a = mTrans({0, ridgeLift, 0}) * a;
  o.head.y += ridgeLift;
  o.tail.y += ridgeLift;
  o.helm.y += ridgeLift;
  o.floorY += ridgeLift;
  o.roofY += ridgeLift;
  // Paired shocks, differential housings, torque rods and ladder frame.
  for (float a : {-.46f, .46f}) {
    m.st = trim;
    m.box({0, 1.245f, a}, {2.13f, .11f, .073f});
  }
  for (float x : {s.axF, s.axR}) {
    m.st = trim;
    m.cyl({x, .805f, -1.23f}, {x, .805f, 1.23f}, .104f, .104f, 10);
    m.ball({x, .805f, 0}, {.236f, .187f, .213f}, 10, 6);
    m.cyl({x, .805f, 0}, {0, 1.21f, 0}, .072f, .072f, 8);
    for (float z : {-.73f, .73f}) {
      m.st = alu;
      m.cyl({x, .805f, z}, {x * .36f, 1.23f, z * .63f}, .05f, .05f, 8);
      for (float j : {-.1f, .1f}) {
        m.st = chrome;
        m.cyl({x + j, .822f, z}, {x + j, 1.46f, z}, .038f, .038f, 8);
        m.st = S(0xd54618, M_METAL, .42f);
        m.cyl({x + j, 1.03f, z}, {x + j, 1.43f, z}, .064f, .064f, 8);
        if (hi)
          for (int n = 0; n < 6; n++) m.cyl({x + j, 1.03f + .06f * n, z}, {x + j, 1.06f + .06f * n, z}, .074f, .074f, 9, false);
      }
    }
  }
}
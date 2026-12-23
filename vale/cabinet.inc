// Three sealed arcade display meshes. The dark insets on the ends
// are painted caps. Grip locations share the player's item pose space.
{
  const Finish walnut = S(0x7d3920, M_WOOD, .44f), copper = S(0xd8873b, M_METAL, .29f, 0, .68f), blue = S(0x263345, M_METAL, .35f, 0, .52f),
               bright = S(0xe2e1cd, M_METAL, .25f, 0, .74f), red = S(0xbb2822, M_PAINT, .37f), yellow = S(0xffcc37, M_PAINT, .4f);
  auto stroke = [&](vec3 a, vec3 z, float w, Finish f) {
    b.st = f;
    b.cyl(a, z, w, w, 9);
  };
  auto panel = [&](std::initializer_list<vec2> path, float half, Finish f) {
    b.st = f;
    vec2 centre{};
    for (auto p : path) centre = centre + p * (1.f / path.size());
    for (int j = 0; j < int(path.size()); ++j) {
      vec2 p = path.begin()[j], q = path.begin()[(j + 1) % path.size()];
      vec3 l{p.x, -half, p.y}, h{q.x, -half, q.y}, d{0, 2 * half, 0};
      b.quad(l, h, h + d, l + d);
      b.quad(l + d, h + d, h, l);
      for (float s : {-half, half}) {
        vec3 a{p.x, s, p.y}, c{q.x, s, q.y}, o{centre.x, s, centre.y};
        b.quad(a, c, o, o);
        b.quad(c, a, o, o);
      }
    }
  };
  auto grip = [&](Finish f) {
    panel({{-.055f, -.062f}, {-.009f, -.07f}, {.043f, .055f}, {.009f, .073f}, {-.02f, .054f}}, .019f, f);
    for (float a : {-.021f, .021f}) {
      b.st = copper;
      b.ball({-.016f, a, 0}, {.006f, .003f, .006f}, 7, 4);
    }
    b.st = blue;
    b.tube({{.01f, 0, .012f}, {.075f, 0, .005f}, {.091f, 0, .037f}, {.09f, 0, .059f}}, .005f, 7);
  };
  m.clear();
  grip(walnut);
  panel({{-.035f, .055f}, {-.014f, .12f}, {.102f, .12f}, {.115f, .043f}, {.03f, .029f}}, .021f, bright);
  rod(.011f, .105f, .081f, .047f, .047f, blue, 16);
  for (int j = 0; j < 7; j++) {
    float a = TAU * j / 7;
    vec3 o{0, .0465f * cosf(a), .081f + .0465f * sinf(a)};
    stroke(o + vec3{.026f, 0, 0}, o + vec3{.091f, 0, 0}, .005f, silver);
  }
  rod(.103f, .31f, .102f, .027f, .022f, bright, 12);
  rod(.31f, .312f, .102f, .015f, .015f, ink);
  block({.208f, 0, .076f}, {.094f, .018f, .012f}, .005f, blue);
  block({.281f, 0, .132f}, {.017f, .007f, .009f}, .003f, red);
  block({-.026f, 0, .127f}, {.014f, .013f, .009f}, .004f, blue);
  gun[WP_MARSHAL].upload(m);

  m.clear();
  panel({{-.324f, -.051f}, {-.308f, .077f}, {-.157f, .088f}, {-.014f, .068f}, {.017f, .015f}, {-.138f, .01f}}, .034f, walnut);
  block({-.321f, 0, .01f}, {.013f, .038f, .069f}, .008f, ink);
  block({.053f, 0, .078f}, {.132f, .035f, .051f}, .013f, blue);
  grip(walnut);
  rod(.16f, .738f, .108f, .026f, .022f, graphite);
  rod(.172f, .585f, .053f, .021f, .02f, blue);
  block({.312f, 0, .05f}, {.122f, .04f, .039f}, .022f, walnut);
  for (int j = 0; j < 10; j++) block({.211f + j * .022f, 0, .047f}, {.003f, .041f, .033f}, .002f, ink);
  for (float a : {-.036f, .036f}) {
    block({.095f, a, .082f}, {.054f, .002f, .021f}, .002f, ink);
    block({.075f, a * 1.05f, .086f}, {.028f, .002f, .009f}, .002f, copper);
  }
  rod(.683f, .695f, .108f, .024f, .024f, copper);
  block({.705f, 0, .14f}, {.01f, .005f, .008f}, .003f, red);
  rod(.738f, .74f, .108f, .016f, .016f, ink);
  gun[WP_COACH].upload(m);

  m.clear();
  grip(ink);
  rod(-.155f, .22f, .111f, .092f, .099f, blue);
  rod(-.188f, -.133f, .111f, .077f, .1f, graphite);
  for (int j = 0; j < 7; j++) rod(-.111f + j * .019f, -.104f + j * .019f, .111f, .098f, .098f, ink);
  rod(.018f, .056f, .111f, .099f, .1f, yellow);
  b.st = ink;
  b.cyl({.093f, -.129f, .06f}, {.093f, .129f, .06f}, .095f, .095f, 18);
  for (float a : {-1.f, 1.f}) {
    b.st = copper;
    b.cyl({.093f, a * .13f, .06f}, {.093f, a * .135f, .06f}, .071f, .071f, 18);
    b.st = blue;
    b.cyl({.093f, a * .136f, .06f}, {.093f, a * .14f, .06f}, .034f, .034f, 12);
  }
  block({.201f, 0, .01f}, {.034f, .04f, .091f}, .013f, ink);
  b.st = bright;
  b.tube({{-.076f, 0, .184f}, {-.026f, 0, .273f}, {.12f, 0, .273f}, {.156f, 0, .178f}}, .015f, 8);
  block({.045f, 0, .274f}, {.065f, .023f, .023f}, .012f, ink);
  turbineBase.upload(m);
  Mesh base = m;
  m.clear();
  auto rotorDetail = [&]() {
    for (int j = 0; j < 6; j++) {
      float a = j * TAU / 6;
      vec3 v{0, .056f * cosf(a), .108f + .056f * sinf(a)};
      stroke(v + vec3{.205f, 0, 0}, v + vec3{.70f, 0, 0}, .022f, graphite);
      stroke(v + vec3{.694f, 0, 0}, v + vec3{.71f, 0, 0}, .016f, ink);
    }
    for (float x : {.225f, .466f, .633f}) rod(x, x + .039f, .108f, .091f, .091f, blue);
    rod(.651f, .663f, .108f, .092f, .092f, yellow);
  };
  rotorDetail();
  turbineSpin.upload(m);
  m = std::move(base);
  rotorDetail();
  gun[WP_TURBINE].upload(m);
}
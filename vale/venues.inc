void venues(const Rect &t, bool fine) {
  MB m = mb();
  auto pad = [&](float x, float z, float w, float d, unsigned color, float lift = .024f, Mat mat = M_PLAIN) {
    m.st = S(color, mat, .84f);
    m.quad({x - w, 40 + lift, z + d}, {x + w, 40 + lift, z + d}, {x + w, 40 + lift, z - d}, {x - w, 40 + lift, z - d});
  };
  if (t.has(-2110, -510)) {
    // Two regulation doubles courts. Open the mesh between the gate posts.
    pad(-2110, -510, 24, 20, 0x21584c, .022f);
    for (float x : {-2121.f, -2099.f}) {
      pad(x, -510, 5.49f, 11.89f, 0x284c6f, .03f);
      for (float s : {-1.f, 1.f}) {
        for (float w : {4.115f, 5.49f}) pad(x + w * s, -510, .035f, 11.92f, 0xfaf8eb, .04f);
        pad(x, -510 + 11.89f * s, 5.49f, .048f, 0xfffcf3, .04f);
        pad(x, -510 + 6.40f * s, 4.115f, .034f, 0xfffcf3, .04f);
        pad(x, -510 + 11.75f * s, .036f, .14f, 0xfffcf3, .04f);
        m.st = S(0x15382e, M_METAL);
        vec3 p{x + 6.4f * s, 40, -510};
        m.cyl(p, p + vec3{0, 1.12f, 0}, .072f, .072f, 10);
      }
      pad(x, -510, .033f, 6.4f, 0xffffff, .041f);
      for (int j = -8; j < 8; ++j) {
        auto tape = [&](int i) { return vec3{x + i * .8f, 40.95f + .0025f * i * i, -510}; };
        vec3 a = tape(j), b = tape(j + 1), c{a.x, 40.08f, -510}, d{b.x, 40.08f, -510};
        m.st = S(0x111823, M_FENCE);
        m.quadUV(c, d, b, a, {0, 0, 1, 1.25f});
        m.quadUV(d, c, a, b, {1, 0, 0, 1.25f});
        m.st = S(0xfaf5e0, M_CLOTH);
        strut(m, a, b, .044f, .058f);
      }
      if (fine) solidBox({x - 6.46f, 40, -510.06f}, {x + 6.46f, 41, -509.94f}, SF_METAL, true);
    }
    for (float s : {-1.f, 1.f}) {
      float z = -510 + 19.7f * s;
      if (fine) fence({-2133.7f, 40, z}, {-2086.3f, 40, z}, 3.85f);
      m.st = S(0x124239, M_CLOTH);
      m.box({-2110, 41.25f, z}, {23.65f, 1.11f, .039f});
      for (float x : {-2133.7f, -2086.3f, -2110.f}) {
        if (fine) fence({x, 40, z}, {x, 40, -510 + s * 2.35f}, 3.2f);
        m.st = S(0x223337, M_METAL);
        m.cyl({x, 40, z}, {x, 48.3f, z}, .105f, .068f, 8);
        m.box({x, 48, z}, {1, .27f, .26f});
        m.st = S(0xffeac0, M_GLOW, .5f, .82f);
        for (int i = -1; i <= 1; i++) m.box({x + i * .65f, 47.79f, z - .15f * s}, {.28f, .08f, .18f});
        if (fine) emit.push_back({6, {x, 47.7f, z}});
      }
      if (fine) prop(PR_BENCH, {-2112, 40, -510 + 7 * s}, PI);
    }
    pad(-2143, -510, 9, 2, 0xbaaa92, .02f, M_SIDEWALK);
    pad(-2070, -510, 16, 2, 0xbaaa92, .02f, M_SIDEWALK);
    for (float z : {-536.f, -484.f})
      for (int j = 0; j < 7; j++) grove(-2131 + 7 * j, 40, z, 9, 0x737d38, j + 8, fine);
    if (fine)
      for (float x : {-2083.f, -2137.f})
        for (int j = 0; j < 3; j++) {
          float a = x + (x < -2100 ? -j : j) * .88f;
          m.st = S(0x33515e, M_METAL);
          for (float z : {-516.f, -504.f}) {
            m.box({a, 40.42f + .36f * j, z}, {.41f, .085f, 4.2f});
            for (int k = -3; k <= 3; k += 2) m.box({a, 40.21f + .18f * j, z + k}, {.065f, .21f + .18f * j, .08f});
            solidBox({a - .41f, 40, z - 4.2f}, {a + .41f, 40.5f + .36f * j, z + 4.2f}, SF_METAL);
          }
        }
  }
  if (t.has(-2110, -562)) {
    shed(-2132, -2088, -570, -554, 40, 4.5f, 0xe5d5ba, 0x36554a, fine);
    m.st = S(0x253c42, M_METAL);
    for (int i = -5; i <= 5; i++) m.box({-2110.f + i * 3.82f, 42, -553.9f}, {1.68f, 1.3f, .14f});
    m.st = S(0x547062, M_WOOD);
    m.box({-2110, 43.6f, -552}, {22, .18f, 2.4f});
    for (int i = -4; i <= 4; i++) m.box({-2110.f + i * 5.2f, 41.78f, -550}, {.11f, 1.78f, .11f});
    say(43, {-2116, 43.5f, -549.51f}, {12, 0, 0}, 2.1f);
  }
  if (t.has(-2480, -514)) {
    pad(-2480, -514, 22, 25, 0x65443e, .02f);
    for (int i = -3; i <= 3; i++) {
      pad(-2480 + 4.f * i, -516, .055f, 13, 0xe8c071, .04f);
      for (int j = 0; j < 4; j++) pad(-2480 + 4.f * i + 2, -523 + 5.f * j, .32f, .06f, 0xf4ba64, .04f);
    }
    m.st = S(0x242e42, M_CORRUGATE);
    m.box({-2480, 43.6f, -537}, {21, 3.6f, .68f});
    for (float s : {-1.f, 1.f}) m.box({-2480 + 20 * s, 43, -516}, {.56f, 3, 21});
    if (fine) {
      solidBox({-2501, 40, -538}, {-2459, 47, -536}, SF_METAL);
      for (float x : {-2500.f, -2460.f}) solidBox({x - .56f, 40, -537}, {x + .56f, 46, -495}, SF_METAL);
    }
    m.st = S(0xf5c850, M_GLOW, .6f, .43f);
    for (float y : {41.f, 46.f}) m.box({-2480, y, -536.27f}, {20, .054f, .065f});
    for (float s : {-1.f, 1.f})
      for (int j = 0; j < 6; j++) {
        float x = -2480 + s * 19.35f, z = -499.f - j * 6.66f;
        m.st = S(0x374766, M_METAL);
        m.box({x, 43, z}, {.17f, 3.3f, .21f});
        m.st = S(0xf8ad35, M_GLOW, .5f, .38f);
        for (int k = 0; k < 4; k++) strut(m, {x - s * .18f, 41.25f, z - 1.6f + k * .85f}, {x - s * .18f, 44.65f, z - .2f + k * .85f}, .12f, .29f);
        m.st = S(0xffe6c1, M_GLOW, .45f, 1.3f);
        m.box({x, 46.18f, z}, {.4f, .12f, 2.1f});
      }
    for (int j = -5; j <= 5; j++) {
      m.st = S(0x354767, M_METAL);
      m.box({-2480 + j * 3.44f, 43.6f, -536.27f}, {.16f, 2.52f, .09f});
    }
    for (float z : {-508.f, -514.f, -520.f, -526.f, -532.f}) {
      m.st = S(0x1e2025, M_METAL);
      m.box({-2480, 40.086f, z}, {14, .058f, .21f});
      m.st = S(0xb7b5a2, M_METAL);
      m.box({-2480, 40.15f, z}, {14, .017f, .047f});
    }
    say(44, {-2486, 46.25f, -536.14f}, {12, 0, 0}, 2.8f);
    for (int j = -2; j <= 2; j++) {
      float x = -2480 + j * 7.f;
      m.st = S(0x243241, M_METAL);
      m.box({x, 40.58f, -496}, {3, .58f, .52f});
      m.st = S(0xeda33c, M_METAL);
      m.box({x, 41.16f, -496}, {3.1f, .07f, .63f});
      if (fine) solidBox({x - 3, 40, -496.5f}, {x + 3, 41.2f, -495.5f}, SF_METAL);
    }
  }
  // Mill Street clubhouse. The covered terrace faces the tees.
  if (t.has(-2780, -516)) {
    shed(-2810, -2750, -526, -506, 40, 6.3f, 0xe2d1af, 0x32534b, fine);
    for (float side : {-1.f, 1.f}) {
      float z = -516 + side * 10;
      for (int j = -7; j <= 7; ++j) {
        float x = -2780 + j * 3.86f;
        m.st = S(0x2a484a, M_METAL, .29f);
        m.box({x, 42.57f, z + .14f * side}, {1.6f, 1.58f, .15f});
        m.st = S(0xece0bd, M_WOOD);
        m.box({x, 42.57f, z + .32f * side}, {.065f, 1.58f, .046f});
        m.box({x, 43.25f, z + .32f * side}, {1.6f, .054f, .046f});
        m.box({x, 40.93f, z + .25f * side}, {1.72f, .09f, .16f});
      }
      m.st = S(0x234839, M_METAL);
      m.box({-2780, 44.88f, z + side * 2.35f}, {30.8f, .17f, 2.52f});
      m.st = S(0xefe0bb, M_WOOD);
      for (int j = -6; j <= 6; ++j)
        if (j) {
          float x = -2780 + 4.77f * j;
          vec3 p{x, 42.34f, z + side * 4.04f};
          m.cyl(p - vec3{0, 2.34f, 0}, p + vec3{0, 2.34f, 0}, .2f, .16f, 8);
          m.box(p - vec3{0, 2, 0}, {.31f, .34f, .31f});
          if (fine) {
            solidBox(p - vec3{.2f, 2.34f, .2f}, p + vec3{.2f, 2.34f, .2f}, SF_WOOD, true);
            if (side > 0) prop(PR_BENCH, p + vec3{0, -2.34f, 2}, PI / 2);
          }
        }
      pad(-2780, z + side * 3.42f, 31, 3.41f, 0xbbac8e, .024f, M_PAVER);
    }
    say(42, {-2788, 43.6f, -501}, {16, 0, 0}, 3.12f);
    m.st = S(0xfaf0cd, M_WOOD);
    m.box({-2780, 51, -516}, {2.4f, 2.15f, 2.4f});
    m.st = S(0x245349, M_METAL);
    m.cyl({-2780, 53, -516}, {-2780, 56, -516}, 3.9f, .15f, 8);
    m.cyl({-2780, 56, -516}, {-2780, 59, -516}, .075f, .058f, 7);
    m.st = S(0xbe3924, M_CLOTH);
    m.box({-2778.6f, 58.4f, -516}, {1.4f, .55f, .054f});
    pad(-2780, -472, 3.2f, 27, 0xa69677, .025f, M_PAVER);
    pad(-2832, -516, 22, 4, 0x8c8175, .027f, M_ASPHALT);
    pad(-2641, -515, 37, 3.8f, 0x746e64, .024f, M_ASPHALT);
    for (int j = 0; j < 9; j++)
      for (float s : {-1.f, 1.f}) {
        float x = -2780 + 6.6f * s;
        float z = -492.f + j * 5.25f;
        if (fine && j % 3 == 0)
          prop(PR_LAMP, {x, 40, z}, 0);
        else
          grove(x, 40, z, 5.9f, 0x798243, 120 + j, fine);
      }
  }
  carPark(t, {-2846, -2817, -561, -520}, 40, .44f, 735, fine, {-549, -528});
  carPark(t, {-2745, -2678, -547, -484}, 40, .49f, 835, fine, {-538, -517, -495});
  for (auto &h : Vale::course) {
    vec3 a = Vale::at(h.flag.x, h.flag.y), b = Vale::at(h.tee.x, h.tee.y);
    if (t.has(a.x, a.z)) {
      for (int j = 0; j < 8; ++j) {
        m.st = S(j % 2 ? 0xf9f4dc : 0xb33429, M_PLAIN);
        m.cyl(a + vec3{0, j * .36f, 0}, a + vec3{0, (j + 1) * .36f, 0}, .034f, .034f, 8);
      }
      m.st = S(0xdd3c1b, M_CLOTH);
      for (int j = 0; j < 6; ++j) {
        vec3 p = a + vec3{j * .17f, 2.85f, .1f * sinf(j * 1.3f)}, q = a + vec3{(j + 1) * .17f, 2.85f, .1f * sinf((j + 1) * 1.3f)}, u{0, .56f, 0};
        m.quad(p, q, q - u, p - u);
        m.quad(q, p, p - u, q - u);
      }
      m.st = S(0xfffcd9);
      m.cyl(a, a + vec3{0, .022f, 0}, .22f, .22f, 16);
      m.st = S(0x161b1f);
      m.cyl(a + vec3{0, .023f, 0}, a + vec3{0, .024f, 0}, .15f, .15f, 16);
    }
    if (t.has(b.x, b.z)) {
      vec3 p = Vale::at(b.x, b.z + 4.2f);
      m.st = S(0x935e38, M_WOOD);
      for (float u : {-.5f, .5f}) m.box(p + vec3{0, .57f, u}, {.074f, .72f, .075f});
      m.st = S(0xf1df9d, M_METAL);
      m.box(p + vec3{0, 1.16f, 0}, {.06f, .49f, .84f});
      m.st = S(0x1e4335, M_METAL);
      m.box(p + vec3{0, 1.16f, 0}, {.07f, .436f, .79f});
      m.st = S(0xf9df92, M_PLAIN);
      int hole = int(&h - Vale::course) + 1;
      for (int i = 0; i < hole; i++) m.box(p + vec3{0, 1.16f, .31f * (i - (hole - 1) * .5f)}, {.08f, .27f, .071f});
    }
    if (t.has(b.x, b.z))
      for (float s : {-2.f, 2.f}) {
        m.st = S(0xffeee0, M_PLAIN);
        m.ball(Vale::at(b.x, b.z + s, .105f), {.13f, .13f, .13f}, 8, 5);
      }
  }
  // Taxiway, apron, runway 09/27, edge lamps and open steel hangars.
  if (t.has(-2920, -760)) {
    pad(-2920, -760, 248, 14, 0x414044, .026f, M_ASPHALT);
    pad(-2920, -702, 216, 6, 0x605d58, .022f, M_ASPHALT);
    for (int i = -11; i <= 11; i++) pad(-2920 + i * 19.f, -760, 5, .25f, 0xf1eddd, .048f);
    for (float s : {-1.f, 1.f}) {
      pad(-2920 + s * 210, -726, 6, 25, 0x605d58, .023f, M_ASPHALT);
      for (int i = 1; i <= 5; i++)
        for (int k : {-1, 1}) pad(-2920 + s * 235, -760 + k * 2.2f * i, 7, .64f, 0xece7da, .049f);
      pad(-2920, -760 + 13 * s, 246, .135f, 0xffffff, .05f);
      for (int i = -15; i <= 15; i++) {
        vec3 p{-2920 + i * 16.f, 40.23f, -760 + s * 15};
        m.st = S(0x666360, M_METAL);
        m.box(p, {.09f, .23f, .09f});
        m.st = S(0xfff8c5, M_GLOW, .2f, 3);
        m.ball(p + vec3{0, .22f, 0}, {.17f, .11f, .17f}, 6, 4);
      }
    }
    pad(-2800, -661, 126, 37, 0x777470, .021f, M_SIDEWALK);
    pad(-2920, -702, 210, .08f, 0xf5c132, .035f);
    for (int i = -10; i < 10; i++) pad(-2800 + i * 12.f, -649, .06f, 16, 0xffcf57, .035f);
    for (float x : {-2860.f, -2782.f, -2700.f}) pad(x, -616, 5, 12, 0x696968, .024f, M_ASPHALT);
  }
  for (float x : {-2990.f, -3052.f, -3114.f})
    if (t.has(x, -650)) {
      pad(x, -650, 27, 42, 0x686967, .03f, M_ASPHALT);
      for (float s : {-1.f, 1.f}) {
        m.st = S(0xa6a7a5, M_CORRUGATE);
        m.box({x + s * 24, 46, -650}, {.38f, 6, 18});
        if (fine) solidBox({x + 24 * s - .38f, 40, -668}, {x + 24 * s + .38f, 52, -632}, SF_METAL);
        m.st = S(0x515e72, M_METAL);
        strut(m, {x, 56, -650}, {x + s * 25, 52, -650}, 36.8f, .48f);
      }
      m.st = S(0x315572, M_CORRUGATE);
      m.box({x, 46, -632}, {24, 6, .45f});
      if (fine) solidBox({x - 24, 40, -632.5f}, {x + 24, 52, -631.5f}, SF_METAL);
      for (int i = 0; i < 5; i++) {
        float z = -668 + i * 9.f;
        m.st = S(0xa44b34, M_METAL);
        m.box({x, 51.8f, z}, {24, .17f, .21f});
        for (float d : {-1.f, 1.f}) {
          strut(m, {x, 55.8f, z}, {x + 24 * d, 51.7f, z}, .31f, .3f);
          m.box({x + 23.5f * d, 46, z}, {.21f, 6, .21f});
        }
      }
    }
  if (t.has(-2890, -642)) {
    shed(-2902, -2878, -650, -634, 40, 6, 0xe0d5bb, 0x404550, fine, true);
    for (int i = 0; i < 3; i++) {
      float y = 46.f + i * 4;
      m.st = S(i == 2 ? 0x284250 : 0xc2bbaa, i == 2 ? M_METAL : M_STONE);
      m.cyl({-2890, y, -642}, {-2890, y + 4, -642}, i == 2 ? 6 : 3, i == 2 ? 7 : 3, 10);
      m.st = S(0xd3582a, M_METAL);
      m.cyl({-2890, y + 3.6f, -642}, {-2890, y + 4, -642}, 7, 7, 10);
    }
    m.cyl({-2890, 58, -642}, {-2890, 64, -642}, .12f, .05f, 8);
    m.st = S(0xff1a10, M_GLOW, .3f, 2);
    m.ball({-2890, 64, -642}, {.26f, .26f, .26f}, 8, 6);
    if (fine) solid(SOL_CYL, {-2890, 0, -642}, {4, 0, 4}, 0, 46, 58, 58, SF_METAL);
  }
}
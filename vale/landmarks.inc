// The Ida reservoir, the long trail and its roadside lodges.
void landmarks(const Rect &t, bool fine) {
  MB m = mb();
  auto box = [&](vec3 p, vec3 half, unsigned c, Mat mat = M_WOOD, bool collides = false) {
    m.st = S(c, mat, .84f);
    m.box(p, half);
    if (fine && collides) solidBox(p - half, p + half, mat == M_WOOD ? SF_WOOD : SF_METAL, true);
  };
  if (t.z1 > 130) {
    for (auto &trail : Vale::plan().trails) {
      for (size_t j = 1; j < trail.size(); ++j) {
        vec2 a = trail[j - 1], b = trail[j];
        if (!t.meets(std::min(a.x, b.x) - 4, std::max(a.x, b.x) + 4, std::min(a.y, b.y) - 4, std::max(a.y, b.y) + 4)) continue;
        int n = int(ceilf(len(b - a) * .52f));
        vec2 r = norm(vec2{a.y - b.y, b.x - a.x});
        auto crossSection = [&](int i, float side) {
          float u = float(i) / n;
          vec2 p = a + (b - a) * u + r * (side + 2 * sinf(PI * u) * sinf(a.x + u * 5));
          return Vale::at(p.x, p.y, .043f);
        };
        for (int i = 0; i < n; ++i) {
          vec3 q = crossSection(i, 0);
          if (!t.has(q.x, q.z) || Vale::plan().verge(q, 3) < 1.4f) continue;
          for (float s : {-1.f, 1.f}) {
            m.st = S(0x9c7d54, M_ROOF, .94f);
            float l = std::min(s * 1.72f, 0.f), h = std::max(s * 1.72f, 0.f);
            m.quad(crossSection(i, h), crossSection(i + 1, h), crossSection(i + 1, l), crossSection(i, l));
            if (fine && i % 13 == 2) {
              vec3 u = crossSection(i, s * 1.97f);
              box(u + vec3{0, .42f, 0}, {.083f, .54f, .083f}, 0x795335);
              box(u + vec3{0, .82f, 0}, {.092f, .052f, .092f}, 0xffbd3d);
            }
          }
        }
      }
    }
    // Shingled cottages with a fireplace, wrap of boards and sheltered porch.
    int id = 0;
    for (auto &c : Vale::camps) {
      ++id;
      if (c.y == 117 || !t.has(c.x, c.z)) continue;
      float x = c.x, z = c.z, y = c.y;
      unsigned boards = id % 3 == 0 ? 0x8e5238 : id % 3 == 2 ? 0x4c665c : 0x75513c;
      shed(x - 6, x + 6, z - 4, z + 4, y, 3.8f, boards, 0x353838, fine);
      vec3 o{x, y, z};
      box(o + vec3{0, .11f, 5.25f}, {6, .11f, 1.25f}, 0x937557, M_WOOD, true);
      box(o + vec3{4, 4, -1}, {.53f, 4, .65f}, 0x726556, M_BRICK);
      box(o + vec3{4, 7.88f, -1}, {.68f, .18f, .76f}, 0xb59c80, M_BRICK);
      box(o + vec3{0, 3.48f, 5.34f}, {6.36f, .15f, 1.73f}, 0x384849);
      for (float u : {-5.8f, -1.7f, 1.7f, 5.8f}) box(o + vec3{u, 1.72f, 6.17f}, {.104f, 1.72f, .104f}, 0xd8c79b, M_WOOD, true);
      box(o + vec3{0, 1.44f, 4.06f}, {.71f, 1.25f, .07f}, 0x472d24);
      for (float s : {-1.f, 1.f}) {
        box(o + vec3{s * 3.55f, 1.86f, 4.1f}, {1.4f, .98f, .078f}, 0xe4cf9f);
        for (int i : {-1, 1})
          for (int j : {-1, 1}) box(o + vec3{s * 3.55f + .635f * i, 1.86f + .43f * j, 4.2f}, {.59f, .39f, .04f}, 0x374947, M_METAL);
        box(o + vec3{s * 3.76f, 1.1f, 6.17f}, {2, .075f, .093f}, 0xd8c79b, M_WOOD, true);
        if (fine)
          for (int j = 0; j < 10; j++) box(o + vec3{s * (2.03f + .38f * j), .65f, 6.17f}, {.036f, .46f, .036f}, 0xac8860);
      }
      if (id == 1) say(47, o + vec3{-4, 3.24f, 7.18f}, {8, 0, 0}, 1.42f);
      if (fine) {
        prop(PR_LAMP, o + vec3{-7, 0, 7}, 0);
        prop(PR_BENCH, o + vec3{4, 0, 9}, PI / 2);
        for (int j = 0; j < 15; j++) box(o + vec3{0, .25f + .23f * j, -4.04f}, {6, .022f, .05f}, 0x402c20);
      }
    }
  }
  if (t.has(-2546, 400)) {
    // Pilings extend below the reservoir bed. A T head carries the little slips.
    for (float s : {-1.f, 1.f}) {
      box({-2546, 36.39f, 400 + 1.55f * s}, {25, .13f, .12f}, 0x4e3b2e);
      for (int k = 0; k < 11; k++) {
        vec3 p{-2521.f - 5 * k, 0, 400 + 1.65f * s};
        m.st = S(0x573f2e, M_WOOD);
        m.cyl(p + vec3{0, 31, 0}, p + vec3{0, 37.54f, 0}, .17f, .17f, 9);
        m.st = S(0xf1dfb8);
        m.cyl(p + vec3{0, 37.51f, 0}, p + vec3{0, 37.63f, 0}, .19f, .19f, 9);
        if (fine) solidBox(p + vec3{-.17f, 36, -.17f}, p + vec3{.17f, 37.6f, .17f}, SF_WOOD, true);
      }
      box({-2569, 36.52f, 400 + s * 7}, {2.1f, .14f, 5.2f}, 0x987052, M_WOOD, true);
      for (float x : {-2570.7f, -2567.3f}) box({x, 34.8f, 400 + s * 11.88f}, {.14f, 2.4f, .14f}, 0x644933);
      // Red and ochre rowboats drawn up alongside the pier.
      for (int k = 0; k < 3; k++) {
        vec3 o{-2559.f + 7 * k, 35.81f, 400 + s * 3.2f};
        for (int j = 0; j < 12; j++) {
          float a = j * TAU / 12, b = a + TAU / 12;
          vec3 p = o + vec3{cosf(a) * 2.42f, .17f + .2f * fabsf(cosf(a)), sinf(a) * .74f};
          vec3 q = o + vec3{cosf(b) * 2.42f, .17f + .2f * fabsf(cosf(b)), sinf(b) * .74f};
          m.st = S(k == 1 ? 0xfdb333 : 0xb53f2a, M_WOOD);
          vec3 u{0, .53f, 0};
          m.quad(p, q, q - u, p - u);
          m.quad(q, p, p - u, q - u);
          m.st = S(0xffe6ba, M_WOOD);
          strut(m, p, q, .09f, .082f);
        }
        box(o, {2, .073f, .5f}, 0x6e5137);
        for (float x : {-.7f, .7f}) box(o + vec3{x, .16f, 0}, {.15f, .05f, .64f}, 0xc79862);
      }
    }
    for (int k = 0; k < 100; k++) box({-2521.25f - .5f * k, 36.57f, 400}, {.246f, .097f, 1.8f}, k % 3 ? 0xad815c : 0x936444);
    if (fine) solidBox({-2571, 36.24f, 398.2f}, {-2521, 36.665f, 401.8f}, SF_WOOD);
  }
  if (t.has(-2880, 840)) {
    box({-2880, 117.01f, 840}, {12, .052f, 7.5f}, 0xab916f, M_STONE);
    for (float s : {-1.f, 1.f}) {
      for (float x : {-2890.f, -2882.f}) {
        box({x, 118.73f, 840 + 3 * s}, {.18f, 1.73f, .18f}, 0x624837, M_WOOD, true);
        m.st = S(0xd2ab70, M_WOOD);
        strut(m, {x, 119.1f, 840 + 3 * s}, {x, 120.4f, 840 + 1.64f * s}, .2f, .17f);
      }
      m.st = S(0x36554f, M_CORRUGATE);
      strut(m, {-2886, 122, 840}, {-2886, 120.42f, 840 + s * 4}, 10, .24f);
      if (fine) prop(PR_BENCH, {-2887, 117.07f, 840 + s * 2}, 0);
      box({-2875, 117.64f, 840 + 7.26f * s}, {7, .086f, .08f}, 0xa5784e, M_WOOD, true);
      for (int i = 0; i < 6; i++) box({-2868.f - i * 2.8f, 117.37f, 840 + 7.26f * s}, {.1f, .56f, .1f}, 0x614731);
    }
    for (int j = -3; j <= 3; j++) box({-2868, 117.57f, 840 + j * 2.33f}, {.12f, .58f, .12f}, 0x59402a);
    for (float y : {117.49f, 118.1f}) box({-2868, y, 840}, {.115f, .08f, 7.42f}, 0xa47b4d, M_WOOD, true);
    m.st = S(0x264457, M_METAL);
    m.cyl({-2869, 117, 840}, {-2869, 118.6f, 840}, .12f, .082f, 10);
    box({-2869, 118.54f, 840}, {.24f, .18f, .28f}, 0x909a9b, M_METAL);
    for (float s : {-1.f, 1.f}) {
      vec3 p{-2869.28f, 118.6f, 840 + s * .137f};
      m.st = S(0x303337, M_METAL);
      m.cyl(p, p + vec3{.74f, 0, 0}, .087f, .13f, 12);
      m.st = S(0x68b4d0, M_METAL, .12f);
      m.cyl(p + vec3{.74f, 0, 0}, p + vec3{.76f, 0, 0}, .108f, .108f, 12);
    }
  }
}
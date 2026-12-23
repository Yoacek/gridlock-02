void athlete(MB &m, vec3 p, float angle, float move, float action, bool cpu = false, bool golfer = false) {
  Look l = player.look;
  if (cpu) {
    l.hero = false;
    l.topT = 6;
    l.hatT = 2;
    l.hat = rgb(0xfff0ce);
    l.top = rgb(0xa32a20);
    l.pants = rgb(0xfaf0db);
    l.shoe = rgb(0xf7f6df);
    l.bag = 0;
    l.stripes = true;
  }
  const vec3 f = yawDir(angle), r = cross(f, up(1));
  float cycle = sinf(time * 15) * move;
  PoseKey key = {};
  key.v[KP_Y] = .84f + .036f * fabsf(cycle);
  key.v[KP_TILT] = golfer ? .37f : .22f;
  key.v[KP_LZ] = key.v[KP_RZ] = .22f;
  key.v[KP_LX] = .1f + .18f * cycle;
  key.v[KP_RX] = -.1f - .18f * cycle;
  key.v[KP_LY] = .14f * std::max(0.f, cycle);
  key.v[KP_RY] = .14f * std::max(0.f, -cycle);
  float arc = golfer ? (action > 0 ? lerp(-1.28f, 1.63f, smooth(.52f, .18f, action)) : -1.28f * power)
                     : (action > 0 ? lerp(-1.42f, 1.15f, smooth(.34f, .09f, action)) : 0);
  float handSide = golfer || cpu ? 1 : float(side);
  key.v[KP_STW] = handSide * arc * .48f;
  BodyIn pose = poseBody(p, angle, key, l, 1);
  pose.haR = p + up(golfer ? .84f + .24f * fabsf(arc) : 1.02f + .19f * arc) + f * .48f - r * (sinf(arc) * .39f - .14f) * handSide;
  pose.haL = golfer ? pose.haR - r * .09f : p + up(1.05f) + f * .40f - r * .42f;
  Skel sk = solveBody(pose);
  drawPerson(m, sk, l, 0);
  vec3 hand = sk.j[J_HAR];
  if (golfer) {
    vec3 end = hand + f * .42f - r * (sinf(arc) * .93f) - up(.82f * cosf(arc));
    m.st = S(0xdce5eb, M_METAL, .24f);
    m.cyl(hand, end, .016f, .013f, 7);
    m.st = S(0x151b27, M_METAL);
    m.ball(end, {.098f, .056f, .092f}, 9, 6);
    return;
  }
  vec3 d = norm(r * (handSide * .8f * cosf(arc)) + f * (.36f + sinf(arc)) + up(.21f + .37f * arc));
  vec3 n = norm(cross(d, f)), a = hand + d * .27f, o = hand + d * .57f;
  m.st = S(0x292831, M_PLAIN);
  m.cyl(hand - d * .07f, a, .029f, .024f, 8);
  m.st = S(0xffba24, M_METAL);
  std::vector<vec3> rim;
  for (int i = 0; i <= 24; i++) rim.push_back(o + d * (.22f * cosf(i * TAU / 24)) + n * (.158f * sinf(i * TAU / 24)));
  m.tube(rim, .018f, 6);
  for (float s : {-1.f, 1.f}) m.cyl(a, o - d * .19f + n * (s * .08f), .016f, .012f, 6);
  m.st = S(0xe4ecdb, M_PLAIN);
  for (int i = -4; i <= 4; i++) {
    float b = i / 5.f, c = sqrtf(1 - b * b);
    vec3 u = o + n * (.158f * b), v = o + d * (.22f * b);
    m.cyl(u - d * (.22f * c), u + d * (.22f * c), .003f, .003f, 3, false);
    m.cyl(v - n * (.158f * c), v + n * (.158f * c), .003f, .003f, 3, false);
  }
}
void render(MB &m, const View &v) {
  if (event == Tennis) {
    athlete(m, court(tx, 12.05f, .04f), -PI / 2, sat(fabsf(tx - lastRunner) * 5), swing);
    athlete(m, court(rivalX, -12.05f, .04f), PI / 2, sat(fabsf(rivalX - lastCpu) * 5), aiSwing, true);
    lastRunner = tx;
    lastCpu = rivalX;
    if (incoming > 0) {
      vec3 p{to.x, 40.061f, -498.4f};
      m.st = S(0xffd64b, M_GLOW, .5f, .5f);
      for (int i = 0; i < 20; i++) {
        auto r = [&](int j) { return vec3{cosf(j * TAU / 20), 0, sinf(j * TAU / 20)}; };
        m.quad(p + r(i) * .45f, p + r(i) * .34f, p + r(i + 1) * .34f, p + r(i + 1) * .45f);
      }
    }
  }
  if (event == Golf) {
    if (speed < .65f) {
      vec3 f = yawDir(yaw), r = cross(f, up(1));
      vec3 p = (speed ? from : ball) - r * .89f;
      p.y = terrainY(p.x, p.z);
      athlete(m, p, yaw + PI / 2, 0, swing, false, true);
      if (!speed) {
        for (int i = 1; i <= 16; i++) {
          vec3 q = ball + f * (i * std::min(carry(), dist()) / 16.f);
          q.y = terrainY(q.x, q.z) + .16f;
          m.st = S(0xffe6a8, M_GLOW, .4f, .42f);
          float a = .035f + .002f * len(q - v.eye);
          m.ball(q, {a, a, a}, 6, 4);
        }
      }
    }
  }
  if (event == Tennis || event == Golf) {
    float a = clampf(.0049f * len(ball - v.eye), .076f, .14f);
    m.st = S(event == Tennis ? 0xeeff25 : 0xffffff, M_GLOW, .3f, .68f);
    m.ball(ball, {a, a, a}, 12, 8);
    vec3 p = Vale::at(ball.x, ball.z, .059f);
    m.st = S(0x2d3723);
    m.ball(p, {.125f, .011f, .125f}, 10, 4);
  }
  if (event == Range || len(v.eye - vec3{-2480, 40, -510}) < 100) {
    for (int i = 0; i < 5; i++) {
      vec3 p = disc(i);
      m.st = S(0x202530, M_METAL);
      m.cyl({p.x, 40, p.z}, p, .053f, .053f, 8);
      for (int k = 0; k < 4; k++) {
        m.st = S(event == Range && wait > 0 && i == rival ? 0x73dd90 : k % 2 ? 0xc22c30 : 0xffe4a8, M_PLAIN);
        vec3 a = p + vec3{0, 0, k * .041f};
        float w = 1.04f - k * .26f;
        m.cyl(a, a + vec3{0, 0, .046f}, w, w, 24);
      }
    }
  }
  pilotDraw(m);
}
float lastRunner = 0, lastCpu = 0;
void camera(View &v) {
  if (event == Tennis) {
    v.eye = court(.48f * tx, 22.4f, 7.88f);
    v.at = court(.25f * tx, 4.2f, .25f);
    v.fov = .89f;
  } else if (event == Golf) {
    vec3 f = yawDir(yaw);
    float above = std::max(0.f, ball.y - terrainY(ball.x, ball.z));
    v.eye = ball - f * (speed ? 8 : 5.8f) + up((speed ? 3.9f : 2.55f) + above * .12f);
    v.eye.y = std::max(v.eye.y, terrainY(v.eye.x, v.eye.z) + 1.4f);
    v.at = ball + f * (speed ? 3.6f : 9) + up(speed ? -.65f : .33f);
    v.fov = .86f;
  } else if (event == Range) {
    v.eye = {-2480, 42, -494};
    v.at = v.eye + vec3{0, 0, -1};
    v.fov = 1.06f;
  } else if (event == Scope) {
    v.eye = optic;
    v.at = optic + yawDir(yaw) * cosf(pitch) + up(sinf(pitch));
    v.fov = .76f / zoom;
  } else if (event == Flight)
    pilotView(v);
}
void overlay() {
  float x = ink.W * .5f, y = ink.H * .5f;
  auto paper = Ink::C(0xfff4e3), gold = Ink::C(0xffc749), bg = Ink::C(0x101523, .93f), mint = Ink::C(0x82e0bc);
  auto label = [&](int size, float a, float b, std::string s, vec4 c) { ink.text(FN_DIN, size, a, b, c, s, 0); };
  if (event == Flight) {
    pilotHud();
    return;
  }
  std::string title, stat, keys;
  if (event == Tennis) {
    title = "CIDER VALE    /    SINGLES";
    auto score = [&](int n, int b) -> std::string {
      return n >= 3 && n > b && b >= 3 ? "AD" : n == 0 ? "0" : n == 1 ? "15" : n == 2 ? "30" : "40";
    };
    stat = points == rival && points >= 3 ? "DEUCE" : "DEX   " + score(points, rival) + "     /     " + score(rival, points) + "   RAE";
    keys = "A D  Move and aim      SPACE  Serve / return      W  Centre shot      X  Leave";
    if (finished) stat = std::string(points > rival ? "DEX WINS  " : "RAE WINS  ") + std::to_string(points) + "  /  " + std::to_string(rival);
    if (!finished && wait <= 0) {
      float w = 202, b = ink.H - 90;
      ink.box(x - w / 2 - 9, b - 11, w + 18, 43, 9, bg);
      ink.box(x - w / 2, b, w, 5, 2, Ink::C(0x495362));
      ink.box(x + 63, b, 38, 5, 2, mint);
      ink.disc(x - w / 2 + w * sat(speed / 1.15f), b + 2, 6, gold);
      label(14, x, b + 20, !incoming ? "SPACE   /   SERVE" : incoming > 0 ? "RETURN IN GREEN" : "RALLY   " + std::to_string(rally), paper);
    }
  } else if (event == Golf) {
    title = "IDA LINKS   /   " + std::to_string(hole + 1) + " OF 3    PAR " + std::to_string(hole ? 4 : 3);
    stat = std::to_string(int(dist() + .5f)) + " M     /     STROKES  " + std::to_string(points);
    keys = "A D  Aim     SHIFT  Fine     W S  Club     Hold SPACE for power and release     X  Leave";
    const char *names[] = {"DRIVER", "5 IRON", "WEDGE", "PUTTER"};
    if (finished) {
      ink.box(x - 210, y - 98, 420, 188, 12, bg);
      label(22, x, y - 65, "IDA LINKS    /    SCORECARD", gold);
      for (int i = 0; i < 3; i++) {
        float a = x - 125 + i * 125;
        label(16, a, y - 26, "HOLE   " + std::to_string(i + 1), paper);
        label(28, a, y + 7, std::to_string(card[i]), mint);
      }
      label(19, x, y + 58, "TOTAL    " + std::to_string(points) + "      /      PAR    11", gold);
    }
    float b = ink.H - 102;
    float mapX = ink.W - 152, mapY = 106;
    auto h = fairway();
    vec2 centre = (h.flag + h.tee) * .5f;
    auto map = [&](vec2 p) { return (p - centre) * .55f + vec2{mapX, mapY}; };
    ink.box(mapX - 126, 26, 252, 159, 9, bg);
    for (int pass = 0; pass < 2; pass++) {
      auto c = Ink::C(pass ? 0x688d42 : 0x385130);
      float w = pass ? 21 : 40;
      ink.line(map(h.tee), map(h.bend), w, c);
      ink.line(map(h.bend), map(h.flag), w, c);
      for (vec2 q : {h.tee, h.bend, h.flag}) {
        vec2 p = map(q);
        ink.disc(p.x, p.y, w * .5f, c);
      }
    }
    vec2 cup = map(h.flag), pos = map({ball.x, ball.z});
    ink.disc(cup.x, cup.y, 7, mint);
    ink.line(cup, {cup.x, cup.y - 19}, 2, paper);
    ink.box(cup.x, cup.y - 19, 9, 5, 0, Ink::C(0xe63c23));
    if (!speed) {
      float d = std::min(carry() * (charging ? power : 1), dist() + 10);
      if (d > 0) ink.line(pos, pos + vec2{cosf(yaw), sinf(yaw)} * (d * .55f), 1.2f, gold);
    }
    ink.disc(pos.x, pos.y, 5, paper, 1.3f, bg);
    if (!speed && !finished && par >= 0) {
      float mx = ink.W - 127;
      ink.box(mx - 63, ink.H - 103, 126, 29, 6, bg);
      label(16, mx, ink.H - 88,
            std::to_string(int(carry() * power * 10) / 10) + "." + std::to_string(int(carry() * power * 10) % 10) + " M   /   " +
                std::to_string(int(power * 100)) + "%",
            gold);
    }
    label(14, mapX, 44, "HOLE   " + std::to_string(hole + 1) + "       /       " + std::to_string(std::max(0, par)) + "   PLAYED", paper);
    x = 220;
    ink.box(x - 178, b - 34, 356, 65, 10, bg);
    label(17, x, b - 14,
          std::string(names[club]) + "    /    " +
              (sand()    ? "SAND"
               : green() ? "GREEN"
               : rough() ? "ROUGH"
                         : "FAIRWAY") +
              "    /    " + std::to_string(int(carry())) + " M",
          paper);
    ink.box(x - 154, b + 5, 308, 10, 4, Ink::C(0x354956));
    if (power > 0) ink.box(x - 154, b + 5, 308 * power, 10, 4, gold);
    ink.box(x - 155 + 308 * sat(dist() / carry()), b + 1, 3, 18, 1, mint);
  } else if (event == Range) {
    title = "BULLSEYE   /   " + std::to_string(std::max(0, 45 - int(time))) + " SEC";
    stat = std::to_string(points) + " PTS     /     " + std::to_string(rally) + " STREAK";
    keys = "Mouse or WASD  Aim     Click or SPACE  Tag     X  Leave";
    float k = y / tanf(.53f), a = x + k * aimX, b = y - k * aimY;
    ink.ring(a, b, 13, 3, bg);
    ink.ring(a, b, 12, 1.6f, gold);
    ink.disc(a, b, 2.4f, paper);
  } else {
    title = optic.x < -2000 ? "FOX RIDGE   /   PAID" : "HUDSON OPTICAL   /   PAID";
    stat = "MAGNIFICATION   " + std::to_string(int(zoom)) + "." + std::to_string(int(zoom * 10) % 10) + "X";
    keys = "Mouse or A D Q E  Pan     W S  Zoom     X  Leave";
    for (int i = 0; i < 4; i++) ink.arc(x, y, y * 2.35f, y * 3, i * PI * .5f, (i + 1) * PI * .5f, Ink::C(0x070b12, .98f));
    ink.ring(x, y, y * .85f, 4, bg);
    ink.ring(x, y, y * .83f, 1, Ink::C(0xffdf96, .45f));
    for (int j = 0; j < 60; j++) {
      vec2 d{cosf(j * TAU / 60), sinf(j * TAU / 60)};
      ink.line(vec2{x, y} + d * (y * .83f), vec2{x, y} + d * (y * .83f - (j % 5 ? 5 : 12)), 1, paper);
    }
    ink.line({x - 20, y}, {x + 20, y}, 1.6f, bg);
    ink.line({x, y - 20}, {x, y + 20}, 1.6f, bg);
  }
  x = ink.W * .5f;
  ink.box(28, 26, 292, 76, 8, bg);
  ink.box(28, 26, 5, 76, 2, gold);
  label(16, 174, 47, title, gold);
  label(24, 174, 77, stat, paper);
  ink.box(x - 340, ink.H - 53, 680, 34, 8, bg);
  label(16, x, ink.H - 36, finished ? "ENTER   Play again                 X   Leave" : keys, paper);
  if (noteT > 0 || finished) {
    ink.box(x - 144, 44, 288, 44, 7, bg);
    label(22, x, 66, note, mint);
  }
}
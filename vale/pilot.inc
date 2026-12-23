struct Craft {
  vec3 p;
  float heading = 0, rotor = 0;
  int solids = -1;
  bool parked = false;
};
Craft aircraft[Kite::count];
int craft = -1;
float climb = 0, bank = 0, orbit = 0, tilt = 0;
bool grounded = true;
FieldDay() {
  for (int i = 0; i < Kite::count; i++) aircraft[i] = {Kite::field[i].p, Kite::field[i].yaw, 0};
}
// Parked aircraft use the same broad phase as cars, pedestrians and rays.
// Reserve two shapes per berth once, then detach both while it is piloted.
void park(int j, bool attach) {
  auto &a = aircraft[j];
  if (a.parked == attach) return;
  if (attach) {
    Kit k;
    auto hull = [&](float x, float hx, float hz, float lo, float hi) {
      vec3 p = a.p + yawDir(a.heading) * x;
      k.solid(SOL_BOX, p, {hx, 0, hz}, a.heading, p.y + lo, p.y + hi, p.y + hi, SF_METAL);
    };
    if (j == 0) {
      hull(-.4f, 2.77f, .76f, .28f, 2.29f);
      hull(-.1f, .77f, 5.48f, 2.29f, 2.58f);
    } else {
      hull(.31f, 2.01f, .99f, .09f, 2.42f);
      hull(-3.89f, 2.22f, .28f, 1.77f, 2.49f);
    }
    if (a.solids < 0) {
      a.solids = W.sSol.take(2);
      if (int(W.sol.size()) < W.sSol.top) W.sol.resize(W.sSol.top);
      W.mark.resize(W.sol.size(), 0);
    }
    for (int i = 0; i < 2; ++i) W.sol[a.solids + i] = k.sol[i];
  }
  for (int id : {a.solids, a.solids + 1}) {
    auto &b = W.sol[id];
    vec2 r = b.reach();
    for (int z = World::cz(b.cz - r.y - World::PAD); z <= World::cz(b.cz + r.y + World::PAD); ++z)
      for (int x = World::cx(b.cx - r.x - World::PAD); x <= World::cx(b.cx + r.x + World::PAD); ++x) {
        auto &bin = W.cell[z * World::GX + x];
        if (attach)
          bin.push_back(id);
        else
          bin.erase(std::remove(bin.begin(), bin.end(), id), bin.end());
      }
  }
  a.parked = attach;
  ++W.version;
}
void hangars() {
  for (int j = 0; j < Kite::count; ++j) {
    park(j, false);
    aircraft[j].p = Kite::field[j].p;
    aircraft[j].heading = Kite::field[j].yaw;
    park(j, true);
  }
  resetActivity();
}
bool plane() const {
  return craft == 0;
}
void resetActivity() {
  if (craft >= 0) {
    if (!grounded) {
      aircraft[craft].p = Kite::field[craft].p;
      aircraft[craft].heading = Kite::field[craft].yaw;
    }
    park(craft, true);
  }
  auto saved = *this;
  *this = FieldDay();
  for (int i = 0; i < Kite::count; i++) aircraft[i] = saved.aircraft[i];
  random = saved.random;
  pilotMotor = 0;
}
void exitActivity() {
  if (event == Flight) {
    Craft &a = aircraft[craft];
    if (!grounded || fabsf(speed) > 1.8f) {
      tell("LAND AND STOP FIRST");
      return;
    }
    bool found = false;
    for (float side : {-1.f, 1.f})
      for (float x : {0.f, 1.3f, -1.3f}) {
        vec3 p = a.p + yawDir(a.heading + side * PI / 2) * 2.1f + yawDir(a.heading) * x;
        auto y = W.ground(p.x, p.z, a.p.y + .6f).y;
        if (!found && fabsf(y - a.p.y) < .7f && W.clear(a.p + up(1), p + up(1)) && inPlayableCity(p, .6f)) {
          p.y = y;
          start = p;
          found = true;
        }
      }
    if (!found) {
      tell("FIND A CLEAR LANDING");
      return;
    }
  }
  settle(start);
  resetActivity();
  mcam.init = false;
}
void fly(const Input &k, float dt) {
  auto &a = aircraft[craft];
  if (k.hit[K_ENTER] || k.hit[K_X]) {
    exitActivity();
    return;
  }
  bool fixed = plane();
  float throttle = k.down[K_UP] - k.down[K_DOWN], turn = k.down[K_RIGHT] - k.down[K_LEFT];
  float lift = k.down[K_OLLIE] - k.down[K_MANUAL];
  if (fixed) {
    speed = clampf(speed + (throttle > 0 ? 12.f : throttle < 0 ? -19.f : grounded ? -4.f : -.58f) * dt, 0, 66);
    climb = reach(climb, speed < 20 ? -8.f : lift * 15.f, dt * 11);
  } else {
    speed = reach(speed, throttle * (throttle < 0 ? 14.f : 39.f), dt * 16);
    climb = reach(climb, lift * 15, dt * 18);
  }
  float rate = fixed ? (grounded ? .62f : .87f) : 1.47f;
  a.heading = wrapPi(a.heading + turn * rate * dt);
  bank = damp(bank, grounded ? 0.f : -turn * (fixed ? .49f : .24f), 5, dt);
  tilt = damp(tilt, grounded ? 0.f : fixed ? climb * .014f : -speed * .006f, 5, dt);
  orbit = wrapPi(orbit + k.mx * .003f);
  pitch = clampf(pitch + k.my * .003f, -.2f, 1.05f);
  if (k.hit[K_CAM]) orbit = pitch = 0;
  vec3 forward = yawDir(a.heading), right = yawDir(a.heading + PI / 2);
  vec3 next = a.p + forward * (speed * dt) + up(climb * dt);
  if (!inPlayableCity(next, 7)) {
    speed = 0;
    next.x = a.p.x;
    next.z = a.p.z;
    tell("CITY LIMIT   /   TURN BACK");
  }
  bool hit = false;
  for (float side : {-1.f, 0.f, 1.f}) {
    vec3 arm = right * side * (fixed ? 4.8f : .92f) + up(fixed && side ? 2.36f : 1.04f);
    vec3 nose = forward * (side ? .35f : 2.48f);
    if (!W.clear(a.p + arm, next + arm + nose)) hit = true;
  }
  // Sweep the high points separately so a low bridge blocks a climb.
  vec3 hub = up(fixed ? 2.68f : 3.09f);
  if (!W.clear(a.p + hub, next + hub)) hit = true;
  for (auto &c : cars.v)
    if (c.on && len(next - c.p) < 3.15f) hit = true;
  auto surface = [&](vec3 p) { return W.ground(p.x, p.z, std::max(a.p.y, p.y) + .54f).y; };
  float floor = surface(next);
  if (hit || floor > a.p.y + .46f) {
    next = a.p - forward * (speed > 0 ? .11f : speed < 0 ? -.11f : 0);
    if (!fixed && climb > 0 && W.clear(a.p + hub, a.p + hub + up(climb * dt + .15f))) next.y += climb * dt;
    speed = 0;
    climb = std::max(0.f, climb);
    floor = surface(next);
    if (wait <= 0) {
      sound(SX_CLANK);
      wait = 1;
      tell("OBSTRUCTION");
    }
  }
  bool water = floor < waterY(next.x, next.z);
  if (water) floor = waterY(next.x, next.z) + 1.2f;
  grounded = !water && next.y <= floor + .055f && climb <= 0;
  if (next.y < floor + .035f) {
    next.y = floor + .035f;
    climb = std::max(0.f, climb);
  }
  if (next.y > 370) next.y = 370, climb = 0;
  a.p = next;
  a.rotor = fmodf(a.rotor + dt * (fixed ? 17 + speed * .61f : 31), TAU);
  hero.p = a.p;
  hero.v = forward * speed + up(climb);
  hero.yaw = a.heading;
  pilotMotor = fixed ? .73f : 1.f;
}
void pilotView(View &v) {
  auto &a = aircraft[craft];
  vec3 d = yawDir(a.heading + orbit);
  v.at = a.p + up(1.63f) + yawDir(a.heading) * 2.7f;
  float dist = plane() ? 14 : 13;
  v.eye = a.p - d * (dist * cosf(pitch)) + up(5.3f + dist * sinf(pitch));
  vec3 delta = v.eye - v.at;
  float n = len(delta);
  if (n > .2f) v.eye = v.at + norm(delta) * clampf(W.ray(v.at, norm(delta), n) - .16f, 1, n);
  v.fov = .94f;
  v.roll = bank * .16f;
}
void pilotDraw(MB &m) {
  for (int j = 0; j < Kite::count; j++) {
    auto &a = aircraft[j];
    if (len(a.p - hero.p) > 820) continue;
    auto x = mAt(a.p, a.heading);
    if (event == Flight && j == craft) x = x * mQuat(qaxis({0, 0, 1}, tilt)) * mQuat(qaxis({1, 0, 0}, bank));
    Kite::show(Kite::field[j].type, x, a.rotor);
    if (event == Flight && j == craft && Kite::field[j].type == 2) {
      vec3 o = xform(x, {2.1f, .4f, 0});
      R.light(o, {12, 11, 9}, 86, norm(yawDir(a.heading) - up(1)), .974f);
    }
  }
}
void pilotHud() {
  float x = ink.W * .5f;
  char status[88];
  auto &a = aircraft[craft];
  const char *name = plane() ? "KITE 180" : Kite::field[craft].type == 2 ? "METRO AIR" : "HERON";
  snprintf(status, sizeof status, "%s    /    %d MPH    /    ALT %d M", name, int(fabsf(speed) * 2.237f), int(a.p.y));
  auto bg = Ink::C(0x121a29, .92f);
  ink.box(x - 209, 20, 418, 38, 7, bg);
  ink.text(FN_DIN, 21, x, 39, Ink::C(0xffcb43), status, 0);
  ink.box(x - 366, ink.H - 53, 732, 34, 8, bg);
  ink.text(FN_DIN, 16, x, ink.H - 36, Ink::C(0xfaf5e3),
           "W S  Speed    A D  Turn    SPACE  Climb    SHIFT  Descend    M  Map    C  Centre    F  Exit", 0);
  if (noteT > 0 || grounded) {
    ink.box(x - 142, 68, 284, 32, 8, bg);
    ink.text(FN_DIN, 16, x, 84, Ink::C(0x8be4c4), noteT > 0 ? note : plane() ? "W + SPACE    /    LIFT AT 45 MPH" : "SPACE    /    LIFT OFF", 0);
  }
}
void begin(Event e, vec3 p) {
  start = hero.p;
  event = e;
  time = 0;
  if (e == Flight) {
    park(craft, false);
    yaw = aircraft[craft].heading;
    pilotMotor = 1;
    sound(SX_CATCH);
  } else if (e == Tennis) {
    settle(court(0, 12));
    ball = court(0, 11.44f, 1);
  } else if (e == Golf)
    tee();
  else if (e == Range)
    settle({-2480, 40, -494});
  else if (e == Scope) {
    bool hill = p.x < -2000;
    optic = p + vec3{hill ? 1.3f : 13.6f, 1.61f, 0};
    --hero.cash;
    pitch = hill ? .038f : .063f;
    yaw = hill ? -.29f : 0;
    sound(SX_BANK);
  }
}
vec3 optic;
bool input(Input &k, float dt) {
  if (hero.dead || hero.busted || hero.mode != PM_FOOT) {
    if (active()) resetActivity();
    return false;
  }
  if (!active()) {
    if (missions.talking() || CabCinema::aboard()) return false;
    auto near = [&](vec3 p, float d) { return len(hero.p - p) < d; };
    for (int i = 0; i < Kite::count; i++) {
      auto &a = aircraft[i];
      if (!near(a.p, 5)) continue;
      if (fabsf(hero.p.y - a.p.y) > 2.8f) continue;
      gDash.hint(i == 0 ? "[F] Fly Kite 180" : Kite::field[i].type == 2 ? "[F] Fly Metro Air police helicopter" : "[F] Fly Heron helicopter", .24f);
      if (k.hit[K_ENTER]) {
        craft = i;
        begin(Flight, a.p);
        return true;
      }
      return false;
    }
    Event local = Free;
    vec3 p;
    const char *prompt = "";
    if (fabsf(hero.p.x + 2110) < 28 && fabsf(hero.p.z + 510) < 22) {
      local = Tennis;
      prompt = "[E] Cider Vale singles";
    } else if (near(Vale::at(-2880, -387), 24) || near(Vale::at(-2860, -417), 22)) {
      local = Golf;
      prompt = "[E] Ida Links  /  Three holes";
    } else if (near({-2480, 40, -494}, 13)) {
      local = Range;
      prompt = "[E] Bullseye  /  45 seconds";
    }
    for (int i : {0, 1, 2, 3, 5}) {
      vec3 post{-1388.6f, NJ_Y + CURB, -580.f + 8 * i};
      if (near(post, 2.4f)) {
        local = Scope;
        prompt = "[E] View Manhattan  /  $1";
        p = post;
      }
    }
    if (near({-2869, 117, 840}, 2.6f)) {
      local = Scope;
      prompt = "[E] Fox Ridge viewer  /  $1";
      p = {-2869, 117, 840};
    }
    if (local == Free) return false;
    gDash.hint(prompt, .28f);
    if (!k.hit[K_ACT]) return false;
    if (local == Scope && hero.cash < 1) {
      gDash.hint("One dollar required", 1);
      return true;
    }
    begin(local, p);
    return true;
  }
  time += dt;
  noteT -= dt;
  wait -= dt;
  if (event == Flight)
    fly(k, dt);
  else if (k.hit[K_X])
    exitActivity();
  else if (finished) {
    if (k.hit[K_OK]) {
      Event e = event;
      vec3 p = start;
      exitActivity();
      begin(e, p);
    }
  } else if (event == Tennis)
    tennis(k, dt);
  else if (event == Golf)
    golf(k, dt);
  else if (event == Range)
    gallery(k, dt);
  else if (event == Scope) {
    yaw = clampf(yaw + (k.mx * .0025f + dt * (k.down[K_RIGHT] - k.down[K_LEFT])) / zoom, -1.48f, 1.48f);
    pitch = clampf(pitch + (-k.my * .0025f + dt * (k.down[K_Q] - k.down[K_ACT])) / zoom, -.7f, 1.23f);
    zoom = clampf(zoom + dt * 4 * (k.down[K_UP] - k.down[K_DOWN]), 1, 10);
  }
  return true;
}
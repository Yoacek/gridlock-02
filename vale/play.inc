// Activities own input only while playing. All cameras, props and scoring
// run on the gameplay clock and pause with the rest of the city.
struct FieldDay {
  enum Event { Free, Tennis, Golf, Range, Scope, Flight } event = Free;
  vec3 start, ball, from, to, velocity;
  float time = 0, yaw = 0, pitch = 0, zoom = 1, wait = 0, swing = 0, power = 0, noteT = 0;
  bool charging = false, finished = false;
  std::string note;
  int points = 0, rival = 0, rally = 0;
  float tx = 0, rivalX = 0, speed = 0, aiSwing = 0, early = 0, duration = 1, lastX = 0;
  int incoming = 0, side = 1;
  int hole = 0, club = 0, par = 0;
  float aimX = 0, aimY = 0;
  int card[3] = {};
  Rng random{2002};
  static constexpr float greenSpeed = 1.65f;
  bool active() const { return event != Free; }
  static vec3 up(float y) { return {0, y, 0}; }
  static vec3 along(float x) { return {x, 0, 0}; }
  static float reach(float a, float b, float step) { return a + clampf(b - a, -step, step); }
  static void sound(int s, float pitch = 1) { snd.play(s, .68f, 0, pitch); }
  void tell(std::string msg, float hold = 1.4f) {
    note = msg;
    noteT = hold;
  }
  void settle(vec3 p) {
    hero.p = p;
    hero.v = {};
    player.hv = {};
    hero.mode = PM_FOOT;
  }
  static vec3 court(float x, float z, float y = 0) { return {-2121 + x, 40 + y, -510 + z}; }
  void point(bool win) {
    if (win)
      points++;
    else
      rival++;
    finished = std::max(points, rival) >= 4 && abs(points - rival) >= 2;
    tell(finished ? (win ? "GAME WON" : "GAME LOST") : (win ? "POINT  +" : "POINT  -"), 1.5f);
    sound(win ? SX_CHEER : SX_OOH);
    wait = 1.5f;
    incoming = 0;
    tx = rivalX = 0;
    speed = early = 0;
    ball = court(.57f, 11.44f, 1.12f);
  }
  void returnBall(bool user, float x, float accuracy) {
    from = ball;
    speed = 0;
    incoming = user ? -1 : 1;
    to = court(clampf(x, -3.86f, 3.86f), incoming * 11.4f, .94f);
    duration = 1.43f - .39f * accuracy - .03f * std::min(5, rally);
    if (user) {
      swing = .34f;
      lastX = x;
    } else
      aiSwing = .34f;
    ++rally;
    sound(SX_POP, 1.3f + accuracy * .34f);
  }
  void tennis(const Input &k, float dt) {
    swing = std::max(0.f, swing - dt);
    aiSwing = std::max(0.f, aiSwing - dt);
    if (wait > 0) return;
    const bool hit = k.hit[K_OLLIE] || k.hit[K_FIRE];
    int move = k.down[K_RIGHT] - k.down[K_LEFT];
    tx = clampf(tx + dt * move * 6.8f, -5.15f, 5.15f);
    if (!incoming) {
      side = 1;
      ball = court(tx + .57f, 11.44f, 1.12f + .12f * sinf(time * 4));
      rally = 0;
      if (hit) returnBall(true, move ? move * 3.4f : -tx * .42f, .6f);
      return;
    }
    speed += dt / duration;
    float t = sat(speed), b = .74f;
    // One playable bounce inside the service end, then the rising return.
    ball = lerp(from, to, t);
    if (t < b) {
      float f = t / b;
      ball.y = lerp(from.y, 40.09f, f) + 6.65f * f * (1 - f);
    } else {
      float f = (t - b) / (1 - b);
      ball.y = 40.09f + 1.65f * f - .8f * f * f;
    }
    float target = to.x + 2121;
    if (incoming < 0) {
      if (speed > .14f) rivalX = reach(rivalX, target + .55f, (3.28f + .11f * std::min(6, rally)) * dt);
      if (speed >= 1) {
        if (fabsf(target - rivalX) > 1.45f) {
          point(true);
          return;
        }
        float x = clampf(-tx * .62f + random.r(-3.4f, 3.4f), -3.8f, 3.8f);
        returnBall(false, x, random.r(.28f, .8f));
      }
    } else {
      rivalX = reach(rivalX, .46f, dt * 2.7f);
      if (!swing) side = target < tx ? -1 : 1;
      if (hit && speed > .60f) {
        early = .18f;
        swing = .34f;
      }
      if (early > 0 && speed > .936f && fabsf(target - tx) < 1.46f) {
        side = target > tx ? 1 : -1;
        float timing = sat(1 - fabsf(speed - 1) * 6.5f);
        float dest = move ? move * (2.45f + 1.38f * timing) : clampf(-tx * .89f + random.r(-.9f, .9f), -3.65f, 3.65f);
        if (k.down[K_UP]) dest = 0;
        early = 0;
        returnBall(true, dest, timing);
        if (timing > .86f) tell("SWEET SPOT", .52f);
      } else if (speed > 1.16f)
        point(false);
      early = std::max(0.f, early - dt);
    }
  }
  const Vale::Hole &fairway() const { return Vale::course[hole]; }
  float dist() const { return len(vec2{ball.x, ball.z} - fairway().flag); }
  bool sand() const { return Vale::bunker({ball.x, ball.z}); }
  bool green() const { return dist() < 12 && !sand(); }
  bool rough() const { return !Vale::fair({ball.x, ball.z}) && !green(); }
  static constexpr float metres[] = {255, 166, 81, 28};
  void address() {
    velocity = {};
    speed = power = 0;
    charging = false;
    vec2 p{ball.x, ball.z}, d = fairway().flag - p;
    yaw = atan2f(d.y, d.x);
    club = dist() < 16 ? 3 : dist() < 72 ? 2 : dist() < 140 ? 1 : 0;
    settle(Vale::at(ball.x, ball.z));
  }
  void tee() {
    auto h = fairway();
    ball = Vale::at(h.tee.x, h.tee.y, .09f);
    par = 0;
    address();
    tell("HOLE " + std::to_string(hole + 1) + "   /   PAR " + std::to_string(hole == 0 ? 3 : 4));
  }
  float carry() const { return (club == 3 && dist() < 7 ? 9 : metres[club]) * (sand() ? (club == 2 ? .77f : .32f) : rough() ? .68f : 1); }
  void golf(const Input &k, float dt) {
    swing = std::max(0.f, swing - dt);
    if (wait > 0) return;
    if (par < 0) {
      ++hole;
      tee();
      return;
    }
    if (!speed) {
      float rate = k.down[K_MANUAL] ? .13f : .71f;
      yaw += (k.down[K_RIGHT] - k.down[K_LEFT]) * dt * rate + k.mx * .0018f;
      if (!charging) {
        if (k.hit[K_UP]) club = (club + 3) % 4;
        if (k.hit[K_DOWN]) club = (club + 1) % 4;
      }
      if (k.down[K_OLLIE] || k.down[K_FIRE]) {
        charging = true;
        power = std::min(1.f, power + dt * (club == 3 ? .51f : .74f));
      } else if (charging) {
        from = ball;
        speed = .001f;
        swing = .52f;
        charging = false;
        ++points;
        ++par;
        float d = std::max(.16f, carry() * power);
        float T = club == 3 ? 0 : sqrtf(d) * (club == 0 ? .31f : club == 1 ? .39f : .5f);
        velocity = club == 3 ? yawDir(yaw) * sqrtf(2 * greenSpeed * d) : yawDir(yaw) * (d / T) + up(T * 4.905f);
        sound(club == 3 ? SX_CATCH : SX_WHOOSH, 1.27f);
      }
      return;
    }
    speed += dt;
    if (speed < .15f) return;
    int n = std::max(1, int(ceilf(dt * 120)));
    for (int i = 0; i < n; ++i) {
      float a = dt / n;
      velocity.y -= 9.81f * a;
      ball += velocity * a;
      float ground = terrainY(ball.x, ball.z) + .073f;
      if (ball.y <= ground) {
        ball.y = ground;
        if (dist() < .52f && len(velocity) < 9) {
          ball = Vale::at(fairway().flag.x, fairway().flag.y);
          velocity = {};
          card[hole] = par;
          wait = 1.9f;
          speed = 0;
          finished = hole == 2;
          tell(finished ? "ROUND COMPLETE" : par == 1 ? "ACE" : par < (hole ? 4 : 3) ? "BIRDIE" : "IN THE CUP", 2);
          par = -1;
          sound(SX_CHEER);
          return;
        }
        float vy = -velocity.y;
        velocity.y = 0;
        if (vy > 1.7f && !sand()) {
          velocity = velocity * (rough() ? .27f : .49f) + up(vy * .24f);
          sound(SX_CATCH, .84f);
        } else {
          float drag = sand() ? 18 : rough() ? 7 : green() ? greenSpeed : 3.7f;
          float v = len(velocity);
          if (v < .14f) {
            address();
            return;
          }
          velocity = velocity * std::max(0.f, 1 - drag * a / v);
          vec3 slope = flat(terrainN(ball.x, ball.z));
          velocity += slope * (a * 3.7f);
        }
      }
      if (ball.x < -3062 || ball.x > -2615 || ball.z < -418 || ball.z > -113) {
        ball = from;
        points++;
        par++;
        address();
        tell("OUT OF BOUNDS   +1");
        return;
      }
      settle(Vale::at(ball.x, ball.z));
    }
  }
  vec3 disc(int i) const {
    float s = i * .84f + time * (.65f + i * .17f);
    return {-2480 + 13 * sinf(s), 42.65f + 1.16f * cosf(s * 1.7f), -508 - i * 6.f};
  }
  void gallery(const Input &k, float dt) {
    float h = k.down[K_RIGHT] - k.down[K_LEFT], v = k.down[K_UP] - k.down[K_DOWN];
    aimX = clampf(aimX + h * dt * .94f + k.mx * .0025f, -.89f, .89f);
    aimY = clampf(aimY + v * dt * .57f - k.my * .0025f, -.18f, .31f);
    if (time >= 45) {
      finished = true;
      tell("TIME UP");
      return;
    }
    if ((k.hit[K_OLLIE] || k.hit[K_FIRE]) && wait <= 0) {
      wait = .16f;
      int best = -1;
      float miss = 2;
      for (int i = 0; i < 5; i++) {
        vec3 p = disc(i);
        float z = -494 - p.z;
        float d = len(vec2{aimX * z - p.x - 2480, aimY * z + 42 - p.y});
        if (d < miss) miss = d, best = i;
      }
      if (miss < 1.04f) {
        points += (miss < .36f ? 100 : 45) + 10 * std::min(9, rally++);
        tell(miss < .36f ? "BULLSEYE" : "HIT", .45f);
        sound(SX_BANK, 1.24f);
        rival = best;
      } else {
        rally = 0;
        rival = -1;
        sound(SX_CLANK, .7f);
      }
    }
  }
#include "pilot.inc"
#include "sports_draw.inc"
};
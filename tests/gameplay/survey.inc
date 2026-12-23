// Opt-in contact sheet for native Windows builds. Use a disposable LOCALAPPDATA.
// Only accepts a numbered set of viewpoints under that profile.
struct SurveyCamera {
  struct Shot {
    float x, z, yaw, hour;
    vec3 eye, at;
    int frames, stars;
  };
  std::vector<Shot> shots;
  int shot = 0, tick = 0;
  std::chrono::steady_clock::time_point start;
  double elapsed = 0;
  int measured = 0;
  std::string root;
  SurveyCamera() {
    if (!getenv("GRIDLOCK_SURVEY")) return;
    root = Saves::folder() + "/";
    if (root.find("GridlockQA-") == std::string::npos) return;
    std::ifstream in(root + "frames.txt");
    Shot p;
    while (in >> p.x >> p.z >> p.yaw >> p.hour >> p.eye.x >> p.eye.y >> p.eye.z >> p.at.x >> p.at.y >> p.at.z >> p.frames >> p.stars)
      shots.push_back(p);
  }
  void before() {
    if (shot >= (int)shots.size()) return;
    start = std::chrono::steady_clock::now();
    if (tick) return;
    elapsed = 0;
    measured = 0;
    Shot p = shots[shot];
    if (p.hour >= 0) {
      gEnv.hour = p.hour;
      gEnv.rain = gEnv.fog = gEnv.wet = 0;
      W.stream({p.x, terrainY(p.x, p.z), p.z}, {}, true);
      hero.p = {p.x, W.ground(p.x, p.z, terrainY(p.x, p.z) + (p.x < -480 && p.x > -710 ? 27.f : 1.f)).y + .16f, p.z};
      hero.yaw = mcam.yaw = p.yaw;
      hero.mode = PM_FOOT;
      hero.veh = -1;
      hero.v = {};
      hero.heat = p.stars;
      player.hv = {};
      W.stream(hero.p, {}, true);
    }
  }
  void view(View &v) {
    if (shot >= (int)shots.size()) return;
    Shot p = shots[shot];
    if (len(p.eye) > 0) {
      v.eye = p.eye;
      v.at = p.at;
      v.fov = .90f;
      v.roll = 0;
    }
  }
  void after(int w, int h) {
    if (shot >= (int)shots.size()) return;
    // Exclude the staged cut, screenshot transfer and inactive-window sleep.
    if (tick >= 4) {
      elapsed += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
      ++measured;
    }
    if (++tick < shots[shot].frames) return;
    std::vector<unsigned char> b(w * h * 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, b.data());
    std::ofstream out(root + "shot" + std::to_string(shot) + ".rgba", std::ios::binary);
    out.write((char *)b.data(), b.size());
    int law = 0, civ = 0;
    for (auto &v : cars.v)
      if (v.on) (v.id >= CIV_SLOTS ? law : civ)++;
    std::ofstream(root + "shots.txt", std::ios::app)
        << shot << " " << w << " " << h << " " << gTime << " " << hero.p.x << " " << hero.p.y << " " << hero.p.z << " " << hero.veh << " "
        << hero.weapon << " " << hero.heat << " " << civ << " " << law << " " << dayOut.event << " " << dayOut.points << " " << dayOut.rival << " "
        << dayOut.rally << " " << dayOut.craft << " " << dayOut.grounded << " " << (measured ? elapsed / measured : 0) << "\n";
    tick = 0;
    ++shot;
  }
};
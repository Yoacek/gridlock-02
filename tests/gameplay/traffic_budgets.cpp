// Real GRIDLOCK traffic, dispatcher, body physics and replay; no window or player files.
// Define GRIDLOCK_TRAFFIC_BASELINE and put an unmodified gridlock.cpp on the include path for A/B CPU timing.
#ifdef GRIDLOCK_TRAFFIC_BASELINE
#include "gridlock.cpp"
#else
#include "../../gridlock.cpp"
#endif

struct TrafficTest {
  struct Count {
    int street = 0, law = 0, parked = 0, traffic = 0, chase = 0;
  };
  static void check(bool ok, const char *why) {
    printf("%s %s\n", ok ? "PASS" : "FAIL", why);
    if (!ok) throw std::runtime_error(why);
  }
  static Count count() {
    Count n;
    for (const auto &v : cars.v) if (v.on) {
#ifdef GRIDLOCK_TRAFFIC_BASELINE
      const bool law = std::any_of(std::begin(police.u), std::end(police.u), [&](const Squad &q) {
        return q.on && q.law && q.car == v.id && q.gen == v.gen;
      });
#else
      const bool law = v.lawPool;
#endif
      n.law += law;
      n.street += !law;
      n.parked += !law && v.mode == VM_PARKED;
    }
    for (const auto &a : traffic.ag) n.traffic += a.on && a.kind != VK_POLICE;
    for (const auto &q : police.u) n.chase += q.on && q.law && q.task == Squad::CHASE;
    return n;
  }
  static void print(const char *phase, const Count &n) {
    printf("%-13s ambient=%d street=%d parked=%d law=%d chase=%d total=%d\n",
           phase, n.traffic, n.street, n.parked, n.law, n.chase, n.law + n.street);
  }
  static void init() {
    gMap.build();
    life.net.build();
    streets.init();
    traffic.init();
    police.init();
    gDents.init();
    W.cell.resize(World::GX * World::GZ);
    W.rcell.resize(World::GX * World::GZ);
    for (int i = 0; i < VEH_MAX; ++i) cars.v[i].id = i;
    gEnv.hour = 17.5f;
    gTime = 20;
    hero.p = {-33, .02f, 0};
    hero.look = {1, 0, 0};
    hero.mode = PM_FOOT;
    hero.veh = -1;
    player.target = -1;
    police.crookT = 10000;
    sandbox.invulnerable = true;
  }
  static void setHeat() {
    hero.heat = 5;
    police.spotted();
    police.quick = 12;
    police.blockT = 0;
  }
  static void tick(bool chase, bool withPolice = true) {
    gTime += DT;
    gDash.blips.clear();
    gEvents.flip();
    if (chase) {
      hero.busted = hero.dead = false;
      hero.heat = 5;
      police.spotted();
    }
    traffic.step(DT, hero.p);
    lots.step(hero.p);
    if (withPolice) police.step(DT);
    cars.step(DT);
    // Include the live snapshot and rolling replay storage as well as traffic/vehicle CPU work.
    Snap frame;
    frame.t = gTime;
    frame.pos = hero.p;
    cars.write(frame);
    police.write(frame);
    recd.push(frame);
  }
  static void timing() {
    for (bool chase : {false, true}) {
      if (chase) setHeat();
      for (int i = 0; i < (chase ? 3600 : 2400); i++) tick(chase);
      printf("phase=%s\n", chase ? "five stars" : "no heat");
      for (int k = 0; k < 5; k++) {
        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < 720; i++) tick(chase);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() / 720;
        printf("timing %.4f ms/tick ", ms);
        print("sample", count());
      }
    }
  }
  static void refill() {
    // Run the same traffic loop with and without heat, without injecting effects from a siren, collision, or barricade.
    // The test deliberately leaves the live population, motion and refills to the production controller.
    for (int i = 0; i < 3600; i++) tick(false, false);
    const auto calm = count();
    print("calm", calm);
    setHeat();
    for (int i = 0; i < 4200; i++) tick(true, false);
    const auto hot = count();
    print("five stars", hot);
    police.clear();
    for (int i = 0; i < 4200; i++) tick(false, false);
    const auto cool = count();
    print("cool", cool);
#ifndef GRIDLOCK_TRAFFIC_BASELINE
    check(calm.traffic > 100 && hot.traffic >= calm.traffic * .85 && cool.traffic >= calm.traffic * .85,
          "five stars and cooling keep the real civil refill population");
    check(calm.street >= 35 && hot.street >= calm.street - 6 && cool.street >= calm.street - 6,
          "wanted level alone does not starve live civilian or parked slots");
#endif
  }
#ifndef GRIDLOCK_TRAFFIC_BASELINE
  static void transfers() {
    // Use a real road so the regular rail controller can regain the same car after dispatch.
    std::vector<int> near;
    gMap.around(hero.p, 160, near);
    int l = -1;
    for (int i : near) if (!traffic.geo[i].shut && !gMap.lane[i].link && gMap.lane[i].len > 42) { l = i; break; }
    check(l >= 0, "budget transfer uses an actual drivable city lane");
    const auto at = gMap.at(l, 24);
    hero.p = at + vec3{44, 0, -26};
    check(traffic.put(l, 24, true, VK_POLICE), "created a real ambient patrol");
    const auto g = cars.gens;
    traffic.promote(hero.p);
    const auto a = std::find_if(traffic.ag.begin(), traffic.ag.end(), [&](const Traffic::Agent &q) { return q.on && q.gen == g; });
    check(a != traffic.ag.end() && a->car >= 0, "normal traffic made the ambient cruiser physical");
    const int id = a->car;
    auto &v = cars.v[id];
    v.wornSeat[1] = gWardrobe.put(CarArt::crewLook(g + 1, DR_COP));
    const auto seat = v.wornSeat[1];
    check(police.adopt() && v.lawPool && v.gen == g && !a->on && traffic.slot[id] == 0 &&
          v.wornSeat[1] == seat && cars.available() == VEH_STREET_MAX && cars.available(true) == VEH_LAW_MAX - 1,
          "recruitment changes the budget/controller, not car ID, generation, or crew");
    auto &m = police.u[Police::GANG_UNITS];
    const int k = Police::GANG_UNITS;
    check(m.on && m.gen == g && m.car == id, "the law squad owns exactly the recruited cruiser");
    police.clear();
    m.t = 4.7f;
    m.to = at + vec3{180, 0, 0};
    m.toT = 99;
    v.v = {};
    police.drive(k, DT);
    check(!m.on && !v.lawPool && v.gen == g && v.wornSeat[1] == seat && v.mode == VM_RAIL &&
          traffic.slot[id] == g && cars.available() == VEH_STREET_MAX - 1 && cars.available(true) == VEH_LAW_MAX,
          "clearance returns the same cruiser and crew to normal traffic and frees reserve capacity");
    int mission = police.gang(VK_SEDAN, hero.p + vec3{-30, 0, 0}, 0, 2, WP_PISTOL);
    check(mission >= 0 && !cars.v[mission].lawPool && cars.v[mission].driver == DR_GANG &&
          police.u[0].on && !police.u[0].law && cars.available(true) == VEH_LAW_MAX,
          "mission gangs use ordinary bodies and never take a law squad slot");
  }
  static void quotas() {
    // Exercise normal streamed street traffic before pinning ordinary bodies to stress the allocation boundary.
    for (int i = 0; i < 1200; i++) tick(false, false);
    const auto calm = count();
    print("calm", calm);
    check(calm.traffic > 100 && calm.street > 30 && calm.parked > 5, "moving and parked street population was materialized");
    uint32_t street[VEH_MAX] = {};
    for (int i = 0; i < VEH_STREET_MAX; i++) {
      if (!cars.available()) break;
      if (cars.spawn(VK_SEDAN, hero.p + vec3{-230.f + i * 6.f, 0, -315.f}, 0) < 0)
        throw std::runtime_error("could not fill the original street allocation");
    }
    for (auto &v : cars.v) if (v.on) street[v.id] = v.gen;
    check(cars.available() == 0 && cars.available(true) == VEH_LAW_MAX, "ordinary quota is full; police reserve is empty");
    check(cars.spawn(VK_CAB, hero.p, 0) == -1, "ordinary traffic cannot borrow police places");
    const int used = count().street;
    setHeat();
    // The player has a continuing sighting at an actual road location. Dispatch uses the real random off-screen
    // lane placement and occupied-site checks. Hold poses here so vehicle AI cannot vacate or lower the test cap.
    for (int i = 0; i < 4800; i++) {
      gTime += DT;
      police.dispatch(DT);
    }
    auto hot = count();
    print("dispatched", hot);
    int recruited = 0;
    for (const auto &v : cars.v) recruited += v.on && v.lawPool && street[v.id] == v.gen;
    check(hot.chase == 12 && hot.law == 12 && hot.street + recruited == used,
          "normal max-wanted dispatch reaches 12 without taking ordinary capacity");
    // A recruited existing patrol can change category, but its identity must not disappear or be recycled.
    auto checkIdentity = [&] {
      for (const auto &v : cars.v) if (street[v.id] && (!v.on || v.gen != street[v.id]))
        throw std::runtime_error("ordinary id/gen changed during police allocation");
    };
    checkIdentity();
    // Converted patrols release their quota immediately. Refill it while the pursuit is active, then
    // follow only ordinary identities through cool-off; the recruited law bodies may retire normally.
    for (const auto &v : cars.v) if (v.on && v.lawPool) street[v.id] = 0;
    for (int k = 0; k < recruited; ++k) {
      const int i = cars.spawn(VK_CAB, hero.p + vec3{12.f * k, 0, -315.f}, 0);
      if (i < 0) throw std::runtime_error("ordinary slot not available while law is active");
      street[i] = cars.v[i].gen;
    }
    const int freeStreet = cars.available();
    check(freeStreet == 0 && count().street == used, "ordinary cars refill to legacy capacity under five-star pursuit");
    for (int k = cars.available(true); k > 0; --k) {
      const auto p = hero.p + vec3{-350.f, 0, -200.f + 8.f * k};
      if (police.unit(VK_POLICE, p, 0, 2, Squad::BLOCK) < 0)
        throw std::runtime_error("law reserve has no independent roadblock room");
    }
    check(police.unit(VK_POLICE, hero.p, 0, 2, Squad::CHASE) == -1, "law at hard cap cannot take over an ordinary slot");
    check(cars.available() == freeStreet && count().law == VEH_LAW_MAX, "max law never changes ordinary chassis capacity");
    checkIdentity();
    const int first = std::find_if(std::begin(police.u), std::end(police.u), [](const Squad &q) { return q.on; }) - police.u;
    auto &unit = police.u[first];
    auto &stolen = cars.v[unit.car];
    const uint32_t gen = stolen.gen;
    const int slot = stolen.id;
    stolen.driver = DR_PLAYER;
    stolen.stolen = true;
    hero.veh = slot;
    police.drive(first, DT);
    check(!unit.on && stolen.on && stolen.gen == gen && stolen.lawPool && !stolen.siren,
          "taking a cruiser detaches its squad without moving or recycling the player's car");
    const int streetCount = count().street;
    auto &leave = *std::find_if(std::begin(police.u), std::end(police.u), [](const Squad &q) { return q.on; });
    const auto oldId = leave.car;
    const auto oldGen = leave.gen;
    police.bust();
    police.clear();
    check(hero.busted && hero.heat == 0 && leave.task == Squad::LEAVE && !cars.v[oldId].siren,
          "arrest and cooldown switch active law to the normal leave lifecycle");
    hero.busted = false;
    for (int i = 0; i < 90; i++) {
      police.tick++;
      for (int k = 0; k < Police::UNITS; k++) if (police.u[k].on) {
        auto &c = cars.v[police.u[k].car];
        // Script a legal departure from the loaded neighborhood, rather than deleting the vehicle in the fixture.
        c.p = hero.p + vec3{-280.f, 0, 150.f + 8.f * k};
        gTime += DT;
        police.drive(k, DT);
      }
    }
    auto cool = count();
    print("cooled", cool);
    check(cool.law == 1 && cool.street == streetCount && stolen.on && stolen.gen == gen && !cars.v[oldId].on &&
          cars.v[oldId].gen == oldGen, "all departing law slots retire while the stolen cruiser and civilians persist");
    checkIdentity();
    // Prove reserve reuse cannot overwrite the player generation.
    int n = police.unit(VK_POLICE, hero.p + vec3{-140,0,20}, 0, 2, Squad::CHASE);
    check(n >= 0 && police.u[n].car != slot && police.u[n].gen != gen && stolen.on && stolen.gen == gen,
          "replacement unit uses a free slot with a fresh generation");
  }
#endif
};
int main(int argc, char **argv) {
  setvbuf(stdout, nullptr, _IONBF, 0);
  try {
    TrafficTest::init();
    const std::string mode = argc > 1 ? argv[1] : "quota";
    if (mode == "timing") TrafficTest::timing();
    else if (mode == "refill") TrafficTest::refill();
#ifndef GRIDLOCK_TRAFFIC_BASELINE
    else if (mode == "quota") TrafficTest::quotas();
    else if (mode == "transfer") TrafficTest::transfers();
#endif
    else throw std::runtime_error("unknown traffic fixture mode");
    return 0;
  } catch (const std::exception &e) {
    fprintf(stderr, "%s\n", e.what());
    return 2;
  }
}

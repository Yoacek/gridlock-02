  // These props affect personal arcade states and particles, not the combat simulation.
  float taffyT = 0, stencilT = 0, stencilBeat = 0, kiteT = 0, kiteBeat = 0;
  vec3 kiteAt{};
  void clearStreetKit() { taffyT = stencilT = stencilBeat = kiteT = kiteBeat = 0; }
  void stepStreetKit(float dt) {
    taffyT = std::max(0.f, taffyT - dt);
    if (stencilT > 0) {
      stencilT -= dt;
      stencilBeat -= dt;
      if (stencilBeat <= 0 && hero.mode == PM_FOOT) {
        stencilBeat = .07f;
        const vec3 side = yawDir(hero.yaw + PI * .5f);
        const vec3 p = hero.p + vec3{0,.23f,0} + side * (.55f*sinf(gTime*14.f));
        fx.burst(p,{0,.2f,0},2,.18f,{.6f,2.4f,.42f},.84f,.07f,Fx::SPARK,0,.60f);
      }
    }
    if (kiteT > 0) {
      kiteT -= dt;
      kiteBeat -= dt;
      if (kiteBeat <= 0) {
        kiteBeat = .19f;
        const float phase = (9.f - kiteT) * 2.3f;
        const float up = std::min(5.5f, (9.f-kiteT)*2.1f);
        const vec3 p = kiteAt + vec3{.75f*cosf(phase),up,.75f*sinf(phase)};
        fx.burst(p,{0,.55f,0},3,.30f,{2.4f,1.56f,.44f},.88f,.11f,Fx::SPARK,.1f,.88f);
      }
    }
  }
  void touchStreetKitCrowd(int slot, vec3 origin, vec3 f) {
    if (slot < WP_GLIMMER || slot > WP_TAFFY) return;
    Life::Npc *bounce = nullptr;
    float closest = 1e6f;
    for (auto &n : life.folk()) {
      // Only nearby live, independently moving pedestrians. Don't interrupt
      // scripted characters, vehicle transfers or ragdoll recovery.
      if (!Life::up(n) || n.hp <= 0 || n.puppet || n.mode==Life::M_PUPPET ||
          n.mode==Life::M_SIT || gTime<n.doorUntil) continue;
      const vec3 d=n.p-hero.p;
      const auto effect=StreetKit::contact(slot,d.x,d.z,d.y,f.x,f.z);
      if (effect==StreetKit::NO_CONTACT || !W.clear(origin,n.p+vec3{0,.95f,0})) continue;
      if (effect==StreetKit::CONFETTI_STAGGER) {
        n.stun=std::max(n.stun,.68f);
        if (n.mode==Life::M_FIGHT) n.a=9;
        life.startle(n,origin,.90f);
        fx.burst(n.p+vec3{0,1.3f,0},{0,.90f,0},7,.58f,{2.0f,.65f,1.35f},.85f,.08f,Fx::LEAF,-.8f,.78f);
      } else if (effect==StreetKit::POWDER_SLOW) {
        n.frostT=std::max(n.frostT,2.7f);
        n.frostBlink=0;
        fx.burst(n.p+vec3{0,.34f,0},{0,.60f,0},12,.55f,{.6f,1.45f,1.95f},.85f,.09f,Fx::SPARK,-.1f,1.12f);
      } else {
        const float q=d.x*d.x+d.z*d.z;
        if (q<closest) { closest=q; bounce=&n; }
      }
    }
    if (bounce) {
      auto &n=*bounce;
      const vec3 out=norm(flat(n.p-hero.p));
      n.slide=out*2.35f;  // short animation-driven spring step, resolved by normal crowd movement
      n.stun=std::max(n.stun,.30f);
      if (n.mode==Life::M_FIGHT) n.a=9;
      life.startle(n,origin,.78f);
      fx.burst(n.p+vec3{0,.8f,0},out*.72f+vec3{0,.84f,0},13,.75f,{2.2f,.55f,1.74f},.88f,.11f,Fx::SPARK,0,.67f);
    }
  }
  void playStreetKit(int slot) {
    if (!sandbox.unlimitedAmmo) {
      if (hero.ammo[slot] <= 0) { snd.play(SX_CLICK,.5f); fireT = .35f; return; }
      --hero.ammo[slot];
    }
    fireT = StreetKit::catalog[slot].cooldown;
    const vec3 p = hero.p + vec3{0,1.18f,0}, f = yawDir(hero.yaw);
    touchStreetKitCrowd(slot,p,f);
    switch (slot) {
      case WP_GLIMMER:
        for (auto color : {0xff69c8u, 0x61e6ffu, 0xfde668u})
          fx.burst(p+f*.42f,f*1.1f+vec3{0,2.6f,0},9,2.f,rgb(color)*1.6f,.87f,.11f,Fx::LEAF,-.8f,1.4f);
        snd.play(SX_CATCH,.75f,0,1.42f);
        break;
      case WP_SNOWDAY:
        hero.stamina = std::min(1.f, hero.stamina + .32f);
        windedT = 0;
        fx.burst(p+f*.40f,f*.7f+vec3{0,.25f,0},22,1.35f,{.69f,1.45f,1.9f},.7f,.13f,Fx::SPARK,-.36f,1.2f);
        snd.play(SX_CATCH,.65f,0,.83f);
        break;
      case WP_TAFFY:
        taffyT = 2.9f;
        for (int i=0;i<18;i++) {
          const vec3 dir=yawDir(TAU*i/18.f);
          fx.burst(p-vec3{0,.62f,0}+dir*.34f,dir*1.7f+vec3{0,.55f,0},1,.16f,{2.2f,.7f,1.65f},.82f,.10f,Fx::SPARK,0,.60f);
        }
        snd.play(SX_BELL,.60f,0,1.29f);
        break;
      case WP_NEON:
        stencilT = 6.f;
        stencilBeat = 0;
        snd.play(SX_CATCH,.65f,0,1.22f);
        break;
      case WP_KITE:
        kiteT = 9.f;
        kiteBeat = 0;
        kiteAt = p;
        snd.play(SX_BELL,.65f,0,1.05f);
        break;
    }
  }

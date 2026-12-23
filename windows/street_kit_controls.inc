  // Called before pause/map handling. While open the world may keep simulating,
  // but no underlying action ever receives the wheel's confirm/cancel buttons.
  bool wheelSpent = false;
  bool wheelHeldBlock[K_COUNT] = {};
  bool kitEligible() const {
    return mode==PLAY && westAct.stage==WestActivity::OFF && !hud.help && hero.mode==PM_FOOT && !hero.dead && !hero.busted &&
           player.ground && player.act==Player::A_MOVE && !missions.talking() && !missions.own &&
           !places.busy() && missions.cur < Missions::TAXI && cabRide.phase==CabRide::OFF;
  }
  bool steerStreetKit() {
    const bool other = in.hit[K_CHEATS] || in.hit[K_METHOD] || in.hit[K_HELP] || in.hit[K_REPLAY];
    const bool was = streetKitWheelState.active;
    const StreetKit::Controls controls{
      kitEligible() && !other, in.down[K_HARD], in.wheelPad, in.wheelPadConnected,
      in.hit[K_OK] || in.hit[K_FIRE] || in.wheelPadConfirm,
      in.hit[K_PAUSE] || in.hit[K_AIM] || in.wheelPadCancel,
      (int)in.hit[K_RIGHT] - (int)in.hit[K_LEFT], in.mx, in.my, in.wheelPadX, in.wheelPadY
    };
    auto r = streetKitWheelState.update(controls, hero.weapon, hero.has);
    wheelSpent = r.spent;
    if (r.opened) { snd.play(SX_CATCH,.36f,0,1.12f); player.aiming = false; hero.aim = 0; }
    if (r.equip >= 0 && hero.weapon != r.equip) {
      hero.weapon = r.equip;
      snd.play(SX_CATCH,.54f,0,1.35f);
    }
    if (was || r.spent) {
      // Only select/cancel inputs need release quarantine. Movement can resume
      // immediately, but holding confirm must not start a legacy automatic item.
      for (auto k : {K_FIRE,K_AIM,K_KICK,K_HEEL,K_OK,K_X,K_OLLIE})
        wheelHeldBlock[k] |= in.down[k];
      in.mx = in.my = 0;
    }
    for (int k = 0; k < K_COUNT; ++k)
      if (!in.down[k]) wheelHeldBlock[k] = false;
    if (!r.spent || other || mode!=PLAY) return false;
    memset(in.hit,0,sizeof in.hit);
    return true;
  }
  void cancelStreetKitFocus() {
    streetKitWheelState = StreetKit::Wheel{};
    memset(wheelHeldBlock,0,sizeof wheelHeldBlock);
    in.wheelPad = in.wheelPadConfirm = in.wheelPadCancel = false;
    in.wheelPadConnected = false;
    in.wheelPadX = in.wheelPadY = 0;
  }

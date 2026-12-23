// Pure arcade controls, integrated on the existing fixed simulation tick. The arena's
// streamed solid grid is authoritative: a roof is ground only when approached from above.
static float westAxis(const Input &k,Key pos,Key neg) { return float(k.down[pos])-float(k.down[neg]); }
static float westApproach(float v,float target,float delta) { return v+clampf(target-v,-delta,delta); }
static int westBoardNear() {
  if(hero.dead || hero.busted || !((hero.mode==PM_FOOT && player.ground && player.act==Player::A_MOVE) ||
                                    (hero.mode==PM_BOARD && sk8.st==SK_GROUND))) return -1;
  int pick=-1; float best=4.8f*4.8f;
  for(int i=0;i<WEST_AIR_MAX;i++) {
    auto &a=westStands[i]; if(a.pose.kind<0 || a.duty || a.pose.piloted || !a.landed || (a.pose.kind==FL_POLICE_HELI && police.heli.on)) continue;
    vec3 e=hero.p-a.pose.p;
    float ds=dot(flat(e),flat(e)); if(ds>=best || fabsf(e.y)>1.65f) continue;
    if(ds>.04f && !W.clear(hero.p+vec3{0,1,0},a.pose.p+vec3{0,1,0})) continue;
    best=ds; pick=i;
  }
  return pick;
}
// A small multi-point hull covers the body, wing ends / skids and tail. Cap the distance
// moved in one tick; a thin fence cannot be jumped at arcade cruise speed (<=0.46m/tick).
static bool westOccupied(const FlightStand &a,vec3 p,float yaw) {
  const vec3 f=yawDir(yaw),r{-f.z,0,f.x}; const bool heli=a.rotorcraft();
  const float span=heli?2.45f:4.85f, length=heli?3.7f:3.2f, high=heli?2.95f:2.55f;
  for(vec3 offset:{vec3{},f*length,-f*length,r*span,-r*span,r*(span*.50f),-r*(span*.50f)}) {
    vec3 q=p+offset; bool blocked=false;
    if(a.landed && a.normal.y>.65f) q.y-=dot(offset,a.normal)/a.normal.y; // wheel/skid plane on a sloped landing
    // Allow low kerbs and runway markings, never a building or a low hangar ceiling.
    W.near(q.x,q.z,.65f,[&](int,const Solid &s){
      float u,v; if(s.y0<q.y+high && s.local(q.x,q.z,u,v,.53f) && s.top(clampf(u,-s.hx,s.hx))>q.y+.37f && !W.cone(s)) blocked=true;
      return blocked;
    });
    if(blocked || terrainY(q.x,q.z)>q.y+.55f) return true;
    for(auto &c:cars.v) {
      if(!c.on || !carNear(c,q,1.3f)) continue;
      vec3 n; if(carBall(c,q+vec3{0,.9f,0},.50f,n)>0) return true;
    }
  }
  for(const auto &b:westStands) if(&b!=&a && b.pose.kind>=0 && !b.duty && fabsf(p.y-b.pose.p.y)<2.7f && len(flat(p-b.pose.p))<5.4f) return true;
  return false;
}
static void westPose(FlightStand &a) {
  const vec3 f=yawDir(a.heading);
  quat base=a.landed?qbasis(norm(projPlane(f,a.normal)),a.normal):qaxis({0,1,0},-a.heading);
  a.pose.q=qmul(base,qmul(qaxis({0,0,1},a.pitch),qaxis({1,0,0},a.bank)));
}
static void westAdvance(FlightStand &a,const Input &k,float dt) {
  const bool heli=a.rotorcraft();
  const float throttle=westAxis(k,K_UP,K_DOWN),turn=westAxis(k,K_RIGHT,K_LEFT),lift=westAxis(k,K_OLLIE,K_MANUAL);
  const vec3 old=a.pose.p;
  const auto support=W.ground(old.x,old.z,old.y+.36f);
  // A craft that rolls off a roof falls instead of snapping to the street.
  if(a.landed && old.y-support.y>.60f) a.landed=false;
  a.rpm=westApproach(a.rpm,1,dt*(heli?.58f:1.55f));
  a.pose.rotor=fmodf(a.pose.rotor+dt*a.rpm*(heli?34.f:49.f),TAU);
  float oldYaw=a.heading, desiredY=0;
  if(heli) {
    if(a.landed && lift>0 && a.rpm>.55f) a.landed=false;
    const float want=a.landed?0:throttle*(throttle<0?14.f:32.f);
    a.speed=westApproach(a.speed,want,dt*(throttle?10.f:13.f));
    a.heading=wrapPi(a.heading+(a.landed?0:turn*1.22f)*dt);
    a.bank=damp(a.bank,a.landed?0:turn*.17f,5,dt);
    a.pitch=damp(a.pitch,a.landed?0:-.19f*(a.speed/32.f),4,dt);
    desiredY=a.landed?0:lift*(lift>0?12.f:9.f);
  } else {
    const float want=throttle>0?52.f:throttle<0?(a.landed?0.f:11.f):(a.landed?0.f:std::min(35.f,a.speed));
    a.speed=westApproach(a.speed,want,dt*(throttle<0?12.f:throttle>0?6.5f:a.landed?1.7f:1.2f));
    if(a.landed && a.speed>=21.f && lift>0) a.landed=false;
    a.bank=damp(a.bank,a.landed?0:turn*.56f,3,dt);
    a.heading=wrapPi(a.heading+dt*(a.landed?turn*.83f*smooth(.5f,6.f,a.speed):a.bank*1.18f));
    const float wing=smooth(13,23,a.speed);
    desiredY=a.landed?0:lift*(lift>0?10.f:8.f)*wing-(1-wing)*6.f;
    a.pitch=damp(a.pitch,a.landed?0:clampf(desiredY*.032f,-.27f,.32f),3.7f,dt);
  }
  const vec3 f=yawDir(a.heading);
  const float dy=damp(a.v.y,desiredY,heli?4.7f:2.8f,dt);
  a.v=damp(flat(a.v),f*a.speed,heli?3.8f:6.f,dt); a.v.y=dy;
  vec3 next=old+a.v*dt;
  const bool outside=!inPlayableCity(next,5.5f);
  if(outside) {
    next.x=old.x; next.z=old.z; a.v.x=a.v.z=0; a.speed=0;
  }
  auto ground=W.ground(next.x,next.z,std::max(old.y,next.y)+.38f);
  float water=waterY(next.x,next.z); bool wet=water>ground.y+.15f;
  float floorY=wet?water+1.55f:ground.y;
  // Do not turn a cliff into an elevator. A taxiing plane must meet a rising
  // slope continuously; from the air only the solid just under its belly counts.
  if(floorY>old.y+.55f) { next.x=old.x;next.z=old.z;ground=support;water=waterY(old.x,old.z);wet=water>ground.y+.15f;floorY=wet?water+1.55f:ground.y;a.v.x=a.v.z=0;a.speed=0; }
  next.y=std::min(next.y,425.f);
  if(next.y>=425.f) a.v.y=std::min(a.v.y,0.f);
  const bool touch=next.y<=floorY+.04f && a.v.y<=0;
  if(touch || (a.landed && fabsf(next.y-floorY)<.6f)) {
    next.y=floorY; a.v.y=0; a.landed=!wet; a.normal=ground.n;
  } else if(a.landed) a.landed=false;
  if(westOccupied(a,next,a.heading)) {
    // Separate axes: forward into a wall doesn't veto climbing away, and a
    // low ceiling doesn't teleport the craft up onto its roof.
    vec3 vertical{old.x,next.y,old.z};
    if(westOccupied(a,vertical,oldYaw)) { vertical=old; a.v.y=0; }
    next=vertical; a.v.x=a.v.z=0; a.speed=0; a.heading=oldYaw;
    a.landed=!wet && fabsf(next.y-support.y)<.06f && a.v.y<=0;
  }
  a.pose.p=next;
  a.agl=std::max(0.f,next.y-W.ground(next.x,next.z,next.y+.20f).y);
  westPose(a);
}
static bool westDismount(FlightStand &a) {
  if(!a.landed || len(a.v)>2.f) return false;
  const vec3 f=yawDir(a.heading),r{-f.z,0,f.x};
  for(vec3 offset:{r*3.1f,-r*3.1f,f*4.9f,-f*4.9f}) {
    vec3 out=a.pose.p+offset; out.y=Player::floorAt(out,a.pose.p.y+.60f);
    if(fabsf(out.y-a.pose.p.y)>1.25f || !Player::roomAt(out)) continue;
    a.speed=a.rpm=0; a.v={}; a.bank=a.pitch=0; a.pose.piloted=false; westPose(a);
    westPilot=-1; player.toFoot(out,a.heading); player.board=true; return true;
  }
  return false;
}
static bool westFlightInput(const Input &k,float dt) {
  if(westPilot>=0 && (hero.mode!=PM_FLIGHT || hero.dead || hero.busted)) {
    auto &a=westStands[westPilot]; a.reset(); westPilot=-1;
    if(hero.mode==PM_FLIGHT) player.toFoot(Player::freeNear(a.home+vec3{0,0,3.2f},a.home.y+1),a.homeHeading);
  }
  if(westPilot<0) {
    if(!k.hit[K_ENTER]) return false;
    int i=westBoardNear(); if(i<0) return false;
    auto &a=westStands[i];
    if(hero.mode==PM_BOARD) player.leaveBoard();
    player.mode(PM_FLIGHT); hero.veh=-1; player.target=player.nearVeh=-1;
    player.lookBack=player.aiming=false; player.aimW=0; player.plat=-1; player.slide={}; player.hv={};
    a.pose.piloted=true; westPilot=i;
    const auto g=W.ground(a.pose.p.x,a.pose.p.z,a.pose.p.y+.7f);
    if(fabsf(a.pose.p.y-g.y)<1.25f) { a.pose.p.y=g.y; a.normal=g.n; }
    westPose(a);
    gDash.say(a.name(),a.rotorcraft()?"Space to lift. Let go to hover.":"Hold W for the runway roll, then Space to lift.",0x5bcfc3,3);
  } else {
    auto &a=westStands[westPilot]; if(k.hit[K_ENTER]) {
      if(westDismount(a)) return true;
      gDash.hint(a.landed?"Brake to a stop; exit needs clear ground beside you.":"Land before leaving the aircraft.",1.8f);
    }
    westAdvance(a,k,dt);
  }
  auto &a=westStands[westPilot]; hero.p=a.pose.p; hero.v=a.v; hero.yaw=a.heading;
  // Keep the unseen occupant's world joints attached for events and transitions.
  const vec3 delta=a.pose.p+vec3{0,1.10f,0}-player.sk.j[J_PELVIS];
  for(auto &joint:player.sk.j) joint+=delta;
  player.lookBack=k.down[K_V]; return true;
}
static void westFlightWrite(Snap &s) {
  for(int i=0;i<WEST_AIR_MAX;i++) if(!westStands[i].duty) s.aircraft[i]=westStands[i].pose;
}
static void westFlightDraw(const Snap &s,vec3 eye) {
  if(!westFlightPainter) return;
  for(auto &a:s.aircraft) if(a.kind>=0 && len(a.p-eye)<650.f) westFlightPainter(a.kind,a.p,a.q,a.rotor);
}

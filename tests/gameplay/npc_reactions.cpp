// Deterministic isolated checks; uses normal combat, car physics, NPC event and law code.
#include "../../gridlock.cpp"
#include <cstdio>
struct TrafficTest { static void crash() { traffic.crashed(0,DT); } };
static int errors;
static void check(bool yes, const char *what) {
  printf("%s %s\n", yes ? "PASS" : "FAIL", what);
  errors += !yes;
}
static void clean() {
  for (auto &v : cars.v) v.on = false;
  gEvents.now.clear(); gEvents.last.clear();
  for (auto &n : life.npc) n = Life::Npc();
  for(auto &a: police.a) a=Actor();
  std::fill(std::begin(life.ragOf),std::end(life.ragOf),-1);
  std::fill(std::begin(police.ragOf),std::end(police.ragOf),-1);
  life.calling = life.fightT = 0;
  player.target = -1;
}
static Vehicle &car(int k, vec3 at = {0,0,0}, int d = DR_CIVIL) {
  Vehicle &v = cars.v[cars.spawn(k, at, 0, VM_RAIL)];
  v.driver = d; return v;
}
static Skel driver(const Vehicle &c) {
  VehS p;p.kind=c.kind;p.driver=c.driver;p.gen=c.gen;p.p=c.p;p.q=c.q;p.steer=c.steer;p.dent=c.dent;
  p.driverDuck=.6f*smooth(0,.38f,c.driverFlinch);
  return driverSkel(p);
}
static vec3 head(const Vehicle &c) {return driver(c).j[J_HEAD];}
static bool cabinLine(const Vehicle &c,vec3 aim,bool headRegion,vec3 &camera,int wantedSeat=0) {
  for(const auto &g: carArt.window[c.kind]) {
    const vec3 w=c.at(g.a+(g.e+g.f)*(1.f/3));
    const vec3 d=norm(aim-w); const vec3 o=w-d*7.5f;
    float glass=0; int pane=-1; bool h=false;
    int seat=-1;const float t=cabinRay(c,o,d,50.f,glass,pane,&h,&seat);
    if(t<50 && pane>=0 && seat==wantedSeat && h==headRegion && carRay(c,o,d,50)<50) {camera=o;return true;}
  }
  return false;
}
static int eventsOf(int type) {int n=0;for(auto &e:gEvents.now)n+=e.type==type;return n;}
static void shot(vec3 at, vec3 from) {
  player.bullet(from, norm(at-from), 60, .35f, DR_PLAYER, -1);
}
static void folk(int i, vec3 p, float guts) {
  auto &n = life.npc[i]; n.on = true; n.p = p; n.id = i; n.guts = guts;
}
int main() {
  setvbuf(stdout,nullptr,_IONBF,0);
  puts("fixture: setup");
  gMap.build();
  life.net.build();
  W.cell.resize(W.GX * W.GZ); W.rcell.resize(W.GX * W.GZ);
  gDents.init();
  for (int k = 0; k < VK_SPORTBIKE; k++) {
    CarModel m;
    CarBuild(k, 1, CarBuild::defOf(k), m).build();
    m.body = CarArt::road(m.body, VEH[k].wheelR);
    for (auto &a : m.part) a = CarArt::road(a, VEH[k].wheelR);
    carArt.captureCabin(k, m);
  }
  hero.p = {-10,0,0};
  for (int kind = 0; kind < VK_SPORTBIKE; kind++) {
    clean();
    Vehicle &c = car(kind);
    vec3 at = head(c);
    vec3 cam{};
    const bool visible=cabinLine(c,at,true,cam);
    if(visible) shot(at,cam);
    printf("cabin %d visible=%d hp=%.2f windowTri=%zu shellTri=%zu\n",kind,visible,c.driverHp,carArt.window[kind].size(),carArt.shell[kind].size());
    check(visible && c.driverDisabled(), "one direct hit to rendered driver head through visible glass in this model");
  }
  for(int model: {VK_CAB,VK_POLICE,VK_BUS}) {
    clean();auto &v=car(model);v.lights&=~VL_TAXI;
    int slot=-1;
    for(int k=0;k<256&&slot<0;++k,++v.gen)
      for(int q=1;q<16;++q)if(reactionSeatPresent(v,q)){slot=q;break;}
    --v.gen;
    vec3 cam{};bool seen=false;vec3 pt{};
    if(slot>=0){pt=v.at(passengerPose(v,slot).j[J_HEAD]);seen=cabinLine(v,pt,true,cam,slot);}
    if(seen)shot(pt,cam);
    check(seen && (v.passengerDown&(1u<<slot)) && v.driverHp==.68f && !v.driverDisabled() && gDash.passengerCue && gDash.driverStopped,
          "visible non-driver passenger takes a single head hit without disabling the driver");
    int before=eventsOf(EV_VEH_ATTACK);if(seen)shot(pt,cam);
    check(eventsOf(EV_VEH_ATTACK)==before,"downed passenger does not emit another hit event");
    static Snap seatFrame;cars.write(seatFrame);
    check(seatFrame.veh_[v.id].passengerDown==v.passengerDown,"seated passenger state is included in replay");
  }
  for(int model=VK_SPORTBIKE;model<VK_N;++model) {
    clean();auto &v=car(model);const auto snap=bikeSnap(v);const auto look=driverLook(snap);
    const auto pose=riderSkel(snap,look,model==VK_BMX?.5f:0.f);
    auto h=pose.j[J_HEAD]; shot(h,h+vec3{0,6,0});
    check(v.driver==DR_NONE && gDash.driverStopped && life.tally()==1 && eventsOf(EV_VEH_ATTACK)==1,
          "mounted NPC head follows bike pose, produces one defeated rider and an available bike");
    shot(h,h+vec3{0,6,0});
    check(life.tally()==1 && eventsOf(EV_VEH_ATTACK)==1,"already defeated rider cannot be spawned or reported twice");
  }
#ifdef GRIDLOCK_DOOR_POSE_API
  {
    clean();doorLedger.events.clear();float t0=gTime;gTime=10;
    auto &v=car(VK_SEDAN);int foot=alightLife(v,0,1);v.driver=DR_NONE;
    gTime+=.69f;
    vec3 hd{};int owner=-1;bool into=false;Skel shape;
    const bool posed=currentDoorHead(v,0,hd,owner,into,&shape);
    bool ghost=true;if(foot>=0)(void)player.hitPose(foot,&ghost);
    check(foot>=0 && owner==foot && posed && !into && !ghost,"walking endpoint hidden during the door transfer");
    if(posed)shot(hd,hd+vec3{0,6,0});
    check(foot>=0 && life.npc[foot].hp<=0 && life.npc[foot].rag>=0 && eventsOf(EV_PED_HIT)==1 &&
          !currentDoorHead(v,0,hd,owner,into), "hit on actual animated exit head resolves once and interrupts the transfer");
    if(foot>=0 && life.npc[foot].rag>=0)
      check(len(life.rag[life.npc[foot].rag].p[J_HEAD]-shape.j[J_HEAD])<.01f,"departing actor rag starts at the same rendered head position");
    doorLedger.events.clear();gTime=t0;
  }
#endif
  puts("fixture: fitted driver, disabled vehicle and reactions");
  clean();
  auto &c=car(VK_SEDAN); vec3 at=driver(c).j[J_CHEST],from{};
  bool vis=cabinLine(c,at,false,from);
  if(vis) shot(at,from);
  check(vis && c.health==1 && c.driverHp>0 && c.driverHp<.68f && !c.driverDisabled() && c.broken!=0,
        "glass transmits body damage without one-shot or car HP loss");
  const float road=W.ground(0,0,20).y;c.p.y=road; c.v={12,0,0};
  at=head(c);vis=cabinLine(c,at,true,from);
  if(vis)shot(at,from);
  check(vis && c.driverDisabled() && gDash.driverStopped,"head hit after driver flinch follows rendered pose");
  bool honked=false,steered=false,coasted=false,braked=false,leaked=false;float z0=c.p.z,zs=0,dist=0;vec3 p0=c.p;
  static Snap impactFrame; cars.write(impactFrame);
  const float firstSeatPose=impactFrame.veh_[c.id].driverDuck;
  for(int i=0;i<960;++i) {
    // The full game advances its shared animation clock once per physics tick.
    gTime+=DT; c.in.thr=1; cars.step(DT);
    honked|=!!(c.lights&VL_HORN);steered|=fabsf(c.steer)>.025f;
    coasted|=c.coastAge<.8f && c.in.brk<.32f && len(c.v)>4;
    braked|=c.coastAge>1.8f && c.in.brk>.8f;leaked|=c.in.thr!=0;zs=std::max(zs,fabsf(c.p.z-z0));
    dist=std::max(dist,len(flat(c.p-p0)));
  }
  printf("moving aftermath: span=%.2f side=%.2f displacement %.2f lateral %.2f terminal speed %.3f horn=%d steering=%d\n",c.coastSpan,c.coastSide,dist,zs,len(c.v),honked,steered);
  check(honked && steered && coasted && braked && !leaked && zs>.3f && dist>4,
        "moving driver loss produces audible horn state, physical lateral drift and a finite braking phase");
  check(len(c.v)<.6f && !c.engine && !c.in.horn && c.mode!=VM_RAIL && !c.locked && eventsOf(EV_HORN)==1,
        "car eventually stops and unlocks with one onset, no stuck horn");
  static Snap frame; cars.write(frame);
  check(firstSeatPose<.99f && frame.veh_[c.id].driverDuck>.99f,"replay records the continuous transition into the disabled driver posture over real simulation time");
  const int cid=c.id;c.driver=DR_PLAYER; c.in=VehCtl();c.in.thr=.5f; cars.step(DT);
  check(c.on && c.id==cid && c.coastAge<0 && c.driverHp>0 && !c.in.horn && c.in.thr>.4f && c.engine,
        "new player driver regains ordinary controls and doesn't inherit reaction");
  clean();
  auto &still=car(VK_SEDAN,{0,road,0});still.driverHp=0; const vec3 park0=still.p;
  for(int i=0;i<360;++i){still.in.thr=1;cars.step(DT);}
  check(still.coastSpan==0 && !still.in.horn && len(flat(still.p-park0))<.3f && still.in.hand,"stationary cars do not gain speed after a driver is disabled");
  clean();
  auto &roof = car(VK_SEDAN); at = head(roof); shot(at,{at.x,6,at.z});
  check(roof.driverHp == .68f && roof.health < 1, "roof hit damages body but does not pass to NPC");
  auto &empty = car(VK_SEDAN,{0,0,8},DR_NONE); at=head(empty); shot(at,{10,at.y,at.z});
  check(empty.driverHp == .68f && empty.health < 1, "unoccupied car has no phantom hit");
  clean();
  auto &shielded = car(VK_SEDAN); at=head(shielded); from={10,at.y,at.z};
  Solid wall{}; wall.t=SOL_BOX; wall.cx=4.2f; wall.cz=at.z; wall.cs=1; wall.hx=.15f; wall.hz=.8f; wall.y0=0; wall.ya=wall.yb=3;
  W.sol.push_back(wall); W.mark.push_back(0);
  for(int z=W.cz(wall.cz-1);z<=W.cz(wall.cz+1);z++)
    for(int x=W.cx(wall.cx-1);x<=W.cx(wall.cx+1);x++) W.cell[z*W.GX+x].push_back(0);
  shot(at,from);
  check(shielded.health==1 && shielded.driverHp==.68f, "nearer world wall shields window and driver");
  for(auto &cell:W.cell) cell.clear();
  W.sol.clear(); W.mark.clear();
  auto &blocker=car(VK_SEDAN,{5.5f,0,0},DR_NONE);
  shot(at,from);
  check(blocker.health<1 && shielded.driverHp==.68f, "nearest car takes impact without hitting a driver behind it");
  clean();
  auto &bat=car(VK_SEDAN); while(StreetGunSound::trait(bat.gen,0xbac233u)>=.075f) ++bat.gen; hero.p={bat.s().half.x+.7f,0,0}; hero.yaw=PI; player.clip=&CL_BAT; player.blow();
  check(bat.health < 1 && bat.attackT > 0 && !bat.attackGun, "real bat strike triggers vehicle awareness");
  traffic.ag.resize(1);
  auto &a=traffic.ag[0]; a=Traffic::Agent(); a.on=true; a.car=bat.id; a.gen=bat.gen; a.kind=VK_SEDAN; a.st=Traffic::T_HIT; a.tm=1; traffic.slot[bat.id]=bat.gen;
  TrafficTest::crash();
  check(bat.driver == DR_NONE && !a.on && life.tally()==1, "a timid stopped driver can still leave after bodywork is struck");
  clean();
  auto &parked=car(VK_SEDAN,{0,0,0},DR_NONE); parked.mode=VM_PARKED;
  hero.p={parked.s().half.x+.7f,0,0}; hero.yaw=PI;
  folk(0,{7,0,2},.8f); folk(1,{110,0,2},.8f);
  player.blow(); gEvents.flip(); life.hear(DT,false);
  check(parked.attackT>0 && life.npc[0].react>.5f && life.npc[1].react==0 && parked.driver==DR_NONE, "parked-car damage startles actual nearby witnesses, not a fictional owner");
  // Actual character poses: not a world-height strip. No extra damage or crime pulse on a downed actor.
  clean(); folk(0,{0,0,0},.8f); auto &n=life.npc[0]; n.hp=1.3f;n.look.scale=1.12f;
  auto sk=player.hitPose(0); at=sk.j[J_HEAD]; shot(at,at+vec3{0,0,7});
  check(n.hp<=0 && n.rag>=0 && eventsOf(EV_PED_HIT)==1,"one head hit drops even a full-health scaled civilian exactly once");
  shot(at,at+vec3{0,0,7});
  check(eventsOf(EV_PED_HIT)==1,"repeated shot at same disabled civilian cannot issue another damage/crime event");
  clean(); folk(0,{0,0,0},.8f); at=player.hitPose(0).j[J_CHEST];shot(at,at+vec3{0,0,7});
  check(fabsf(life.npc[0].hp-.65f)<.001f&&eventsOf(EV_PED_HIT)==1,"body shot retains ordinary weapon damage");
  clean(); folk(0,{0,0,0},.8f); life.npc[0].mode=Life::M_COWER;life.npc[0].a=.55f;
  at=player.hitPose(0).j[J_HEAD];shot(at,at+vec3{0,5,0});
  check(life.npc[0].hp<=0&&eventsOf(EV_PED_HIT)==1,"cowering NPC head follows pose and supports vertical screen rays");
  clean(); auto &cop=police.a[0];cop.on=true;cop.hp=2.2f;cop.p={0,0,0};cop.role=AR_SWAT;cop.look.scale=.95f;
  auto &mirror=life.npc[NPC_N];mirror.on=true;mirror.p=cop.p;
  at=player.hitPose(NPC_N).j[J_HEAD];shot(at,at+vec3{0,0,6});
  check(cop.out && cop.hp<=0 && eventsOf(EV_PED_HIT)==1,"armored law actor head hit uses real actor HP/pose");
  clean(); folk(0,{0,0,0},.5f); folk(1,{0,0,-1.2f},.6f);
  at=player.hitPose(0).j[J_HEAD];shot(at,at+vec3{0,0,7});
  check(life.npc[0].hp<=0 && life.npc[1].hp==1 && eventsOf(EV_PED_HIT)==1,"only front NPC receives a collinear hit");
  clean();
  folk(0,{3,0,2},.8f); folk(1,{4,0,1.5f},.12f); folk(2,{130,0,1.5f},.8f); folk(3,{2,13,1.5f},.8f); folk(4,{4,0,5},.12f);
  life.npc[4].puppet=true; hero.weapon=WP_PISTOL; hero.ammo[WP_PISTOL]=8; hero.p={0,0,0};
  player.sk.j[J_HAR]={0,1.25f,0}; player.aimDir={1,0,0}; player.aimAt={40,1.33f,0}; player.shoot(); gEvents.flip(); life.hear(DT,false);
  check(life.npc[0].mode==Life::M_FLEE && life.npc[1].mode==Life::M_COWER, "real shot immediately scatters and cowers nearby crowd");
  check(life.npc[2].mode==Life::M_WALK && life.npc[3].mode==Life::M_WALK && life.npc[4].mode==Life::M_WALK, "distant, vertically separated and scripted NPCs unaffected");
  clean();
  police.clear(); police.cap=5; hero.p={2,0,0}; police.crime(.5f,2,hero.p,false);
  check(!police.wanted() && police.calls.empty(), "unwitnessed damage does not automatically make player wanted");
  folk(0,{9,0,2},.8f); police.crime(.5f,2,{2,0,0},false);
  check(!police.wanted() && police.calls.size()==1, "civilian witness calls instead of eye tracking");
  hero.p={160,0,0}; police.watch(5.1f);
  check(police.wanted() && police.last.x==2 && gDash.search, "delayed report remembers reported location, not actual player position");
  police.clear(); hero.heat=1; hero.p={0,0,0}; police.watch(DT); hero.p={350,0,0};
  for(int i=0;i<1200;i++) police.watch(DT);
  check(police.wanted() && gDash.search && gDash.searchT>.3f && gDash.searchT<1, "search persists at least ten seconds outside known area");
  police.spotted();
  check(!gDash.search && gDash.searchT==0 && police.last.x==350, "genuine resighting resets timer and moves search center");
  for(int i=0;i<38*120;i++) police.watch(DT);
  check(!police.wanted() && !gDash.search, "undiscovered stationary player inside search area eventually loses heat");
  return errors ? 1 : 0;
}


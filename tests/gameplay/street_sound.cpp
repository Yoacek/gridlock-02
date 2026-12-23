// Deterministic native gameplay integration: not an audio-mixer mock, no real save/profile access.
#define WinMain GridlockUnusedGuiEntry
#include "../../gridlock.cpp"
#include <cstdio>
static int errors=0, checks=0;
static void check(bool ok,const char *label) {++checks; errors+=!ok;printf("%s %s\n",ok?"PASS":"FAIL",label);}
static bool reacting(const Life::Npc &n) {return n.mode==Life::M_FLEE||n.mode==Life::M_COWER||n.pendingFlinch>=0;}
struct TrafficTest {
  static void init() {
    gMap.build();life.net.build();streets.init();
    W.cell.resize(W.GX*W.GZ);W.rcell.resize(W.GX*W.GZ);
    gDents.init();police.init();for(int i=0;i<VEH_MAX;i++)cars.v[i].id=i;
    traffic.survey();traffic.ag.resize(Traffic::AG);traffic.cell.assign(1024,-1);traffic.ready=true;
  }
  static void grid() {traffic.sort();traffic.obstacles();}
  static void clear() {
    for(auto&a:traffic.ag)a=Traffic::Agent();
    for(auto&v:cars.v)v.on=false; for(auto&n:life.npc)n=Life::Npc();for(auto&f:life.fig)f=Life::Fig();
    for(auto&n:police.a)n=Actor();for(auto&u:police.u)u=Squad();police.heli=Chopper();
    for(auto&i:life.ragOf)i=-1;
    gEvents.now.clear();gEvents.last.clear();doorLedger.events.clear();life.calls.clear();life.fightT=life.calling=0;
    for(auto&i:traffic.slot)i=0;traffic.cabGen=0;traffic.cabNext.clear();
    hero.mode=PM_FOOT;hero.veh=-1;hero.p={300,0,180};hero.v={};hero.dead=hero.busted=false;hero.aim=0;
    hero.hp=1;police.clear();police.tick=1;police.shooters=0;life.me=hero.p;traffic.clock_=gTime=20;
    traffic.tick=1;life.tick=1;grid();
  }
  static void listen(){traffic.hear(hero.p);}
  static int straight() {
    for(int i=0;i<(int)gMap.lane.size();++i) {
      auto&l=gMap.lane[i];if(!l.link && l.len>105 && !traffic.geo[i].shut && traffic.geo[i].line && !l.next.empty() && fabsf(l.p.front().y)<1 && !inRiver(l.p[0].x))return i;
    }
    return -1;
  }
  static Traffic::Agent& setup(int i,int id,float s,uint32_t gen=5521,int kind=VK_SEDAN) {
    auto&a=traffic.ag[i];a=Traffic::Agent();a.on=true;a.kind=(uint8_t)kind;a.gen=gen;a.s=s;a.plan[0]=id;
    a.A=2.3f;a.head=1.3f;a.pace=1;a.off=1.1f;a.drv=DR_CIVIL;a.rude=.27f;
    if(id>=0){traffic.extend(a,0);traffic.stand(a);}return a;
  }
  static Vehicle& seat(Traffic::Agent&a) {
    auto&v=cars.v[cars.spawn(a.kind,a.p,atan2f(a.dir.z,a.dir.x),VM_RAIL)];
    a.car=v.id;v.gen=a.gen;traffic.slot[a.car]=a.gen;v.driver=a.drv;
    traffic.sync((int)(&a-traffic.ag.data()),0);return v;
  }
  static void driveTick(int i) {
    traffic.clock_=gTime+=DT;traffic.tick++;grid();traffic.think(i);traffic.move(i,DT);traffic.sync(i,DT);
  }
  static void think(int i){grid();traffic.think(i);}
  static void recover(int i,float dt){traffic.crashed(i,dt);}
  static int red(int i) {
    for(int id=0;id<(int)gMap.lane.size();++id){
      const auto&l=gMap.lane[id];
      if(l.link||l.len<30||l.next.empty()||traffic.geo[id].shut||l.p[0].y>2||!gMap.node[gMap.lane[l.next[0]].n0].signal)continue;
      auto&a=setup(i,id,l.len-4,8702);if(a.plan[1]<0)continue;
      const auto&q=gMap.lane[a.plan[1]];
      for(int t=0;t<120;t++){
        if(gMap.light(q.n0,q.phase,float(t))!=SG_RED ||gMap.light(q.n0,q.phase,float(t+7))!=SG_RED)continue;
        a.s=l.len-traffic.noseOf(a)-a.off-traffic.geo[id].early-.04f;
        traffic.clock_=gTime=float(t);traffic.stand(a);grid();traffic.think(i);
        if(a.why=='l' && fabsf(a.want)<.02f)return id;
      }
    }return -1;
  }
};
static Life::Npc& ped(int i,vec3 p,float guts) {
  auto&n=life.npc[i]; n=Life::Npc();n.id=1000+i;n.p=n.goal=n.home=p;n.gy=p.y;n.guts=guts;n.on=true;n.lk=gWardrobe.put(n.look);return n;
}
static void wallAt(vec3 p,float width=.4f) {
  Solid box{}; box.t=SOL_BOX;box.cs=1;box.cx=p.x;box.cz=p.z;box.hx=box.hz=width;box.y0=p.y-1;box.ya=box.yb=p.y+3;
  const int ix=(int)W.sol.size();W.sol.push_back(box);W.mark.push_back(0);
  for(int z=W.cz(p.z-width-1);z<=W.cz(p.z+width+1);z++)
    for(int x=W.cx(p.x-width-1);x<=W.cx(p.x+width+1);x++)W.cell[z*W.GX+x].push_back(ix);
}
static void cleanWalls(){for(auto&v:W.cell)v.clear();W.sol.clear();W.mark.clear();}
static Event single(int by,int who) {
  int n=0;Event found{};for(const auto&e:gEvents.now)if(e.type==EV_SHOT){++n;found=e;}
  check(n==1 && found.by==by && found.who==who,"native source emits exactly one sound with its own owner");
  return found;
}
static void feed(vec3 p,int by=DR_GANG,int who=NPC_N) {
  gEvents.push(EV_SHOT,p,1.f,who,by);gEvents.flip();life.hear(DT,false);TrafficTest::listen();police.hear();
}
static void roles(){
  for(int role:{AR_THUG,AR_COP,AR_SWAT}) {
    TrafficTest::clear();const vec3 src={1,0,3};
    auto &shooter=police.a[0];shooter.on=true;shooter.p=src;shooter.weapon=role==AR_SWAT?WP_SMG:WP_PISTOL;shooter.role=role;shooter.yaw=0;
    ped(0,src+vec3{3,0,5},.86f);ped(1,src+vec3{4,0,-6},.04f);ped(2,hero.p+vec3{3,0,5},.1f);
    police.shoot(0);auto e=single(role==AR_THUG?DR_GANG:DR_COP,NPC_N);gEvents.flip();life.hear(DT,false);police.hear();
    check(len(e.p-src)<3 && life.npc[0].mode==Life::M_FLEE && life.npc[1].mode==Life::M_COWER && !reacting(life.npc[2]),"actual non-player firing scatters the local block, not the block around the player");
    check(!police.wanted() && police.calls.empty() && police.armed==0 && life.calls.empty(),"non-player firing is not a player offence or player sighting");
  }
  TrafficTest::clear();auto &witness=ped(0,{1,0,8},.99f);const vec3 chest=player.hitPose(0).j[J_CHEST];
  player.bullet(chest+vec3{0,0,5},{0,0,-1},10,.14f,DR_GANG,NPC_N);gEvents.flip();police.hear();
  check(witness.by==DR_GANG && witness.rag>=0 && !police.wanted() && police.calls.empty(),"an NPC-caused accidental hit retains its source through civilian recovery; no player blame");
  for(int w:{WP_PISTOL,WP_SMG,WP_RIFLE,WP_RPG}) {
    TrafficTest::clear();hero.p={0,0,0};hero.weapon=w;hero.ammo[w]=4;
    player.sk.j[J_HAR]={0,1.3f,0};player.aimDir={1,0,0};player.aimAt={80,1.4f,0};
    player.shoot();single(DR_PLAYER,-1);gEvents.flip();police.hear();
    check(police.armed>9,"the player-originated event still reaches the normal law subscriber");
  }
  for(int law=0;law<2;law++) {
    TrafficTest::clear();auto &v=cars.v[cars.spawn(law?VK_POLICE:VK_SEDAN,{0,0,0},0,VM_SIM)];
    v.driver=law?DR_COP:DR_GANG;v.mission=true;
    auto&h=cars.v[cars.spawn(VK_SEDAN,{2,0,12},0,VM_SIM)];h.driver=DR_PLAYER;hero.mode=PM_CAR;hero.veh=h.id;hero.v=h.v={5,0,0};hero.p=h.p;hero.heat=law?3:0;
    auto&m=police.u[0];m.on=true;m.law=law;m.car=v.id;m.gen=v.gen;m.crew=2;m.weapon=WP_PISTOL;m.task=Squad::CHASE;m.fire=0;
    ped(0,{-5,0,-3},.86f);police.drive(0,DT);auto e=single(law?DR_COP:DR_GANG,v.id);
    float heat=hero.heat;gEvents.flip();life.hear(DT,false);police.hear();
    check(reacting(life.npc[0]) && hero.heat==heat && police.armed==0 && len(e.p-v.p)<4,"gameplay squad passenger fires locally without new blame");
  }
  TrafficTest::clear();hero.p={13,0,4};hero.heat=5;auto&h=police.heli;
  h.on=true;h.p={0,26,0};h.hp=1;h.think=10;h.via={0,27,0};h.beam=hero.p;h.fire=0;
  ped(0,{4,0,-2},.8f);ped(1,{180,0,0},.2f);
  police.fly(DT);auto e=single(DR_COP,StreetGunSound::AIR);
  gEvents.flip();life.hear(DT,false);police.hear();
  check(StreetGunSound::strength(e,life.npc[0].p+vec3{0,1.4f,0})>.35f && reacting(life.npc[0]) && !reacting(life.npc[1]) && police.armed==0 && hero.heat==5,"actual airborne report is heard on the street below without new blame");
}
static void people(){
  TrafficTest::clear();Event e{EV_SHOT,{-12,1.35f,0},1,NPC_N,DR_GANG};
  vec3 close={2,1.35f,0},far={68,1.35f,0};const float nearStrength=StreetGunSound::strength(e,close),farStrength=StreetGunSound::strength(e,far);
  wallAt({-5,0,0},1);const float muffled=StreetGunSound::strength(e,close);
  check(muffled>0 && muffled<nearStrength*.7f && farStrength<nearStrength*.4f && StreetGunSound::strength(e,{200,0,0})==0,"acoustic attenuation: nearby, screened, distant and out-of-range");
  Event notAShot=e;notAShot.type=EV_HORN;
  check(StreetGunSound::strength(notAShot,close)==0 && StreetGunSound::strength(e,{2,15,0})<.12f,"unrelated noises and separate ground floors do not scatter the crowd");
  auto&n=ped(0,{2,0,0},.8f);feed(e.p);
  check(n.dread>0 && n.pendingFlinch==0 && !W.clear(e.p,close),"a nearby pedestrian hears through a wall without eye contact");
  for(int i=0;i<105;i++){gTime+=DT;life.tick++;life.person(0,DT,false);}
  check(n.mode==Life::M_FLEE,"a muffled delayed flinch grows into a run on the native AI clock");
  cleanWalls();TrafficTest::clear();
  int modes[36]={};for(int i=0;i<36;i++)ped(i,{float(i%6)-3,0,3.f+float(i/6)},(i+.5f)/36.f);
  auto&door=ped(36,{2,0,2},.05f);door.doorUntil=gTime+2;auto&script=ped(37,{3,0,2},.1f);script.puppet=true;
  feed({0,1.3f,0});int run=0,duck=0;float fuss=life.npc[0].fuss;vec3 from=life.npc[0].from;
  for(int i=0;i<36;i++){modes[i]=life.npc[i].mode;run+=modes[i]==Life::M_FLEE;duck+=modes[i]==Life::M_COWER;}
  bool stable=true;for(int f=0;f<18;f++){gTime+=.02f;feed({-3.f+f*.23f,1.3f,0});for(int i=0;i<36;i++)stable&=life.npc[i].mode==modes[i];}
  printf("CROWD %d ran %d ducked\n",run,duck);
  check(run>=10&&duck>=8&&run+duck==36,"individual temperaments produce visibly mixed reactions at the same event");
  check(stable && len(life.npc[0].from-from)<.001f && life.npc[0].fuss==fuss,"a burst does not reroll, redirect or restart committed reactions every frame");
  check(!reacting(door)&&!reacting(script),"scripted and mid-door-transfer actors retain ownership");
  TrafficTest::clear();bool sheltered=false,settled=false,continuous=true;
  for(int id=0;id<(int)life.net.link.size() && !sheltered;id+=2) {
    const auto &l=life.net.link[id];if(l.kind!=WalkNet::SIDE||l.len<24||fabsf(l.p.y)>.6f)continue;
    const vec3 p=life.spot(l,l.len*.5f,0),side=Life::side(l.d),from=p-side*10+vec3{0,1.35f,0};
    if(inRiver(p.x)||fabsf(terrainY(p.x,p.z)-p.y)>1) continue;
    auto&n=ped(0,p,.04f);n.link=id;
    wallAt(p+l.d*1.9f-side*5,.40f);
    gEvents.last={{EV_SHOT,from,1,NPC_N,DR_GANG}};life.hear(DT,false);
    sheltered=n.toShelter; if(sheltered) {
      const vec3 target=n.goal, start=n.p;vec3 prev=start;life.me=start+vec3{42,0,30};
      for(int f=0;f<260&&n.mode!=Life::M_COWER;f++){gTime+=DT;life.tick++;life.person(0,DT,false);continuous&=len(n.p-prev)<.25f;prev=n.p;}
      settled=n.mode==Life::M_COWER && len(flat(n.p-start))>1.0f && len(flat(n.p-target))<.8f && !W.clear(from,n.p+vec3{0,.9f,0});
    }
    cleanWalls();
  }
  check(sheltered&&settled&&continuous,"a shelter-seeking pedestrian physically walks to a screened sidewalk patch then crouches");
  TrafficTest::clear();int id=0;while(id<(int)life.net.link.size()&&life.net.link[id].len<16)id++;
  auto &fg=life.fig[0];fg.id=42;fg.link=id;fg.s=life.at(id).len*.45f;const auto&l=life.at(id);vec3 p=life.spot(l,fg.s,0);
  const vec3 source=p+l.d*6+vec3{0,1.4f,0};feed(source);
  check((fg.kit&Life::FG_RUN)&&fg.link==l.rev&&len(life.spot(life.at(fg.link),fg.s,fg.lat)-p)<.01f,"distant pedestrian LOD turns away continuously instead of walking through the incident");
}
static void driving(){
  TrafficTest::clear();const int lane=TrafficTest::straight();check(lane>=0,"native road fixture has a clear long road");if(lane<0)return;
  auto drive=[&](bool scared){
    TrafficTest::clear();auto&a=TrafficTest::setup(0,lane,20);auto&v=TrafficTest::seat(a);
    hero.p=a.p+vec3{0,0,150};const float start=a.s;const vec3 src=a.p-a.dir*4+vec3{0,1.3f,0};
    if(scared)feed(src);vec3 last=a.p;float biggest=0;
    for(int f=0;f<270;f++){TrafficTest::driveTick(0);biggest=std::max(biggest,len(a.p-last));last=a.p;}
    check(a.on && v.driver==DR_CIVIL && v.mode==VM_RAIL && biggest<.23f,"driver stays seated and follows the road continuously");
    return std::pair<float,float>{a.s-start,a.v};
  };
  auto normal=drive(false),urgent=drive(true);printf("OPEN ROAD 2.25s: normal %.2fm / %.2fm/s; alarm %.2fm / %.2fm/s\n",normal.first,normal.second,urgent.first,urgent.second);
  check(urgent.first>normal.first*1.40f&&urgent.second>normal.second*1.40f,"panic visibly increases initial acceleration, not only the eventual speed cap");
  TrafficTest::clear();int sign=TrafficTest::red(0);check(sign>=0,"found actual occupied-red-phase stop line");
  if(sign>=0) {
    auto &a=traffic.ag[0];const float start=a.odo;for(int f=0;f<90;f++)TrafficTest::driveTick(0);
    float held=a.odo-start;const vec3 source=a.p-a.dir*6+vec3{0,1.25f,0};feed(source);
    const int connector=a.plan[1]; bool entered=false;
    for(int f=0;f<390;f++){TrafficTest::driveTick(0);if(a.plan[0]==connector && gMap.light(gMap.lane[connector].n0,gMap.lane[connector].phase,gTime)==SG_RED)entered=true;}
    printf("RED: normal %.2fm, alarm %.2fm, entered=%d\n",held,a.odo-start-held,entered);
    check(held<.10f&&a.odo-start-held>3&&a.panic>0&&entered,"civilian crosses the stop line into an unoccupied intersection while the actual signal is still red");
  }
  TrafficTest::clear();auto&a=TrafficTest::setup(0,lane,30,5521,VK_CAB);auto&v=TrafficTest::seat(a);v.lights&=~VL_TAXI;
  const int passenger=2+(seatStyle(v.gen)>>6&1);const bool occupied=seatedNpc(v,passenger);
  const vec3 source=a.p-a.dir*3+vec3{0,1,0};const uint32_t gen=a.gen;feed(source);int route[4];std::copy(a.plan,a.plan+4,route);const vec3 fear=a.fear;
  for(int i=0;i<20;i++){gTime+=.02f;feed(source+vec3{float(i)*.12f,0,0});}
  check(occupied&&seatedNpc(v,passenger)&&a.on&&a.gen==gen&&a.panic>0&&v.driverFlinch>0&&!v.passengersOut&&life.tally()==0&&len(a.fear-fear)==0&&std::equal(a.plan,a.plan+4,route),"occupied cab braces without ejecting its seats or changing its route every round");
  // A stopped car ahead is still an obstacle, even when the signal no longer holds the panicked driver.
  auto &lead=TrafficTest::setup(1,lane,a.s+VEH[a.kind].half.x*2+1.25f,8800);lead.v=0;a.v=4.5f;
  TrafficTest::think(0);check(a.want<0&&a.cd[0]<4,"panic still brakes for the vehicle ahead");
  lead.on=false; a.v=0;
  for(int i=0;i<2000&&a.panic>0;i++){a.want=0;traffic.clock_=gTime+=DT;TrafficTest::driveTick(0);}
  check(a.panic<=0,"quiet ends the panic episode");
  TrafficTest::clear();auto&cab=TrafficTest::setup(0,lane,24,660,VK_CAB);auto&vc=TrafficTest::seat(cab);
  traffic.cabGen=cab.gen;cab.halt=Traffic::H_FARE;cab.haltLane=lane;
  auto&cop=TrafficTest::setup(1,lane,34,661,VK_POLICE);cop.drv=DR_COP;
  auto&job=TrafficTest::setup(2,lane,44,662);auto&jv=TrafficTest::seat(job);jv.mission=true;
  auto&slump=TrafficTest::setup(3,lane,50,663);auto&sv=TrafficTest::seat(slump);sv.driverHp=0;
  auto&distant=TrafficTest::setup(4,lane,56,664);distant.p.x+=160;
  auto&offlane=TrafficTest::setup(5,lane,60,665);auto&iv=TrafficTest::seat(offlane);iv.gen++; // recycled slot
  feed(cab.p+vec3{0,1.35f,1});
  check(cab.panic==0&&cab.halt==Traffic::H_FARE&&vc.driverFlinch==0&&cop.panic==0&&job.panic==0&&slump.panic==0&&distant.panic==0&&offlane.panic==0,"reserved taxi, patrol, mission, disabled, distant and recycled slots are untouched");
  TrafficTest::clear();auto&moving=TrafficTest::setup(0,lane,28);moving.v=8.f;auto&shell=TrafficTest::seat(moving);
  const vec3 oldp=shell.p,oldv=shell.v, body=shell.at({0,shell.s().cy,0});
  // A cosmetic shell hit does not make the normal road controller abandon its moving car.
  player.bullet(body+vec3{0,6,0},{0,-1,0},10,.2f,DR_GANG,NPC_N);
  gEvents.flip();TrafficTest::listen();TrafficTest::driveTick(0);
  check(shell.health<1 && shell.attackGun && moving.panic>0 && shell.driver==DR_CIVIL && shell.mode==VM_RAIL &&
        len(shell.p-oldp)<.2f && dot(shell.v,oldv)>61,"a moving roadworthy car with a superficial body hit keeps rolling in the same lane and accelerates, without a brake/teleport reset");
  TrafficTest::clear();auto&direct=TrafficTest::setup(0,lane,40);auto&dc=TrafficTest::seat(direct);dc.attackGun=true;dc.attackT=2.8f;dc.mode=VM_SIM;direct.st=Traffic::T_HIT;
  gEvents.last={{EV_VEH_ATTACK,dc.p,1,dc.id,DR_GANG,dc.gen}};TrafficTest::listen();
  const vec3 before=dc.p;for(int f=0;f<100&&direct.st!=Traffic::T_DRIVE;f++){gTime+=DT;TrafficTest::recover(0,DT);dc.attackT-=DT;}
  check(direct.on&&dc.driver==DR_CIVIL&&direct.st==Traffic::T_DRIVE&&direct.panic>0&&!dc.passengersOut&&life.tally()==0&&len(flat(dc.p-before))<.25f,"a viable directly damaged car keeps the occupants and rejoins in place before escaping");
}
int main(){
  setvbuf(stdout,nullptr,_IONBF,0);TrafficTest::init();roles();people();driving();
  printf("RESULT checks=%d failures=%d\n",checks,errors);return errors?1:0;
}


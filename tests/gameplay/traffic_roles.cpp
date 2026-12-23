// GRIDLOCK '02: exercise the actual traffic curb, AI controllers and door seat transfers. No user save or window.
#include "../../gridlock.cpp"
#include <cstdio>
struct TrafficTest {
 static void ck(bool ok,const char* msg){printf("%s %s\n",ok?"PASS":"FAIL",msg);if(!ok)throw std::runtime_error(msg);}
 static int lane;
 static vec3 city(float s,vec3* d=nullptr) {return gMap.at(lane,s,d);}
 static void reset() {
  cabRide.clear();doorLedger.events.clear();for(auto&c:cars.v)if(c.on)cars.remove(c.id);
  for(auto&a:police.a)a=Actor();for(auto&u:police.u)u=Squad();
  for(auto&n:life.npc)n=Life::Npc();for(auto&a:traffic.ag)a=Traffic::Agent();
  std::fill(traffic.slot,traffic.slot+VEH_MAX,0u);traffic.sort();traffic.ob.clear();gEvents.now.clear();gEvents.last.clear();
  hero.dead=hero.busted=false;hero.heat=0;hero.veh=-1;hero.mode=PM_FOOT;hero.p=city(68);hero.v={};player.target=-1;
  police.unseen=0;police.tick=1;police.known=0;gTime+=15.f;
 }
 static int car(int kind,int driver,float at) {
  vec3 d;auto p=city(at,&d);int id=cars.spawn(kind,p,atan2f(d.z,d.x),VM_SIM);
  auto&c=cars.v[id];c.driver=driver;c.engine=true;c.v={};return id;
 }
 static int agent(int kind,float s) {
  auto temp=hero.p;hero.p=city(s)+vec3{55,0,45};bool ok=traffic.put(lane,s,true,kind);hero.p=temp;
  ck(ok,"real ambient agent registered on city lane");int k=-1;for(int i=0;i<Traffic::AG;i++)if(traffic.ag[i].on&&traffic.ag[i].gen==cars.gens){k=i;break;}
  if(k<0)throw std::runtime_error("agent missing");auto&a=traffic.ag[k];hero.p=city(s)+vec3{2,0,2};traffic.promote(hero.p);if(a.car<0)throw std::runtime_error("not promoted");
  return k;
 }
 static void run(){
  gMap.build();life.net.build();gDents.init();W.cell.resize(World::GX*World::GZ);W.rcell.resize(World::GX*World::GZ);
  for(int i=0;i<VEH_MAX;i++)cars.v[i].id=i;
  traffic.survey();traffic.ag.resize(Traffic::AG);traffic.cell.assign(1024,-1);traffic.ready=true;
  std::vector<int> near;gMap.around({-33,0,0},160,near);
  for(auto l:near)if(!gMap.lane[l].link&&gMap.lane[l].right<0&&gMap.lane[l].len>82&&!traffic.geo[l].shut){lane=l;break;}
  ck(lane>=0,"test uses drivable city street");reset();
  {int k=agent(VK_CAB,43);auto&a=traffic.ag[k];auto&c=cars.v[a.car];
   c.passengersOut=false;c.wornSeat[3]=gWardrobe.put(randomLook(life.r));c.wornSeat[2]=-2;
   a.v=a.want=a.acc=0;a.halt=Traffic::H_FARE;a.exchanged=false;a.vacant=false;a.haltLane=lane;a.haltS=a.s;a.haltT=3;
   traffic.move(k,DT);
   ck(a.exchanged&&a.vacant&&!doorLedger.events.empty(),"ambient fare leaves through a real animated door");
   int actor=doorLedger.events.back().footNpc;
   ck(actor>=0&&actor<NPC_N&&life.npc[actor].on && life.npc[actor].mode!=Life::M_COWER && life.npc[actor].mode!=Life::M_FLEE &&
      life.npc[actor].mode!=Life::M_FIGHT && life.npc[actor].dread==0 && life.npc[actor].fuss<=0,"uneventful alighting passenger does not panic or confront");
   gTime=c.boardingUntil+.05f;int danger=life.stepOut(doorFoot(c,2),0,randomLook(life.r),STREET_EXIT_FLEE);
   ck(danger>=0&&life.npc[danger].dread>0,"real emergency exit still uses fear");
  }
  reset();int clear=0,bail=0;
  for(uint32_t seed=1;seed<=160;seed++) {
   auto&id=traffic.ag[0];int k=car(VK_SEDAN,DR_CIVIL,38);
   auto&v=cars.v[k];v.gen=seed;v.attackT=1;hero.p=v.p+v.fwd()*3.f;
   id=Traffic::Agent();id.on=true;id.st=Traffic::T_HIT;id.tm=1;id.car=k;id.gen=v.gen;id.kind=VK_SEDAN;traffic.slot[k]=v.gen;
   traffic.crashed(0,DT);
   if(!id.on&&v.driver==DR_NONE)++bail;else if(id.on&&v.driver==DR_CIVIL&&(id.panic>0||id.st==Traffic::T_DRIVE))++clear;
   if(id.on){traffic.slot[k]=0;id.on=false;}cars.remove(k);for(auto&n:life.npc)n=Life::Npc();doorLedger.events.clear();
  }
  printf("direct-bodywork scare: %d kept driving vs %d exited across 160 fixed identities\n",clear,bail);
  ck(clear+bail==160&&clear>137&&bail>=2&&bail<23,"roadworthy scared drivers overwhelmingly stay in car; a stable minority bail");
  reset();{int j=agent(VK_SEDAN,38);auto&a=traffic.ag[j];auto&c=cars.v[a.car];a.foe=3000;a.cd[2]=1.4f;a.v=3.0f;a.shut=true;a.panic=6.f;
   hero.p=c.p+c.fwd()*5.4f;traffic.obstacles();ck(traffic.dartSoon(a,c),"real player obstruction can start physical escape");
   a.st=Traffic::T_BACK;a.darting=true;a.dart=.1f;c.mode=VM_SIM;c.v=c.fwd()*3.2f;
   const auto before=c.p;traffic.crashed(j,DT);ck(a.on&&a.darting&&c.driver==DR_CIVIL&&c.in.thr>0&&len(c.p-before)<.001f,"blocked panicked driver applies throttle, not a forced teleport or ejection");
   // An actor outside the gap isn't targeted; an actor who remains in the travel lane receives
   // ordinary physical contact from the moving game chassis rather than a synthetic damage event.
   a.straightRush=true;a.dart=0;a.panic=6.f;c.mode=VM_SIM;c.v=c.fwd()*6.3f;
   uint32_t gen=c.gen;player.toFoot(c.p+c.fwd()*(c.s().half.x+2.6f),c.yaw());hero.hp=1;player.plat=player.target=player.ignoreCar=-1;
   bool touched=false,forced=false;auto origin=c.p;
   for(int t=0;t<100 && !touched;t++){
    gTime+=DT;traffic.obstacles();auto prev=c.p;traffic.crashed(j,DT);forced|=len(c.p-prev)>.18f;
    cars.step(DT);touched=player.meetCars();if(hero.mode==PM_RAGDOLL)touched=true;
   }
   ck(touched&&!forced&&c.gen==gen&&len(flat(c.p-origin))>1.0f&&c.driver==DR_CIVIL,"staying in a panicked driver's path can produce a real game collision");
   c.mission=true;ck(!traffic.canDart(a,c),"scripted mission vehicles never borrow the civilian controller");
  }
  reset();hero.heat=2.5f;int playerCar=car(VK_SEDAN,DR_PLAYER,50);auto &target=cars.v[playerCar];
  hero.mode=PM_CAR;hero.veh=playerCar;hero.p=target.p;hero.v={};int u=police.unit(VK_POLICE,city(44),target.yaw(),2,Squad::CHASE);
  auto&q=police.u[u];auto&c=cars.v[q.car];c.v={};
  for(int n=0;n<210;n++){gTime+=DT;police.drive(u,DT);}
  ck(q.crew==2&&!q.wantOff&&doorLedger.events.empty(),"brief low-speed pause in vehicle chase no longer empties pursuing cruiser");
  target.v=target.fwd()*9;hero.v=target.v;bool contact=false,screen=false;
  for(int n=0;n<60;n++){gTime+=.25f;q.rank=0;police.drive(u,.25f);contact|=q.pilot.way==Pilot::RAM;
   q.rank=1;police.drive(u,.25f);screen|=q.pilot.way==Pilot::AHEAD;}
  ck(contact&&screen&&q.crew==2,"lead cruiser applies contact role and supporting cruiser takes blocking role");
  q.wantOff=true;c.v=c.fwd()*4;police.drive(u,DT);ck(!q.wantOff&&q.crew==2,"moving suspect cancels a stale dismount order");
  hero.mode=PM_FOOT;hero.veh=-1;hero.v={};hero.p=city(59);c.p=city(44);c.v={};q.rank=0;bool rolled=false,keptDistance=false;
  // Allow the real staggered scheduler to reach this squad's check, independent of its slot.
  for(int n=0;n<50;n++){gTime+=16;q.curbBeat=0;q.nextCurbBeat=0;q.still=0;
   for(int phase=0;phase<18&&q.nextCurbBeat<=gTime;++phase){
    ++police.tick;gTime+=DT;c.v={};police.drive(u,DT);
   }
   rolled|=q.curbBeat>0&&q.pilot.way==Pilot::RAM;keptDistance|=q.curbBeat==0;}
  ck(rolled&&keptDistance,"on-foot street encounter is possible but not the default every time");
  hero.heat=.3f;q.curbBeat=0;q.nextCurbBeat=0;police.drive(u,DT);ck(q.curbBeat==0&&q.pilot.way!=Pilot::RAM,"low heat never forces on-foot contact");
  c.v={};police.getOut(u);ck(q.crew==0&&doorLedger.events.size()>=2,"ground pursuit has real squad members and separate door transfers");
  gTime=c.boardingUntil+.06f;hero.heat=2.3f;hero.mode=PM_CAR;hero.veh=target.id;hero.v=target.fwd()*12;target.v=hero.v;hero.p=city(72);
  for(int k=0;k<LAW_N;k++)if(police.a[k].on){auto&n=police.a[k];n.job=Actor::HUNT;n.sees=true;n.lost=0;police.act(k,DT);}
  bool boarding=false;for(auto&n:police.a)if(n.on&&(n.job==Actor::BOARD||n.boardingBody))boarding=true;
  ck(boarding&&q.crew==2&&c.driver==DR_COP&&c.boardingUntil>gTime,"original officers board their available cruiser through animated doors when the player pulls away");
  gTime=c.boardingUntil+.03f;for(int k=0;k<LAW_N;k++)if(police.a[k].on)police.act(k,DT);police.drive(u,DT);
  ck(q.crew==2&&c.on&&c.engine&&c.siren&&c.gen==q.gen&&police.insiders(u)==0,"reunited crew resumes original cruiser without duplicating actors");
  puts("PASS traffic, pursuit and remount integration");
 }
};
int TrafficTest::lane=-1;
int main(){setvbuf(stdout,nullptr,_IONBF,0);try{TrafficTest::run();return 0;}catch(const std::exception&e){fprintf(stderr,"FAIL: %s\n",e.what());return 2;}}


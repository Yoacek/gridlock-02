// Real GRIDLOCK traffic, police and mission entry points. Run on a fresh isolated QA profile.
#include "../../gridlock.cpp"
#include <cstdio>
struct TrafficTest { static void exit( Traffic::Agent& a){ traffic.getOut(a,1); } };
static int errors;
static void ck(bool yes,const char *label){printf("%s %s\n",yes?"PASS":"FAIL",label); errors+=!yes;}
static float dist(vec3 a,vec3 b){return len(a-b);}
static VehS snapv(const Vehicle& c){VehS o;o.kind=c.kind;o.gen=c.gen;o.p=c.p;o.q=c.q;o.steer=c.steer;o.lean=c.lean;o.dent=c.dent;return o;}
static void clean(){
  for(auto &c:cars.v)c.on=false;
  for(auto &n:life.npc) n=Life::Npc();
  for(auto &a:police.a)a=Actor();
  for(auto &u:police.u)u=Squad();
  doorLedger.events.clear(); gTime+=4;
}
int main(){
  setvbuf(stdout,nullptr,_IONBF,0); gMap.build();life.net.build();
  W.cell.resize(W.GX*W.GZ);W.rcell.resize(W.GX*W.GZ);gDents.init();
  for(int i=0;i<VEH_MAX;i++) cars.v[i].id=i;
  for(int kind=0;kind<VK_SPORTBIKE;kind++){
    CarModel m;CarBuild(kind,1,CarBuild::defOf(kind),m).build();m.body=CarArt::road(m.body,VEH[kind].wheelR);
    for(auto &a:m.part) a=CarArt::road(a,VEH[kind].wheelR);
    carArt.captureCabin(kind,m);carArt.cacheSeatRigs(kind);
  }
  static Snap frame;hero.p={-10,0,0};gTime=10;
  auto &v=cars.v[cars.spawn(VK_SEDAN,{0,0,0},0,VM_PARKED)];v.driver=DR_CIVIL;
  Traffic::Agent a;a.on=true;a.car=v.id;a.gen=v.gen;a.kind=v.kind;traffic.slot[v.id]=v.gen;TrafficTest::exit(a);
  ck(!a.on && v.driver==DR_NONE && doorLedger.events.size()==1,"traffic abandons by one animated handoff");
  DoorTrip d=doorLedger.events.back();int n=d.footNpc;float t=gTime;
  ck(n>=0 && life.npc[n].on && life.npc[n].doorUntil==d.end(),"civilian slot reserved until body reaches pavement");
  life.write(frame);ck(frame.npc[n].id<0,"standing endpoint suppressed while climbing out");
  auto o=snapv(v);Skel seat=driverSkel(o);
  ck(dist(npcDoorPose(d,o,t).j[J_HEAD],seat.j[J_HEAD])<.001f,"egress starts at exact rendered roof-fitted driver's head");
  ck(d.swing(t)==0 && d.swing(t+.40f)>.96f && d.swing(t+1.04f)<.001f,"door opens and closes with person, not a held flapping panel");
  vec3 last=npcDoorPose(d,o,t).j[J_HEAD];float shift=0,mx=0;
  for(int j=1;j<=120;j++){vec3 p=npcDoorPose(d,o,t+j*d.duration()/120).j[J_HEAD];mx=std::max(mx,dist(last,p));shift+=dist(last,p);last=p;}
  printf("exit path length=%.2fm peak step=%.3f\n",shift,mx);
  ck(shift>.7f && mx<.12f,"120 samples move continuously from seat to pavement");
  gTime=t+.36f;vec3 h;int actor;bool in;Skel k;
  ck(currentDoorHead(v,0,h,actor,in,&k) && actor==n && !in && dist(h,npcDoorPose(d,o,gTime).j[J_HEAD])<.001f,"visible moving contact resolves to correct owner and same animated joint");
  gTime=d.end()+.001f;life.write(frame);ck(frame.npc[n].id==life.npc[n].id && !doorLedger.busy(v.id,v.gen,0,gTime),"exactly one normal pedestrian after door closes");
  clean();auto &cab=cars.v[cars.spawn(VK_CAB,{0,0,0},.47f,VM_PARKED)];cab.driver=DR_PLAYER;cab.passengersOut=true;
  CastMember fare;vec3 curb=doorFoot(cab,3);fare.put(C_FARE,curb,1.3f,771);fare.p=curb;Look original=fare.look;
  ck(fare.board(cab,3,2) && !fare.on && doorLedger.events.back().panel==3,"taxi fare boards right rear using real rear panel");
  ck(cab.wornSeat[3]>=0 && !seatedNpc(cab,3),"no rendered static duplicate while boarding");
  gTime=cab.boardingUntil+.001f;
  ck(seatedNpc(cab,3) && dist(seatWho(cab,3).top,original.top)<.001f,"same fare stays in seat until arrival");
  fare.alight(cab,3);ck(fare.on && fare.doorUntil>gTime && !seatedNpc(cab,3),"same scripted fare exits instead of being replaced");
  o=snapv(cab);Skel rear=carArt.seatPose(VK_CAB,3,0);ck(dist(npcDoorPose(doorLedger.events.back(),o,gTime).j[J_HEAD],cab.at(rear.j[J_HEAD]))<.001f,"rear fare starts from correct model seat");
  uint32_t gen=cab.gen;cab.gen++;ck(!doorLedger.busy(cab.id,cab.gen,3,gTime),"recycled car slot does not inherit old visual");
  cab.gen=gen;clean();int unit=police.unit(VK_POLICE,{0,0,0},.7f,2,Squad::BLOCK);auto &squad=police.u[unit];auto &car=cars.v[squad.car];car.v={};
  auto driverLook=seatWho(car,0), partner=seatWho(car,1);police.getOut(unit);
  ck(squad.crew==0 && doorLedger.events.size()==2 && doorLedger.events[0].panel!=doorLedger.events[1].panel,"patrol exits via independent left and right panels");
  auto d0=doorLedger.events[0],d1=doorLedger.events[1];police.write(frame);
  ck(frame.npc[d0.footNpc].id<0 && frame.npc[d1.footNpc].id<0,"two squads actors never doubled during out");
  gTime=car.boardingUntil+.01f;police.write(frame);
  ck(frame.npc[d0.footNpc].id>=0 && frame.npc[d1.footNpc].id>=0,"both officers emerge in their same uniforms");
  int lawId=d0.footNpc-NPC_N;auto &law=police.a[lawId];law.job=Actor::BOARD;law.t=2;law.beat=0;law.unit=unit;law.p=doorFoot(car,0);
  police.act(lawId,DT);
  police.write(frame);ck(law.on && law.boardingBody && frame.npc[NPC_N+lawId].id<0 && squad.crew==1 && doorLedger.busy(car.id,car.gen,0,gTime),"actual police BOARD action uses visible return animation");
  gTime=car.boardingUntil+.01f;police.act(lawId,DT);ck(!law.on && seatedNpc(car,0) && dist(seatWho(car,0).top,driverLook.top)<.001f,"returning officer still owns his driver seat and clothes");
  clean();auto &bus=cars.v[cars.spawn(VK_BUS,{},0,VM_PARKED)];bus.driver=DR_CIVIL;
  int riders=0;for(int s=2;s<16;s++)riders+=seatedNpc(bus,s);
  player.emptyOut(bus,1);ck(riders>0 && int(doorLedger.events.size())==riders,"bus evacuates the actual visible seats, no arbitrary 4 cloned passengers");
  bool seq=false;for(auto &d:doorLedger.events) seq|=d.delay>0;
  ck(seq && bus.passengersOut,"bus riders queued in two staggered real-door streams");
  clean();auto &bike=cars.v[cars.spawn(VK_SCOOTER,{},0,VM_PARKED)];bike.driver=DR_CIVIL;alightLife(bike,0,1);
  auto dis=doorLedger.events.back();ck(dis.duration()<.7f && dis.swing(gTime+.2f)==0 && dist(npcDoorPose(dis,snapv(bike),gTime).j[J_HEAD],riderSkel(snapv(bike),dis.who,0).j[J_HEAD])<.001f,"scooter uses player's straddle/dismount without a phantom door");
  clean();auto &mixed=cars.v[cars.spawn(VK_BUS,{},.4f,VM_PARKED)];mixed.driver=DR_CIVIL;
  int quiet=-1,nOther=0;for(int z=2; z<16; ++z) if(seatedNpc(mixed,z)){if(quiet<0)quiet=z;else ++nOther;}
  ck(quiet>=2 && nOther>=1,"mixed bus fixture includes a passenger who stays seated");
  if(quiet>=2){
    mixed.passengerDown|=uint16_t(1u<<quiet);mixed.passengerDamage[quiet]=.9f;
    player.emptyOut(mixed,1);
    ck(int(doorLedger.events.size())==nOther && !doorLedger.busy(mixed.id,mixed.gen,quiet,gTime),"no copy of a defeated passenger exits alongside the other passengers");
    gTime=mixed.boardingUntil+.05f;
    ck(seatedNpc(mixed,quiet) && !canWalkOutOfSeat(mixed,quiet),"the actual passenger stays in the same seat after the bus empties");
  }
  printf("%d failures\n",errors);return errors?1:0;
}
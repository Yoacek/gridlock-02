// Deterministic gameplay tests, no window, network, disk/profile or device input.
#include "../../gridlock.cpp"
#include <cstdio>
static void verify(bool yes,const char*what){if(!yes)throw std::runtime_error(what);printf("PASS %s\n",what);}
using Y=YellowShift;
static void init(){
  gMap.build();life.net.build();W.cell.resize(W.GX*W.GZ);W.rcell.resize(W.GX*W.GZ);gDents.init();
  for(int i=0;i<VEH_MAX;i++)cars.v[i].id=i;
  gTime=20;
}
static Vehicle& reset(int kind=VK_CAB){
  for(auto&v:cars.v)v.on=false;for(auto&n:life.npc)n=Life::Npc();for(auto&a:missions.act)a=CastMember();
  doorLedger.events.clear();gEvents.now.clear();gEvents.last.clear();gKeys=Keys();gTime+=3;gDash.clearJob();
  missions.cur=-1;missions.story=missions.autoTutorial=missions.own=false;missions.scene.clear();missions.restT=0;
  missions.yellow=Y();missions.lostCastJob=-1;hero=Hero();hero.cash=100;hero.p={16,0,16};missions.streak=0;missions.shift=0;
  const int i=cars.spawn(kind,hero.p,0,VM_SIM);auto&v=cars.v[i];v.driver=DR_PLAYER;hero.mode=PM_CAR;hero.veh=i;return v;
}
static void begin(){missions.sideBegin(Missions::TAXI);}
static void tap(Key k){Input in;in.hit[k]=true;missions.keys(in);}
static void ticks(int n=1){while(n--){gTime+=DT;missions.taxi(DT);missions.t+=DT;missions.total+=DT;missions.act[0].step(DT);gKeys=Keys();}}
static void offer(Vehicle&v,int taste=Y::VINYL,int extra=Y::BIRTHDAY){
  begin();if(missions.cur!=Missions::TAXI)throw std::runtime_error("valid vacancy did not start");
  auto&m=missions.yellow;m.taste=taste;m.extra=extra;m.base=30;m.metres=695;m.pick={v.p,doorFoot(v,3),v.fwd(),0,"Pickup"};
  m.dest={v.p+v.fwd()*330,v.p+v.fwd()*330+v.right()*3,v.fwd(),1,"Grand Terminal"};missions.st=Y::OFFER;
  auto&a=missions.act[0];a.put(C_FARE,m.pick.foot,0,145);a.p=a.home=a.to=m.pick.foot;a.hailFrom=gTime-1;a.hailTo=gTime+300;
}
static void board(Vehicle&v,int taste=Y::VINYL,int extra=Y::BIRTHDAY){
  offer(v,taste,extra);tap(K_OK);ticks();if(missions.st!=Y::PICKUP)throw std::runtime_error("offer did not accept");
  ticks();if(missions.st!=Y::METER)throw std::runtime_error("fare did not board the physical door");
  gTime=std::max(gTime,v.boardingUntil+.05f);
}
static void finishSpot(Vehicle&v){auto&m=missions.yellow;v.p=m.dest.car;hero.p=v.p;v.v=hero.v={};}
int main(){setvbuf(stdout,nullptr,_IONBF,0);try{
  init();
  {auto&v=reset();hero.heat=.9f;begin();verify(missions.cur<0 && hero.heat==.9f,"wanted driver cannot start or scrub heat");
   hero.heat=0;police.calls.push_back({2.f,.67f,1,hero.p});begin();verify(missions.cur<0 && police.calls.size()==1 && hero.stars()==0,"pending witness report blocks duty without clearing it or inventing stars");police.calls.clear();
   v.driver=DR_CIVIL;begin();verify(missions.cur<0,"an NPC at the wheel cannot start a driver shift");
   v.driver=DR_PLAYER;hero.mode=PM_PASSENGER;begin();verify(missions.cur<0,"passenger cannot operate the meter");hero.mode=PM_CAR;
   v.wornSeat[3]=0;begin();verify(missions.cur<0,"an existing physical rider cannot be overwritten");v.wornSeat[3]=-1;
   v.passengerDown=4;begin();verify(missions.cur<0,"a disabled rider still occupies the cab");v.passengerDown=0;
   v.boardingUntil=gTime+2;begin();verify(missions.cur<0,"no duty start while an evacuation door is still occupied");v.boardingUntil=-1;
   missions.cur=2;missions.story=true;begin();verify(missions.cur==2 && missions.story,"explicit story cannot be replaced");
   missions.cur=-1;missions.story=false;v.stolen=true;begin();verify(missions.cur==Missions::TAXI && missions.yellow.gen==v.gen,"lawful player-controlled taken taxi starts the existing side mission");}
  {auto&v=reset(VK_SEDAN);(void)v;begin();verify(missions.cur<0,"a sedan is not a taxi");}
  {auto&v=reset();missions.cur=0;missions.autoTutorial=true;missions.story=true;begin();verify(missions.cur==Missions::TAXI && !missions.story,"unsolicited Block Party opener yields only when the driver deliberately goes on duty");}
  {auto&v=reset();offer(v);missions.streak=4;tap(K_ENTER);tap(K_OLLIE);ticks();verify(missions.st==Y::OFFER,"F and Space are not driver-offer acceptance");
   const auto before=hero.cash;tap(K_X);ticks();verify(missions.st==Y::RELEASE && hero.cash==before && missions.streak==4 && !missions.act[0].on,"X returns the real pedestrian to the street with no cash or streak penalty");
   bool calm=false;for(auto&n:life.npc)if(n.on)calm=n.dread<=0 && n.mode!=Life::M_FLEE && !n.puppet;
   verify(calm,"declined pedestrian resumes ordinary city life, not an evacuation animation");}
  {auto&v=reset();board(v);auto&m=missions.yellow;auto&a=missions.act[0];verify(a.seatedIn==v.id && a.seatGen==v.gen && !a.on && v.wornSeat[a.seat]>=0,"same sidewalk actor actually takes and owns the modeled rear seat");
   finishSpot(v);v.v={4,0,0};ticks();verify(hero.cash==100 && missions.st==Y::METER,"no moving payout");
   v.v={};v.p.y+=7;ticks();verify(hero.cash==100,"no payout through a different vertical road deck");finishSpot(v);
   ticks();long once=hero.cash;verify(missions.st==Y::RELEASE && once==100+m.base+m.tip() && m.paid && a.on && a.seatedIn<0 && !doorLedger.events.back().ingress,"stopped correct curb triggers one legitimate wallet payment and a real exit");
   ticks(165);verify(hero.cash==once && m.deliveries==1 && missions.shift==once-100,"a lingering cab does not earn twice");}
  {auto&v=reset();board(v);v.v={13,0,0};tap(K_ACT);ticks();verify(missions.yellow.unpaidExit && missions.act[0].seatedIn==v.id && hero.cash==100,"ending duty at speed requests a safe stop with rider still seated");
   v.v={};ticks();verify(hero.cash==100 && missions.st==Y::RELEASE,"voluntarily aborted ride pays nothing");ticks(150);verify(missions.cur<0,"clean shift end after the passenger finishes exiting");}
  {auto&v=reset();board(v);hero.heat=1;finishSpot(v);ticks();verify(missions.cur<0 && hero.cash==100 && hero.stars()==1,"wanted abort retains wanted level and cannot settle a destination");}
  {auto&v=reset();board(v);v.gen+=2;finishSpot(v);ticks();verify(missions.cur<0 && hero.cash==100 && !v.releaseSeats,"slot reuse never releases or charges another cab");}
  {auto&v=reset();board(v);hero.busted=true;finishSpot(v);ticks();verify(missions.cur<0 && hero.cash==100,"bust cancels before delivery");}
  {auto&v=reset();board(v);hero.dead=true;finishSpot(v);ticks();verify(missions.cur<0 && hero.cash==100,"player loss cancels before delivery");}
  {auto&v=reset();board(v);v.wrecked=true;finishSpot(v);ticks();verify(missions.cur<0 && hero.cash==100,"wreck ends the shift without payment");}
  {auto&v=reset();Y slowFast,patient,quiet;slowFast.taste=Y::THRILL;patient.taste=Y::TOURIST;quiet.taste=Y::CLOCK;
   for(int i=0;i<120*15;i++){slowFast.comfort(v,DT,false);patient.comfort(v,DT,false);quiet.comfort(v,DT,false);}
   float idle=slowFast.stress;verify(idle>22 && patient.stress<1 && quiet.stress>10,"thrill seekers dislike crawling, sightseers wait calmly, and couriers dislike long idles");
   v.v=v.fwd()*18;for(int i=0;i<120*12;i++){slowFast.comfort(v,DT,false);patient.comfort(v,DT,false);}
   verify(slowFast.stress<idle-16 && patient.stress>35,"the same fast clean trip reverses those preferences");
   Y vinyl;vinyl.taste=Y::VINYL;vinyl.avgSpeed=20;v.v={};vinyl.comfort(v,.1f,false);float braked=vinyl.stress;verify(braked>12,"record collector reacts to harsh braking");
   v.health=.7f;vinyl.comfort(v,DT,false);verify(vinyl.stress>braked+30,"actual cab damage immediately worsens the meter");
   v.health=.62f;slowFast.comfort(v,DT,false);verify(slowFast.stress>25,"thrill seeker likes speed, not smashed bodywork");}
  {auto&v=reset();board(v,Y::THRILL);auto&m=missions.yellow;m.stress=99;v.health=.7f;v.v={6,0,0};ticks();verify(m.unpaidExit && m.stress==100 && missions.st==Y::METER,"at 100% a fed-up rider requests a stop, never jumps");
   finishSpot(v);ticks();verify(missions.st==Y::RELEASE && hero.cash==100 && !m.paid,"fed-up rider cannot accidentally pay even at destination");}
  {auto&v=reset();board(v,Y::VINYL,Y::BIRTHDAY);auto&m=missions.yellow;m.meterAge=24;ticks();verify(m.eventLive && !m.eventDone,"an actual onboard random request opens");
   tap(K_HORN);ticks();verify(m.honks==1 && hero.cash==100,"one horn is only one reply and yields no instant money");
   tap(K_HORN);ticks();verify(m.eventDone && m.extraTip==8 && hero.cash==100,"two horn taps reserve the birthday bonus");finishSpot(v);ticks();verify(hero.cash==100+m.base+m.tip()+8,"birthday bonus enters wallet once, at drop-off");}
  {auto&v=reset();board(v,Y::VINYL,Y::POLAROID);auto&m=missions.yellow;m.eventLive=true;v.v=v.fwd()*7;ticks(240);verify(m.progress>1.8f && !m.eventDone,"photo asks for four continuous smooth seconds");v.v={};ticks();verify(m.progress==0,"a broken photo pace restarts its exposure");v.v=v.fwd()*7;ticks(495);verify(m.eventDone && m.extraTip==10 && hero.cash==100,"held moving exposure completes the photo bonus");}
  {auto&v=reset();board(v,Y::CLOCK,Y::ENCORE);auto&m=missions.yellow;m.eventLive=true;m.alternate=m.dest;m.alternate.car.z+=191;m.alternate.name="Second venue";
   auto first=m.dest.car;tap(K_X);ticks();verify(m.eventDone && m.extraTip==0 && len(m.dest.car-first)<.01f,"route change is optional and declining preserves original fare and stop");}
  {auto&v=reset();board(v,Y::CLOCK,Y::ENCORE);auto&m=missions.yellow;m.eventLive=true;m.alternate=m.dest;m.alternate.car.z+=191;m.alternate.name="Second venue";
   auto first=m.dest.car;tap(K_OK);ticks();verify(m.eventDone && m.extraTip==14 && len(m.dest.car-first)>190 && len(gDash.goal-m.dest.car)<.01f && hero.cash==100,"explicit encore acceptance reroutes the native map and reserves the tip");v.p=first;ticks();verify(hero.cash==100 && missions.st==Y::METER,"old venue cannot pay after reroute");}
  {auto&v=reset();offer(v);auto&n=life.npc[0];n.on=true;n.hp=1;verify(Y::available(n),"calm resident is eligible");n.pendingFlinch=1;verify(!Y::available(n),"live alarmed civilian is not repurposed as a fare");
   n.pendingFlinch=-1;n.puppet=true;verify(!Y::available(n),"story puppet cannot be stolen by dispatch");}
  {auto&v=reset();board(v);auto data=Saves::text(SaveData());SaveData d;verify(Saves::parse(data,d) && Saves::text(d)==data,"legacy career format round-trips with no transient fare state");
   sandbox.active=true;finishSpot(v);ticks();verify(hero.cash>100 && saves.put(true) && saves.writes==0,"sandbox fare pays only its temporary wallet; save writer remains idle");sandbox.active=false;}
  {saves.off=false;saves.on=true;saves.ours=true;saves.due=-1;sandbox.active=false;yellowCheckpoint();verify(saves.due==.5f,"legitimate fare requests the ordinary career autosaver");saves.ours=false;saves.due=-1;front.tally.secs=20;yellowCheckpoint();verify(saves.due<0,"a replacement new game under a minute preserves the protected older career");sandbox.active=true;saves.ours=true;yellowCheckpoint();verify(saves.due<0,"sandbox fare never schedules a career checkpoint");saves.off=true;sandbox.active=false;}
  puts("ALL YELLOW SHIFT TESTS PASSED");return 0;
}catch(const std::exception&e){printf("FAIL %s\n",e.what());return 2;}}

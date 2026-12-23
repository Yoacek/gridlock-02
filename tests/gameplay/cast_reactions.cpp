// Standalone integration, actual gameplay dispatch. No save/load or audio device writes.
#define main run_street_regression
#include "npc_reactions.cpp"
#undef main
static void resetCast(){
  clean();for(auto&f:missions.act)f=CastMember();for(auto&f:missions.host)f=CastMember();
  missions.cur=-1;missions.story=false;missions.lostCastJob=-1;missions.st=0;missions.enter=missions.fresh=false;
  missions.scene.clear();missions.failed=-1;missions.done=0;missions.streak=0;missions.shift=0;
  doorLedger.events.clear();hero.mode=PM_FOOT;hero.veh=-1;hero.p={-15,0,0};
}
static Skel castStand(const CastMember&a){static Snap f;f.t=gTime;NpcS n;
  n.id=int16_t(900+a.who);n.p=a.p;n.yaw=a.yaw;n.phase=a.ph;n.speed=a.sp;return npcSkel(n,a.look,f);}
static void placeActor(CastMember&a,int who,vec3 p){
  a.put(who,p,0);a.p=a.home=a.to=p;
}
int main(){
  setvbuf(stdout,nullptr,_IONBF,0);gMap.build();life.net.build();
  W.cell.resize(W.GX*W.GZ);W.rcell.resize(W.GX*W.GZ);gDents.init();
  for(int k: {VK_CAB,VK_SEDAN,VK_VAN}) {CarModel m;CarBuild(k,1,CarBuild::defOf(k),m).build();m.body=CarArt::road(m.body,VEH[k].wheelR);
    for(auto&a:m.part)a=CarArt::road(a,VEH[k].wheelR);carArt.captureCabin(k,m);}
  resetCast();gTime=20;auto &a=missions.act[1];placeActor(a,C_CHIP,{});missions.cur=8;missions.story=true;missions.save.m=8;
  auto p=castStand(a);shot(p.j[J_CHEST],p.j[J_CHEST]+vec3{0,0,7});
  check(a.hp>.6f && a.hp<.7f && a.on && missions.lostCastJob<0,"named walking NPC body takes ordinary damage and keeps its mission");
  shot(p.j[J_HEAD],p.j[J_HEAD]+vec3{0,6,0});
  check(a.hp<=0 && !a.on && life.tally()==1 && missions.lostCastJob==8,"Chip's actual rendered head is one hit, one ragdoll");
  shot(p.j[J_HEAD],p.j[J_HEAD]+vec3{0,6,0});
  check(eventsOf(EV_PED_HIT)==2 && life.tally()==1,"defeated cast cannot emit a duplicate hit");
  missions.resolveCastLoss();check(missions.cur==-1 && missions.failed==8 && missions.save.m==8 && missions.done==0,"story contact loss uses real retry and preserves career/checkpoint");
  resetCast();gTime=70;auto&b=missions.act[0];auto& cab=car(VK_CAB);placeActor(b,C_FARE,doorFoot(cab,3));missions.cur=Missions::TAXI;
  check(b.board(cab,3,2.f),"actual fare boards assigned seat");
  gTime+=.02f;vec3 h;int foot=-1;bool into=false;Skel sk;
  bool current=currentDoorHead(cab,3,h,foot,into,&sk);if(current)shot(h,h+vec3{0,6,0});
  check(current && into && foot==-1 && b.hp==0 && !b.on && life.tally()==1 && !currentDoorHead(cab,3,h,foot,into),"boarding fare interrupted at its animated head; no second seated body");
  long cash=hero.cash;missions.taxi(DT);check(missions.cur==-1 && hero.cash==cash && !missions.streak,"interrupted boarding fare closes shift without payment");
  resetCast();gTime=180;auto&c=missions.act[0];auto&cab2=car(VK_CAB);placeActor(c,C_FARE,doorFoot(cab2,3));missions.cur=Missions::TAXI;missions.st=1;
  c.board(cab2,3,1.8f);gTime+=2;vec3 head=cab2.at(passengerPose(cab2,3).j[J_HEAD]),o;
  bool visible=cabinLine(cab2,head,true,o,3);if(visible)shot(head,o);
  check(visible && c.hp==0 && cab2.passengerDown&(1u<<3) && cab2.driverHp>0 && eventsOf(EV_VEH_ATTACK)==1 && !eventsOf(EV_PED_HIT),
        "seated named fare resolves against real glass, registers only one incident, leaves driver alive");
  c.alight(cab2,3);cash=hero.cash;missions.taxi(DT);
  check(!c.on && !life.tally() && !currentDoorHead(cab2,3,h,foot,into) && hero.cash==cash && missions.cur<0,"defeated seated fare cannot walk out healthy or pay");
  resetCast();gTime=250;auto &d=missions.act[2];auto &sedan=car(VK_SEDAN);
  placeActor(d,C_DOT,{0,0,0});missions.story=true;missions.cur=7;d.alight(sedan,2);gTime+=.70f;
  current=currentDoorHead(sedan,2,h,foot,into,&sk);if(current)shot(h,h+vec3{0,6,0});
  check(current && !into && foot==-1 && d.hp==0 && !d.on && life.tally()==1 && missions.lostCastJob==7,"one direct head hit on alighting named lady with no Life slot");
  bool aligned=false;for(auto&n:life.npc)if(n.on && n.rag>=0 && n.hp<=0)aligned=len(life.rag[n.rag].p[J_HEAD]-sk.j[J_HEAD])<.01f;
  check(aligned,"departing named actor retains exact pose when switching to ragdoll");
  resetCast();gTime=350;auto &host=missions.host[0];placeActor(host,C_MINA,{});auto hx=castStand(host).j[J_HEAD];shot(hx,hx+vec3{0,7,0});
  check(host.hp<=0 && !host.on && missions.lostCastJob<0,"idle quest giver is hittable but no unrelated mission is failed");
  gTime+=10;hero.p=DEF[0].at;missions.offers(DT);check(host.hp<=0,"host does not instantly duplicate beside its body");
  hero.p=DEF[0].at+vec3{180,0,0};missions.offers(DT);check(host.hp>0 && !host.on,"leaving block releases host cooldown without permanent lockout");
  resetCast();gTime=400;auto&van=car(VK_VAN);van.driverHp=0;missions.cur=8;missions.st=2;missions.story=true;missions.car[0]={van.id,van.gen};missions.script(DT);
  check(missions.st==3 && !missions.act[1].on,"coin-van objective advances without conjuring a second Chip");
  Driver road;road.ghost=true;van.mode=VM_PARKED;vec3 p0=van.p;road.drive(van,{1000,0,0},{},30,true,.5f);
  check(!road.ghost && van.mode==VM_SIM && len(van.p-p0)==0,"distant scripted driver no longer teleports the disabled vehicle");
  return errors?1:0;
}
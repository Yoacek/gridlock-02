// Real GRIDLOCK on-foot and doorway state transitions, skeleton sampling, simulation and replay; no user save.
#define main prior_door_checks
#include "door_transitions.cpp"
#undef main
static float rigDiff(const Skel&a,const Skel&b){float v=0;for(int j=0;j<J_SOL;++j)v=std::max(v,len(a.j[j]-b.j[j]));return v;}
static void sample(Snap&s){s=Snap();s.t=gTime;cars.write(s);life.write(s);police.write(s);}
static Skel visible(const Snap&s,int i){const auto&n=s.npc[NPC_N+i];return npcSkel(n,police.a[i].look,s);}
static void startWorld(){clean();police.init();gEvents.now.clear();gEvents.last.clear();hero.p={0,0,9};hero.veh=-1;hero.mode=PM_FOOT;hero.heat=0;}
int main(){
  setvbuf(stdout,nullptr,_IONBF,0);gMap.build();life.net.build();W.cell.resize(W.GX*W.GZ);W.rcell.resize(W.GX*W.GZ);gDents.init();
  for(int i=0;i<VEH_MAX;i++)cars.v[i].id=i;
  startWorld();static Snap pre,after,blend,post;gTime=30;
  std::vector<Skel> standing;std::vector<int> ids;
  for(int i=0;i<LAW_N;i++){
    int k=police.person(i%3==0?AR_SWAT:(i%3==1?AR_COP:AR_THUG),{float(i%7)*3,0,float(i/7)*4},.23f*i,WP_PISTOL);
    auto &a=police.a[k];a.sp=4.2f;a.v=yawDir(a.yaw)*a.sp;a.aim=.91f;a.crouch=i%2?.63f:0.f;a.pitch=-.22f;
    ids.push_back(k);
  }
  sample(pre);for(int k:ids)standing.push_back(visible(pre,k));
  for(int k:ids){auto at=standing[k].j[J_CHEST];life.hit(NPC_N+k,at,{1.9f,.22f,.33f},2);}
  sample(after);bool poses=true,vels=true,owned=true,interpolated=true;
  for(int k:ids){auto &a=police.a[k];owned&=a.rag>=0&&after.npc[NPC_N+k].pose==PK_RAGDOLL;
    if(a.rag<0)continue;const auto &g=police.rag[a.rag];poses&=rigDiff(standing[k],g.raw())<.0002f;
    vels&=len(g.vel())>.45f;
    for(float f:{0.f,.12f,.4f,.55f,.9f,1.f}){mixSnap(blend,pre,after,f);
      interpolated&=(blend.npc[NPC_N+k].a==float(RAG_N+a.rag) && rigDiff(visible(blend,k),standing[k])<.0002f);}
  }
  ck(owned,"every one of 26 simultaneous officers/SWAT/gang contacts receives an independent physics rig");
  ck(poses&&vels,"exact rendered crouch/aim/running skeleton and nonzero motion at contact");
  ck(interpolated,"live and replay interpolation never reads an adjacent actor or empty rig");
  auto a0=standing[0];float largest=0;auto previous=a0;for(int tick=0;tick<135;tick++){gTime+=DT;police.act(0,DT);sample(post);auto z=visible(post,0);largest=std::max(largest,rigDiff(previous,z));previous=z;}
  printf("first fall: head at %.4f -> %.4f, largest 120Hz joint step %.4f, fixed replay bytes %zu, reference table increase %zu bytes\n",a0.j[J_HEAD].y,previous.j[J_HEAD].y,largest,(size_t)Recorder::BYTES,(RAG_ALL-16u)*Recorder::CAP*sizeof(uint32_t));
  ck(previous.j[J_HEAD].y<a0.j[J_HEAD].y-.5f && largest<.34f,"limbs travel through space over multiple ticks instead of snapping to ground");
  recd.push(pre);recd.push(after);recd.push(post);
  auto &z=recd.npc(recd.count-2,NPC_N+ids.back());ck(z.pose==PK_RAGDOLL&&z.a==float(RAG_N+police.a[ids.back()].rag),"compressed replay holds independent concurrent actor identity");
  startWorld();gTime=53;
  const int unit=police.unit(VK_POLICE,{0,0,0},.2f,2,Squad::BLOCK);auto &squad=police.u[unit];auto&car=cars.v[squad.car];car.v={};
  police.getOut(unit);auto trip=doorLedger.events.front();int i=trip.footNpc-NPC_N;gTime=trip.at+trip.delay+.70f;
  vec3 head;int foot=-1;bool into=false;Skel door;bool valid=currentDoorHead(car,trip.seat,head,foot,into,&door);
  ck(valid && !into && foot==NPC_N+i,"disembarking figure has exactly one door owner");
  life.hit(NPC_N+i,door.j[J_CHEST],{1.4f,.2f,.25f},2);
  sample(after);ck(police.a[i].rag>=0 && rigDiff(visible(after,i),door)<.0002f && !doorLedger.busy(car.id,car.gen,trip.seat,gTime),"doorway motion transfers to a single actual ragdoll at its current joints");
  gTime=car.boardingUntil+.02f;auto d1=doorLedger.events[1];int j=d1.footNpc-NPC_N;auto &b=police.a[j];
  b.job=Actor::BOARD;b.unit=unit;b.homeSeat=0;b.p=doorFoot(car,0);b.t=2;police.act(j,DT);const auto dx=doorLedger.events.back();
  gTime=dx.at+dx.delay+.33f;valid=currentDoorHead(car,dx.seat,head,foot,into,&door);
  ck(valid&&into&&foot==NPC_N+j&&squad.crew==1,"boarding officer remains identifiable until the seat owns them");
  // Exercise the real general-game contact dispatcher; an incident is counted once.
  gEvents.now.clear();auto from=head+vec3{0,2.7f,0};player.bullet(from,norm(head-from),4,2.f,DR_PLAYER,-1);
  sample(after);int hits=0;for(const auto&e:gEvents.now) if(e.type==EV_PED_HIT)++hits;
  ck(b.on&&b.out&&b.rag>=0 && rigDiff(visible(after,j),door)<.0002f && !seatedNpc(car,dx.seat) && !squad.crew && hits==1,"mid-boarding contact: visible rig, one incident, no duplicate person left in car");
  // A stale door owner can lose its car between ticks but can never teleport to the world origin.
  startWorld();int far=police.person(AR_COP,{65,0,45},.32f,WP_PISTOL);auto&v=police.a[far];v.doorUntil=gTime+2;
  life.hit(NPC_N+far,v.p+vec3{0,.8f,0},{.4f,.3f,1},2);ck(v.rag>=0&&len(flat(police.rag[v.rag].p[J_PELVIS]-vec3{65,0,45}))<1.f,"orphaned door references recover at the real world position");
  startWorld();int mu=police.unit(VK_POLICE,{0,0,0},.2f,2,Squad::BLOCK);auto &m=police.u[mu];auto &c=cars.v[m.car];c.v={};police.getOut(mu);auto d=doorLedger.events.front();auto &a=police.a[d.footNpc-NPC_N];
  gTime=c.boardingUntil+.02f;a.job=Actor::BOARD;a.unit=mu;a.homeSeat=0;a.p=doorFoot(c,0);a.t=2;police.act(d.footNpc-NPC_N,DT);auto back=doorLedger.events.back();
  gTime=back.at+back.delay+.90f;currentDoorHead(c,back.seat,head,foot,into,&door);Player::MovingSeatHit mh;const vec3 o=head+vec3{0,2.4f,0};
  Player::movingSeatRay(o,norm(head-o),3.f,DR_PLAYER,mh);ck(mh.door && mh.seat==0 && mh.foot<0,"closed-cabin late ingress belongs to the supported seat, not a free-falling duplicate");
  return errors?1:0;
}

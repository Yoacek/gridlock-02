// Isolated tests for real civilian animation -> physics ownership and the car-seat constraint.
#define main previous_npc_fixture
#include "npc_reactions.cpp"
#undef main
static float joints(const Skel&a,const Skel&b){float d=0;for(int j=0;j<J_N;j++)d=std::max(d,len(a.j[j]-b.j[j]));return d;}
static void cfClean(){clean();doorLedger.events.clear();for(auto&f:missions.act)f=CastMember();for(auto&f:missions.host)f=CastMember();gTime+=3;hero.mode=PM_FOOT;hero.p={-10,0,0};}
template<class T>static auto inkCount(const T&t,int)->decltype(t.inkCount){return t.inkCount;}
template<class T>static int inkCount(const T&,long){return -1;}
static void setupModels(){
 gMap.build();life.net.build();W.cell.resize(W.GX*W.GZ);W.rcell.resize(W.GX*W.GZ);gDents.init();
 for(int k: {VK_CAB,VK_SEDAN}){CarModel m;CarBuild(k,1,CarBuild::defOf(k),m).build();m.body=CarArt::road(m.body,VEH[k].wheelR);
 for(auto &a:m.part)a=CarArt::road(a,VEH[k].wheelR);carArt.captureCabin(k,m);carArt.cacheSeatRigs(k);}
}
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);setupModels();
 const int modes[]={Life::M_WALK,Life::M_FLEE,Life::M_COWER,Life::M_SIT,Life::M_DIVE,Life::M_HANDS,Life::M_FIGHT};
 const char* labels[]={"walking","running","cowering","part-way into a bench seat","diving","hands raised","mid-gesture"};
 for(int k=0;k<7;k++){
  cfClean();const int i=3;folk(i,{2,.05f,0},.8f);auto &n=life.npc[i];Rng rng(407);n.look=citizenLook(rng);n.look.scale=1.11f;n.lk=gWardrobe.put(n.look);n.mode=modes[k];n.a=k==4?.49f:k==2?.70f:k==6?.18f:.39f;n.b=k==6?2:-1;
  n.yaw=.61f;n.phase=1.44f;n.sp=k==1?4.8f:k==0?1.55f:0.f;n.t=1.2f;n.hold=k==0?HD_TEXT:HD_NONE;n.phone=k==0?.92f:0;n.gaze=.34f;
  auto before=player.hitPose(i);const vec3 point=before.j[J_CHEST];life.hit(i,point,{1.9f,.38f,1.5f},1.f);
  auto after=player.hitPose(i);float first=joints(before,after);printf("%s initial joint shift %.5fm\n",labels[k],first);
  check(n.rag>=0 && first<.002f,"all rendered civilian joints continuous at the hit");
  float peak=0;auto last=after;float firstY=after.j[J_HEAD].y,at12=0,at40=0;
  for(int j=1;j<=120;j++){gTime+=DT;life.ragged(n,i,DT);auto next=player.hitPose(i);
   peak=std::max(peak,len(next.j[J_PELVIS]-last.j[J_PELVIS]));if(j==12)at12=next.j[J_HEAD].y;if(j==40)at40=next.j[J_HEAD].y;last=next;}
  printf("%s head initial %.3f, .1s %.3f, .33s %.3f, 1s %.3f; max pelvis step %.4f\n",labels[k],firstY,at12,at40,last.j[J_HEAD].y,peak);
  check(peak<.13f && fabsf(firstY-at12)<.31f && len(last.j[J_PELVIS]-after.j[J_PELVIS])>.09f,"fall develops over fixed steps, not a cut to the floor");
 }
 cfClean();folk(2,{100,8,0},.8f);auto&high=life.npc[2];high.lk=gWardrobe.put(high.look);auto sk=player.hitPose(2);
 life.hit(2,sk.j[J_CHEST],{1.7f,.3f,2},1.f);life.ragged(high,2,DT);
 check(high.p.y>7 && life.rag[high.rag].p[J_PELVIS].y>8,"elevated in-flight root stays with body, not the road below");
 high.link=0;check(!life.demote(2),"a falling civilian cannot become a far walking figure");
 hero.look={1,0,0};life.me={0,8,0};life.rIn=35;life.wantIn=life.wantFar=0;life.count=1;life.tick=2;
 life.populate(DT);check(high.on&&high.rag>=0,"visible unfinished fall survives ordinary crowd streaming outside the near radius");
 cfClean();auto &cab=car(VK_CAB);const int n=alightLife(cab,0,1);cab.driver=DR_NONE;gTime+=.63f;
 vec3 h{};int owner=-1;bool into=false;Skel door;bool found=currentDoorHead(cab,0,h,owner,into,&door);
 check(n>=0&&found&&owner==n&&!into,"actual ordinary departing door pose ready");
 if(found&&n>=0) {
  life.hit(n,door.j[J_CHEST],{2.1f,.5f,-1.7f},1.f);
  check(life.npc[n].rag>=0&&joints(player.hitPose(n),door)<.002f && !currentDoorHead(cab,0,h,owner,into),"non-projectile hit on departing civilian transfers the actual door pose once");
 }
 cfClean();auto &cab2=car(VK_CAB);const int foot=alightLife(cab2,0,1);cab2.driver=DR_NONE;gTime+=.72f;
 found=currentDoorHead(cab2,0,h,owner,into,&door);if(found)shot(h,h+vec3{0,5,0});
 check(found&&foot>=0&&life.npc[foot].rag>=0&&joints(door,player.hitPose(foot))<.002f&&eventsOf(EV_PED_HIT)==1,
       "normal projectile endpoint also retains the drawn exit pose and one incident");
 cfClean();auto &v=car(VK_CAB);Look outfit=stockDriverLook(v.gen,DR_CIVIL);
 const int seat=3;vec3 p=doorFoot(v,seat);startDoor(v,seat,true,outfit,p,0);gTime+=.12f;
 found=currentDoorHead(v,seat,h,owner,into,&door);if(found)shot(h,h+vec3{0,4,0});
 int detached=-1;for(int i=0;i<NPC_N;i++)if(life.npc[i].on&&life.npc[i].rag>=0)detached=i;
 check(found && into && detached>=0 && joints(door,player.hitPose(detached))<.002f && (v.clearedSeats&(1u<<seat)) &&
       !currentDoorHead(v,seat,h,owner,into) && !seatedNpc(v,seat) && eventsOf(EV_VEH_ATTACK)==1,
       "ordinary passenger hit while outside on entry falls from the real door pose; no phantom seated copy");
 cfClean();auto &sedan=car(VK_SEDAN);auto headP=head(sedan);vec3 from;bool visible=cabinLine(sedan,headP,true,from);
 if(visible)shot(headP,from);static Snap f;cars.write(f);float start=f.veh_[sedan.id].driverDuck;
 gTime+=.23f;cars.write(f);float mid=f.veh_[sedan.id].driverDuck;gTime+=.46f;cars.write(f);float end=f.veh_[sedan.id].driverDuck;
 check(visible&&sedan.driverDisabled()&&life.tally()==0&&start<.02f&&mid>.2f&&mid<.75f&&end>.99f,"seated driver stays in the car and slumps over time while gameplay disable is immediate");
 cfClean();auto &fare=car(VK_CAB);fare.wornSeat[3]=gWardrobe.put(outfit);fare.lights&=~VL_TAXI;
 auto passHead=fare.at(passengerPose(fare,3).j[J_HEAD]);visible=cabinLine(fare,passHead,true,from,3);
 if(visible)shot(passHead,from);cars.write(f);const int a=f.veh_[fare.id].seatRemain[3];gTime+=.25f;cars.write(f);const int b=f.veh_[fare.id].seatRemain[3];
 gTime+=.4f;cars.write(f);const int z=f.veh_[fare.id].seatRemain[3];
 check(visible && (fare.passengerDown&(1u<<3)) && a==255 && b>15&&b<235 && z==0 && !life.tally(),
       "cabin passenger remains constrained and its recorded pose changes gradually, without a street rag");
 cfClean();auto &named=missions.act[2];named.put(C_CHIP,{1,0,0},.55f);named.sp=2;named.ph=1.7f;
 static Snap frm;frm.t=gTime;NpcS s;s.id=int16_t(900+named.who);s.p=named.p;s.yaw=named.yaw;s.phase=named.ph;s.speed=named.sp;
 auto cast=npcSkel(s,named.look,frm);int oldInk=inkCount(fx,0);
 shot(cast.j[J_HEAD],cast.j[J_HEAD]+vec3{0,5,0});int fslot=-1;for(int i=0;i<NPC_N;++i)if(life.npc[i].on&&life.npc[i].rag>=0)fslot=i;
 check(fslot>=0 && !named.on && named.hp==0 && joints(cast,player.hitPose(fslot))<.002f && eventsOf(EV_PED_HIT)==1,
       "named character-to-Life handoff preserves walking pose and one incident");
 check(oldInk<0 || inkCount(fx,0)==oldInk+1,"ownership handoff does not invent a second hit effect");
 cfClean();auto &actor=missions.act[2];auto &namedCab=car(VK_CAB);actor.put(C_FARE,doorFoot(namedCab,3),0);
 actor.p=actor.home=actor.to=doorFoot(namedCab,3);bool boarded=actor.board(namedCab,3,1.8f);float ends=actor.doorUntil;
 gTime+=.82f;bool rendered=currentDoorHead(namedCab,3,h,owner,into,&door);SceneCastHit seated;
 seated.key=2;seated.car=namedCab.id;seated.seat=3;seated.ingress=true;seated.head=true;seated.pose=door;
 if(boarded&&rendered)sceneCastImpact(seated,1.f,h,{1,0,0});
 check(boarded&&rendered&&supportedCabinPose(namedCab,door)&&!actor.on&&actor.hp==0&&life.tally()==0&&
       (namedCab.passengerDown&(1u<<3))&&currentDoorHead(namedCab,3,h,owner,into),"late named entry finishes the remaining seat motion instead of dropping through the cabin");
 gTime=ends+.001f;cars.write(f);int namedStart=f.veh_[namedCab.id].seatRemain[3];gTime+=.6f;cars.write(f);
 check(namedStart>253 && f.veh_[namedCab.id].seatRemain[3]==0 && seatedNpc(namedCab,3),"named seated settle begins at transfer completion and has a single retained occupant");
 return errors?1:0;
}


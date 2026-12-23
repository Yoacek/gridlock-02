// Author-owned scene actors listen to the same street without losing mission destinations.
#define main gridlock_prior_crowd_regression
#include "npc_reactions.cpp"
#undef main
static void resetCast(){clean();for(auto&f:missions.act)f=CastMember();for(auto&f:missions.host)f=CastMember();doorLedger.events.clear();hero.mode=PM_FOOT;hero.veh=-1;hero.p={-15,0,0};}
static void boomFrom(int who,vec3 p) {
  gEvents.last.clear();gEvents.now.clear();gEvents.push(EV_SHOT,p,1,-1,who);gEvents.flip();
}
int main() {
  setvbuf(stdout,nullptr,_IONBF,0);gMap.build();life.net.build();
  W.cell.resize(W.GX*W.GZ);W.rcell.resize(W.GX*W.GZ);gDents.init();resetCast();
  const vec3 base=onLand({30,2,18}), sound=base+vec3{-3,1.3f,0};
  gTime=24;int run=0,cover=0;
  for(int j=0;j<36;++j) {
    auto&a=missions.host[0];a.put(C_FARE,base,0,131u*j+17);boomFrom(j%2?DR_COP:DR_GANG,sound);
    a.step(DT,true);const bool runs=a.noiseDetour;run+=runs;cover+=!runs;
    for(int q=0;q<13;++q){gTime+=DT;boomFrom(DR_COP,sound);a.step(DT,true);}
    if(a.episode!=1 || a.noiseDetour!=runs || len(a.to-base)>.002f) {check(false,"stable burst response and preserved objective");return 1;}
    NpcS n;a.liveNoisePose(n);if((runs && n.pose!=PK_RUN)||(!runs && n.pose!=PK_COWER)) {check(false,"physical reaction/pose");return 1;}
    gTime+=4.5f;
  }
  printf("named guests: %d retreat, %d brace in place\n",run,cover);
  check(run>5 && cover>5,"named guests react differently to police and gang gunfire; semi-independent deterministic episodes");
  missions.host[0]=CastMember();auto&a=missions.act[2];a.put(C_MURRAY,base,0);const vec3 dest=base+vec3{4,0,0};a.walk(dest,1.2f);
  boomFrom(DR_GANG,sound);a.step(DT);
  check(a.visibleFear==PK_RUN && len(a.to-dest)<.001f&&!a.noiseDetour,"authored walk quickens without replacing its actual objective");
  a.put(C_MINA,base,0);boomFrom(DR_COP,sound);a.step(DT);gTime+=.25f;gEvents.last.clear();a.step(DT);
  NpcS pose;pose.id=int16_t(900+a.who);pose.p=a.p;pose.yaw=a.yaw;pose.phase=a.ph;pose.speed=a.sp;a.liveNoisePose(pose);
  static Snap frame;frame.t=gTime;auto head=npcSkel(pose,a.look,frame).j[J_HEAD];SceneCastHit hx;
  const auto hit=sceneCastRay(head+vec3{0,3,0},{0,-1,0},4,hx);
  check(pose.pose==PK_COWER && hit<3.2f && hx.key==2 && hx.head,"visible braced mission silhouette and gameplay head label use same pose");
  gTime+=4.f;gEvents.last.clear();a.step(DT);
  check(a.visibleFear==PK_NONE && a.on && a.hp==1,"named actor recovers intact after local street quiets");
  a.put(C_MINA,base,0);boomFrom(DR_GANG,base+vec3{1200,0,0});a.step(DT,true);
  check(!a.episode && a.visibleFear==PK_NONE,"noise that is out of hearing range does not spook distant named actor");
  a.put(C_MINA,base,0);a.doorFrom=gTime-.1f;a.doorUntil=gTime+2;boomFrom(DR_PLAYER,sound);a.step(DT,true);
  check(!a.episode && len(a.p-base)<.002f,"occupied door animation is not superseded by a cowering double");
  a.hp=0;a.on=false;gTime+=3;a.step(DT,true);
  check(!a.episode&&!a.on,"defeated actor cannot be recruited into a reaction");
  return errors?1:0;
}
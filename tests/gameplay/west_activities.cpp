// Standalone native fixture: real game, no window, graphics context, network or career file I/O.
// Data-only Map drawing is tested by the artist. See west-activities-windows.cmd.
#include "../../gridlock.cpp"
#include <stdexcept>
static int passed=0;
static void check(bool b,const char *label){
  if(!b)throw std::runtime_error(label);++passed;printf("PASS  %s\n",label);
}
static Input key(Key k,bool hit=true){Input q;q.down[k]=true;q.hit[k]=hit;return q;}
static float sampleGround(float,float){return 40;}
static WestVenue venues[8];
static WestActivity fresh(WestVenueKind k,long &wallet){
  WestActivity a;a.offer(venues[k]);a.tick(key(K_OK),DT,wallet);return a;
}
static void verifyScope(){
  auto &a=westAct;Input q;long wallet=7;
  a.offer(venues[3]);a.tick(q,DT,wallet);a.tick(key(K_X),DT,wallet);
  check(a.stage==WestActivity::OFF && wallet==7,"cancelling offer never takes a dollar");
  a.offer(venues[3]);wallet=0;a.tick(key(K_OK),DT,wallet);
  check(a.stage==WestActivity::OFFER && !a.charged && !wallet,"cannot buy a view with an empty wallet");
  wallet=1;a.tick(key(K_OK),DT,wallet);check(a.stage==WestActivity::PLAY && !wallet && a.charged,"ticket accepted exactly once");
  for(int n=0;n<12;n++)a.tick(key(K_OK),DT,wallet);
  check(wallet==0 && !a.charged,"repeated accept does not deduct again");
  View v;float yaw0=mcam.yaw,pitch0=mcam.pitch;int cam0=mcam.mode;
  check(westActivityCamera(v) && len(v.eye-venues[3].origin)<.01f,"scope uses authored world eyepiece");
  a.look(100,-80);for(int n=0;n<400;n++)a.tick(key(K_Q,false),DT,wallet);
  check(westActivityCamera(v) && v.fov<.10f && fabsf(a.yaw)>.1f && a.pitch>0,"pan and optical zoom change actual camera");
  a.tick(key(K_PAUSE),DT,wallet);v.eye={13,12,11};bool took=westActivityCamera(v);
  check(!took && v.eye.x==13 && yaw0==mcam.yaw && pitch0==mcam.pitch && cam0==mcam.mode,"normal camera state untouched and restored on escape");
  q=key(K_FIRE);q.down[K_UP]=true;westRelease(q);check(!q.down[K_FIRE]&&!q.hit[K_FIRE]&&!q.down[K_UP],"leaving does not leak held paint or movement into street control");
  float yy=0;for(int i=3;i<8;i++){hero.p=venues[i].entry;auto *at=westNearby();if(at && at->kind==WV_SCOPE && len(at->entry-hero.p)<.01f)yy++;}
  check(yy==5,"all five distinct far shore telescopes found by actual proximity");
  hero.p={0,0,0};check(!westNearby(),"no countryside prompt across town");
  a=WestActivity{};
}
static void verifyBridge(){
  auto &a=westAct;a=WestActivity{};hero.mode=PM_FOOT;hero.p=venues[3].entry;hero.cash=3;hero.heat=0;hero.dead=hero.busted=false;
  missions.cur=-1;missions.own=false;missions.callT=0;hud.help=false;cabRide.phase=CabRide::OFF;
  Input enter=key(K_ACT);
  missions.cur=2;check(!westActivityKeys(enter,DT) && a.stage==WestActivity::OFF,"explicit missions retain priority over recreation entries");missions.cur=-1;
  check(westActivityKeys(enter,DT) && a.stage==WestActivity::OFFER && hero.cash==3,"street E opens a real offer without charging");
  Input accept=key(K_OK);westActivityKeys(accept,DT);
  check(a.stage==WestActivity::PLAY && hero.cash==2,"bridge debits player wallet only at positive confirmation");
  Input cancel=key(K_PAUSE);cancel.down[K_FIRE]=true;westActivityKeys(cancel,DT);
  check(a.stage==WestActivity::OFF && !cancel.down[K_FIRE] && hero.cash==2 && !westActivityKeys(cancel,DT),"actual cancellation releases control on the next step");
}
static void verifyTennis(){
  Input nil;long wallet=40;
  auto lose=fresh(WV_TENNIS,wallet);
  for(int i=0;i<20000 && lose.stage==WestActivity::PLAY;i++){
    Input k;if(lose.serving && !lose.last)k=key(K_OLLIE);lose.tick(k,DT,wallet);
  }
  printf("  unopposed match: %d-%d\n",lose.tennis[0],lose.tennis[1]);
  check(lose.stage==WestActivity::FINAL && lose.tennis[1]==5,"opponent serves, returns and wins against an idle receiver");
  auto win=fresh(WV_TENNIS,wallet);int longest=0,cpuHits=0,playerReturns=0;bool moved=false;
  for(int i=0;i<60000 && win.stage==WestActivity::PLAY;i++){
    Input k;float x=win.human.x;
    if(!win.serving && win.last){
      float t=clampf((win.human.z-win.ball.z)/std::min(-.01f,win.vel.z),0,1.3f);
      x=clampf(win.ball.x+win.vel.x*t,-4.95f,4.95f);
      if(fabsf(x-win.human.x)>.09f)k.down[x>win.human.x?K_RIGHT:K_LEFT]=true;
    }
    if(win.cpu.x>=0)k.hit[K_Q]=true;else k.hit[K_V]=true;
    if((win.serving && !win.last) || (!win.serving && win.last && win.contact(win.human)))k.hit[K_OLLIE]=true;
    int before=win.rally;int was=win.last;win.tick(k,DT,wallet);
    if(before<win.rally && before>0){cpuHits+=!was;playerReturns+=was;}
    longest=std::max(longest,win.rally);moved|=fabsf(win.human.x)>.6f;
  }
  printf("  controlled match: %d-%d; longest rally %d, opponent returns %d, player returns %d\n",win.tennis[0],win.tennis[1],longest,cpuHits,playerReturns);
  check(longest>=3 && cpuHits>0 && playerReturns>0 && moved,"physical returns and movement produce multi-hit rallies");
  check(win.stage==WestActivity::FINAL && win.tennis[0]==5 && win.record[0]==1,"beatable club opponent and scored win");
}
static void golfShot(WestActivity &a,long &wallet,float p){
  // Use real key hold/release, no direct setting of velocity, distance or score.
  a.tick(key(K_OLLIE),DT,wallet);
  for(int t=1;t<(int)roundf(p*.96f/DT)-1;t++)a.tick(key(K_OLLIE,false),DT,wallet);
  a.tick(Input{},DT,wallet);
}
static void verifyGolf(){
  long wallet=40;auto a=fresh(WV_GOLF,wallet);int airborne=0,rolling=0,nGround=0,holes=0;vec3 lastTee{};
  while(a.stage==WestActivity::PLAY && nGround++<42){
    if(a.holeOver){a.tick(key(K_OK),DT,wallet);continue;}
    float d=a.distCup();if(!a.card[a.hole]){
      check(a.hole==0 || len(a.v.tee[a.hole]-lastTee)>10,"independently authored golf tee in use");lastTee=a.v.tee[a.hole];
    }
    a.tick(key(K_T),DT,wallet);
    int club=d<=10.55f?2:d<=41?1:0;
    for(int n=0;a.club!=club && n<3;n++)a.tick(key(K_DOWN),DT,wallet);
    float estimate=club==0?155.f:club==1?54.f:10.81f;
    float run=club==2?d:std::max(2.f,d*.86f);
    float p=clampf((sqrtf(run/estimate)-.055f)/.945f,.005f,1);
    golfShot(a,wallet,p);
    for(int n=0;a.flight && n<2200;n++){
      airborne+=a.ball.y>40.25f;rolling+=a.rolling;
      a.tick(Input{},DT,wallet);
    }
    if(a.holeOver && !a.picked)holes++;
  }
  printf("  golf card: %d + %d + %d = %d strokes; cups %d, flight ticks %d, roll ticks %d\n",a.card[0],a.card[1],a.card[2],a.total(),holes,airborne,rolling);
  check(airborne>20 && rolling>20,"golf swing creates an airborne shot followed by a rolling ball");
  check(a.stage==WestActivity::FINAL && holes==3 && !a.picked && a.record[1]==a.total(),"three natural cup finishes and a genuine complete scorecard");
  auto b=fresh(WV_GOLF,wallet);
  for(int i=0;i<300;i++)b.tick(key(K_RIGHT,false),DT,wallet);
  golfShot(b,wallet,.9f);for(int i=0;b.flight && i<3000;i++)b.tick(Input{},DT,wallet);
  check(b.card[0]==2 && len(flat(b.ball-b.v.tee[0]))<.1f,"out of bounds consumes penalty and restores previous lie");
  b.tick(key(K_X),DT,wallet);check(b.stage==WestActivity::OFF,"golf mid-round cancel");
}
static void verifyRankings(){
  long wallet=9;auto a=fresh(WV_GOLF,wallet);a.record[1]=7;
  a.hole=2;a.card[0]=3;a.card[1]=3;a.card[2]=3;a.endHole(false);
  check(a.record[1]==7,"a worse completed golf card cannot replace the personal best");
  a=fresh(WV_GOLF,wallet);a.hole=2;a.card[0]=3;a.card[1]=3;a.card[2]=9;a.endHole(true);
  check(!a.record[1] && a.picked==1 && a.stage==WestActivity::FINAL,"stroke-limit pickup is not counted as a qualifying best");
  a=fresh(WV_GOLF,wallet);a.tick(key(K_OLLIE),DT,wallet);a.tick(key(K_X),DT,wallet);
  check(!a.card[0] && a.stage==WestActivity::OFF && wallet==9,"golf backs out mid-charge without shooting or charging");
}
static void verifyPop(){
  long wallet=40;auto a=fresh(WV_RANGE,wallet);
  auto first=a.visual();int visible=0;for(bool v:first.targetVisible)visible+=v;
  check(visible==1 && fabsf(len(flat(first.targets[2]-venues[2].origin))-20)<.01f,"arcade plates align with real 20m lane and world draw packet");
  a.tick(key(K_FIRE),DT,wallet);check(a.hits==1 && a.score==100 && a.visual().ballVisible,"aimed throw pops a plate and draws a paintball");
  for(int i=0;i<30;i++)a.tick(Input{},DT,wallet);
  a.tick(key(K_FIRE),DT,wallet);check(a.hits==1 && a.shots==2 && a.streak==0,"missing a plate does not score");
  for(int i=0;i<8000 && a.stage==WestActivity::PLAY;i++){
    Input k;
    if(i%70==0){
      vec3 delta=a.plate(a.slot)-a.world({0,1.5f,0});float y=atan2f(delta.z,delta.x);
      a.look(wrapPi(y-a.yaw)/.0018f,0);k=key(K_FIRE);
    }
    a.tick(k,DT,wallet);
  }
  printf("  arcade: %d points, %d/%d; remaining %.3fs\n",a.score,a.hits,a.shots,a.clock);
  check(a.stage==WestActivity::FINAL && a.clock==0 && a.hits>3 && a.score>a.hits*100 && a.record[2]==a.score,"30-second round stops, counts streaks and records best score");
  int s=a.score;a.tick(key(K_FIRE),DT,wallet);check(a.score==s,"cannot score after the clock");
}
static void verifyRecords(){
  SaveData old;auto before=Saves::text(old);check(before.find("county_recreation")==std::string::npos,"old unplayed saves retain exact field layout");
  SaveData round;check(Saves::parse(before,round) && Saves::text(round)==before,"old-format normal save round-trips exactly");
  old.countyRecords[0]=4;old.countyRecords[1]=7;old.countyRecords[2]=220;
  auto encoded=Saves::text(old);SaveData current;
  check(Saves::parse(encoded,current) && current.countyRecords[0]==4 && current.countyRecords[1]==7 && current.countyRecords[2]==220,"career recreation records survive normal save serialization");
}
int main(int argc,char **argv){
  setvbuf(stdout,nullptr,_IONBF,0);try{
    if(westVenueList(venues,8)!=8)throw std::runtime_error("expected eight artist-provided venues");
    bool integrated=argc>1 && std::string(argv[1])=="--world";
    if(!integrated)westGolfGround=sampleGround;
    else{
      check(westDrawActivity!=nullptr,"artist dynamic mesh hook registered");
      bool aligned=true;
      for(int i=0;i<3;i++)for(vec3 p:{venues[1].tee[i],venues[1].cup[i]})aligned&=fabsf(WestActivity::floorAt(p)-p.y)<.8f;
      check(aligned,"real terrain aligns with every authored tee and cup");
    }
    verifyScope();verifyBridge();verifyTennis();verifyGolf();verifyRankings();verifyPop();verifyRecords();
    printf("WEST_ACTIVITIES_OK: %d checks.\n",passed);return 0;
  }catch(const std::exception&e){fprintf(stderr,"WEST_ACTIVITIES_FAIL after %d: %s\n",passed,e.what());return 1;}
}

// Game bridge. When active, the activity owns only its camera/input; the outside world
// keeps ticking. Exit leaves the street avatar and its normal camera where they were.
#if __has_include("world_activity_draw.inc")
#include "world_activity_draw.inc"
static const bool westArtRegistered=[](){westDrawActivity=westActivityArtistDraw;return true;}();
#endif
static const char *westVenueName(int kind){
  const char *names[]={"CIDER COURT / TENNIS","QUARRY LINKS / THREE-HOLE GOLF","TIN CAN ALLEY / PAINT ARCADE","HUDSON LOOKOUT / RIVER VIEWER"};
  return kind>=0 && kind<4?names[kind]:"";
}
static const char *westBrief(int k){
  const char *s[]={"Beat the club pro to 5 points. Serves change every two points.",
    "Play three fairways. Lowest total wins; nine strokes is the limit per hole.",
    "Pop the lit plates in 30 seconds. Hit in a row for a streak bonus.",
    "Look across the water. One dollar per viewing, no time limit."};return s[k];
}
static const char *westKeys(int k){
  const char *s[]={"WASD move  /  SPACE serve or swing  /  Q left, T middle, V right",
    "A/D aim  /  W/S club  /  Hold SPACE for power, release to swing  /  T face cup",
    "Mouse or WASD aim  /  Click or SPACE throw paint",
    "Mouse or WASD pan  /  Hold Q zoom in, V zoom out"};return s[k];
}
static const char *westClub(int c){return c==0?"DRIVER":c==1?"IRON":"PUTTER";}
static bool westCanStart(){
  return (hero.mode==PM_FOOT || hero.mode==PM_BOARD) && cabRide.phase==CabRide::OFF && !hud.help && CabRide::allowed();
}
static const WestVenue *westNearby(){
  if(!westVenueList)return nullptr;
  static WestVenue book[24]{};static int count=-1;static decltype(westVenueList) source=nullptr;
  if(count<0 || source!=westVenueList){source=westVenueList;count=std::max(0,std::min(24,source(book,24)));}
  float best=3.35f*3.35f;const WestVenue *near=nullptr;
  for(int i=0;i<count;i++){
    vec3 d=hero.p-book[i].entry;float d2=dot(d,d);
    if(fabsf(d.y)<2.7f && d2<best){best=d2;near=book+i;}
  }
  return near;
}
static void westRelease(Input &in){
  // Clear the physical actions that meant something else in the booth. In particular
  // a held paint-throw must never become street combat as the round disappears.
  in=Input();
}
static bool westActivityKeys(Input &in,float dt){
  auto &a=westAct;
  if(a.stage==WestActivity::OFF){
    if(!in.hit[K_ACT] || !westCanStart())return false;
    auto *v=westNearby();if(!v || hero.mode!=PM_FOOT)return false;
    a.offer(*v);return true;
  }
  if(hero.mode!=PM_FOOT || hero.dead || hero.busted || hero.stars()>0 || cabRide.phase!=CabRide::OFF || missions.talking() || (missions.cur>=0 && !(missions.cur==0 && missions.autoTutorial)) || places.busy()){
    a.close();westRelease(in);return true;
  }
  int prevPts=a.tennis[0]+a.tennis[1],prevR=a.rally,prevHits=a.hits,prevShots=a.shots,prevStrokes=a.total();
  auto was=a.stage;bool sunk=a.holeOver;
  a.tick(in,dt,hero.cash);
  if(a.charged){++places.spent;snd.play(SX_CASH,.55f);yellowCheckpoint();}
  if(a.stage==WestActivity::FINAL && was!=a.stage){snd.play(SX_BELL,.6f);yellowCheckpoint();}
  else if(a.tennis[0]+a.tennis[1]!=prevPts || (a.holeOver && !sunk))snd.play(SX_BELL,.45f);
  else if(prevHits!=a.hits)snd.play(SX_POP,.55f,0,1.3f);
  else if(prevShots!=a.shots)snd.play(SX_SPLASH,.32f);
  else if(prevR<a.rally || prevStrokes<a.total())snd.play(SX_POP,.44f,0,1.12f);
  if(a.closed)westRelease(in);
  return true;
}
static bool westActivityCamera(View &v){
  const auto &a=westAct;
  if(a.stage!=WestActivity::PLAY && a.stage!=WestActivity::FINAL)return false;
  v=View();v.live=false;
  if(a.v.kind==WV_TENNIS){v.eye=a.world({0,11.8f,-17.f});v.at=a.world({0,0,.2f});v.fov=1.02f;}
  if(a.v.kind==WV_GOLF){
    vec3 dir=yawDir(a.yaw);
    v.eye=a.ball-dir*(a.flight?7.f:4.7f)+vec3{0,a.flight?4.3f:2.55f,0};
    v.eye.y=std::max(v.eye.y,WestActivity::floorAt(v.eye)+1.4f);
    v.at=a.ball+dir*(a.flight?3.5f:5.8f)+vec3{0,.4f,0};v.fov=.90f;
  }
  if(a.v.kind==WV_RANGE || a.v.kind==WV_SCOPE){
    v.eye=a.v.kind==WV_RANGE?a.world({0,1.5f,0}):a.v.origin;v.at=v.eye+a.lookDir()*24;
    v.fov=a.v.kind==WV_SCOPE?a.fov:.66f;
  }
  return true;
}
static bool westScreen(const View &v,vec3 p,vec2 &xy){
  vec3 d=p-v.eye,f=norm(v.at-v.eye),r=norm(cross(f,v.up)),u=cross(r,f);float z=dot(d,f);
  if(z<.1f)return false;float scale=ink.H/(2*tanf(v.fov*.5f)*z);
  xy={ink.W*.5f+dot(d,r)*scale,ink.H*.5f-dot(d,u)*scale};return xy.x>=0 && xy.x<=ink.W && xy.y>=0 && xy.y<=ink.H;
}
static void westHud(const View &v,GLuint fb,int pw,int ph){
  const auto &a=westAct;
  if(a.stage==WestActivity::OFF)return;
  ink.begin(fb,pw,ph);
  auto C=[](unsigned color,float alpha=1.f){return Ink::C(color,alpha);};
  const unsigned ac[]={0xc4e87b,0x93dccc,0xffac75,0x99d1f3};const int k=a.v.kind;
  float left=20,w=std::min(ink.W-40,730.f),center=ink.W*.5f;
  auto panel=[&](float x,float y,float width,float height){
    ink.box(x,y,width,height,5,C(0x101a22,.94f));ink.box(x,y,4,height,1,C(ac[k]));};
  auto row=[&](float x,float y,float width,Face font,float sz,unsigned color,const std::string&s){ink.fit(font,sz,x,y,C(color),s,width);};
  auto tx=[&](float x,float y,float wid,const std::string&s){row(x,y,wid,FN_BODY,18,Ink::PAPER,s);};
  if(a.stage==WestActivity::OFFER || a.stage==WestActivity::FINAL){
    float wide=std::min(600.f,ink.W-36),x=center-wide*.5f,y=ink.H*.5f-102;
    panel(x,y,wide,204);row(x+20,y+26,wide-40,FN_CAPS,16,ac[k],a.stage==WestActivity::OFFER?"BRAMBLE COUNTY / RECREATION":"BRAMBLE COUNTY / RESULT");
    row(x+20,y+59,wide-40,FN_STEN,29,Ink::PAPER,westVenueName(k));
    std::string result,detail;
    if(a.stage==WestActivity::OFFER){
      result=westBrief(k);detail=k==WV_SCOPE?fmt("Ticket $1     /     Wallet $%ld",hero.cash):westKeys(k);
      if(!a.notice.empty())detail=a.notice;
    }else if(k==WV_TENNIS){
      result=fmt("%s   %d - %d",a.tennis[0]>a.tennis[1]?"YOU WIN!":"CLUB PRO WINS",a.tennis[0],a.tennis[1]);
      detail=fmt("Club matches won: %d",a.record[0]);
    }else if(k==WV_GOLF){
      result=fmt("SCORECARD    1: %d     2: %d     3: %d      /      TOTAL %d",a.card[0],a.card[1],a.card[2],a.total());
      detail=a.picked?fmt("Stroke limit reached on %d hole(s). Not a qualifying card.",a.picked):fmt("Completed all three holes. Personal best: %d strokes.",a.record[1]);
    }else{
      result=fmt("%d POINTS    /    %d plates popped",a.score,a.hits);
      detail=fmt("%d throws   /   Accuracy %d%%   /   Best score %d",a.shots,a.shots?int(100*a.hits/a.shots):0,a.record[2]);
    }
    tx(x+20,y+98,wide-40,result);tx(x+20,y+129,wide-40,detail);
    row(x+20,y+175,wide-40,FN_CAPS,17,ac[k],a.stage==WestActivity::OFFER?(k==WV_SCOPE?"ENTER  Pay $1 and look      /      X or ESC  Cancel":"ENTER  Start      /      X or ESC  Leave"):"ENTER, X or ESC  Back to the street");
    ink.flush();return;
  }
  panel(left,17,w,66);row(left+13,37,w*.58f,FN_CAPS,17,ac[k],westVenueName(k));
  row(left+13,64,w-26,FN_STEN,22,Ink::PAPER,
    k==WV_TENNIS?fmt("YOU  %d    /    PRO  %d     |     FIRST TO 5",a.tennis[0],a.tennis[1]):
    k==WV_GOLF?fmt("HOLE  %d/3    /    %d strokes    /    %.0f m to cup",a.hole+1,a.card[a.hole],a.distCup()):
    k==WV_RANGE?fmt("%d pts    /    %02d sec    /    streak %d",a.score,(int)ceilf(a.clock),a.streak):
    fmt("Skyline viewer    /    %.1fx    /    $1 paid",.58f/a.fov));
  float y=ink.H-84;
  panel(left,y,w,67);
  std::string msg=a.notice;
  if(k==WV_TENNIS){
    std::string aim=a.aimSide<0?"LEFT":a.aimSide>0?"RIGHT":"MIDDLE";
    msg=(a.serving?(a.last?"Pro serving":"SPACE to serve"):fmt("Rally %d  /  swing as the ball reaches you",a.rally))+"   |   Aim: "+aim;
    if(a.serving && !a.notice.empty())msg=a.notice+"   /   "+msg;
  }
  if(k==WV_GOLF){
    const float range=a.club==0?155.f:a.club==1?54.f:10.81f, pulse=.055f+.945f*a.power;
    if(a.holeOver)msg=fmt("%s / ENTER for tee %d, %d m away.",a.notice.c_str(),a.hole+2,(int)len(flat(a.v.tee[a.hole+1]-a.ball)));
    else if(a.charging)msg=fmt("%s    /    %.0f%% power    /    approx. %.1f m on level grass",westClub(a.club),100*a.power,range*pulse*pulse);
    else msg=fmt("%s  /  Full swing ~%.0f m  /  %s",westClub(a.club),range,a.notice.c_str());
  }
  if(k==WV_RANGE)msg=fmt("%s     /     %d of %d throws on target",a.notice.empty()?"Find the lit plate":a.notice.c_str(),a.hits,a.shots);
  if(k==WV_SCOPE)msg="Optical viewer / no time limit";
  tx(left+13,y+20,w-26,msg);
  row(left+13,y+48,w-26,FN_CAPS,15,ac[k],std::string(westKeys(k))+"    /    X or ESC leave");
  vec2 dotp;
  if(k==WV_TENNIS && westScreen(v,a.world(a.ball),dotp))ink.ring(dotp.x,dotp.y,4.6f,1.3f,C(0xf8ff81,.97f));
  if(k==WV_GOLF){
    if(a.charging){float span=182,x=center-span/2;ink.box(x,ink.H-114,span,13,3,C(0x141c1a));ink.box(x+2,ink.H-112,(span-4)*a.power,9,2,C(ac[k]));}
    if(westScreen(v,a.v.cup[a.hole]+vec3{0,2.1f,0},dotp))ink.ring(dotp.x,dotp.y,5.f,1.3f,C(ac[k]));
    if(westScreen(v,a.ball,dotp))ink.ring(dotp.x,dotp.y,4.f,1,C(Ink::PAPER,.75f));
  }
  if(k==WV_RANGE){ink.ring(center,ink.H/2,7.f,1.8f,C(Ink::PAPER));ink.disc(center,ink.H/2,1.5f,C(ac[k]));}
  if(k==WV_SCOPE){ink.line({center-12,ink.H/2},{center-3,ink.H/2},1,C(ac[k],.8f));ink.line({center+3,ink.H/2},{center+12,ink.H/2},1,C(ac[k],.8f));}
  ink.flush();
}

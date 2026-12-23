// GRIDLOCK '02 / West recreational venues. Include after vec3 math, before world authoring.
struct MB;
enum WestVenueKind { WV_TENNIS, WV_GOLF, WV_RANGE, WV_SCOPE };
struct WestVenue {
  WestVenueKind kind = WV_TENNIS;
  vec3 entry{}, origin{};       // World metres: approach spot, activity origin / eyepiece.
  float yaw = 0;                // yawDir(yaw) is local forward. Y is up.
  vec3 tee[3]{}, cup[3]{};      // Golf ground positions, world metres.
};
struct WestActivityVisual {
  int kind = -1;
  bool active = false, ballVisible = false;
  vec3 nearActor{},farActor{},ball{},marker{}; // actor feet; marker = current cup.
  float swingNear = 0, swingFar = 0;            // 1 at contact, decays to zero over .35s.
  vec3 targets[5]{};
  bool targetVisible[5]{};
  int hole = 0;                                // zero-based
  float aimYaw = 0, aimPitch = 0;
  WestVenue venue{};
};
// Artist-owned layout, adapted without re-authoring mesh data. A world package may replace
// the list callback at initialization. Never generate gameplay targets from mesh indices.
static int westAuthoredVenues(WestVenue *out,int cap) {
  if(!out || cap<1)return 0;
  WestVenue v[8]{};
  v[0].kind=WV_TENNIS;v[0].entry={-2280,40,-606};v[0].origin={-2280,40,-620};v[0].yaw=-PI*.5f;
  v[1].kind=WV_GOLF;v[1].tee[0]={-2520,40,-570};v[1].tee[1]={-2590,40,-450};v[1].tee[2]={-2450,40,-420};
  v[1].cup[0]={-2600,40,-490};v[1].cup[1]={-2470,40,-450};v[1].cup[2]={-2500,40,-550};
  v[1].entry=v[1].origin=v[1].tee[0];
  v[2].kind=WV_RANGE;v[2].entry=v[2].origin={-3060,40,-590};v[2].yaw=-PI*.5f;
  const float z[5]={-580,-572,-564,-556,-540};
  for(int i=0;i<5;i++){auto &s=v[3+i];s.kind=WV_SCOPE;s.entry={-1389.6f,40.2f,z[i]};s.origin={-1388.6f,41.75f,z[i]};}
  int n=std::min(8,cap);std::copy(v,v+n,out);return n;
}
static int (*westVenueList)(WestVenue*,int)=westAuthoredVenues;
static float (*westGolfGround)(float,float)=nullptr; // Optional override, otherwise the real terrainY in-game.
static void (*westDrawActivity)(MB&,const WestActivityVisual&)=nullptr;
static WestActivityVisual westActivityVisuals();

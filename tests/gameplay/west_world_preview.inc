// Feed the painter directly on the art branch, before the gameplay packages are merged.
// No alternate simulation is run here.
#if !__has_include("west/activities_game.inc")
struct WestActivityVisual {
  int kind=0;
  bool active=true,ballVisible=false;
  vec3 nearActor{},farActor{},ball{},marker{};
  float swingNear=0,swingFar=0;
  vec3 targets[5]{};
  bool targetVisible[5]{};
  int hole=0;
  float aimYaw=0,aimPitch=0;
  struct {vec3 entry{},origin{};float yaw=0;} venue;
};
#include "west/world_activity_draw.inc"
#endif
static void westWorldPreview(MB &b,vec3 eye) {
  if(len(eye-west::aircraft[1])<200)
    for(int i=0;i<3;i++) westAircraft(i,west::aircraft[i],{},.37f);
  WestActivityVisual v;
  v.active=true;
  if(len(eye-west::range)<40) {
    v.kind=2;
    for(int i=0;i<5;i++){v.targets[i]=west::plate(i);v.targetVisible[i]=i==3;}
  } else if(len(eye-west::court)<40) {
    v.kind=0; v.venue.yaw=-PI/2;
    v.nearActor=west::court+vec3{1,0,10};
    v.farActor=west::court+vec3{-1,0,-10};
    v.ballVisible=true;v.ball=west::court+vec3{.1f,1.4f,8};
    v.swingNear=.85f;
  } else if(len(eye-west::tees[0])<50) {
    v.kind=1; v.aimYaw=.75f*PI;
    v.nearActor=west::tees[0]+vec3{.78f,0,0};
    v.ballVisible=true;v.ball=west::tees[0]+vec3{0,.10f,0};
  } else return;
  westActivityArtistDraw(b,v);
}

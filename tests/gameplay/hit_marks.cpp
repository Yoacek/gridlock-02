// Real single-player damage dispatch; headless geometry, replay and private preference checks.
#define main previous_hit_regression
#include "npc_reactions.cpp"
#undef main
#include <fstream>
static void freshInk(){
  clean();for(auto &a:missions.act)a=CastMember();for(auto &a:missions.host)a=CastMember();
  fx.setBlood(false);fx.setBlood(true);fx.past=false;fx.ps.clear();fx.shades.clear();fx.glow.clear();
  sandbox.invulnerable=false;hero=Hero();hero.mode=PM_FOOT;hero.p={-10,0,0};gTime=20;
}
static void solidForTest(Solid s){
  const int id=int(W.sol.size());W.sol.push_back(s);W.mark.push_back(0);
  vec2 e=s.reach();for(int z=W.cz(s.cz-e.y);z<=W.cz(s.cz+e.y);++z)for(int x=W.cx(s.cx-e.x);x<=W.cx(s.cx+e.x);++x)W.cell[z*W.GX+x].push_back(id);
}
static void clearWorld(){for(auto &p:W.cell)p.clear(); W.sol.clear(); W.mark.clear();}
static int geometry(float t,int k){
  gTime=t;View v;v.eye={0,3.8f,5.2f};v.at={0,.25f,0};fx.emitQuads(v);
  return int(std::count_if(R.parts.begin(),R.parts.end(),[&](const PartV &p){return int(p.k)==k;}));
}
static std::string bytes(const std::filesystem::path &p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(){
  setvbuf(stdout,nullptr,_IONBF,0);gMap.build();life.net.build();
  W.cell.resize(W.GX*W.GZ);W.rcell.resize(W.GX*W.GZ);gDents.init();
  const int model=VK_SEDAN;CarModel m;CarBuild(model,1,CarBuild::defOf(model),m).build();m.body=CarArt::road(m.body,VEH[model].wheelR);
  for(auto &a:m.part)a=CarArt::road(a,VEH[model].wheelR);carArt.captureCabin(model,m);
  freshInk();folk(0,{0,0,0},.8f);
  shot({6,1,0},{6,1,6});check(!fx.inkCount,"ordinary missed shot produces no blood");
  auto aim=player.hitPose(0).j[J_CHEST];shot(aim,aim+vec3{0,0,7});
  check(fx.inkCount==1 && fx.inkHits[0].deposit>0 && life.npc[0].hp<1 && eventsOf(EV_PED_HIT)==1,"confirmed civilian hit produces one grounded mark record and unchanged gameplay incident");
  const auto hit=fx.inkHits[0];
  check(fabsf(hit.center.y-.012f)<.004f && dot(hit.normal,{0,1,0})>.999f && fabsf(dot(hit.normal,hit.u))<1e-4f,"road mark sits flush on asphalt");
  check(!geometry(hit.t-.2f,Fx::BLOOD_PRINT) && !geometry(hit.t-.2f,Fx::BLOOD_FLECK),"rewind before contact hides both effects");
  check(geometry(hit.t+.06f,Fx::BLOOD_FLECK)==6*Fx::INK_DASHES && !geometry(hit.t+.02f,Fx::BLOOD_PRINT),"contact dashes appear before the print lands");
  check(geometry(hit.t+.6f,Fx::BLOOD_PRINT)==6 && !geometry(hit.t+.6f,Fx::BLOOD_FLECK),"dashes vanish while one supported print remains");
  check(Fx::printOpacity(hit,hit.t+72)>0 && Fx::printOpacity(hit,hit.t+72)<Fx::printOpacity(hit,hit.t+2) &&
        !geometry(hit.t+Fx::INK_LIFE+.01f,Fx::BLOOD_PRINT),"finite 85-second mark fades before expiration");
  fx.past=true;fx.bloodHit(aim,{1,0,0},.4f);check(fx.inkCount==1,"replay draws history without generating new marks");fx.past=false;
  freshInk();folk(0,{.60f,0,0},.8f);hero.p={0,0,0};hero.yaw=0;player.clip=&CL_BAT;player.blow();
  check(fx.inkCount==1 && life.npc[0].hp<1,"real bat contact also produces exactly one effect");life.npc[0].on=false;player.blow();
  check(fx.inkCount==1,"a missed bat swing makes no new effect");
  freshInk();folk(0,{},.8f);life.npc[0].hp=0;life.hit(0,{0,1,0},{.4f,0,0},.15f);
  check(!fx.inkCount,"already defeated actor cannot add a print");
  freshInk();auto &cop=police.a[0];cop.on=true;cop.hp=.95f;cop.p={};auto &mirror=life.npc[NPC_N];mirror.on=true;mirror.p={};
  aim=player.hitPose(NPC_N).j[J_CHEST];shot(aim,aim+vec3{0,0,7});
  check(fx.inkCount==1 && cop.hp<.95f,"law actor contact resolves without mirror-double counting");
  freshInk();auto &named=missions.act[2];named.put(C_CHIP,{},0);named.p=named.home=named.to={};
  static Snap frame;frame.t=gTime;NpcS n;n.id=int16_t(900+named.who);n.p=named.p;n.yaw=named.yaw;n.phase=named.ph;n.speed=named.sp;
  aim=npcSkel(n,named.look,frame).j[J_CHEST];shot(aim,aim+vec3{0,0,6});
  check(fx.inkCount==1 && named.hp<1 && named.on,"named cast contact produces one print without retiring surviving cast");
  freshInk();auto &v=car(VK_SEDAN);aim=driver(v).j[J_CHEST];vec3 from{};
  bool vis=cabinLine(v,aim,false,from);if(vis)shot(aim,from);
  check(vis && fx.inkCount==1 && fx.inkHits[0].deposit<0 && v.driverHp<.68f,"occupied cabin hit has contact flecks but no world paint through the floor");
  freshInk();auto &empty=car(VK_SEDAN,{},DR_NONE);aim=head(empty);shot(aim,{10,aim.y,aim.z});
  check(fx.inkCount==0 && empty.health<1,"empty glass/body-only impact leaves no blood");
  freshInk();auto &roof=car(VK_SEDAN);aim=head(roof);shot(aim,{aim.x,7,aim.z});
  check(!fx.inkCount && roof.driverHp==.68f && roof.health<1,"occluding roof cannot stain the car or street");
  freshInk();hero.p={0,0,0};sandbox.invulnerable=true;player.bullet({0,1.22f,4},{0,0,-1},8,.4f,DR_GANG,-1);
  check(hero.hp==1 && !fx.inkCount,"undamaged invulnerable player produces no contact");sandbox.invulnerable=false;
  player.bullet({0,1.22f,4},{0,0,-1},8,.4f,DR_GANG,-1);check(fx.inkCount==1 && hero.hp<1,"actual player damage produces an effect");
  freshInk();Solid wall{};wall.t=SOL_BOX;wall.cx=2.9f;wall.cz=0;wall.hx=.13f;wall.hz=3;wall.cs=1;wall.y0=0;wall.ya=wall.yb=3;wall.surf=SF_BRICK;solidForTest(wall);
  player.bullet({2.1f,1.1f,0},{1,0,0},5,.35f,DR_PLAYER,-1);check(!fx.inkCount,"ordinary wall-only shot leaves no blood");
  fx.bloodHit({2.1f,1.1f,0},{1,0,0},.35f);auto w=fx.inkHits[0];
  check(w.deposit>0 && w.normal.x<-.99f && fabsf(w.center.x-(wall.cx-wall.hx-.016f))<.004f &&
        fabsf(dot(w.u,w.normal))+fabsf(dot(w.v,w.normal))<.001f,"nearby static wall receives a print on its actual supported face");
  clearWorld();freshInk();Solid ramp{};ramp.t=SOL_WEDGE;ramp.cx=ramp.cz=0;ramp.hx=ramp.hz=4;ramp.cs=1;ramp.y0=0;ramp.ya=.25f;ramp.yb=3;ramp.surf=SF_CONCRETE;solidForTest(ramp);
  float gy=W.ground(0,0,8).y;fx.bloodHit({0,gy+1,0},{1,0,0},.35f);auto slope=fx.inkHits[0];
  const Ground sg=W.ground(slope.center.x,slope.center.z,8);bool flush=slope.deposit>0&&sg.n.x<-.2f&&dot(sg.n,slope.normal)>.99f;
  for(int j=0;j<4;j++){vec3 p=slope.center+slope.u*(j&1?1.f:-1.f)+slope.v*(j&2?1.f:-1.f);flush&=fabsf(p.y-W.ground(p.x,p.z,9).y)<.027f;}
  check(flush,"every corner of the ramp print follows its slope rather than a horizontal billboard");
  clearWorld();freshInk();fx.bloodHit({0,62,0},{1,0,0},.5f);check(fx.inkHits[0].deposit<0,"airborne contact never projects to a distant road");
  float rx=SHORE_E+40;fx.bloodHit({rx,terrainY(rx,0)+.7f,0},{1,0,0},.5f);
  check(waterY(rx,0)>terrainY(rx,0) && fx.inkHits[1].deposit<0,"submerged ground is not a decal surface");
  freshInk();for(int i=0;i<5*Fx::INK_MAX+13;i++){gTime=20+i*.1f;fx.bloodHit({0,1,0},{1,0,0},.25f);}
  check(fx.inkCount==Fx::INK_MAX && fx.inkNext==13,"five ring revolutions stay fixed at 96 records with correct recycling");
  // Only an explicitly opted-in, throwaway test profile can exercise disk preferences.
  const char *profile=std::getenv("GRIDLOCK_INK_TEST_PROFILE");
  if(profile) {
    saves.dir=profile;saves.off=false;const auto dir=std::filesystem::path(profile);
    Saves::write(saves.dir,"save.txt","untouched private career sentinel");Saves::write(saves.dir,"graphics.txt","world_resolution native\n");
    front.option(Front::OPT_BLOOD,1);
    check(!fx.bloodOn && !fx.inkCount && !saves.readBlood() && front.optValue(Front::OPT_BLOOD)=="OFF","Options opt-out clears live effects and persists only its own preference");
    freshInk();fx.setBlood(false);folk(0,{},.8f);aim=player.hitPose(0).j[J_CHEST];shot(aim,aim+vec3{0,0,7});
    check(!fx.inkCount && life.npc[0].hp<1 && !geometry(20.3f,Fx::BLOOD_PRINT),"disabled effects never suppress damage, scoring or reactions");
    front.option(Front::OPT_BLOOD,-1);
    check(fx.bloodOn && saves.readBlood() && bytes(dir/"save.txt")=="untouched private career sentinel" &&
          bytes(dir/"graphics.txt")=="world_resolution native\n","reenable works and career and resolution files remain byte-for-byte unchanged");
  }
  return errors?1:0;
}


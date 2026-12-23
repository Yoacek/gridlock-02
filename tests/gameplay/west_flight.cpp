// Windows headless regression. No window, save writes, audio device, or injected OS input.
#define WinMain GridlockUnusedGuiEntry
#include "../../gridlock.cpp"
#include <stdexcept>
namespace FlightTest {
void expect(bool cond,const char *why) { if(!cond) throw std::runtime_error(why); }
void pass(const char *s) { printf("PASS %s\n",s); fflush(stdout); }
void ticks(int n,std::initializer_list<Key> keys={}) {
  Input k; for(Key e:keys) k.down[e]=true;
  for(int i=0;i<n;++i) { gTime+=DT; player.step(k,DT); }
}
void f() { Input k; k.down[K_ENTER]=k.hit[K_ENTER]=true; gTime+=DT; player.step(k,DT); }
void approach(int slot) { auto &a=westStands[slot]; player.toFoot(a.pose.p+vec3{0,0,3.4f},a.heading); }
void rig() {
  W.cell.resize(World::GX*World::GZ); W.rcell.resize(World::GX*World::GZ);
  for(int i=0;i<VEH_MAX;i++) cars.v[i].id=i;
  // Flat course inside the original map: tests stand independently of artist's city work.
  westFlightSpawn(0,FL_DODO,{0,0,100},0);
  westFlightSpawn(1,FL_CIVIL_HELI,{20,0,-80},0);
  westFlightSpawn(2,FL_POLICE_HELI,{40,0,-105},0);
}
void flight() {
  rig();
  auto &p=westStands[0];auto &c=westStands[1];auto &l=westStands[2];
  approach(0);expect(westBoardNear()==0,"walk-up board prompt");f();
  expect(hero.mode==PM_FLIGHT && westPilot==0 && hero.veh==-1,"F claims only the local plane pilot seat");
  ticks(180,{K_OLLIE});expect(p.landed && hero.p.y<.2f,"plane cannot take off while motionless");
  ticks(260,{K_UP}); expect(p.speed>12 && p.landed && p.pose.p.x>9,"actual runway roll before rotation");
  ticks(500,{K_UP,K_OLLIE}); expect(!p.landed && p.pose.p.y>10 && p.speed>28,"runway rotation, forward motion and positive climb");
  float y=p.pose.p.y, hd=p.heading; ticks(140,{K_RIGHT});expect(p.bank>.2f && qrot(p.pose.q,{0,0,1}).y<-.15f && wrapPi(p.heading-hd)>.34f,"turn input produces sustained bank and heading change");
  f();expect(westPilot==0 && hero.mode==PM_FLIGHT,"F in flight is rejected, not a midair exit");
  y=p.pose.p.y;ticks(160,{K_MANUAL});expect(p.pose.p.y<y-3,"descent key lowers the plane");
  ticks(1300,{K_MANUAL,K_DOWN}); expect(p.landed && p.speed<1 && fabsf(p.pose.p.y)<.2f,"plane settles, rolls out, and brakes");
  vec3 parked=p.pose.p;f();expect(hero.mode==PM_FOOT && westPilot==-1 && !p.pose.piloted && len(hero.p-parked)>2,"safe exit next to newly parked plane");
  f();expect(westPilot==0,"parked plane can be reboarded");f();pass("Pip: board, impossible takeoff blocked, runway roll, rotation, bank/turn, descent, landing, exit/reboard");
  approach(1); f(); ticks(390,{K_OLLIE});
  expect(!c.landed && c.pose.p.y>12 && len(flat(c.v))<.1f,"helicopter lifts without runway");
  ticks(160);vec3 hover=c.pose.p; ticks(360);
  expect(len(c.pose.p-hover)<.12f,"hands-off helicopter hover");
  ticks(230,{K_RIGHT,K_UP});expect(len(flat(c.pose.p-hover))>8 && wrapPi(c.heading)>1.4f,"rotorcraft moves and changes heading");
  ticks(120); ticks(900,{K_MANUAL}); expect(c.landed && c.speed<1 && c.pose.p.y<.1f,"vertical landing without forward roll");f();
  expect(hero.mode==PM_FOOT && !c.pose.piloted,"civil helicopter exit");
  pass("Glasswing: vertical takeoff, hands-off hover, yaw/translation, landing, exit");
  approach(2); f(); expect(!westCanDispatch() && westPilot==2,"police seat mutually exclusive with AI dispatch");
  ticks(240,{K_OLLIE}); expect(l.pose.p.y>6,"police helicopter pilot lift");
  static Snap one,two,mix; player.write(one);westFlightWrite(one);
  expect(one.aircraft[2].piloted && one.aircraft[2].kind==FL_POLICE_HELI && one.veh<0 && (one.flags&SNF_HIDE),"player and police airframe occupy exactly one snapshot slot");
  ticks(3,{K_OLLIE}); player.write(two);westFlightWrite(two); mixSnap(mix,one,two,.5f);
  expect(mix.aircraft[2].p.y>one.aircraft[2].p.y && mix.aircraft[2].p.y<two.aircraft[2].p.y,"replay snapshot interpolation");
  ticks(640,{K_MANUAL});f(); expect(westCanDispatch() && westPilot==-1,"landed police release allows normal dispatch");
  gMap.build(); streets.init(); police.init(); hero.heat=4;police.spawnT=police.beatT=police.rankT=12;
  police.dispatch(DT);expect(police.heli.on,"existing Air Four simulation dispatches");westDutyUpdate(police.heli.on);
  approach(2); expect(westBoardNear()<0,"AI-duty craft not simultaneously available on pad");one=Snap();westFlightWrite(one);police.write(one);
  expect(one.law.heli && one.aircraft[2].kind<0,"one visible police craft while on duty");
  police.clear(); police.heli.t=4;police.heli.p.y=hero.p.y+180;police.fly(DT);westDutyUpdate(police.heli.on);
  expect(!police.heli.on && !l.duty && !l.pose.piloted && len(l.pose.p-l.home)<.1f && westBoardNear()==2,"normal AI farewell returns the unique helicopter to its stand");
  pass("Air Four: pilot exclusion, snapshots/interpolation, existing AI dispatch, no duplicate, return, reboard");
  // A low roof with clearance for the rotorcraft at rest, but not enough to fly through it.
  Places::solid(l.home+vec3{0,5,0},{9,.4f,9},0); f();ticks(470,{K_OLLIE});
  expect(westPilot==2 && l.pose.p.y>1.0f && l.pose.p.y<1.85f,"climb cannot pop through the ceiling onto the roof");
  ticks(520,{K_MANUAL});expect(l.landed,"land under roof"); f();
  pass("clearance: low ceiling stops climb without snapping craft to roof");
  // Use only inputs from a parked stand for a directly approached, thin obstruction.
  auto &wing=westStands[3]; westFlightSpawn(3,FL_DODO,{90,0,-200},0);
  Places::solid({120,3,-200},{.10f,3,11},0); approach(3); f(); ticks(850,{K_UP});
  expect(wing.landed && wing.pose.p.x<117.1f && wing.pose.p.x>111.f && fabsf(wing.pose.p.y)<.05f,"thin wall stops nose; taxiing does not jump onto wall");
  f();expect(hero.mode==PM_FOOT,"exit after obstruction");pass("clearance: wing/body cannot taxi through a thin wall");
  auto savePose=l.pose.p; westFlightSpawn(2,FL_CIVIL_HELI,{600,0,0},2); expect(l.pose.kind==FL_POLICE_HELI && len(l.pose.p-savePose)<.01f,"streaming cannot duplicate/overwrite stand identity");
}
}
// Run separately on the merged map: collect only normal authored near-tile solids
// around the stands/runway. No GL uploads, window, GPU measurements or career profile.
static void actualAirport() {
  using namespace FlightTest;
  westFlightAirport();
  for(int i=0;i<3;i++) expect(inPlayableCity(westStands[i].home,5.5f),"actual airport outside the playable footprint (western map must be merged)");
  W.cell.resize(World::GX*World::GZ);W.rcell.resize(World::GX*World::GZ);
  gMap.build();W.listTiles();int ntiles=0;
  for(const auto &tile:W.tile) {
    if(tile->kind==TK_WATER || tile->x1< -3565 || tile->x0> -3100 || tile->z1<305 || tile->z0>430) continue;
    ++ntiles;Kit k;World::buildNear(*tile,k);
    int base=(int)W.props.size();W.props.insert(W.props.end(),k.props.begin(),k.props.end());
    for(auto s:k.sol) {
      if(s.prop>=0) s.prop+=base;
      vec2 r=s.reach();int i=(int)W.sol.size();W.sol.push_back(s);W.mark.push_back(0);
      for(int z=World::cz(s.cz-r.y-World::PAD);z<=World::cz(s.cz+r.y+World::PAD);z++)
        for(int x=World::cx(s.cx-r.x-World::PAD);x<=World::cx(s.cx+r.x+World::PAD);x++)
          W.cell[z*World::GX+x].push_back(i);
    }
  }
  expect(ntiles>0,"no authored tiles around real airfield");
  for(int i=0;i<3;i++) {
    auto &a=westStands[i];expect(fabsf(W.ground(a.home.x,a.home.z,a.home.y+1).y-a.home.y)<1.2f,"authored stand is not on its actual support");
    approach(i);f();expect(westPilot==i,"real stand unreachable by F");
    if(i==0){ ticks(530,{K_UP,K_OLLIE});expect(!a.landed && a.agl>3 && a.pose.p.x>a.home.x+38,"plane must take off using the authored runway");
      ticks(680,{K_DOWN,K_MANUAL}); }
    else {ticks(300,{K_OLLIE});expect(!a.landed && a.agl>7,"helicopter must clear its actual pad");ticks(550,{K_MANUAL});}
    expect(a.landed,"return to authored ground");f();expect(westPilot<0 && hero.mode==PM_FOOT,"real site landing and walkable exit");
  }
  printf("PASS physical western airport: %d authored tiles, %zu collider solids, all 3 actual stands and runway controls\n",ntiles,W.sol.size());
}
int main(int argc,char **argv){try{if(argc==2 && !strcmp(argv[1],"--airport"))actualAirport();else FlightTest::flight();return 0;}catch(const std::exception &e){fprintf(stderr,"FAIL: %s\n",e.what());return 2;}}

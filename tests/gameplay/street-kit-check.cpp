#include "../../windows/street_kit.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

using namespace StreetKit;

int main() {
  assert(WP_FISTS == 0 && WP_RPG == 5 && WP_N == 11);
  for (int i=0;i<WP_N;++i) {
    const float a=angle(i);
    assert(sector(std::cos(a),std::sin(a),.3f)==i);
    assert(sector(std::cos(a-SLICE*.49f),std::sin(a-SLICE*.49f),.3f)==i);
    assert(sector(std::cos(a+SLICE*.51f),std::sin(a+SLICE*.51f),.3f)==(i+1)%WP_N);
    assert(quickSlot(i)==(i<WP_QUICK_N?i:-1));
    if (gadget(i)) assert(!classicRanged(i) && charges(i) && catalog[i].refill>0 && catalog[i].grant>=catalog[i].refill);
  }
  assert(sector(0,.1f,.4f)==-1 && sector(.3f,0,.4f)==-1);
  assert(sector(std::numeric_limits<float>::quiet_NaN(),0,.4f)==-1);
  assert(contact(WP_GLIMMER,0,-1,0,1,0)==CONFETTI_STAGGER);
  assert(contact(WP_GLIMMER,4,0,0,1,0)==NO_CONTACT);
  assert(contact(WP_SNOWDAY,4,2,0,1,0)==POWDER_SLOW);
  assert(contact(WP_SNOWDAY,-4,0,0,1,0)==NO_CONTACT);
  assert(contact(WP_SNOWDAY,4,0,2,1,0)==NO_CONTACT);
  assert(contact(WP_TAFFY,4,1,0,1,0)==CANDY_BOUNCE);
  assert(contact(WP_TAFFY,1,4,0,1,0)==NO_CONTACT);
  assert(contact(WP_TAFFY,0,0,0,1,0)==NO_CONTACT);
  assert(contact(WP_NEON,2,0,0,1,0)==NO_CONTACT);
  assert(frostSpeed(2.f)<.31f && frostSpeed(0.f)==1.f);
  assert(primaryMarker(false,false)==NO_MARKER && primaryMarker(false,true)==PLAYER_PIN);
  assert(primaryMarker(true,false)==ACTIVE_GOAL && primaryMarker(true,true)==ACTIVE_GOAL);
  assert(distance(0,0)=="0 m" && distance(3,4)=="5 m" && distance(-3,-4)=="5 m");
  assert(distance(999.44f,0)=="999 m" && distance(999.7f,0)=="1.00 km" && distance(1000,0)=="1.00 km");
  assert(distance(1500,2000)=="2.50 km" && distance(9999,9999)=="14.14 km");
  assert(distance(std::numeric_limits<float>::infinity(),0).empty());

  int reserve[WP_N]{};
  assert(reserveWidth(reserve,WP_N)==4);
  reserve[WP_RIFLE]=2;assert(reserveWidth(reserve,WP_N)==6);
  reserve[WP_RPG]=1;assert(reserveWidth(reserve,WP_N)==6);
  reserve[WP_GLIMMER]=3;assert(reserveWidth(reserve,WP_N)==7);
  reserve[WP_KITE]=9;assert(reserveWidth(reserve,WP_N)==WP_N);

  bool owned[WP_N]{};
  owned[WP_FISTS]=owned[WP_BAT]=owned[WP_NEON]=true;
  Wheel w;
  Controls in{true,true,false,false,false,false,0,0,0,0,0};
  auto cycle = [&](){ return w.update(in,WP_BAT,owned); };
  auto center = [&](int id) {in.dx=90*std::cos(angle(id));in.dy=90*std::sin(angle(id));};
  assert(cycle().opened && w.active && w.hovered==WP_BAT);
  in.cycle=1;assert(cycle().spent && w.hovered==WP_NEON);
  in.cycle=0;in.keyboard=false;assert(cycle().equip==WP_NEON && !w.active);

  in.keyboard=true;assert(cycle().opened);
  center(WP_SNOWDAY);cycle();assert(w.hovered==WP_SNOWDAY);
  in.dx=in.dy=0;in.keyboard=false;assert(cycle().equip==-1 && !w.active);

  in.keyboard=true;assert(cycle().opened);
  center(WP_NEON);cycle();assert(w.hovered==WP_NEON);
  in.dx=in.dy=0;in.cancel=true;assert(cycle().equip==-1 && !w.active);
  in.cancel=false;assert(!cycle().opened); // wait for physical release after Escape or click
  in.keyboard=false;cycle();in.keyboard=true;assert(cycle().opened);
  in.confirm=true;assert(cycle().equip==WP_BAT && !w.active);
  in.confirm=false;assert(!cycle().opened); // cannot repeatedly confirm while still holding I

  in.keyboard=false;cycle();
  in.eligible=false;in.keyboard=true;assert(!cycle().opened);
  in.eligible=true;assert(!cycle().opened); // hold began in a protected menu or vehicle
  in.keyboard=false;cycle();in.keyboard=true;assert(cycle().opened);
  in.eligible=false;assert(cycle().spent && !w.active && cycle().equip==-1);

  in.keyboard=false;cycle();
  in={true,false,true,true,false,false,0,0,0,std::cos(angle(WP_NEON)),std::sin(angle(WP_NEON))};
  assert(cycle().opened && w.padOwner && w.hovered==WP_NEON);
  in.sx=in.sy=0;cycle();assert(w.hovered==WP_NEON); // stick may return to neutral before releasing
  in.shoulder=false;assert(cycle().equip==WP_NEON);
  in.shoulder=true;assert(cycle().opened);
  in.connected=false;in.shoulder=false;assert(cycle().equip==-1 && !w.active); // unplug is not a commit
  in.connected=true;in.shoulder=true;assert(cycle().opened);
  in.cancel=true;in.confirm=true;assert(cycle().equip==-1 && !w.active); // cancel wins simultaneous input

  std::cout << "PASS: 11 fixed sectors, six legacy hotkeys, cartography, reserve compatibility, mouse, keyboard, gamepad and focus guards\n";
}

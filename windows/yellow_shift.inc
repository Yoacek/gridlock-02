// Portable game code (the single-TU Win32 fixture also copies this include directory).
bool YellowShift::offer(Vehicle&c,CastMember&a,Rng&r){
  std::vector<std::pair<float,int>> people;
  for(int i=0;i<NPC_N;i++){auto&n=life.npc[i];float d=len(flat(n.p-c.p));if(d<20 || d>105 || !available(n) || n.id==lastResident)continue;
    people.push_back({d-16*dot(norm(flat(n.p-c.p)),c.fwd())+(n.act==Life::AC_HAIL?-40:0),i});}
  std::sort(people.begin(),people.end());
  int resident=-1;Stop chosen;float best=1e9f;
  for(size_t j=0;j<std::min<size_t>(8,people.size());j++){
    auto &n=life.npc[people[j].second];float s=0;int id=gMap.nearest(n.p,&s,{},false,15);
    if(id<0)continue;while(gMap.lane[id].right>=0)id=gMap.lane[id].right;
    Stop q;if(!stop(id,s,true,q) || len(n.p-q.foot)>5.6f || !W.clear(n.p+vec3{0,.9f,0},q.foot+vec3{0,.9f,0}))continue;
    float m=roadDistance(c.p,q.car,c.fwd());if(m<0 || m>420)continue;
    float cost=m*.52f+people[j].first;if(cost<best){best=cost;chosen=q;resident=people[j].second;}
  }
  if(chosen.lane<0){
    std::vector<int> ls;gMap.around(c.p,118,ls);if(ls.empty())return false;
    for(int j=0;j<52;j++){
      int id=ls[r.i(int(ls.size()))];const auto&l=gMap.lane[id];if(l.len<27)continue;
      Stop q;if(!stop(id,r.r(10,l.len-10),true,q))continue;float d=len(flat(q.car-c.p));if(d<30||d>110)continue;
      float m=roadDistance(c.p,q.car,c.fwd());if(m<0 || m>410)continue;
      float cost=m*.55f+d*.2f+(life.seen(q.foot)?13:0);if(cost<best){best=cost;chosen=q;}
    }
  }
  if(chosen.lane<0)return false;
  float m=0;Stop to;if(!destination(r,chosen,to,m))return false;
  pick=chosen;dest=to;alternate=Stop();metres=m;base=8+int(ceilf(m/32.f));lastPaid=0;extraTip=0;eventDone=eventLive=expired=end=paid=unpaidExit=false;
  taste=lastTaste=varied(r,TASTES,lastTaste);extra=lastExtra=varied(r,EXTRAS,lastExtra);
  vec3 from=resident<0?pick.foot:life.npc[resident].p;float yaw=atan2f(c.p.z-from.z,c.p.x-from.x);
  a.put(C_FARE,from,yaw,r.next());
  if(resident>=0){auto&n=life.npc[resident];a.look=n.look;a.yaw=n.yaw;a.ph=n.phase;a.hp=n.hp;a.p=n.p;life.drop(resident);}
  a.home=pick.foot;a.walk(pick.foot,1.35f);a.face=yaw;a.hailFrom=gTime;a.hailTo=gTime+300.f;
  return true;
}
void Missions::endTaxiActor() {
  auto&m=yellow;if(m.cab>=0&&m.cab<VEH_MAX){
    auto&v=cars.v[m.cab];if(v.on && v.gen==m.gen){if(m.originalRoof)v.lights|=VL_TAXI;else v.lights&=~VL_TAXI;}
  }
  auto&a=act[0];a.hailTo=std::min(a.hailTo,gTime);
  // A passenger still seated after an emergency belongs to releaseFares()/the car, not two scripts.
  if(a.on){YellowShift::street(a,hero.dead || hero.busted || hero.stars()>0,m.lastResident);if(a.on)a.walk(a.p+yawDir(a.yaw)*12,1.5f,true);}
  m=YellowShift();
}
static std::string yellowEventText(const YellowShift&m) {
  if(!m.eventLive)return m.eventDone ? (m.extraTip?fmt("Extra tip secured: +$%d",m.extraTip):"Request passed. Base fare unchanged.") : "";
  float seconds=std::max(0.f,(m.extra==YellowShift::POLAROID?25.f:m.extra==YellowShift::BIRTHDAY?16.f:18.f)-m.eventAge);
  if(m.extra==YellowShift::BIRTHDAY)return fmt("H twice: %d / 2 honks   |   %ds   |   +$8",m.honks,int(ceilf(seconds)));
  if(m.extra==YellowShift::POLAROID)return fmt("9-22 MPH (15-36 km/h)   %.1f/4s   +$10",std::min(4.f,m.progress));
  return fmt("ENTER change venue   /   X keep route   |   +$14");
}
void Missions::taxi(float dt) {
  using Y=YellowShift;auto&m=yellow;auto&a=act[0];auto*c=mine();
  // Every award sits below these checks. A swapped cab/generation, wanted driver or lost
  // actor cannot settle an old fare. No police immunity is applied to an honest day job.
  if(lostCastJob==TAXI || a.hp<=0){lostCastJob=-1;quit("FARE LOST");return;}
  if(hero.dead || hero.busted || hero.stars()>0){quit(hero.stars()?"SHIFT SUSPENDED: WANTED":"SHIFT INTERRUPTED");return;}
  if(!m.match(c)){quit("END OF SHIFT: CAB LEFT");return;}
  if(st==Y::METER && (a.seatedIn!=m.cab || a.seatGen!=m.gen || a.seat<1 || !canWalkOutOfSeat(*c,a.seat))){quit("FARE INTERRUPTED");return;}
  const bool yes=m.accept,no=m.pass,honk=m.horn;m.accept=m.pass=m.horn=false;
  if(m.off || gKeys.act){
    m.off=false;gKeys.act=false;
    if(st==Y::METER){m.end=m.unpaidExit=true;m.eventLive=false;}
    else {quit("OFF DUTY");return;}
  }
  if(st==Y::SEARCH || st==Y::OFFER)c->lights|=VL_TAXI;else c->lights&=~VL_TAXI;
  auto flag=[&](vec3 at,const char*label,unsigned color,float size){
    gDash.task.clear();gDash.goalOn=true;gDash.goal=at;gDash.blip(at,color,BI_GOAL,true,label);beacons.add(at,size,color);
  };
  if(st==Y::SEARCH){
    gDash.goalOn=false;gDash.task.clear();
    if((m.searchIn-=dt)<=0){m.searchIn=1.35f;if(m.offer(*c,a,r)){next(Y::OFFER);snd.play(SX_PAGER,.34f);}}
    return;
  }
  if(st==Y::OFFER || st==Y::PICKUP){
    const float d=len(flat(a.p-c->p));
    flag(a.p,"Hailing passenger",st==Y::OFFER?0xffd24b:0x79e8c1,1.05f);
    if((no && st==Y::OFFER) || d>300 || (st==Y::OFFER && t>40) || (st==Y::PICKUP && t>125)){
      a.hailTo=gTime;Y::street(a,false,m.lastResident);
      // Occupied ambient pool: finish the ordinary walk before recycling this cast slot.
      if(a.on)a.walk(a.p+m.pick.dir*9,1.4f,true);
      m.lastPaid=0;m.searchIn=2.2f;next(Y::RELEASE);gDash.goalOn=false;return;
    }
    if(st==Y::OFFER){
      if(yes){a.hailTo=gTime;next(Y::PICKUP);snd.play(SX_CLICK,.5f);}
      return;
    }
    const float speed=len(c->v);
    if(d>10.5f || speed>1.19f){
      if(a.approaching){a.approaching=false;a.walk(m.pick.foot,1.5f);}
      return;
    }
    if(gTime<c->boardingUntil)return;
    const int preferred=c->local(a.p).z>0?3:2;
    const int door=a.approaching?a.seat:preferred;int usable=-1;
    for(int s:{door,5-door})if(s>=2 && s<=3 && !seatedNpc(*c,s) && !(c->passengerDown&(1u<<s)) && Player::roomAt(doorFoot(*c,s),c->id)){usable=s;break;}
    if(usable<0)return;
    a.seat=usable;
    if(a.board(*c,usable,2.1f)){
      m.startMeter(*c);next(Y::METER);
      gDash.talk(Y::name(m.taste),m.dest.name+". "+Y::preference(m.taste));
    }
    return;
  }
  if(st==Y::RELEASE){
    gDash.goalOn=false;gDash.task.clear();
    if(gTime>=a.doorUntil && a.on)Y::street(a,false,m.lastResident);
    if(!a.on && t>1.05f){if(m.end){quit("OFF DUTY");return;}m.searchIn=std::max(.45f,m.searchIn);next(Y::SEARCH);}
    return;
  }
  if(st!=Y::METER)return;
  // Wait for the actor to finish settling into the same fitted rear seat before starting the meter.
  // Distant geometry is streamed. Check the final curb against actual loaded sidewalk/parked cars
  // on approach and slide along the same legal curb if a static obstruction occupies the first spot.
  if(!m.unpaidExit && !m.curbChecked && m.dest.along>=0 && len(flat(c->p-m.dest.car))<82.f && Driver::loaded(m.dest.car)){
    m.curbChecked=true;
    for(float offset:{0.f,7.f,-7.f,13.f,-13.f,20.f,-20.f,28.f,-28.f}){
      Y::Stop open;if(!Y::stop(m.dest.lane,m.dest.along+offset,true,open))continue;
      m.dest=open;break;
    }
  }
  if(!m.unpaidExit)flag(m.dest.car,"Passenger drop-off",0x79e8c1,3.8f);else {gDash.goalOn=false;gDash.task.clear();}
  if(gTime<a.doorUntil)return;
  const float d=len(flat(c->p-m.dest.car)),speed=len(flat(c->v));
  float travel=len(flat(c->p-m.lastPos));if(travel<12)m.driven+=travel;
  m.lastPos=c->p;m.meterAge+=dt;
  const float rough=m.comfort(*c,dt,d<19);
  if(m.stress>=100.f && !m.unpaidExit){
    m.unpaidExit=true;m.eventLive=false;gDash.talk(Y::name(m.taste),"That's my limit. Pull over and let me out.");
    gDash.goalOn=false;
  } else if(m.stress>=72 && !(m.flags&2)){
    m.flags|=2;gDash.talk(Y::name(m.taste),m.taste==Y::THRILL && m.slow>4.5f?"I asked for a yellow rocket, not a yellow bench.":"This ride is nearly over. Take it easy.");
  } else if(m.stress>=42 && !(m.flags&1)){
    m.flags|=1;gDash.talk(Y::name(m.taste),Y::preference(m.taste));
  }
  if(!m.unpaidExit && !m.eventLive && !m.eventDone && d>70 && ((m.meterAge>7 && m.driven>38)||m.meterAge>23)){
    m.eventLive=true;m.eventAge=m.progress=0;m.honks=0;
    if(m.extra==Y::ENCORE){
      Y::Stop now;now.car=c->p;now.dir=c->fwd();float additional=0;
      if(!m.destination(r,now,m.alternate,additional,&m.dest))m.extra=Y::POLAROID;
    }
    const std::string msg=m.extra==Y::BIRTHDAY?"My sister's birthday! Two quick honks for her? Eight bucks extra.":m.extra==Y::POLAROID?
      "Keep it steady at 9 to 22 mph for four seconds. Ten extra for a skyline Polaroid.":
      "The band moved to "+m.alternate.name+". Change the drop? Fourteen extra.";
    gDash.talk(Y::name(m.taste),msg);snd.play(SX_PAGER,.3f);
  } else if(m.eventLive && !m.unpaidExit){
    m.eventAge+=dt;bool done=false;
    if(m.extra==Y::BIRTHDAY){if(honk)++m.honks;if(m.honks>=2){m.extraTip=8;done=true;}else if(m.eventAge>=16)done=true;}
    else if(m.extra==Y::POLAROID){if(speed>=15.f/3.6f && speed<=10 && rough<.65f && m.collisionHold<=0)m.progress+=dt;else m.progress=0;
      if(m.progress>=4){m.extraTip=10;done=true;}else if(m.eventAge>=25)done=true;}
    else if(yes){m.dest=m.alternate;m.curbChecked=false;m.extraTip=14;done=true;flag(m.dest.car,"Changed drop-off",0x79e8c1,3.8f);}
    else if(no || m.eventAge>=18)done=true;
    if(done){m.eventDone=true;m.eventLive=false;if(m.extraTip){snd.play(SX_CLICK,.55f);gDash.talk(Y::name(m.taste),
       m.extra==Y::BIRTHDAY?"She heard it! That's the birthday tip.":m.extra==Y::POLAROID?"That one's going on my wall. Keep the extra ten.":"Thanks. The new venue is on your map.");}}
  }
  // Nearest safe door only; no throwing a passenger out of a moving car, through a wall or onto a different road deck.
  const bool arrived=near2(m.dest.car,c->p,8.0f,2.6f);
  if(!m.unpaidExit && !arrived || speed>=.85f || fabsf(c->v.y)>.62f || c->up().y<.7f || gTime<c->boardingUntil)return;
  float side=0;
  auto safe=[&](float sd){
    vec3 q=doorFoot(*c,a.seat,sd);return fabsf(q.y-c->p.y)<1.07f && Player::roomAt(q,c->id) && W.clear(c->at({c->s().seat.x,c->s().cy,0}),q+vec3{0,.82f,0});
  };
  if(!safe(0)){side=doorAxis(*c,a.seat,0).z>0?-1.f:1.f;if(!safe(side))return;}
  a.alight(*c,a.seat,side);if(a.hp<=0 || !a.on){quit("FARE INTERRUPTED");return;}
  a.walk(a.p+(m.unpaidExit?c->fwd():m.dest.dir)*7,1.4f,true);
  m.lastPaid=0;
  if(!m.unpaidExit && !m.paid){ // commit before calling the wallet/feedback layer
    m.paid=true;streak++;++m.deliveries;
    const long tip=m.tip(),totalFare=m.base+tip+m.extraTip;m.lastPaid=int(totalFare);shift+=totalFare;
    const auto receipt=fmt("Fare $%d  +  tip $%ld  +  extra $%d",m.base,tip,m.extraTip);
    places.pay(totalFare,receipt.c_str());yellowCheckpoint();
  } else {streak=0;gDash.say("NO CHARGE",m.end?"Driver ended the fare":"Passenger ended the fare",0xffc64a,2.4f);}
  gDash.goalOn=false;gDash.task.clear();m.searchIn=1.2f;next(Y::RELEASE);
}

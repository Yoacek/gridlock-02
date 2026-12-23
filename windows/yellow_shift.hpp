// Yellow Shift is an extension of Missions::TAXI, not a second passenger or vehicle system.
// It is intentionally session-only: only a fare actually paid to Places is career progress.
static void yellowCheckpoint();
struct YellowShift {
  enum Stage { SEARCH, OFFER, PICKUP, METER, RELEASE };
  enum Taste { VINYL, CLOCK, TOURIST, THRILL, TASTES };
  enum Extra { BIRTHDAY, POLAROID, ENCORE, EXTRAS };
  struct Stop { vec3 car{}, foot{}, dir{}; int lane=-1; std::string name; float along=-1; };
  int cab=-1, taste=VINYL, lastTaste=-1, extra=BIRTHDAY, lastExtra=-1;
  uint32_t gen=0; bool originalRoof=false, end=false, unpaidExit=false, paid=false, expired=false;
  bool accept=false, pass=false, horn=false, off=false, eventLive=false, eventDone=false, curbChecked=false;
  int flags=0, lastResident=-1, honks=0, base=0, extraTip=0, lastPaid=0, deliveries=0;
  Stop pick, dest, alternate;
  float searchIn=0, meterAge=0, stress=0, worst=0, hp=1, avgSpeed=0, slow=0, collisionHold=0, eventAge=0, progress=0, metres=0, driven=0;
  vec3 lastPos{};
  static const char *name(int i){static const char*n[]={"Record collector","Bike courier","Sightseer","Thrill seeker"};return n[i];}
  static const char *preference(int i){static const char*n[]={"Easy brakes. That record is a first pressing.","Keep moving. The messenger clock is running.","Take it steady. I want to see the city.","Give me speed and clean corners!"};return n[i];}
  static const char *sign(int i){static const char*n[]={"GENTLE BRAKES","NO LONG IDLES","MAX 29 MPH / 47 KM/H","28+ MPH / 45+ KM/H"};return n[i];}
  static const char *extraName(int i){static const char*n[]={"BIRTHDAY SIGNAL","WINDOW POLAROID","ENCORE VENUE"};return n[i];}
  static bool wheel(const Vehicle*c){return c && c->on && hero.mode==PM_CAR && hero.veh==c->id && c->driver==DR_PLAYER && c->kind==VK_CAB && !c->wrecked && c->health>.04f && c->fireT<=0;}
  static bool vacant(const Vehicle&c){
    if(c.boardingUntil>gTime || c.releaseSeats || c.passengerDown)return false;
    for(int q=1;q<=3;q++)if(c.wornSeat[q]>=0 || seatedNpc(c,q))return false;
    return true;
  }
  bool match(const Vehicle*c)const{return wheel(c) && c->id==cab && c->gen==gen;}
  static std::string distance(float m){return m>=1000?fmt("%.1f km",m*.001f):fmt("%d m",int(std::max(0.f,m)+.5f));}
  static int varied(Rng&r,int n,int last){if(last<0)return r.i(n);int k=r.i(n-1);return k>=last?k+1:k;}
  static void street(CastMember&a,bool alarm,int &id){
    if(!a.on || a.hp<=0 || a.seatedIn>=0)return;
    const bool alarmed=alarm || gTime<a.alarmUntil;
    // Normal passengers return to the walking network, not the carjacking/evacuation state.
    // Avoid stealing a visible actor if this handoff cannot allocate a civilian slot.
    const int p=alarmed ? life.stepOut(a.p,a.yaw,a.look,1) : life.hire(a.look,a.p,a.yaw);
    if(p<0)return;
    auto&n=life.npc[p];if(!alarmed){n.was=n.p;n.gy=n.p.y;n.dir=yawDir(n.yaw);life.release(p);}
    n.look=a.look;n.lk=gWardrobe.put(n.look);n.hp=a.hp;n.phase=a.ph;id=n.id;
    if(gTime<a.doorUntil){
      n.doorUntil=a.doorUntil;
      for(auto &d:doorLedger.events)if(d.car==a.doorCar && d.gen==a.doorGen && d.seat==a.seat && !d.ingress && d.at==a.doorFrom)d.footNpc=p;
    }
    a.on=false;a.approaching=false;a.doorCar=-1;a.doorUntil=-1;
  }
  // Passenger stand + adjacent stopping position from the actual outer lane and road width.
  // Never pick a bridge/intersection, river, construction-closed lane or outside the city.
  static bool stop(int id,float s,bool local,Stop&out) {
    if(id<0 || id>=int(gMap.lane.size()))return false;
    const Lane&l=gMap.lane[id];
    if(l.link || l.road<0 || l.right>=0 || l.len<27 || (id<int(traffic.geo.size()) && traffic.geo[id].shut))return false;
    const Road&rd=gMap.road[l.road];const auto&ofs=l.n0==rd.n0?rd.fwd:rd.back;
    if(rd.kind==RK_BRIDGE || l.idx<0 || l.idx>=int(ofs.size()))return false;
    vec3 f,p=gMap.at(id,clampf(s,10.f,l.len-10.f),&f); f=norm(flat(f));vec3 right{-f.z,0,f.x};
    const float edge=rd.hw-ofs[l.idx];
    if(edge<.6f || edge>17.f || !inPlayableCity(p,1))return false;
    vec3 car=p+right*(edge-1.42f),foot=p+right*(edge+1.15f);
    if(!inPlayableCity(car,1.4f)||!inPlayableCity(foot,.65f)||inRiver(car.x)||inRiver(foot.x))return false;
    if(local){
      if(!Driver::loaded(car)||!Driver::loaded(foot))return false;
      car.y=W.ground(car.x,car.z,p.y+.75f).y;foot.y=W.ground(foot.x,foot.z,p.y+.85f).y;
      if(fabsf(car.y-p.y)>.62f || fabsf(foot.y-car.y)>.61f || !Player::roomAt(foot) ||
          !W.clear(car+vec3{0,.92f,0},foot+vec3{0,.92f,0}))return false;
      // A spot may be on legal asphalt yet occupied by a parked vehicle.
      for(const Vehicle&v:cars.v)if(v.on && v.id!=hero.veh && len(flat(v.p-car))<v.s().half.x+1.55f && fabsf(v.p.y-car.y)<2)return false;
    }
    out.car=car;out.foot=foot;out.dir=f;out.lane=id;out.along=clampf(s,10.f,l.len-10.f);out.name=std::string(gMap.nameAt(car))+", "+DS_NAME[districtAt(car)];return true;
  }
  static float roadDistance(vec3 a,vec3 b,vec3 head){
    const auto path=gMap.route(a,b,head);if(path.size()<2)return -1;
    float sum=0;for(size_t n=1;n<path.size();n++)sum+=len(path[n]-path[n-1]);return sum;
  }
  bool destination(Rng&r,const Stop&origin,Stop&out,float &roadMetres,const Stop*avoid=nullptr)const {
    std::vector<int> lanes;gMap.around(origin.car,720,lanes);
    if(lanes.empty())return false;
    for(int j=0;j<90;j++){
      int id=lanes[r.i(int(lanes.size()))];const Lane&l=gMap.lane[id];if(l.len<27)continue;
      Stop q;if(!stop(id,r.r(10,l.len-10),false,q))continue;
      const float dist=len(flat(q.car-origin.car));
      if(dist<220 || dist>680 || (q.car.x<-900)!=(origin.car.x<-900) || (avoid && len(flat(q.car-avoid->car))<140))continue;
      float m=roadDistance(origin.car,q.car,origin.dir);if(m<235 || m>1500)continue;
      out=q;roadMetres=m;return true;
    }
    return false;
  }
  // Prefer an actual unoccupied pedestrian already on this pavement. Never take a vendor,
  // police/story puppet, child of a paired walk, casualty or person responding to a threat.
  static bool available(const Life::Npc&n){return n.on && !n.puppet && !n.vendor && !n.jay && n.rag<0 && n.hp>.9f && n.mate<0 && n.site<0 &&
    n.post<0 && n.kit==0 && n.pendingFlinch<0 && n.dread<=0 && n.fuss<=0 && n.stun<=0 && n.limp<=0 && gTime>=n.doorUntil &&
    (n.mode==Life::M_WALK || (n.mode==Life::M_ACT && n.act==Life::AC_HAIL));}
  bool offer(Vehicle&c,CastMember&a,Rng&r);
  void startMeter(const Vehicle&c){hp=c.health;avgSpeed=len(flat(c.v));lastPos=c.p;driven=0;stress=worst=slow=meterAge=collisionHold=eventAge=progress=0;
    honks=extraTip=0;curbChecked=false;paid=eventLive=eventDone=expired=unpaidExit=false;flags=0;}
  float comfort(const Vehicle&c,float dt,bool parking){
    const float speed=len(flat(c.v)), loss=std::max(0.f,hp-c.health);hp=c.health;
    const float brake=std::max(0.f,(avgSpeed-speed)*4.f);avgSpeed=damp(avgSpeed,speed,4.f,dt);
    const float corner=fabsf(c.w.y)*speed, skid=fabsf(dot(c.v,c.right()));
    collisionHold=std::max(0.f,collisionHold-dt);
    // New collision events and actual health deltas measure impacts, not real-time frame rate.
    float smash=loss*135.f;
    if(collisionHold<=0)for(const auto&e:gEvents.last)if(e.type==EV_CRASH && e.who==c.id && e.mag>3.7f)
      smash=std::max(smash,std::min(22.f,(e.mag-3.7f)*1.6f));
    if(smash>1.f)collisionHold=.6f;
    const float rough=std::max(0.f,brake-4.8f)*1.1f+std::max(0.f,corner-5.f)*.24f+std::max(0.f,skid-3.2f)*.7f;
    const bool energy=(speed>=12.5f && rough<4.2f) || (speed>8.5f && corner>3.f && corner<12.f && brake<10.f && skid<6.f);
    slow=(!parking && (taste==THRILL ? speed<11.1f && !energy : speed<2.f))?slow+dt:0;
    float rate=rough;
    if(taste==VINYL)rate+=std::max(0.f,brake-2.6f)*2.8f+std::max(0.f,corner-3.7f)*.38f;
    else if(taste==CLOCK)rate+=slow>6 ? 1.65f : 0;
    else if(taste==TOURIST)rate+=std::max(0.f,speed-13.f)*.85f+std::max(0.f,corner-4.2f)*.32f;
    else {rate=rough*.45f+(slow>4.5f?2.45f:0);if(energy)rate-=2.2f;}
    // No penalty while the door is working, and a normal red light won't wreck a fare.
    if(speed>3 && rough<.3f && (taste!=THRILL || speed>=11))rate-=.44f;
    if(!parking && meterAge>22 && driven<5 && slow>18 && taste!=THRILL)rate+=.65f;
    stress=clampf(stress+smash+dt*rate,0.f,100.f);worst=std::max(worst,stress);
    return rough;
  }
  long tip()const{return std::max(0L,long(floorf(base*.42f*(1.f-worst*.01f)+.5f)));}
};

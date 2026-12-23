// Include after the game definition. No window/input capture, profile access or system event injection.
// If used by the integrated native harness, run ONLY in its disposable fresh world.
struct TrafficTest {
  static void keepLocalTraffic() { traffic.last=hero.p; }
  static void initCity() {
    gMap.build();W.cell.resize(World::GX*World::GZ);W.rcell.resize(World::GX*World::GZ);
    for(int i=0;i<VEH_MAX;i++) cars.v[i].id=i;
    traffic.survey();traffic.ag.resize(Traffic::AG);traffic.cell.assign(1024,-1);traffic.ready=true;
  }
  static void clearStreet() {
    cabRide.clear(); for(auto &a:traffic.ag) if(a.on) traffic.drop(a);
    for(auto &v:cars.v) if(v.on) cars.remove(v.id);
    std::fill(traffic.slot,traffic.slot+VEH_MAX,0u);
    traffic.sort();hero.dead=hero.busted=false; hero.heat=0; hero.cash=100;missions.cur=-1;
    gDash.pinOn=false;traffic.cabAfterSkip=0;
  }
  static void check(bool b,const char *name) {
    if(!b) throw std::runtime_error(std::string("TAXI FAIL: ")+name);
  }
  static void key(Key k) {Input in;in.hit[k]=true;cabRide.keys(in);}
  static int madeCab(int id,float s) {
    vec3 at=gMap.at(id,s);
    auto src=hero.p;hero.p=at+vec3{50,0,50};bool ok=traffic.put(id,s,true,VK_CAB);hero.p=src;
    if(!ok)return -1;
    for(int i=0;i<Traffic::AG;i++) if(traffic.ag[i].on && traffic.ag[i].gen==cars.gens) return i;return -1;
  }
  static void refreshTraffic(){traffic.sort();traffic.obstacles();}
  static void stepOne() {
    gTime+=DT;traffic.tick++;traffic.clock_=gTime;
    traffic.sort();traffic.obstacles();
    for(int i=0;i<Traffic::AG;i++) if(traffic.ag[i].on) {
      traffic.think(i);traffic.move(i,DT);traffic.ag[i].at=traffic.tick;traffic.sync(i,DT);
    }
    traffic.promote(hero.p);cabRide.step(DT);
  }
  static void toMeter() {
    clearStreet();
    // Exactly one honest driver in an outer lane near the skate block, heading toward the caller.
    std::vector<int> nearby;gMap.around({-33,0,0},110,nearby);
    for(int lane:nearby){
      const auto &l=gMap.lane[lane];if(l.link||l.right>=0||l.len<62||traffic.geo[lane].shut)continue;
      auto pickup=CabRide::point(lane,l.len*.66f);
      int i=madeCab(lane,pickup.s-26);if(i<0)continue;
      traffic.ag[i].v=6; player.toFoot(pickup.curb,0);traffic.promote(hero.p);key(K_HORN);
      check(cabRide.phase==CabRide::PICKUP && cabRide.agent==i,"H reserved the real, driver-occupied, vacant cab");
      key(K_HORN);check(cabRide.phase==CabRide::PICKUP,"early H preserves summon");bool flashed=false,unlit=false;float started=traffic.ag[i].s;
      for(int n=0;n<4800&&!cabRide.ready;n++){stepOne();bool on=traffic.ag[i].lights&VL_HEAD;flashed|=on;unlit|=!on;}
      check(cabRide.ready && cabRide.slot()>=0 && traffic.ag[i].s>started+5 && flashed,"cab followed lane, flashed and stopped");
      auto &a=traffic.ag[i];auto &c=cars.v[a.car];
      player.toFoot(a.p+c.right()*2.2f,0);key(K_HORN);
      check(cabRide.phase!=CabRide::METER && cabRide.phase!=CabRide::OFF,"H starts rear door entry before the meter");
      for(int tick=0;tick<800 && cabRide.phase!=CabRide::METER && cabRide.phase!=CabRide::OFF;tick++) stepOne();
      check(cabRide.phase==CabRide::METER && hero.mode==PM_PASSENGER && hero.veh<0 && !a.vacant && !c.stolen && c.driver==DR_CIVIL && hero.stars()==0,"H rear-seat boarding never takes the wheel");
      return;
    }
    throw std::runtime_error("No fixture curb lane");
  }
  static void run(const std::function<void(const std::string&)> &log) {
    gEnv.hour=12;
    toMeter();log("PASS: genuine NPC taxi, visible acknowledgment, moving pickup and passenger-only boarding.");
    // Pin 30 metres farther ahead on this same lane; watch and skip should give the same receipt and sidewalk.
    auto shortTrip=[](){
      auto &a=*cabRide.get();auto &l=gMap.lane[a.plan[0]];
      gDash.pinOn=true;gDash.pin=CabRide::point(a.plan[0],std::min(l.len-8.f,a.s+32)).curb;
      cabRide.choice=0;cabRide.buildQuote();
      check(cabRide.dest.id>=0 && cabRide.fare==CabRide::price(cabRide.metres),"quote uses real lane distance");
    };
    shortTrip();
    auto *cab=cabRide.get();int fare=cabRide.fare;hero.cash=fare-1;key(K_OK);
    check(cabRide.phase==CabRide::METER && hero.cash==fare-1,"unaffordable fare rejected before departure");
    hero.cash=100;key(K_RIGHT);key(K_LEFT);check(cabRide.fare==fare,"destination browser and map pin");
    key(K_OK);check(cabRide.phase==CabRide::RIDE && hero.cash==100,"confirmed fare locked; no upfront or double debit");
    vec3 at=cab->p;for(int n=0;n<36000 && cabRide.phase==CabRide::RIDE;n++)stepOne();
    check(cabRide.phase==CabRide::OFF && hero.mode==PM_FOOT && hero.cash==100-fare && len(cab->p-at)>7,"watched arrival and single charge");
    vec3 walked=hero.p;log("PASS: watched on-road ride; passenger put down on a clear curb; one fare.");
    toMeter();shortTrip();int second=cabRide.fare;key(K_OK);key(K_OLLIE);key(K_OLLIE);
    check(cabRide.phase==CabRide::OFF && hero.cash==100-second && second==fare && len(hero.p-walked)<1.5f,"skip and watched have the same finish; repeated skip is free of double debit");
    log("PASS: repeated skip, receipt and endpoint parity. Insufficient funds refused.");
    toMeter();int money=hero.cash;key(K_X);
    check(cabRide.phase==CabRide::OFF && hero.mode==PM_FOOT && hero.cash==money,"cancel before confirming");
    toMeter();shortTrip();key(K_OK);int slot=cabRide.slot();cars.v[slot].gen++;cabRide.step(DT);
    check(cabRide.phase==CabRide::OFF && hero.mode==PM_FOOT && hero.cash==100,"recycled car slot does not carry/charge passenger");
    log("PASS: meter cancellation; interrupted or recycled car incurs no fare.");
    toMeter();
    auto options=cabRide.placesList();int reachable=0;
    for(int i=0;i<(int)options.size();i++){cabRide.choice=i;cabRide.buildQuote();if(cabRide.dest.id<0) continue;
      reachable++;bool bridge=false;int id=cabRide.get()->plan[0];
      for(int k=0;k<(int)gMap.lane.size() && id!=cabRide.dest.id;k++){
        int next=cabRide.quote.next[id];auto &nx=gMap.lane[id].next;
        check(next>=0 && std::find(nx.begin(),nx.end(),next)!=nx.end() && !traffic.geo[next].shut,"every route link is legal");
        bridge|=gMap.road[gMap.lane[id].road].kind==RK_BRIDGE;id=next;
      }
      check(id==cabRide.dest.id && (options[i].p.x>NJ_SHORE || bridge),"NJ routed through real bridge");
      log(fmt("STOP %s: %.0f m, $%d",options[i].name,cabRide.metres,cabRide.fare));
    }
        check(reachable>=4,"landmark destinations available");
    cabRide.choice=0;cabRide.buildQuote();int longfare=cabRide.fare;int lanes=0,prior=-1;
    key(K_OK);
    for(int n=0;n<150000 && cabRide.phase==CabRide::RIDE;n++) {
      auto *a=cabRide.get();if(a && a->plan[0]!=prior){lanes++;prior=a->plan[0];}
      stepOne();
    }
    check(cabRide.phase==CabRide::OFF && hero.cash==100-longfare && lanes>3,"watched multi-junction trip follows route and settles once");
    log(fmt("PASS: actual multi-junction watched trip followed %d directed lane pieces and arrived ($%d).",lanes,longfare));
    toMeter();
    gDash.pinOn=true;gDash.pin={-900,-2,80};cabRide.choice=0;cabRide.buildQuote();
    check(cabRide.dest.id<0,"pin in river has no false route");key(K_X);
    vec3 dispatchCurb=cabRide.pickup.curb; clearStreet();player.toFoot(dispatchCurb,0);key(K_HORN);
    check(cabRide.phase==CabRide::SEARCH || cabRide.phase==CabRide::PICKUP,"no cab starts real dispatch");
    for(int n=0;n<700 && cabRide.phase==CabRide::SEARCH;n++)stepOne();
    check(cabRide.phase==CabRide::PICKUP && cabRide.get()->vacant,"dispatch found a real upstream cab");
        log("PASS: route legality, river pin disabled, vacant NPC dispatch.");
    auto failed=cabRide.gen;int blocked=cabRide.agent;
    traffic.ag[blocked].panic=8;cabRide.step(DT);
    check(cabRide.phase==CabRide::SEARCH && cabRide.refused.size()==1 && !strcmp(cabRide.lastDispatchReason,"panic"),"caller remains in dispatch after approach loss (panic)");
    for(int n=0;n<800 && cabRide.phase==CabRide::SEARCH;n++)stepOne();
    check(cabRide.phase==CabRide::PICKUP && cabRide.gen!=failed && cabRide.totalWait>0,"different cab assigned without new key or resetting overall wait");
    cabRide.stalled=39;cabRide.observedOdo=cabRide.get()->odo;cabRide.step(DT);
    check(cabRide.phase==CabRide::SEARCH && !strcmp(cabRide.lastDispatchReason,"no-progress"),"stalled generation not immediately reselected");
    key(K_X);clearStreet();player.toFoot(dispatchCurb,0);
    missions.told=missions.done=0;missions.awake=2.3f;gStory=true;missions.idle(DT);
    check(missions.cur==0 && missions.autoTutorial,"fresh game crossed automatic intro timer");
    key(K_HORN);check(cabRide.phase!=CabRide::OFF && passengerFarePending(),"H works after the unsolicited starter lesson begins");
    int stage=missions.st;missions.step(DT);check(missions.cur==0 && missions.st==stage && gDash.task.empty(),"intro prompts suspended, tutorial stage preserved");
    key(K_X);missions.begin(0,false);key(K_HORN);
    check(!missions.autoTutorial && cabRide.phase==CabRide::OFF,"explicitly chosen tutorial/job is not interrupted by hailing");
    log("PASS: lost or stuck cab redispatched; native optional story timer, hailing after intro, and explicitly chosen job isolation.");
  }
};




// Dedicated dispatch scenarios on the procedural road network; called after TrafficTest::initCity().
struct TaxiDispatchTest {
 static void run(){
 gEnv.hour=12;
    auto require=TrafficTest::check;
    std::vector<int> nearby;gMap.around({-33,0,0},125,nearby);
    int id=-1;
    for(int q:nearby){const auto& l=gMap.lane[q];if(!l.link && l.right<0 && l.len>72 && !traffic.geo[q].shut) {id=q;break;}}
    require(id>=0,"test curb exists");const float s=gMap.lane[id].len*.66f;
    const auto stop=CabRide::point(id,s);
    auto reset=[&](){
      TrafficTest::clearStreet();player.toFoot(stop.curb,0);hero.look={1,0,0};player.ground=true;
      cabRide.hailAt=stop.curb;cabRide.pickupRoutes={cabRide.plan(stop)};
      cabRide.dispatchBirths=0;cabRide.phase=CabRide::SEARCH;
    };
    auto make=[&](int lane,float axle,float speed){int i=TrafficTest::madeCab(lane,axle);require(i>=0,"spawn test NPC");traffic.ag[i].v=speed;return i;};
    auto count=[](){int n=0;for(auto&a:traffic.ag)n+=a.on && a.kind==VK_CAB;return n;};
    reset();
    // Insert the farther free cab first: ordering in the agent pool must not determine pickup.
    int far=make(id,s-35,3),near=make(id,s-12,2);
    cabRide.search(true);
    require(cabRide.agent==near && cabRide.agent!=far && count()==2 && cabRide.dispatchBirths==0,"closest existing cab takes the call; no duplicate spawn");
    printf("PASS near vs far in reverse slot order; existing ID %u, %g m by road\n",cabRide.gen,cabRide.approachMetres);
    reset();
    int free=make(id,s-35,3),busy=make(id,s-12,2);traffic.ag[busy].vacant=false;
    cabRide.search(true);require(cabRide.agent==free && count()==2,"occupied nearest cab bypassed");
    reset();free=make(id,s-35,3);int broken=make(id,s-12,0);traffic.ag[broken].limp=true;cabRide.search(true);require(cabRide.agent==free,"disabled near taxi bypassed");
    reset();free=make(id,s-35,3);int stuck=make(id,s-12,0);traffic.ag[stuck].v=0;traffic.ag[stuck].wait=20;traffic.ag[stuck].foe=1000;
    cars.v[0].on=true;cars.v[0].driver=DR_NONE;cars.v[0].v={};cabRide.search(true);require(cabRide.agent==free,"cab trapped by hard stationary blocker bypassed");cars.v[0].on=false;
    printf("PASS closer occupied, disabled or physically trapped cab does not steal the call\n");
    reset();
    int valid=-1;float road=0,asCrow=0;
    for(int q=0;q<(int)gMap.lane.size();q++){
      const auto &l=gMap.lane[q];float at=l.len*.4f;if(l.link||l.len<30||traffic.geo[q].shut)continue;
      float d=cabRide.pickupRoutes[0].left(q,at),e=len(gMap.at(q,at)-stop.curb);
      if(d<330 || d>900 || e<239 || e>430)continue;
      valid=make(q,at,4);road=d;asCrow=e;break;
    }
    require(valid>=0,"long directed route candidate exists");
    cabRide.search(true);require(cabRide.agent==valid && count()==1 && cabRide.dispatchBirths==0,"existing long-range NPC chosen, no replacement spawned");
    cabRide.age=98;cabRide.totalWait=138;cabRide.step(DT);
    require(cabRide.agent==valid && cabRide.phase==CabRide::PICKUP,"travelling taxi still active after old 96s/130s cutoff");
    printf("PASS real existing cab %.0f m away along streets / %.0f straight chosen over creating one; progressing call is not timed out\n",road,asCrow);
    reset();int here=make(id,s+.55f,0);cabRide.search(true);
    require(cabRide.agent==here && fabsf(cabRide.pickup.s-traffic.ag[here].s)<.1f && count()==1,"stopped cab already at caller not excluded by braking cutoff");
    reset();int down=make(id,s+1.3f,4);cabRide.search(true);
    require(cabRide.agent==down && cabRide.pickup.s>traffic.ag[down].s && cabRide.pickup.s<traffic.ag[down].s+7,"just passing cab still stops forward on same sidewalk");
    printf("PASS stationary and gently passing existing taxis get a reachable forward stop\n");
    // Dispatched empty cab reached only by circling, not by reversing through a one-way curb.
    reset();
    if(s+19<gMap.lane[id].len-7){
      int passed=make(id,s+19,3);cabRide.search(false);
      if(cabRide.pickupLoop>=0){
        require(cabRide.agent==passed && cabRide.approachMetres>19 && traffic.ag[passed].halt==Traffic::H_NONE,"legal loop instead of reverse");
        int lane0=traffic.ag[passed].plan[0];bool left=false,back=false;
        for(int n=0;n<80000 && cabRide.phase==CabRide::PICKUP && !cabRide.ready;n++){TrafficTest::stepOne();if(traffic.ag[passed].plan[0]!=lane0)left=true;else if(left)back=true;}
        require(left && back && cabRide.agent==passed && cabRide.ready,"already passed cab can physically circle the block and arrive");
        printf("PASS passed-curb NPC physically follows a legal loop and stops for the caller\n");
      }
    }
    reset();
    // Cars that look close on the map need not have the shortest drive (one-way links).
    {int detourLane=-1,directLane=-1;float at=0,front=0,e1=0,d1=0;
     for(int q=0;q<(int)gMap.lane.size()&&detourLane<0;q++){
       auto&l=gMap.lane[q];if(l.link||l.right>=0||l.len<85||traffic.geo[q].shut)continue;
       auto&road=gMap.road[l.road];if(road.back.empty()||road.fwd.empty())continue;
       front=l.len*.65f;auto curb=CabRide::point(q,front);if(!inPlayableCity(curb.curb,1))continue;
       auto plan=cabRide.plan(curb);
       for(int r=0;r<(int)gMap.lane.size();r++){auto&m=gMap.lane[r];if(m.link || m.road!=l.road || m.n0==l.n0 || traffic.geo[r].shut)continue;
         float k=m.len*.35f;float d=plan.left(r,k),dist=len(gMap.at(r,k)-curb.curb);
         if(dist<33&&d>75&&d<Traffic::INF){directLane=q;detourLane=r;at=k;d1=d;e1=dist;
           cabRide.hailAt=curb.curb;player.toFoot(curb.curb,0);cabRide.pickupRoutes={std::move(plan)};break;}}
     }
     require(detourLane>=0,"one-way routing fixture on a real road");int detour=make(detourLane,at,2),direct=make(directLane,front-38,3);
     cabRide.search(true);require(cabRide.agent==direct&&count()==2,"reachable 38m cab beats physically closer wrong-direction traffic");
     printf("PASS near-looking %.0fm cab would travel %.0fm; nearer-by-road 38m cab chosen\n",e1,d1);
    }
    reset();
    // Ask a cab in the adjacent same-direction lane first; normal safe lane change permits it.
    {int inner=-1,outer=-1;for(int q:nearby){const auto&l=gMap.lane[q];if(!l.link && l.right<0 && l.left>=0 && l.len>80 && !traffic.geo[q].shut && !traffic.geo[l.left].shut){outer=q;inner=l.left;break;}}
     require(inner>=0,"test road has two parallel lanes");
     const float hereS=gMap.lane[outer].len*.66f;auto curb=CabRide::point(outer,hereS);cabRide.hailAt=curb.curb;
     player.toFoot(curb.curb,0);cabRide.pickupRoutes={cabRide.plan(curb)};
     int ahead=make(inner,hereS-18,3);int distant=make(outer,hereS-51,3); TrafficTest::refreshTraffic();
     require(cabRide.mergeOffer(ahead,0).cost<51,"nearby interior lane yields a local pull-over offer");
     cabRide.search(true);
     require(cabRide.agent==ahead && cabRide.get()->plan[0]==outer && count()==2,"nearer adjacent-lane taxi legally merges instead of summoning far cab");
     for(int n=0;n<6000&&!cabRide.ready;n++)TrafficTest::stepOne();
     require(cabRide.ready && cabRide.agent==ahead,"merged taxi arrives at curb in actual traffic simulation");
     printf("PASS adjacent-lane taxi used a physical traffic lane change and reached curb\n");
    }
    reset();mcam.init=true;mcam.oldEye=stop.curb+vec3{0,1.8f,0};mcam.oldAt=mcam.oldEye+vec3{1,0,0};
    hero.look=norm(mcam.oldAt-mcam.oldEye);
    cabRide.search(true);
    require(cabRide.phase==CabRide::PICKUP && cabRide.dispatchBirths==1 && count()==1,"no available existing cab creates exactly one NPC");
    const auto born=cabRide.gen;vec3 p=cabRide.get()->p;
    require(cabRide.get()->drv==DR_CIVIL && cabRide.get()->vacant && !cabRide.visibleBirth(p) && len(p-hero.p)>=29,"spawn out of sight on a real road, away from player");
    for(int n=0;n<30;n++){TrafficTest::key(K_HORN);TrafficTest::stepOne();}
    require(count()==1 && cabRide.gen==born,"repeated H does not multiply cabs");
    TrafficTest::key(K_X);TrafficTest::key(K_HORN);
    require(cabRide.phase==CabRide::PICKUP && cabRide.gen==born && count()==1,"canceled and hailed again: previously spawned cab reused");
    printf("PASS hidden fallback id %u, %.0fm from caller; repeated hail and re-hail reuse it\n",born,len(p-hero.p));
    reset();int bad=make(id,s-15,2);traffic.ag[bad].st=Traffic::T_HIT;cabRide.search(true);
    require(cabRide.agent!=bad && cabRide.dispatchBirths==1 && count()==2,"only ineligible spawned cab triggers fallback");
    for(int n=0;n<2;n++){cabRide.get()->panic=5;cabRide.step(DT);require(cabRide.phase==CabRide::SEARCH,"loss leads to re-dispatch");cabRide.search(true);}
    require(cabRide.phase==CabRide::PICKUP && cabRide.dispatchBirths==3,"failed cab never wins a repeat dispatch");
    cabRide.get()->panic=5;cabRide.step(DT);int old=count();for(int k=0;k<12;k++)cabRide.search(true);
    require(cabRide.phase==CabRide::SEARCH && old==count() && cabRide.dispatchBirths==3,"bounded fallback even under repeated pickup failure");
    printf("PASS disabled-only fleet, failed reservation, capped births and repeated retries\n");
    mcam.init=false;
    
 }
};

// Run after taxi_fixture.inc (shared traffic test rig); uses isolated actors, never reads a save.
struct TaxiEarlyStopTest {
  static void both(){Input i;i.hit[K_X]=i.hit[K_OLLIE]=true;cabRide.keys(i);}
  static void longFare(bool nj){
    TrafficTest::toMeter(); auto list=cabRide.placesList();
    for(size_t k=0;k<list.size();++k) if(std::string(list[k].name)==(nj?"Palisade Heights, NJ":"Times Square")){
      cabRide.choice=(int)k;cabRide.buildQuote();break;
    }
    TrafficTest::check(cabRide.dest.id>=0 && cabRide.metres>600,"long fare for early stop");
    TrafficTest::key(K_OK);
    TrafficTest::check(cabRide.phase==CabRide::RIDE,"departed long fare");
  }
  static void run(){
    using T=TrafficTest;
    longFare(false);int cash=(int)hero.cash;float start=cabRide.get()->odo;auto curb=cabRide.pickup.curb;
    auto *atPickup=cabRide.get();both(); // may still be creeping at up to 0.35 m/s on the last pickup brake frame
    for(int n=0;n<600&&cabRide.phase==CabRide::RIDE;n++)T::stepOne();
    T::check(atPickup->odo-start<1.f,"immediate request finishes without driving away from pickup");
    T::check(cabRide.phase==CabRide::OFF && hero.mode==PM_FOOT && hero.cash==cash,"X+Space before movement leaves at pickup, zero charge");
    T::check(len(hero.p-curb)<10 && Player::roomAt(hero.p),"free cancellation lands on clear nearby surface");
    fprintf(stdout,"PASS immediate cancel, X-over-Space, no movement no charge.\n");fflush(stdout);
    longFare(false);
    auto *cab=cabRide.get();start=cab->odo;int fare=cabRide.fare;float booked=cabRide.metres;auto oldDest=cabRide.dest.curb;cash=(int)hero.cash;
    for(int n=0;n<80000 && (cab->odo-start<126 || cab->v<2);++n) T::stepOne();
    T::check(cabRide.phase==CabRide::RIDE && cab->odo-start>125 && cab->v>=2,"real cab is moving away from departure");
    vec3 call=cab->p;float callOdo=cab->odo;
    both();T::check(cabRide.phase==CabRide::RIDE && cabRide.stopRequested && hero.cash==cash,"moving cancel stays aboard; no immediate debit/teleport");
    T::key(K_OLLIE);T::key(K_X);
    T::check(cabRide.phase==CabRide::RIDE && len(cab->p-call)<.1f,"pending stop ignores skip and repeated bell");
    for(int n=0;n<90000&&cabRide.phase==CabRide::RIDE;n++)T::stepOne();
    int expected=(int)floorf(fare*sat((cab->odo-start)/booked)+.5f);
    T::check(cabRide.phase==CabRide::OFF && hero.mode==PM_FOOT && cash-hero.cash==expected && expected>0 && expected<fare,"distance pro-rated at actual pull-over, less than quoted fare");
    T::check(cab->v<=.15f && CabRide::curbLane(cab->plan[0]) && len(hero.p-cab->p)<13 && len(hero.p-oldDest)>100 && Player::roomAt(hero.p),"arrived beside own stopped car on a usable curb before destination");
    long balance=hero.cash;T::key(K_X);T::key(K_OLLIE);T::check(hero.cash==balance,"repeated keys after alighting cannot charge again");
    fprintf(stdout,"PASS moving stop at %.1f m, cab drove %.1f m to safe curb: $%d of $%d (%.0f m booked).\n",callOdo-start,cab->odo-callOdo,expected,fare,booked);fflush(stdout);
    longFare(true);cab=cabRide.get();start=cab->odo;booked=cabRide.metres;fare=cabRide.fare;cash=(int)hero.cash;
    bool onBridge=false;
    for(int n=0;n<260000 && cabRide.phase==CabRide::RIDE;n++){
      int lane=cab->plan[0];
      if(gMap.road[gMap.lane[lane].road].kind==RK_BRIDGE && !gMap.lane[lane].link && cab->s>15 && cab->v>3){onBridge=true;break;}
      T::stepOne();
    }
    T::check(onBridge,"real cab reached bridge");
    T::key(K_X);T::check(cabRide.phase==CabRide::RIDE && cabRide.stopRequested && hero.mode==PM_PASSENGER,"bridge cancel waits for curb");
    T::check(CabRide::curbLane(cabRide.dest.id),"requested curb not on bridge/inner lane/intersection");
    T::key(K_OLLIE);
    for(int n=0;n<260000 && cabRide.phase==CabRide::RIDE;n++)T::stepOne();
    expected=(int)floorf(fare*sat((cab->odo-start)/booked)+.5f);
    T::check(cabRide.phase==CabRide::OFF && hero.mode==PM_FOOT && cash-hero.cash==expected && expected<fare,"bridge cancellation fare proportional, not charge for original destination");
    T::check(cab->v<=.15f && CabRide::curbLane(cab->plan[0]) && Player::roomAt(hero.p) && len(cab->p-hero.p)<13,"exit occurs only beside stopped cab after bridge");
    fprintf(stdout,"PASS canceled on bridge; pulled over on legal roadway, $%d vs original $%d.\n",expected,fare);fflush(stdout);
    longFare(false);cab=cabRide.get();for(int n=0;n<14000 && cab->v<2;++n)T::stepOne();
    T::key(K_X);T::check(cabRide.stopRequested,"pending stop exists for interruption");
    int slot=cabRide.slot();cars.v[slot].gen++;cabRide.step(DT);
    T::check(cabRide.phase==CabRide::OFF && hero.mode==PM_FOOT && hero.cash==100,"lost cab interrupts pending stop free, no stranded passenger");
    fprintf(stdout,"PASS interruption while requesting stop releases passenger without charge.\n");fflush(stdout);
  }
};


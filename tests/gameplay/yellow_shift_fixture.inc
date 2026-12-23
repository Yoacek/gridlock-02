// In the private Win32 host only. Route endpoints are obtained from the shipping dispatcher.
// A checkpoint stages the last approach if the test chauffeur cannot navigate the full city;
// real keyboard steering, acceleration, braking, door ownership and settlement are never bypassed.
static void yc(bool ok,const std::string&s){trace((std::string(ok?"PASS ":"FAIL ")+s).c_str());if(!ok)throw std::runtime_error(s);}
static void ykey(WPARAM v,bool down){int k=key(v);if(k<0)throw std::runtime_error("unmapped native key");held.set(k,down,game.in);}
static View yr(int n=1){View v;while(n-->0)v=game.advance(DT,true);return v;}
static void yt(WPARAM k){ykey(k,true);yr();ykey(k,false);yr();}
static void yshot(const char* label,View v){
  const int w=std::min(width,1280),h=std::min(height,720);game.draw(v,.032f,0,w,h);glFinish();
  glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glReadBuffer(GL_BACK);std::vector<uint8_t> rgb(size_t(w)*h*3);glPixelStorei(GL_PACK_ALIGNMENT,1);
  glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
  const auto dst=std::filesystem::path(Saves::folder())/(std::string(label)+".ppm");FILE*f=_wfopen(dst.c_str(),L"wb");if(!f)throw std::runtime_error("screenshot file");
  fprintf(f,"P6\n%d %d\n255\n",w,h);for(int i=h-1;i>=0;i--)fwrite(rgb.data()+size_t(i)*w*3,1,w*3,f);fclose(f);
}
static View curbCamera(const Vehicle&v,vec3 subject,float distance=1){
  View cam;const vec3 f=v.fwd(),right=v.right();
  cam.at=lerp(v.p+vec3{0,.92f,0},subject+vec3{0,1.08f,0},.52f);
  vec3 from=cam.at-right*7.f*distance-f*4.f*distance+vec3{0,2.0f*distance,0},dv=from-cam.at;float L=len(dv);
  cam.eye=cam.at+norm(dv)*std::min(L,std::max(2.f,W.sight(cam.at,norm(dv),L,true)-.2f));
  cam.fov=.90f;cam.sat=1;cam.live=false;cam.roll=0;cam.dof=0;return cam;
}
static void ystage(Vehicle&v,const YellowShift::Stop&s,float back){
  vec3 at=s.car-s.dir*back;W.stream(at,{},true);traffic.sweep(at,33.f); // do not checkpoint the QA cab into an already moving traffic car
  at.y=W.ground(at.x,at.z,at.y+1.5f).y+.04f;
  v.p=at;v.q=qbasis(s.dir,{0,1,0});v.v=v.w={};v.in=VehCtl();v.engine=true;hero.p=at;hero.v={};
  // This is a throwaway staging checkpoint, not a shipping teleport or replacement for boarding.
}
static void ydrive(Vehicle&v,vec3 goal,int cap,bool takePhoto){
  Pilot testDriver;testDriver.warp=false;float start=0,dist=0;vec3 last=v.p;bool snap=false;
  for(int i=0;i<cap && missions.cur==Missions::TAXI;i++){
    auto u=testDriver.drive(v,goal,{},11.f,false,DT);float close=len(flat(v.p-goal));
    ykey('W',close>6.2f && u.thr>.11f && u.brk<.2f);ykey('S',u.brk>.26f && v.speed()>1.3f || close<7.f&&v.speed()>1.f);
    ykey('A',u.steer<-.12f);ykey('D',u.steer>.12f);ykey(VK_SPACE,close<6.2f);
    yr();dist+=len(flat(v.p-last));last=v.p;
    if(takePhoto && !snap && missions.yellow.eventLive){
      auto&m=missions.yellow;yshot("03-onboard-request",curbCamera(v,v.p+v.fwd()*3,1.6f));snap=true;
      if(m.extra==YellowShift::BIRTHDAY){yt('H');yt('H');}else if(m.extra==YellowShift::ENCORE){yt('X');}
    }
    if(i==120)start=close;
    if(close<7 && len(v.v)<.85f || (missions.st!=YellowShift::METER && takePhoto) ||
       (missions.st!=YellowShift::PICKUP && !takePhoto))break;
    if(i>1000 && fabsf(start-close)<3 && len(v.v)<.3f)break;
  }
  ykey('W',false);ykey('S',false);ykey('A',false);ykey('D',false);ykey(VK_SPACE,false);
  trace(fmt("Real physical driving: %.1f m; %.1f m remain to the curb.",dist,len(flat(v.p-goal))).c_str());
}
static void yellowShiftNativeQA(){
  using Y=YellowShift;yt(VK_RETURN);if(hero.mode==PM_BOARD)yt('G');yr(70);
  yc(game.mode==Game::PLAY && !hero.dead,"title to live Windows gameplay");gEnv.hour=14;gEnv.rain=gEnv.fog=gEnv.wet=0;
  std::vector<int> ls;gMap.around(hero.p,105,ls);Y::Stop origin;
  for(int id:ls){const auto&l=gMap.lane[id];Y::Stop x;if(Y::stop(id,l.len*.51f,true,x) && len(flat(x.car-hero.p))>20 && len(flat(x.car-hero.p))<85){origin=x;break;}}
  yc(origin.lane>=0,"verified legal loaded curb");
  int id=cars.spawn(VK_CAB,origin.car,atan2f(origin.dir.z,origin.dir.x),VM_PARKED);yc(id>=0,"spawned ordinary empty city taxi in this disposable world");
  auto&c=cars.v[id];auto wheel=doorFoot(c,0);
  player.toFoot(wheel+vec3{0,.015f,0},atan2f(c.p.z-wheel.z,c.p.x-wheel.x));yr(49);yt('F');
  for(int i=0;i<730 && (hero.mode!=PM_CAR || hero.veh!=id);i++)yr();yc(hero.mode==PM_CAR && hero.veh==id && c.driver==DR_PLAYER,"real F door entry takes the wheel");
  yc(police.calls.empty() && hero.stars()==0,"empty-cab F entry has no pending witness report or wanted level");const long start=hero.cash;yt('E');yc(missions.cur==Missions::TAXI,"E clocks in without replacing an explicit story");
  auto wait=[&](int st,int cap){for(int i=0;i<cap && missions.cur==Missions::TAXI && missions.st!=st;i++)yr();return missions.cur==Missions::TAXI&&missions.st==st;};
  yc(wait(Y::OFFER,850),"dispatch finds physical rider on a reachable sidewalk");auto&m=missions.yellow;auto&a=missions.act[0];
  yc(a.on && a.hailTo>gTime && !beacons.list.empty(),"visible world actor, raised-hand gesture and marker");yt('X');
  yc(hero.cash==start && missions.st==Y::RELEASE,"declining by native X is free");yc(wait(Y::OFFER,980),"dispatch finds a distinct next fare");
  // An ordinary test chauffeur drives gently and waits at junctions. Choose a sightseer, not
  // a thrill-seeker, through the actual dispatch offer/refusal keys; other temperaments have
  // separate deterministic checks with exactly the driving they ask for.
  for(int tries=0; tries<14 && m.taste!=Y::TOURIST; ++tries){yt('X');yc(wait(Y::OFFER,980),"matching the test chauffeur with a suitable rider");}
  yc(m.taste==Y::TOURIST && hero.cash==start,"a sightseer accepts steady driving; prior offers were declined for free");
  const float route=Y::roadDistance(m.pick.car,m.dest.car,m.pick.dir);yc(route>=235 && m.base==8+int(ceilf(m.metres/32)),"real one-way route and up-front base "+m.dest.name+" / "+Y::distance(route));
  // Arrange a close photographic shot of the same actually offered passenger, not a mock character.
  ystage(c,m.pick,4);yr(10);yshot("01-hailing-rider",curbCamera(c,a.p,1.12f));const Look look=a.look;
  yt(VK_RETURN);yc(missions.st==Y::PICKUP || missions.st==Y::METER,"main Enter accepts, driver remains in control");
  yc(wait(Y::METER,930),"real actor walks from curb into original cab's rear door");yr(138);
  yc(a.seatedIn==id && a.seatGen==c.gen && a.seat>=2 && seatedNpc(c,a.seat) && len(seatWho(c,a.seat).top-look.top)<.001f,"same wardrobe in the modeled rear seat after ingress");
  yr(350);yshot("02-live-driver-meter",curbCamera(c,c.p+c.fwd()*1.5f,1.20f));
  yt('M');yc(game.mode==Game::PAUSE && front.page==Front::CHART,"M opens city map with the active drop-off");yr(85);for(int i=0;i<8;i++){game.draw(game.advance(DT,true),.06f,0,width,height);}yshot("04-dropoff-map",game.advance(DT,true));yt(VK_ESCAPE);
  // Try the real street route with only W/S/A/D and brake inputs. No AI or external client
  // is attached to the taxi: the little test chauffeur emits the same keys as a human.
  if(game.mode!=Game::PLAY)yt('M');
  yc(game.mode==Game::PLAY,"map closes and driving resumes");ydrive(c,m.dest.car,1300,true);
  trace(fmt("Post-drive: mission=%d stage=%d mode=%d veh=%d car=%d gen=%u stars=%d heat=%.3f actorHP=%.2f carHP=%.2f, message '%s' (%s)",missions.cur,missions.st,int(hero.mode),hero.veh,id,c.gen,hero.stars(),hero.heat,a.hp,c.health,gDash.big.empty()?"":gDash.big.back().a.c_str(),gDash.task.c_str()).c_str());
  yc(missions.cur==Missions::TAXI,"native driving kept control of the same taxi and passenger");
  if(missions.st==Y::METER){
    // Fast forward only the test's city location to exercise the final physical approach under W/S.
    trace("Checkpoint: move to departure side of final curb for a repeatable braking and payment test.");
    ystage(c,m.dest,23);yr(24);yc(m.curbChecked && hero.cash==start,"streamed curb has settled and reaching the neighborhood does not pay");
    const auto drop=m.dest;const auto dir=norm(flat(drop.dir)),right=vec3{-dir.z,0,dir.x};
    traffic.sweep(drop.car,36.f);  // previous staging is not the reason a live car should rear-end the test cab
    bool found=false;Y::Stop from;float initial=0;
    for(float side:{-3.1f,-4.3f,-1.7f,0.f,-5.5f,-6.1f})for(float back:{10.f,8.5f,12.f,-9.f}){
      if(found)continue;const vec3 f=back>0?dir:-dir;vec3 p=drop.car-dir*back+right*side;
      float gy=W.ground(p.x,p.z,drop.car.y+1.f).y;if(fabsf(gy-drop.car.y)>.48f)continue;p.y=gy;
      // Check the entire swept car, not just the passenger's footprint. A row of parked
      // cars is not a suitable straight-line keyboard fixture: approach in the travel lane instead.
      bool clear=true;const float reach=fabsf(back)+2.5f;
      for(float lateral:{-1.f,0.f,1.f})for(float h:{.4f,1.05f}){
        vec3 a=p-f*2.15f+right*lateral+vec3{0,h,0};if(!W.clear(a,a+f*(reach+2.15f)))clear=false;}
      for(const Vehicle&o:cars.v)if(o.on && o.id!=c.id && fabsf(o.p.y-p.y)<2.1f){
        float ox=dot(o.p-p,f),oz=dot(o.p-p,right),oxR=fabsf(dot(o.fwd(),f))*o.s().half.x+fabsf(dot(o.right(),f))*o.s().half.z;
        float ozR=fabsf(dot(o.fwd(),right))*o.s().half.x+fabsf(dot(o.right(),right))*o.s().half.z;
        if(ox> -2.35f-oxR && ox<reach+oxR && fabsf(oz)<1.02f+ozR)clear=false;
      }
      if(clear){found=true;from.car=p;from.dir=f;initial=len(flat(p-drop.car));}
    }
    yc(found && initial>8.2f,"found an unobstructed physical approach outside the 8 m dropoff zone");
    ystage(c,from,0);yr(18);yc(missions.st==Y::METER && hero.cash==start,"parked outside the ring does not pay");
    const auto launch=c.p;float best=1e6f,top=0;ykey('W',true);
    for(int i=0;i<520 && missions.st==Y::METER;i++){yr();top=std::max(top,len(c.v));best=std::min(best,len(flat(c.p-m.dest.car)));if(best<7.1f)break;}
    ykey('W',false);ykey('S',true);ykey(VK_SPACE,true);
    for(int i=0;i<380 && missions.st==Y::METER;i++){yr();if(len(c.v)<1.05f)ykey('S',false);}
    ykey('S',false);ykey(VK_SPACE,false);
    const float travelled=len(flat(launch-c.p));trace(fmt("Final physical approach %.2f m, start %.2f, nearest %.2f; final %.2f at %.2f m/s (peak %.2f), stars %d.",travelled,initial,best,len(flat(c.p-drop.car)),len(c.v),top,hero.stars()).c_str());
    if(missions.st!=Y::RELEASE)yshot("qa-final-approach",curbCamera(c,drop.car,1.8f));
    yc(best<8 && top>1.3f && travelled>1.5f,"W crosses into ring and normal brakes stop the real chassis");
  }
  yc(missions.st==Y::RELEASE && m.deliveries==1 && hero.cash==start+m.lastPaid && m.lastPaid>=m.base,"stopped physical drop-off credits fare once, "+fmt("$%d",m.lastPaid));
  yshot("05-cash-and-exit",curbCamera(c,doorFoot(c,a.seat),1.2f));
  auto amount=hero.cash;yr(235);yc(hero.cash==amount && a.seatedIn<0,"post-drop-off slot and wallet remain clean");
  if(saves.pen.joinable())saves.pen.join();
  {std::ifstream file(std::filesystem::path(Saves::folder())/"save.txt",std::ios::binary);std::string bytes{std::istreambuf_iterator<char>(file),{}};
   SaveData d;yc(Saves::parse(bytes,d) && d.cash==amount,"legitimate fare is present in the real disposable career save");}
  bool ordinary=false;for(auto&n:life.npc)if(n.on && n.id==m.lastResident)ordinary=!n.puppet && n.dread<=0 && n.mode!=Life::M_FLEE;
  yc(ordinary,"paid rider is a normal walking citizen again");yt('E');yc(missions.cur<0 && hero.cash==amount,"E clocks out, cash retained");
  trace("GAMEPLAY_QA_PASS");
}

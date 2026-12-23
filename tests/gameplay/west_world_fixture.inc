static void qshot(const char* name,View v,int rw=1280,int rh=720){
  // Clamp readback to this isolated window: ink always draws at its native UI size.
  const int w=std::min(width,rw),h=std::min(height,rh);
  game.draw(v,.05f,0,w,h);glFinish();glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glReadBuffer(GL_BACK);
  std::vector<uint8_t> rgb(w*h*3);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
  const auto dst=std::filesystem::path(Saves::folder())/(std::string(name)+".ppm");
  FILE *f=_wfopen(dst.c_str(),L"wb");if(!f)throw std::runtime_error("screenshot file");
  fprintf(f,"P6\n%d %d\n255\n",w,h);for(int y=h-1;y>=0;--y)fwrite(rgb.data()+size_t(y)*w*3,1,w*3,f);fclose(f);
}
// Executed inside the shipping Win32 host on a private desktop, using an isolated LOCALAPPDATA.
static void worldQA() {
  saves.off=true; game.mode=Game::PLAY; gStory=false; game.acc=0; front.leave();
  R.setResolution(WORLD_NATIVE);
  gEnv.hour=15;gEnv.rain=gEnv.fog=gEnv.wet=0;
  auto check=[](bool ok,const char* why){if(!ok) throw std::runtime_error(why);trace(why);};
  auto load=[](vec3 at){
    hero.p=at; hero.v={}; W.stream(at,{},true);
    lots.tick=0; lots.step(at);
  };
  auto capture=[&](const char* name,vec3 eye,vec3 at,float hour=15.f){
    load(at);gEnv.hour=hour;
    vec3 stand=eye+norm(flat(eye-at))*4;
    stand.y=terrainY(stand.x,stand.z);
    player.toFoot(stand,0);
    hud.dist=-1;hud.askT=0;hud.newT=0;
    lots.tick=0;lots.step(at);
    View v;
    for(int j=0;j<12;++j) v=game.advance(DT,true);
    v.eye=eye;v.at=at;v.fade=1;v.live=false;v.fov=.91f;
    qshot(name,v,960,540);
  };
  check(inPlayableCity({-3890,40,0},5) && !inPlayableCity({-3901,40,0}),"PASS boundary and pad");
  check(!gMap.route({-1630,40,-760},{-3100,40,-744}).empty(),"PASS westbound network from Jersey");
  check(!gMap.route({-2800,40,-720},{-1670,40,400}).empty(),"PASS eastbound network to Jersey");
  int blocked=0,probes=0;
  vec3 prev{};
  auto probe=[&](vec3 p,float tol=.15f){
    if(len(flat(p-prev))>108) {load(p);prev=p;}
    auto g=W.ground(p.x,p.z,p.y+2.25f);
    bool bad=fabsf(g.y-p.y)>tol;
    W.near(p.x,p.z,.8f,[&](int,const Solid &s){
      float a,b;
      if(s.yb>p.y+.3f && s.y0<p.y+2 && s.local(p.x,p.z,a,b,.6f)) bad=true;
      return bad;
    });
    if(bad && ++blocked<18) {
      char msg[256]; snprintf(msg,sizeof msg,"BLOCK x %.2f z %.2f ground %.2f",p.x,p.z,g.y); trace(msg);
    }
    ++probes;
  };
  for(auto &r:west::roads()){
    Kit::Way w(r.p);
    for(float u=0;u<w.len_;u+=2) {
      vec3 d,p=w.at(u,&d);
      for(float o:{-1.9f,1.9f}) probe(p+vec3{-d.z,0,d.x}*o);
    }
  }
  for(float x=-3559;x<-2760;x+=3) for(float z:{389.f,400.f,411.f}) probe({x,40,z});
  for(auto p:west::aircraft) {
    for(float x:{-6.f,0.f,3.f}) for(float z:{-5.f,0.f,5.f}) probe(p+vec3{x,0,z});
  }
  for(auto q:west::drives) {
    vec3 a{q.x,40,q.y},b{q.z,40,q.w};
    for(float t=0;t<len(b-a);t+=2) probe(a+norm(b-a)*t);
  }
  for(int z=-17;z<=17;z++) if(z)
    for(int x=-8;x<=8;x++) probe(west::court+vec3{float(x),0,float(z)});
  for(auto p:{west::aircraft[1],west::range,west::tennis,west::tees[0],west::monster}) {
    auto entry=west::driveway(p);
    check(!entry.empty() && !gMap.route({-1630,40,-760},entry.front()).empty(),"PASS routed turnoff from Jersey");
  }
  for(auto p:west::tees) probe(p);
  for(auto p:west::cups) probe(p);
  for(auto p:{west::tennis,west::range,west::pickup,west::monster}) probe(p);
  for(float z:west::scopes) probe({-1389.6f,40.2f,z},.24f);
  char stats[128];snprintf(stats,sizeof stats,"probes %d blocked %d",probes,blocked);trace(stats);
  capture("plane",{-3501,43,408},{-3511,41.4f,400});
  capture("plane-back",{-3520,44,392},{-3510,41.4f,400});
  capture("police",{-3361,43,337},{-3371,41.45f,330});
  capture("civil",{-3413,42,323},{-3421,41.4f,330});
  capture("tennis",{-2280,51.8f,-603},{-2280,40,-620});
  capture("golfer",{-2516,42.55f,-574},{-2521,41,-569});
  capture("plates",{-3060,41.5f,-590},{-3060,41.5f,-610});
  capture("road",{-2020,43.6f,-762},{-2320,40,-755});
  capture("lookout",{-1393,42.4f,-567},{-1388.6f,41.6f,-564});
  capture("court",{-2300,51,-596},{-2272,45,-642});
  capture("pickup",{-2277,42.7f,-705},{-2270,41,-699});
  capture("links",{-2490,67,-588},{-2557,40,-498});
  capture("range",{-3067,44,-581},{-3060,42,-600});
  capture("monster",{-3518,42,-206},{-3510,41.6f,-202});
  capture("field",{-3448,61,375},{-3392,41,302});
  capture("night",{-2294,49,-597},{-2280,41,-620},22);
  check(blocked==0,"PASS sites and both lanes every 2 m");
  auto drive=[&](int kind,vec3 p,bool existing) {
    load(p);
    int id=-1;
    if(existing) {
      for(auto &c:cars.v) if(c.on && c.kind==kind && len(c.p-p)<2) id=c.id;
    } else id=cars.spawn(kind,p,PI,VM_SIM);
    check(id>=0,"PASS actual Garage/parking spawn");
    Vehicle &c=cars.v[id];
    if(existing) {
      player.toFoot(c.at(c.s().door),-PI*.5f);
      check(player.canEnter()==id,"PASS interaction selects truck by driver door");
      player.beginEnter(id);
      for(int tick=0;tick<360 && hero.mode==PM_ENTER;tick++) game.advance(DT,true);
      check(hero.veh==id && hero.mode==PM_CAR && c.driver==DR_PLAYER,"PASS door animation seats player in truck");
    }
    c.driver=DR_PLAYER;c.mode=VM_SIM;c.engine=true;
    vec3 last=p;
    float goal=existing?15:315;
    for(int j=0;j<3600 && p.x-c.p.x<goal;++j) {
      if(len(c.p-last)>75){W.stream(c.p,c.v,true);last=c.p;}
      c.in.thr=c.speed()<21?1.f:0.f;
      c.in.steer=clampf((c.p.z-p.z)*.11f+c.v.z*.055f,-.35f,.35f);
      cars.step(DT);
    }
    char msg[200];snprintf(msg,sizeof msg,"%s driven %.2f m z %.2f speed %.1f spin %.2f",VEH[kind].name,p.x-c.p.x,c.p.z,c.speed(),c.spin[0]);trace(msg);
    check(p.x-c.p.x>=goal && fabsf(c.p.z-p.z)<4 && c.up().y>.9f && fabsf(c.spin[0])>.001f,"PASS powered wheels and forward progress");
    if(existing) player.toFoot(c.at(c.s().door),0);
    cars.remove(id);
  };
  drive(VK_PICKUP,west::pickup,true);
  drive(VK_MONSTER,west::monster,true);
  drive(VK_PICKUP,{-1744,40,-761.9f},false);
  for(auto p:{west::tennis,west::tees[0],west::range,west::aircraft[1],vec3{-1389.6f,40.2f,-564}}) {
    bool found=false;for(auto &b:chart.fixed) found|=len(b.p-p)<.1f;
    check(found,"PASS chart pin");
  }
  for(int i=0;i<5;++i){
    Mesh d; MB m(&d);westProp(m,i);
    check(d.i.size()>60,"PASS prize mesh");
  }
  Kit roof;
  MB surface=roof.mb();
  surface.st=S(0x424240,M_ROOF);
  surface.quad({-7,37,8},{7,37,8},{7,37,-8},{-7,37,-8});
  vec3 base{0,42,0},ledge{6.5f,37,0};
  check(roof.seatTank(base,1) && fabsf(base.y-37)<.02f && !roof.seatTank(ledge,1),"PASS roof below omitted penthouse and overhanging corner rejection");
  check(worldTankCount.load()>0,"PASS supported tanks retained on live downtown roof meshes");
  snprintf(stats,sizeof stats,"City roof seats accepted %d",int(worldTankCount.load()));trace(stats);
  player.toFoot(west::tennis,0);
  W.stream(hero.p,{},true);
  View view=game.advance(DT,true);view.fade=1;
  game.mode=Game::PAUSE;front.openMap(true);
  chart.look={-2600,-65};chart.mag=chart.magTo=.375f;
  chart.openT=1;gDash.pin=west::range;gDash.pinOn=true;
  qshot("map",view,1280,720);
  trace("GAMEPLAY_QA_PASS");
}

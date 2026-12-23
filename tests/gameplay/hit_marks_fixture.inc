// GPU proof via ordinary Win32 host and the complete city renderer. All staged actors and cameras are test-only.
static void mc(bool ok,const char* s){trace((std::string(ok?"PASS ":"FAIL ")+s).c_str());if(!ok)throw std::runtime_error(s);}
static View mk(WPARAM v,bool down=true){int src=key(v);if(src<0)throw std::runtime_error("unmapped key");held.set(src,down,game.in);return game.advance(DT,true);}
static View mtap(WPARAM v){mk(v);return mk(v,false);}
static View mgo(int n){View v;while(n-->0)v=game.advance(DT,true);return v;}
static void pngSource(const char* name,View v){
 const int w=std::min(width,1000),h=std::min(height,600);game.draw(v,.016f,0,w,h);glFinish();
 glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glReadBuffer(GL_BACK);
 std::vector<uint8_t> rgb(w*h*3);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
 const auto path=std::filesystem::path(Saves::folder())/(std::string(name)+".ppm");FILE *f=_wfopen(path.c_str(),L"wb");if(!f)throw std::runtime_error("cannot save frame");
 fprintf(f,"P6\n%d %d\n255\n",w,h);for(int y=h-1;y>=0;--y)fwrite(rgb.data()+size_t(y)*w*3,1,w*3,f);fclose(f);
}
static View mcamAt(vec3 c,vec3 offset,float fov){View v;v.at=c;v.eye=c+offset;v.fov=fov;v.dof=0;v.sat=1;v.live=false;return v;}
static void marksQA(){
  mtap(VK_RETURN);if(hero.mode==PM_BOARD)mtap('G');mgo(90);
  mc(game.mode==Game::PLAY && !hero.dead,"real title -> street");
  mc(fx.bloodOn && saves.readBlood(),"default presentation enables hit effects");
  gEnv.hour=12.4f;gEnv.rain=gEnv.fog=gEnv.wet=0;
  // Find an open patch of actual nearby city road. Only the test figure is placed, not a bespoke rendering stage.
  vec3 spot{};bool found=false;const vec3 start=hero.p;
  for(float r:{7.f,11.f,15.f,20.f,28.f,34.f}){if(found)break;
    for(int k=0;k<32&&!found;k++){float a=.31f+k*.19635f;vec3 p=start+vec3{r*cosf(a),0,r*sinf(a)};
      auto g=W.ground(p.x,p.z,start.y+1.f);p.y=g.y;
      if(g.surf!=SF_ASPHALT || g.n.y<.995f || fabsf(g.y-start.y)>1.1f || Life::blocked(p,.65f))continue;
      bool open=true;for(vec3 e:{vec3{1.8f,1.9f,3.3f},vec3{-.9f,1.4f,2.4f},vec3{2.1f,1.4f,-2.8f},vec3{0,1.32f,3.2f}}){
        open&=W.clear(p+vec3{0,.4f,0},p+e) && W.clear(p+vec3{0,1.2f,0},p+e);
        for(auto &c:cars.v)if(c.on && len(flat(c.p-p))<4.f)open=false;
      }
      if(open){spot=p;found=true;}
    }
  }
  mc(found,"verified open road near spawn");
  for(int i=0;i<NPC_N;i++)if(len(life.npc[i].p-spot)<5.f)life.npc[i].on=false;
  constexpr int slot=3;auto &n=life.npc[slot];n=Life::Npc();n.on=true;n.id=237;Rng stand(64);
  n.look=citizenLook(stand);n.look.bag=0;n.look.hold=0;n.lk=gWardrobe.put(n.look);n.p=spot;n.mode=Life::M_STAND;n.yaw=PI*.5f;
  life.write(game.shown);fx.setBlood(false);fx.setBlood(true);
  vec3 aim=player.hitPose(slot).j[J_CHEST];const vec3 from=aim+vec3{0,.03f,3.3f};fx.ps.clear();
  player.bullet(from,norm(aim-from),9,.13f,DR_PLAYER,-1);
  mc(n.hp<1 && fx.inkCount==1 && fx.inkHits[0].deposit>0,"real isolated city character hit created exactly one road print");
  life.write(game.shown);const auto hit=fx.inkHits[0];double t0=hit.t;
  View body=mcamAt(aim+vec3{0,-.17f,0},{.9f,.62f,2.65f},.65f);
  gTime=float(t0+.11);fx.bloodOn=false;pngSource("contact-off",body);fx.bloodOn=true;pngSource("contact-on",body);
  // Clear the staged figure from frame after the contact to inspect the unchanged road at two oblique angles.
  n.on=false;life.write(game.shown,slot);gTime=float(t0+12);fx.ps.clear();
  View road=mcamAt(hit.center+vec3{0,.07f,0},{.88f,1.37f,1.73f},.59f);
  View other=mcamAt(hit.center+vec3{0,.07f,0},{1.55f,.80f,-1.80f},.65f);
  fx.bloodOn=false;pngSource("street-off",road);fx.bloodOn=true;pngSource("street-on",road);pngSource("street-second-angle",other);
  // A second real-world support search: find a broad, unobstructed static wall near this street.
  bool testedWall=false;
  for(float height:{1.16f,1.42f})for(int k=0;k<96&&!testedWall;++k){
    float angle=k*TAU/96.f;vec3 d{cosf(angle),0,sinf(angle)},o=spot+vec3{0,height,0};int sid=-1;
    float t=W.ray(o,d,31.f,true,&sid);if(sid<0 || t<2.8f || t>=31.f)continue;
    vec3 impact=o+d*(t-.46f);Fx::InkHit sample;sample.at=impact;
    if(!Fx::inkWall(sample,d,.15f,.45f))continue;
    vec3 eye=sample.center+sample.normal*2.25f+norm(sample.u)*.50f+vec3{0,.10f,0};
    if(!W.clear(eye,sample.center+sample.normal*.06f))continue;
    n=Life::Npc();n.on=true;n.id=237;n.look=citizenLook(stand);n.lk=gWardrobe.put(n.look);n.p=impact-vec3{0,height,0};
    life.hit(slot,impact,d*1.1f,.15f);n.on=false;life.write(game.shown,slot);
    auto h=fx.inkHits[(fx.inkNext+Fx::INK_MAX-1)%Fx::INK_MAX];if(h.deposit<=0 || fabsf(h.normal.y)>.05f)continue;
    gTime=h.t+3.f;View face=mcamAt(h.center,eye-h.center,.68f);
    fx.bloodOn=false;pngSource("wall-off",face);fx.bloodOn=true;pngSource("wall-on",face);testedWall=true;
  }
  mc(testedWall,"confirmed real actor contact next to a static city wall yields a flush decal");
  // Test visibility from an actual menu row with real native navigation, not a test-only checkbox.
  mtap(VK_ESCAPE);
  for(int i=0;i<12 && front.items()[front.sel].second!=4;++i)mtap(VK_DOWN);
  for(auto item:front.items())trace((std::string("menu ")+item.first).c_str());
  if(front.items()[front.sel].second==4){
    mtap(VK_RETURN);mc(front.page==Front::OPTIONS,"pause -> Options");
    for(int i=0;i<Front::OPT_N+1 && front.opt!=Front::OPT_BLOOD;i++)mtap(VK_DOWN);mc(front.opt==Front::OPT_BLOOD,"Blood effects row reachable by keyboard");mtap(VK_RIGHT);
    mc(!fx.bloodOn && saves.readBlood()==false && !fx.inkCount,"native option clears all effects immediately and persists only the display choice");
    pngSource("effects-option-off",mgo(20));
  } else throw std::runtime_error("Options row missing");
  trace("GAMEPLAY_QA_PASS");
}


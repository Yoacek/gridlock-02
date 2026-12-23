} // namespace winhost: the existing fixture uses the global TrafficTest friend
#include "taxi_fixture.inc"
namespace winhost {

// Native OpenGL QA only. Drives the shipping input, camera and game renderer
// with fixture-local input/traffic on an isolated Windows desktop.
static void cinemaShot(const View &v,const char *label) {
  constexpr int w=1280,h=720;
  if(width<w || height<h) throw std::runtime_error("1280x720 QA drawable required");
  game.draw(v,DT,0,w,h);
  glFinish(); glBindFramebuffer(GL_READ_FRAMEBUFFER,0); glReadBuffer(GL_BACK);
  std::vector<uint8_t> rgb(w*h*3);glPixelStorei(GL_PACK_ALIGNMENT,1);
  glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
  if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("native QA GL readback");
  auto path=std::filesystem::path(Saves::folder())/(std::string(label)+".ppm");
  FILE *f=_wfopen(path.c_str(),L"wb");if(!f)throw std::runtime_error("screenshot file");
  fprintf(f,"P6\n%d %d\n255\n",w,h);
  for(int y=h-1;y>=0;--y)fwrite(rgb.data()+size_t(y)*w*3,1,w*3,f);
  fclose(f);
}
static View cinemaTap(WPARAM keyCode) {
  const int src=key(keyCode);
  if(src<0)throw std::runtime_error("fixture key missing native binding");
  held.set(src,true,game.in);
  View v=game.advance(DT,true);
  held.set(src,false,game.in);
  return v;
}
static void cabVisualQA() {
  saves.off=true; game.mode=Game::PLAY; gStory=false; game.acc=0; front.leave();
  R.setResolution(WORLD_NATIVE);
  gEnv.hour=14.75f;gEnv.rain=gEnv.fog=gEnv.wet=0;
  TrafficTest::toMeter();
  W.stream(hero.p,hero.v,true);
  TrafficTest::keepLocalTraffic(); // fixture teleported to the real pickup; don't rewarm as a city jump
  const auto options=cabRide.placesList();
  int target=-1;float length=0;
  for(int j=0;j<int(options.size());++j) {
    cabRide.choice=j;cabRide.buildQuote();
    if(cabRide.dest.id>=0 && cabRide.metres>length){length=cabRide.metres;target=j;}
  }
  if(target<0)throw std::runtime_error("fixture has no routed stops");
  cabRide.choice=target;cabRide.buildQuote();hero.cash=1000;
  cinemaTap(VK_RETURN);
  if(!CabCinema::aboard()) {
    char msg[512];snprintf(msg,sizeof msg,"fixture fare not driving (phase %d, hero %d, wanted %d, world %.2f s, car %d, reason: %s)",(int)cabRide.phase,(int)hero.mode,hero.stars(),(double)gTime,cabRide.slot(),cabRide.message.c_str());
    throw std::runtime_error(msg);
  }
  View ext;
  for(int i=0;i<42;i++)ext=game.advance(DT,true);
  if(ext.cabInterior)throw std::runtime_error("cab cinema should be opt-in");
  cinemaShot(ext,"01-exterior");
  cinemaTap('Y');
  View fwd;
  for(int i=0;i<36;i++)fwd=game.advance(DT,true);
  if(!fwd.cabInterior || !CabCinema::matches(game.shown))throw std::runtime_error("production Y/compose did not pick the matching cab seat");
  cinemaShot(fwd,"02-cabin-forward");
  game.in.mx=410; game.in.my=-28;
  View right=game.advance(DT,true);
  if(!right.cabInterior || dot(norm(fwd.at-fwd.eye),norm(right.at-right.eye))>.91f)
    throw std::runtime_error("native free look did not change heading");
  cinemaShot(right,"03-cabin-right");
  game.in.mx=-770; game.in.my=12;
  View left=game.advance(DT,true);
  if(!left.cabInterior || dot(norm(right.at-right.eye),norm(left.at-left.eye))>.87f)
    throw std::runtime_error("native free look did not sweep opposite way");
  cinemaShot(left,"04-cabin-left");
  game.in.mx=360;game.in.my=16;
  gEnv.hour=22.3f;
  View night=game.advance(DT,true);
  if(!night.cabInterior)throw std::runtime_error("night frame not in cabin");
  cinemaShot(night,"05-cabin-night");
  cinemaTap('Y');
  View out;
  for(int i=0;i<36;i++)out=game.advance(DT,true);
  if(out.cabInterior)throw std::runtime_error("second Y failed to restore external camera");
  cinemaShot(out,"06-exterior-return");
  trace("Real Win32 key/ride, production cabin compose, both directions, night and external restoration: native capture PASS");
  trace("GAMEPLAY_QA_PASS");
}

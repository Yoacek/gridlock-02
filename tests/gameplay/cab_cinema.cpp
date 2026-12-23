// Real fare/seat/camera and offline full-mixer signal tests. No window, speakers, user input, or real save directory.
#define WinMain GridlockUnusedGuiEntry
#include "../../gridlock.cpp"
#include "taxi_fixture.inc"
namespace {
int count=0;
void ck(bool b,const char* s){std::printf("%s %s\n",b?"PASS":"FAIL",s);if(!b)throw std::runtime_error(s);++count;}
void raw(WPARAM v) {static Held held;int src=winhost::key(v);held.set(src,true,game.in);game.menu(.016f);held.set(src,false,game.in);}
void scene() {
  game.shown=Snap();game.shown.t=gTime;game.shown.mode=hero.mode;game.shown.veh=hero.mode==PM_PASSENGER?cabRide.slot():hero.veh;
  game.shown.pos=hero.p;game.shown.sk=player.sk;cars.write(game.shown);
}
void ride(){
  TrafficTest::toMeter();TrafficTest::key(K_OK);
  ck(CabCinema::aboard(),"civilian-driver fare has a valid contract, full car and seated passenger");
  scene();
}
void settingsUnchanged(int oldCam) {ck(!ears.mute && snd.music.load() && mcam.mode==oldCam,"ordinary camera, music and driver radio preferences unchanged");}
struct Levels {double roadLo=0,roadHi=0,radio=0;};
Levels mixLevels(bool inside) {
  constexpr int SR=44100,N=SR*2;const int nSong=int(Tape::SR)*3;
  auto m=std::make_unique<Mixer>();
  m->song.resize(nSong);
  for(int i=0;i<nSong;++i)m->song[i]=.055f*sinf(TAU*997.f*i/Tape::SR);
  m->songUp=true;m->station=ST_TAPE;
  // A genuine outside one-shot and an independent cabin radio play simultaneously.
  m->bank[SX_CLICK].emplace_back(N+1);auto &wave=m->bank[SX_CLICK].front();
  for(int i=0;i<int(wave.size());++i) wave[i]=.055f*(sinf(TAU*173.f*i/SR)+sinf(TAU*4871.f*i/SR));
  m->up[SX_CLICK]=true;m->spawn(SX_CLICK,1,0,1,0,0,0,false);
  auto &s=m->post.put();s=Scene();s.master=.85f;s.hum=s.crowd=s.wind=s.core=s.day=s.boom=s.street=0;
  s.radio=1;s.radioDull=s.inside=0;s.backSeat=inside?1:0;m->post.send();
  double cs[3]{},ss[3]{};const double hz[3]={173,4871,997};
  float l[512],r[512];
  for(int i=0;i<N;i+=512){int n=std::min(512,N-i);m->render(l,r,n);for(int j=0;j<n;++j)
    if(i+j>=SR)for(int k=0;k<3;++k){double a=6.283185307179586*hz[k]*(i+j)/SR, mono=(l[j]+r[j])*.5;
    cs[k]+=cos(a)*mono;ss[k]+=sin(a)*mono;}}
  return {hypot(cs[0],ss[0])*2/SR,hypot(cs[1],ss[1])*2/SR,hypot(cs[2],ss[2])*2/SR};
}
void run() {
  setvbuf(stdout,nullptr,_IONBF,0);gEnv.hour=12;game.mode=Game::PLAY;saves.off=true;
  TrafficTest::initCity();gDents.init();
  auto def=CarBuild::defOf(VK_CAB);CarModel model;CarBuild build(VK_CAB,0,def,model);build.build();carArt.captureCabin(VK_CAB,model);
  ck(mapKey(winhost::key('Y'))==K_CAB_CINEMA && K_CAB_CINEMA!=K_CAM,"dedicated Y is bound on the real host, separately from C");
  hero.mode=PM_FOOT;raw('Y');ck(!cabCinema.viewGen,"foot: Y ignored");
  TrafficTest::toMeter();raw('Y');ck(!cabCinema.viewGen,"unconfirmed meter: Y ignored");
  TrafficTest::key(K_OK);scene();int oldCam=mcam.mode;raw('Y');View v;cabCinema.compose(v,game.shown,.016f);game.mix();auto a=snd.post.get();
  ck(v.cabInterior && cabCinema.viewGen==cabRide.gen && a.backSeat==1 && a.radio>.9f && !a.radioDull,"native input selects cabin camera and clean radio scene with closed-window mix");
  auto c=game.shown.veh_[game.shown.veh];vec3 local=qrot(qconj(c.q),v.eye-c.p);float clearance=CarArt::ceilingAt(build.sh,local.x,local.z)-local.y;
  std::printf("rear-right eye x/y/z %.3f/%.3f/%.3f m; actual roof clearance %.3f m\n",local.x,local.y,local.z,clearance);
  ck(local.x<-.5f && local.z>.20f && local.z<.60f && local.y>1.0f && clearance>.09f && clearance<.32f,"eyes above the belt in the correct rear seat, clear of roof");
  const auto eye=v.eye;const auto direction=v.at-v.eye;cabCinema.look(290,-80);cabCinema.compose(v,game.shown,.016f);
  ck(len(eye-v.eye)<1e-5f && dot(direction,v.at-v.eye)<.80f && (v.at-v.eye).y>direction.y+.06f,"mouse turns head in two axes without moving the seated eye");
  cabCinema.look(50000,-50000);ck(cabCinema.yaw<2.63f && cabCinema.pitch<.96f,"bounded neck limits cannot put camera out the window");
  cabCinema.look(-50000,50000);ck(cabCinema.yaw>-2.63f && cabCinema.pitch>-.99f,"opposite extreme bounded");
  auto &sample=game.shown.veh_[game.shown.veh];sample.p+=vec3{3,.9f,4};sample.q=qmul(qaxis({0,1,0},.8f),qaxis({1,0,0},.29f));cabCinema.compose(v,game.shown,.02f);
  ck(len(qrot(qconj(sample.q),v.eye-sample.p)-local)<.00015f,"banked and displaced sampled car keeps camera and body in exact registration");
  scene();raw('B');game.mix();ck(snd.station==ST_GUTTER && snd.music && !ears.mute,"B tunes only the passenger's borrowed dial, not global music/mute");
  raw('Y');cabCinema.guard(true);ck(!cabCinema.viewGen && mcam.mode==oldCam,"second Y restores the original external view");
  game.mix();a=snd.post.get();ck(a.backSeat==0 && a.radio<.6f,"normal ride immediately targets ordinary exterior mix");settingsUnchanged(oldCam);
  raw('Y');raw('C');ck(!cabCinema.viewGen && mcam.mode==(oldCam+1)%3,"C exits cabin and keeps its normal camera cycle");oldCam=mcam.mode;
  raw('Y');raw(VK_ESCAPE);cabCinema.guard(game.mode==Game::PLAY);game.mix();a=snd.post.get();
  ck(game.mode==Game::PAUSE && !cabCinema.viewGen && !cabCinema.dialGen && !a.backSeat && snd.station==ST_OFF,"pause removes matte/borrowed radio without waiting for a simulation tick");
  game.mode=Game::PLAY;raw('Y');cabCinema.compose(v,game.shown,.016f);game.mix();ck(snd.station==ST_GUTTER,"station choice survives pausing within the same fare");
  raw('M');cabCinema.guard(game.mode==Game::PLAY);game.mix();ck(!cabCinema.viewGen && !cabCinema.dialGen && game.mode==Game::PAUSE,"map restores camera and music");
  game.mode=Game::PLAY;raw('Y');raw(VK_TAB);cabCinema.guard(game.mode==Game::PLAY&&!hud.help);game.mix();
  ck(hud.help && !cabCinema.viewGen && !cabCinema.dialGen,"controls/help restores camera and music");hud.help=false;
  raw('Y');cabCinema.compose(v,game.shown,.016f);game.mix();auto holdCash=hero.cash;int fare=cabRide.fare;
  TrafficTest::key(K_OLLIE);scene();cabCinema.guard(true);game.mix();
  ck(cabRide.phase==CabRide::OFF && hero.mode==PM_FOOT && hero.cash==holdCash-fare && !cabCinema.viewGen && !cabCinema.dialGen && snd.station==ST_OFF,"skip takes exact quoted fare and restores original station/views");
  ride();raw('Y');game.mix();auto *agent=cabRide.get();cars.v[agent->car].gen++;cabRide.step(DT);cabCinema.guard(true);scene();game.mix();
  ck(cabRide.phase==CabRide::OFF && !cabCinema.dialGen && !cabCinema.viewGen,"recycled/interrupted cab cannot retain the mix or camera");
  ride();raw('Y');game.mix();TrafficTest::key(K_X);
  for(int i=0;i<20000 && cabRide.phase==CabRide::RIDE;++i)TrafficTest::stepOne();scene();cabCinema.guard(true);game.mix();
  ck(cabRide.phase==CabRide::OFF && !cabCinema.dialGen && !cabCinema.viewGen,"X safe early stop releases cabin perspective and radio");
  ride();raw('Y');game.mix();int s=cabRide.slot();hero.mode=PM_CAR;hero.veh=s;scene();cabCinema.guard(true);game.mix();raw('Y');
  ck(!cabCinema.viewGen && !cabCinema.dialGen && !snd.post.get().backSeat,"Y cannot enter when switched to the driver's seat");
  cabRide.clear();hero.mode=PM_FOOT;hero.veh=-1;ride();ears.mute=true;snd.music=true;cabCinema.rememberedGen=0;raw('Y');game.mix();a=snd.post.get();
  ck(a.backSeat && a.radio==0 && ears.mute,"preexisting radio-off preference preserved at entry");
  raw('B');game.mix();ck(snd.station!=ST_OFF && ears.mute,"explicit B overrides radio-off only for this ride");
  snd.music=false;raw('B');game.mix();a=snd.post.get();ck(!snd.music && a.radio==0 && a.backSeat && snd.station==ST_OFF,"music disabled: no passenger audio, no forced change to settings");
  auto baseline=mixLevels(false),quiet=mixLevels(true);auto db=[](double x,double y){return 20*log10(std::max(1e-12,x/y));};
  std::printf("mixer two-tone outside: 173 Hz %.2f dB; 4871 Hz %.2f dB. Cabin radio 997 Hz %.3f dB at identical master. Reference stems %.5f/%.5f/%.5f.\n",
              db(quiet.roadLo,baseline.roadLo),db(quiet.roadHi,baseline.roadHi),db(quiet.radio,baseline.radio),baseline.roadLo,baseline.roadHi,baseline.radio);
  ck(baseline.roadLo>.009 && baseline.roadHi>.009 && baseline.radio>.009 && db(quiet.roadLo,baseline.roadLo)<-6 && db(quiet.roadHi,baseline.roadHi)<-15 &&
    db(quiet.roadHi,baseline.roadHi)<db(quiet.roadLo,baseline.roadLo)-5 && fabs(db(quiet.radio,baseline.radio))<.8,"real mixer: quieter exterior, extra HF loss, no comparable loss to chosen radio");
  std::printf("%d checks passed\n",count);
}
}
int main(){try{run();return 0;}catch(const std::exception&e){std::fprintf(stderr,"%s\n",e.what());return 2;}}

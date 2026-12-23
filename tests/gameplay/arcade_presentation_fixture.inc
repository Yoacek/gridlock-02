// Native development fixture, not in the shipping host. Uses the real city renderer.
static void vpContact(const Snap &s,const char *label) {
  const int w=s.item&15; achek(Player::fittedProp(w),"fitted slot visible");
  Skel k=s.sk;
  mat4 X=Player::fitArcadeProp(k,w,s.aim,s.itemSpring,s.heading,player.look.fem);
  vec3 o=xform(X,{}), x=xform(X,{1,0,0})-o, y=xform(X,{0,1,0})-o, z=xform(X,{0,0,1})-o;
  float worst=0; int touches[2]{};
  const vec3 nu=norm(k.j[J_NECK]-k.j[J_CHEST]);
  for(int q=0;q<2;q++){
    int sh=q?J_SHR:J_SHL,el=q?J_ELR:J_ELL,ha=q?J_HAR:J_HAL;
    vec3 pm=norm(k.j[q?J_PMR:J_PML]-k.j[ha]), fd=norm(k.j[ha]-k.j[el]), hx=projPlane(fd,pm);
    if(len(hx)<.15f) hx=projPlane(-nu,pm);hx=norm(hx);
    mat4 hand=frame(hx,-pm,q?cross(-pm,hx):cross(hx,-pm),k.j[ha],player.look.fem?.84f:.93f);
    vec3 center=xform(hand,{.070f,-.025f,0});
    worst=std::max(worst,len(center-xform(X,Player::gripSocket(w,q))));
    // Compare the actual skinned finger mesh with the continuous solid pad,
    // not simply the IK target with itself. We count skin vertices on the
    // volume or within a tiny rounding margin for the rounded edge.
    vec3 mid,half;
    if(w==WP_RIFLE){mid=q?vec3{.005f,0,.005f}:vec3{.228f,0,.032f};half=q?vec3{.025f,.022f,.062f}:vec3{.068f,.026f,.018f};}
    else {mid=q?vec3{.001f,0,.017f}:vec3{.161f,0,.003f};half=q?vec3{.031f,.029f,.066f}:vec3{.039f,.030f,.063f};}
    for(const Vtx &v:handMesh(1,2).v) {
      vec3 d=xform(hand,v.p)-o;
      if(fabsf(dot(d,x)-mid.x)<half.x+.001f && fabsf(dot(d,y)-mid.y)<half.y+.001f &&
         fabsf(dot(d,z)-mid.z)<half.z+.001f) touches[q]++;
    }
    const float sc=len(k.j[J_CHEST]-k.j[J_PELVIS])/.36f;
    if(!Game::fine(center)||fabsf(len(k.j[el]-k.j[sh])-UARM*sc)>.0015f||fabsf(len(k.j[ha]-k.j[el])-FARM*sc)>.0015f)
      throw std::runtime_error("nonfinite or stretched arm");
  }
  char out[250];snprintf(out,sizeof(out),"%s: palm residual %.2f mm, actual skin/pad intersections L=%d R=%d, aim=%.3f, spring=%.3f",
                      label,1000*worst,touches[0],touches[1],len(s.aim),s.itemSpring);
  achek(worst<.012f&&touches[0]>=6&&touches[1]>=6,out);
}
static View vpClose(float sign,float angle=0) {
  const Snap &s=game.shown;vec3 f=yawDir(s.heading),r=cross(f,vec3{0,1,0});
  View v;v.at=s.sk.j[J_CHEST]+f*.22f+vec3{0,.023f,0};v.eye=v.at+r*(sign*1.83f)+f*angle+vec3{0,.07f,0};
  v.fov=.55f;v.roll=0;v.up={0,1,0};v.dof=0;v.sat=1;v.live=false;return v;
}
static void vpShot(const View &v,const char *name) {
  // Paint exactly the shipping scene; read the back buffer on the private desktop.
  game.draw(v,DT,0,width,height);shotFile(name,width,height);
}
static void vpSaveWave(float beat) {
  // Render the actual three game-generated assets. This is a direct PCM
  // audition, not a microphone recording and not an observation of user volume.
  auto get=[](int k){Noises n;n.nz=Hiss(777+k*131);n.r=Rng(31+k);auto bank=n.get(k);
    if(bank.empty())throw std::runtime_error("missing sound bank");return bank[0];};
  auto release=get(SX_COMET_RELEASE),tail=get(SX_COMET_TAIL),low=get(SX_BOOM);
  auto rms=[](const Wave &w,float a,float b){double s=0;int n=0;for(int i=int(a*44100);i<std::min(int(w.size()),int(b*44100));i++){s+=double(w[i])*w[i];n++;}return n?sqrt(s/n):0.;};
  char info[160];snprintf(info,sizeof(info),"audible nonclipped stems: release %.3f, tail %.3f, final %.4f",
    rms(release,0,.12f),rms(tail,.04f,.20f),rms(tail,.74f,.95f));
  achek(rms(release,0,.12f)>.05&&rms(tail,.04f,.20f)>.022&&rms(tail,.74f,.95f)<rms(tail,.04f,.20f)*.1,info);
  const int n=44100*3, offset=(int)(clampf(beat,.12f,1.30f)*44100);std::vector<int16_t> pcm(n);
  for(int i=0;i<n;i++){int j=i-offset;float a=i<(int)release.size()?release[i]*.80f:0;
    if(j>=0){if(j<(int)tail.size())a+=tail[j]*.64f;if(j<(int)low.size())a+=low[j]*.72f;}
    pcm[i]=(int16_t)(tanhf(a)*29800);}
  auto path=std::filesystem::path(Saves::folder())/"comet-cues.wav";FILE*f=_wfopen(path.c_str(),L"wb");if(!f)throw std::runtime_error("wave output");
  auto u16=[&](uint16_t v){fwrite(&v,2,1,f);};auto u32=[&](uint32_t v){fwrite(&v,4,1,f);};
  fwrite("RIFF",1,4,f);u32(36+n*2);fwrite("WAVEfmt ",1,8,f);u32(16);u16(1);u16(1);u32(44100);u32(88200);u16(2);u16(16);fwrite("data",1,4,f);u32(n*2);fwrite(pcm.data(),2,n,f);fclose(f);
}
static void arcadePresentationQA(){
  atap(VK_RETURN);if(hero.mode==PM_BOARD)atap('G');adt(60);
  achek(game.mode==Game::PLAY&&hero.mode==PM_FOOT,"live city / foot");
  sandbox.invulnerable=true;hero.has[WP_RIFLE]=hero.has[WP_RPG]=true;hero.ammo[WP_RIFLE]=24;hero.ammo[WP_RPG]=3;
  gEnv.hour=14.5f;gEnv.rain=gEnv.fog=gEnv.wet=0;
  atap('5');adt(28);vpContact(game.shown,"low carry");vpShot(vpClose(1,.15f),"01-carry");
  mcam.yaw=hero.yaw;mcam.pitch=0;held.set(SRC_RIGHT,true,game.in);adt(5);vpContact(game.shown,"raising");
  adt(45);vpContact(game.shown,"level aim");vpShot(vpClose(1,.12f),"02-side");vpShot(vpClose(-1,.71f),"03-reverse");
  // Off-axis rig sweep supplements the gameplay inputs, including reversal
  // transitions and the left/right edge of a moving camera.
  {Snap s=game.shown;vec3 f=yawDir(s.heading),r=cross(f,vec3{0,1,0});
   for(float angle:{-1.42f,1.42f})for(float pitch:{-.72f,.72f})for(float w:{.49f,1.f}){
     s.aim=norm(f*cosf(angle)+r*sinf(angle)+vec3{0,pitch,0})*w;s.itemSpring=.82f;
     vpContact(s,"off-axis socket sweep");}}
  mcam.pitch=-.65f;adt(34);vpContact(game.shown,"aim high");vpShot(vpClose(1,.57f),"04-high");
  mcam.pitch=.49f;adt(30);vpContact(game.shown,"aim low");held.set(key('W'),true,game.in);adt(13);vpContact(game.shown,"aim walking");held.set(key('W'),false,game.in);
  ak('X');adt(30);vpContact(game.shown,"crouched");ak('X',false);held.set(SRC_RIGHT,false,game.in);adt(48);
  atap('6');adt(45);vpContact(game.shown,"Comet low carry");
  held.set(SRC_RIGHT,true,game.in);mcam.yaw=hero.yaw;mcam.pitch=.26f;adt(50);vpContact(game.shown,"Comet aim");
  // A normal input issues the effect. The travel insert follows the visible
  // bead; the last two frames deliberately share one locked camera.
  vec3 f=norm(flat(player.aimDir)),side=cross(f,vec3{0,1,0});View wide;
  wide.at=hero.p+f*3.0f+vec3{0,1.02f,0};wide.eye=wide.at+side*7.7f-f*1.6f+vec3{0,1.06f,0};wide.fov=.83f;wide.dof=0;wide.live=false;
  float emitError=99;int shotTick=-1,impactTick=-1,launch=0,streak=0,bloom=0,blast=0;long read=fx.asked;const long notes0=snd.notes;
  for(int tick=0;tick<560;tick++){
    if(tick==0)held.set(key('J'),true,game.in);if(tick==1)held.set(key('J'),false,game.in);adt(1);
    for(;read<fx.asked;read++){
      auto &q=fx.log[read%Fx::LOG];
      if(q.what==Fx::A_COMET_LAUNCH){launch++;shotTick=tick;
        auto sk=game.shown.sk;mat4 grip=Player::fitArcadeProp(sk,WP_RPG,game.shown.aim,game.shown.itemSpring,game.shown.heading,player.look.fem);
        emitError=len(q.a-xform(grip,{handTip(WP_RPG),0,.142f}));}
      if(q.what==Fx::A_COMET_TRAIL)streak++;
      if(q.what==Fx::A_COMET_BLOOM){bloom++;impactTick=tick;wide.at=q.a+vec3{0,.35f,0};wide.eye=wide.at+side*7.1f-f*1.25f+vec3{0,1.32f,0};}
    }
    for(auto &e:gEvents.now) if(e.type==EV_EXPLODE&&e.by==DR_PLAYER)blast++;
    if(shotTick>=0&&tick==shotTick+2){vpContact(game.shown,"Comet kick");vpShot(vpClose(-1,.50f),"05-launch");}
    if(shotTick>=0&&tick==shotTick+8&&impactTick<0){
      View fly=wide;for(const auto &q:player.comets)if(q.left>0){
        fly.at=lerp(hero.p+vec3{0,1.25f,0},q.p,.73f);
        fly.eye=fly.at+side*3.65f-f*.50f+vec3{0,.36f,0};fly.fov=.71f;break;}
      vpShot(fly,"06-flight");
    }
    if(impactTick>=0&&tick==impactTick+9)vpShot(wide,"07-bloom");
    if(impactTick>=0&&tick==impactTick+92){vpShot(wide,"08-decay");break;}
  }
  int release=0,tail=0;for(long i=notes0;i<snd.notes;i++){auto&q=snd.note[i%Audio::NOTES];if(q.sfx==SX_COMET_RELEASE)release++;if(q.sfx==SX_COMET_TAIL)tail++;}
  char msg[180];snprintf(msg,sizeof(msg),"one native press: launch=%d trails=%d impact=%d blast=%d sound=%d/%d travel=%.3fs",launch,streak,bloom,blast,release,tail,(impactTick-shotTick)*DT);
  achek(launch==1&&streak>=2&&bloom==1&&blast==1&&release==1&&tail==1&&impactTick>shotTick+2,msg);
  snprintf(msg,sizeof(msg),"release cue starts at the displayed shell (distance %.2f mm)",1000*emitError);
  achek(emitError<.035f,msg);
  vpSaveWave((impactTick-shotTick)*DT);
  // An isolated Fx instance can play a logged cue without making a real game
  // event or another sound. The accents have bounded particle lifetimes.
  Fx copy;copy.ask(Fx::A_COMET_BLOOM,{100,100,100},{});auto save=copy.ps;copy.ps.clear();copy.run(copy.log[0]);
  achek(save.size()==copy.ps.size()&&save.size()>10&&len(save.back().v-copy.ps.back().v)<1e-5f,"seeded replay recreates bloom without another gameplay event");
  float lifeMax=0;for(const auto &q:copy.ps)lifeMax=std::max(lifeMax,q.life);achek(lifeMax<=2.21f,"added particles decay before 2.21 seconds");
  trace("GAMEPLAY_QA_PASS");
}

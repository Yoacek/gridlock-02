// Isolated Win32/OpenGL inspector. Real city renderer and actual actor, simulation, snapshot and vehicle doorway.
static void lk(bool v,const char*s){trace((std::string(v?"PASS ":"FAIL ")+s).c_str());if(!v)throw std::runtime_error(s);}
static void lkey(WPARAM v){auto q=key(v);held.set(q,true,game.in);game.advance(DT,true);held.set(q,false,game.in);game.advance(DT,true);}
static float poseGap(const Skel&a,const Skel&b){float g=0;for(int j=0;j<J_SOL;++j)g=std::max(g,len(a.j[j]-b.j[j]));return g;}
static View lv(vec3 p,vec3 e,float f=.60f){View v;v.at=p;v.eye=p+e;v.fov=f;v.dof=0;v.sat=1;v.live=false;return v;}
static void snapOfficer(const char* label, View v){
  auto&s=game.shown;s.t=gTime;cars.write(s);life.write(s);police.write(s);
  const int w=std::min(width,1000),h=std::min(height,600);game.draw(v,.016f,0,w,h);glFinish();
  glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glReadBuffer(GL_BACK);glPixelStorei(GL_PACK_ALIGNMENT,1);
  std::vector<uint8_t> rgb(w*h*3);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
  const auto path=std::filesystem::path(Saves::folder())/(std::string(label)+".ppm");FILE*f=_wfopen(path.c_str(),L"wb");if(!f)throw std::runtime_error("frame output");
  fprintf(f,"P6\n%d %d\n255\n",w,h);for(int y=h-1;y>=0;--y)fwrite(rgb.data()+size_t(y)*w*3,1,w*3,f);fclose(f);
}
static Skel lawPose(int id){static Snap f;f.t=gTime;police.write(f,id);return npcSkel(f.npc[NPC_N+id],police.a[id].look,f);}
static void officerQA(){
  lkey(VK_RETURN);if(hero.mode==PM_BOARD)lkey('G');for(int i=0;i<80;i++)game.advance(DT,true);
  lk(game.mode==Game::PLAY&&!hero.dead,"native title -> playable street");
  gEnv.hour=12.4f;gEnv.rain=gEnv.fog=gEnv.wet=0;
  vec3 spot{};bool found=false;const vec3 start=hero.p;
  for(float r:{7.f,11.f,15.f,20.f,28.f,34.f}){if(found)break;for(int k=0;k<32&&!found;k++){float a=.31f+k*.19635f;vec3 p=start+vec3{r*cosf(a),0,r*sinf(a)};auto g=W.ground(p.x,p.z,start.y+1.f);p.y=g.y;
    if(g.surf!=SF_ASPHALT||g.n.y<.995f||fabsf(g.y-start.y)>1.1f||Life::blocked(p,.65f))continue;
    bool ok=true;for(vec3 e:{vec3{3.5f,1.8f,3.8f},vec3{2.1f,1.4f,-3.3f},vec3{.1f,1.4f,3.4f}})ok&=W.clear(p+vec3{0,.4f,0},p+e)&&W.clear(p+vec3{0,1.3f,0},p+e);
    for(auto&c:cars.v)if(c.on&&len(flat(c.p-p))<4.f)ok=false;
    if(ok){found=true;spot=p;}
  }}
  lk(found,"unobstructed daylight street located in the original city");
  const int id=police.person(AR_COP,spot,.6f,WP_PISTOL);lk(id>=0,"native uniformed actor spawned");
  auto&a=police.a[id];a.hp=.19f;a.sp=2.2f;a.v=yawDir(a.yaw)*a.sp;a.aim=.9f;a.pitch=-.12f;a.crouch=.43f;
  auto before=lawPose(id);auto view=lv(spot+vec3{.55f,.81f,.15f},{2.5f,.69f,3.1f});auto reverse=lv(spot+vec3{.6f,.68f,.12f},{1.4f,.82f,-2.8f});
  snapOfficer("fall-a-upright",view);
  vec3 target=before.j[J_CHEST];const vec3 from=target+vec3{.18f,.08f,2.1f};player.bullet(from,norm(target-from),4,.27f,DR_PLAYER,-1);
  lk(a.out&&a.rag>=0&&poseGap(lawPose(id),before)<.0002f,"first physical pose exactly matches the officer that was on screen");
  snapOfficer("fall-b-transfer",view);
  float worst=0;auto was=before;for(int i=1;i<=148;i++){gTime+=DT;police.act(id,DT);if(i==2)fx.ps.clear();auto next=lawPose(id);worst=std::max(worst,poseGap(was,next));was=next;
    if(i==32)snapOfficer("fall-c-quarter",view);
    if(i==59){snapOfficer("fall-d-half",view);snapOfficer("fall-second-angle",reverse);}
    if(i==143)snapOfficer("fall-e-contact",view);}
  char l[160];snprintf(l,sizeof l,"worldspace head %.3f -> %.3f; largest 120Hz joint travel %.4f",before.j[J_HEAD].y,was.j[J_HEAD].y,worst);trace(l);
  lk(was.j[J_HEAD].y<before.j[J_HEAD].y-.5f&&worst<.36f,"walk/aim -> falling -> pavement has no single-frame ground snap");
  // A second real doorway in the same scene; direct actor hit isolates the animation handoff from unrelated chassis hits.
  int m=police.unit(VK_POLICE,spot+vec3{.2f,0,1.8f},.35f,2,Squad::BLOCK);lk(m>=0,"native patrol vehicle created");auto &c=cars.v[police.u[m].car];c.v={};
  auto last=doorLedger.events.size();police.getOut(m);lk(doorLedger.events.size()>last,"patrol starts real disembark animation");
  auto d=doorLedger.events[last];gTime=d.at+d.delay+.72f;int officer=d.footNpc-NPC_N;vec3 head;int foot=-1;bool into=false;Skel door;
  lk(currentDoorHead(c,d.seat,head,foot,into,&door)&&foot==d.footNpc,"visible exiting joints and occupant agree");
  const auto doorview=lv(door.j[J_CHEST]+vec3{0,-.30f,0},flat(door.j[J_CHEST]-c.p)*2.1f+vec3{1.25f,1.45f,.13f},.82f);
  snapOfficer("door-a-exiting",doorview);
  life.hit(d.footNpc,door.j[J_CHEST],{1.8f,.3f,.6f},2.f);
  lk(police.a[officer].rag>=0&&!doorLedger.busy(c.id,c.gen,d.seat,gTime)&&poseGap(door,lawPose(officer))<.0002f,"door figure disappears only as the identical physical body takes over");
  snapOfficer("door-b-transfer",doorview);
  for(int i=0;i<40;i++){gTime+=DT;police.act(officer,DT);}
  snapOfficer("door-c-falling",doorview);trace("GAMEPLAY_QA_PASS");
}

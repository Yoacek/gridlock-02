// Real pose & hit dispatch, physics at its usual 120 Hz, frozen camera/ambient world only for comparison.
static void vc(bool ok,const char* s){trace((std::string(ok?"PASS ":"FAIL ")+s).c_str());if(!ok)throw std::runtime_error(s);}
static View vkey(WPARAM v,bool down=true){int src=key(v);held.set(src,down,game.in);return game.advance(DT,true);}
static View vtap(WPARAM v){vkey(v);return vkey(v,false);}
static View vcam(vec3 focus,vec3 e,float fov=.73f){View v;v.at=focus;v.eye=focus+e;v.fov=fov;v.dof=0;v.sat=1;v.live=false;return v;}
static void vphoto(const std::string& name,View v){
 const int w=std::min(width,1000),h=std::min(height,600);game.shown.t=gTime;game.draw(v,.016f,0,w,h);glFinish();
 glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glReadBuffer(GL_BACK);std::vector<uint8_t> rgb(w*h*3);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
 const auto path=std::filesystem::path(Saves::folder())/(name+".ppm");FILE*f=_wfopen(path.c_str(),L"wb");if(!f)throw std::runtime_error("cannot save frame");
 fprintf(f,"P6\n%d %d\n255\n",w,h);for(int y=h-1;y>=0;--y)fwrite(rgb.data()+size_t(y)*w*3,1,w*3,f);fclose(f);
}
static float vgap(const Skel&a,const Skel&b){float g=0;for(int j=0;j<J_N;j++)g=std::max(g,len(a.j[j]-b.j[j]));return g;}
static void vtrack(int slot,View v,const char* path,const Skel& before){
 auto &n=life.npc[slot];vc(n.rag>=0,"actual gameplay path owns an active civilian rag");
 const auto a=player.hitPose(slot);trace(fmt("%s FIRST-POSE max joint shift %.5fm",path,vgap(a,before)).c_str());
 vc(vgap(a,before)<.003f,"first rendered civilian pose equals last animated pose");
 life.write(game.shown,slot);vphoto(std::string(path)+"-01-impact",v);
 float maxStep=0;vec3 prior=a.j[J_PELVIS];
 for(int i=1;i<=128;i++){
   gTime+=DT;life.ragged(n,slot,DT);life.write(game.shown,slot);
   auto sk=player.hitPose(slot);vec3 p=sk.j[J_PELVIS];maxStep=std::max(maxStep,len(p-prior));prior=p;
   if(i==18||i==43||i==79||i==128){vphoto(std::string(path)+fmt("-%03d",i),v);trace(fmt("%s %d ticks: pelvis %.3f, head %.3f",path,i,p.y,sk.j[J_HEAD].y).c_str());}
 }
 trace(fmt("%s MAX 120Hz pelvis step %.4f m",path,maxStep).c_str());
 vc(maxStep<.14f && len(prior-a.j[J_PELVIS])>.2f,"multiple intermediate fall frames with bounded motion");
}
static void civilianQA(){
 vtap(VK_RETURN);if(hero.mode==PM_BOARD)vtap('G');for(int i=0;i<80;i++)game.advance(DT,true);
 vc(game.mode==Game::PLAY&&!hero.dead,"native title -> play");
 gEnv.hour=12.4f;gEnv.rain=gEnv.fog=gEnv.wet=0;
 vec3 ground{};bool open=false;vec3 start=hero.p;
 for(float r:{9.f,15.f,21.f,27.f,33.f}){if(open)break;
  for(int k=0;k<32&&!open;k++){float a=.31f+k*.19635f;vec3 p=start+vec3{r*cosf(a),0,r*sinf(a)};Ground g=W.ground(p.x,p.z,start.y+1.f);p.y=g.y;
   if(g.surf!=SF_ASPHALT||g.n.y<.995f||fabsf(g.y-start.y)>1.1f||Life::blocked(p,.65f))continue;
   bool ok=true;for(vec3 e:{vec3{2,1.35f,3.8f},vec3{1.8f,1.1f,-4.f},vec3{-3.f,1,0},vec3{0,.5f,-3}}){
    ok &= W.clear(p+vec3{0,.15f,0},p+e)&&W.clear(p+vec3{0,1.2f,0},p+e);
    for(auto &c:cars.v)if(c.on&&len(flat(c.p-p))<4.f)ok=false;
   }
   if(ok){ground=p;open=true;}
  }
 }
 vc(open,"unobstructed test area on actual streamed street");
 for(int i=0;i<NPC_N;i++)if(len(life.npc[i].p-ground)<6.f)life.npc[i].on=false;
 constexpr int slot=3;auto &n=life.npc[slot];n=Life::Npc();n.on=true;n.id=237;Rng rng(407);n.look=citizenLook(rng);
 n.look.bag=0;n.look.hold=0;n.lk=gWardrobe.put(n.look);n.p=ground;n.mode=Life::M_FLEE;n.t=.9f;n.phase=1.44f;n.sp=3.1f;n.yaw=.75f;n.v=yawDir(n.yaw)*1.3f;
 auto first=player.hitPose(slot);View camA=vcam(ground+vec3{.24f,.73f,.12f},{2.32f,1.32f,3.6f},.65f);
 life.write(game.shown);vphoto("onfoot-00-before",camA);
 vec3 aim=first.j[J_CHEST];player.bullet(aim+vec3{0,.01f,3},norm(vec3{0,-.01f,-3}),9.f,.28f,DR_PLAYER,-1);vtrack(slot,camA,"onfoot",first);
 life.drop(slot);life.write(game.shown,slot);
 const int cid=cars.spawn(VK_CAB,ground,0,VM_PARKED);vc(cid>=0,"cast separate ordinary yellow taxi");
 auto &c=cars.v[cid];c.driver=DR_CIVIL;const int who=alightLife(c,0,1);c.driver=DR_NONE;gTime+=.70f;
 vec3 h{};int owner=-1;bool into=false;Skel door;vc(who>=0&&currentDoorHead(c,0,h,owner,into,&door)&&owner==who&&!into,"ordinary taxi driver's animated exit underway");
 const vec3 side=c.right()*(doorAxis(c,0,0).z>0?1.f:-1.f);
 View camB=vcam(door.j[J_PELVIS]+vec3{0,-.03f,0}+side*.25f,side*3.1f+c.fwd()*1.60f+vec3{0,1.10f,0},.68f);
 cars.write(game.shown);life.write(game.shown,who);vphoto("door-00-before",camB);
 player.bullet(h+vec3{0,4,0},{0,-1,0},9,.35f,DR_PLAYER,-1);vtrack(who,camB,"door",door);
 vc(!currentDoorHead(c,0,h,owner,into) && c.driver==DR_NONE,"no second actor in door or seat");
 trace("GAMEPLAY_QA_PASS");
}


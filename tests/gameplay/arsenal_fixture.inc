// Development-only native GPU/input fixture. Compiled into a disposable isolated game copy.
static void achek(bool ok,const char* s){trace((std::string(ok?"PASS ":"FAIL ")+s).c_str());if(!ok)throw std::runtime_error(s);}
static View ak(WPARAM v,bool down=true){int src=key(v);achek(src>=0,"native input mapping");held.set(src,down,game.in);return game.advance(DT,true);}
static View atap(WPARAM v){ak(v);return ak(v,false);}
static View adt(int n){View v;while(n-->0)v=game.advance(DT,true);return v;}
static void shotFile(const char* name,int w,int h){
 glFinish(); glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glReadBuffer(GL_BACK);
 std::vector<uint8_t> rgb(w*h*3);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
 const auto path=std::filesystem::path(Saves::folder())/(std::string(name)+".ppm");
 FILE *f=_wfopen(path.c_str(),L"wb");if(!f)throw std::runtime_error("screenshot file");
 fprintf(f,"P6\n%d %d\n255\n",w,h);for(int y=h-1;y>=0;--y)fwrite(rgb.data()+size_t(y)*w*3,1,w*3,f);fclose(f);
}
static void itemStudio(int id,float sgn,const char* name){
 // The exact in-game mesh in the native renderer with a solid backdrop and the city's daylight.
 const int w=std::min(width,1000),h=std::min(height,560);
 const vec3 center{200,290,130};
 if(!player.gun[id].n)player.makeGuns();
 achek(player.gun[id].n>300&&player.gun[id].h.x>.3f,"native multi-part prop uploaded");
 R.resizeWorld(w,h); R.insts.clear(); R.lights.clear();
 Mesh stage; MB b(&stage); b.st=S(0x53636a,M_PAINT,.85f); b.box(center+vec3{0,-.8f,0},{9,.025f,9});
 R.dyn.upload(stage,true); gEnv.hour=11.8f;gEnv.rain=gEnv.fog=gEnv.wet=0;
 mat4 base=mTrans(center)*mScale(2.2f)*mQuat(qaxis({1,0,0},-PI/2))*mTrans({-.16f,0,-.082f});
 R.inst(&player.gun[id],base);
 View v;v.at=center;v.eye=center+vec3{.95f*sgn,.58f,2.4f*sgn};v.fov=.61f;v.dof=0;v.sat=1;
 R.render(v,center,0,w,h);shotFile(name,w,h);
}
static void wardrobeShot(const char *name){
 // Side-on photo mode uses the actual camera renderer, player rig, look and hand-mounted mesh.
 View v=adt(2); vec3 f=yawDir(hero.yaw),r{-f.z,0,f.x};
 v.at=hero.p+vec3{0,1.05f,0}+f*.15f;
 v.eye=v.at+r*2.7f+f*.42f+vec3{0,.50f,0};v.fov=.70f;v.roll=0;v.up={0,1,0};v.dof=0;v.live=false;
 game.draw(v,.016f,0,width,height);shotFile(name,width,height);
}
static void arsenalQA(){
 SaveData old;old.guns=15;old.weapon=WP_SMG;old.ammo[2]=8;old.ammo[3]=37;const auto legacy=Saves::text(old);
 SaveData back;achek(legacy.find("ammo 0 0 8 37\n")!=std::string::npos && Saves::parse(legacy,back)&&Saves::text(back)==legacy,"four-slot legacy save roundtrips byte-for-byte");
 auto county=old;
 county.guns|=(1<<7)|(1<<11)|(1<<12)|(1<<13);
 county.ammo[7]=19;county.ammo[11]=24;county.ammo[12]=16;county.ammo[13]=160;county.weapon=13;
 SaveData kept;auto extended=Saves::text(county);
 achek(Saves::parse(extended,kept)&&kept.weapon==WP_TURBINE&&kept.ammo[7]==19&&Saves::text(kept)==extended,"new and retired inventory slots remain independent");
 auto newer=old;newer.guns|=48;newer.weapon=5;newer.ammo[4]=17;newer.ammo[5]=3;auto save=Saves::text(newer);SaveData load;
 achek(Saves::parse(save,load)&&load.ammo[5]==3&&load.ammo[4]==17&&load.weapon==WP_RPG&&Saves::text(load)==save,"six-slot career save roundtrip");
 atap(VK_RETURN);if(hero.mode==PM_BOARD)atap('G');adt(90);achek(hero.mode==PM_FOOT && !hero.dead,"native title -> play -> on foot");
 atap('5');atap('6');achek(hero.weapon==WP_FISTS,"unowned entries do not select");
 {const vec3 start=hero.p;const float angle=hero.yaw;const long startCash=hero.cash;
  hero.cash=0;
  auto stand=[&](int kind){for(const auto &q:PICKS)if(q.kind==kind&&q.price){vec3 spot=onLand(q.p+vec3{.93f,0,0});player.toFoot(spot,PI);adt(5);return;}throw std::runtime_error("missing Sal's stock");};
  stand(PU_RIFLE);atap('E');achek(!hero.has[WP_RIFLE]&&hero.cash==0,"career: insufficient cash does not grant shop equipment");
  hero.cash=6200;atap('E');achek(hero.has[WP_RIFLE]&&hero.weapon==WP_RIFLE&&hero.ammo[WP_RIFLE]==64&&hero.cash==4000,"career: E buys the rifle, equips it and charges exactly 2200");
  stand(PU_RPG);atap('E');achek(hero.has[WP_RPG]&&hero.weapon==WP_RPG&&hero.ammo[WP_RPG]==4&&hero.cash==0,"career: E buys the RPG from the adjacent counter spot for exactly 4000");
  hero.cash=startCash;hero.has[WP_RIFLE]=hero.has[WP_RPG]=false;hero.ammo[WP_RIFLE]=hero.ammo[WP_RPG]=0;hero.weapon=WP_FISTS;player.toFoot(start,angle);adt(12);
 }
 atap(VK_F2);for(int i=0;i<Front::CH_N&&front.opt!=Front::CH_GUNS;i++)atap(VK_DOWN);atap(VK_RETURN);atap(VK_RETURN);atap(VK_F2);
 achek(sandbox.active&&hero.has[WP_RIFLE]&&hero.has[WP_RPG]&&hero.ammo[WP_RIFLE]>=64&&hero.ammo[WP_RPG]>=4,"real F2 grant gives both items and their ammo");
 atap('5');adt(24);achek(hero.weapon==WP_RIFLE,"5 selects rifle");
 int reserve=hero.ammo[WP_RIFLE];mcam.pitch=-.65f;ak('J');adt(60);ak('J',false);
 achek(hero.ammo[WP_RIFLE]<reserve-1,"rifle automatic input consumes ammo across ticks");
 wardrobeShot("rifle-held");
 atap('6');adt(45);achek(hero.weapon==WP_RPG,"6 selects RPG");
 wardrobeShot("comet-held");
 for(auto &c:player.comets)c={};
 reserve=hero.ammo[WP_RPG];ak('J');adt(12);ak('J',false);
 bool moving=false; for(const auto &q:player.comets)if(q.left>0&&q.left<99.5f)moving=true;
 achek(moving&&hero.ammo[WP_RPG]==reserve-1,"one RPG press launches a discrete time-of-flight arcade projectile");
 // Fixed controlled high empty street volume in a running GPU world, no player save touched.
 for(auto &q:player.comets)q={};
 auto &test=player.comets[0]; vec3 origin={150,220,85};test={origin,{1,0,0},70,0};
 int id=cars.spawn(VK_SEDAN,origin+vec3{15,-.65f,0},0,VM_PARKED);achek(id>=0,"spawn isolated parked test car");
 gEvents.now.clear();player.stepComets(DT);achek(test.left>0&&!cars.v[id].wrecked,"distant target untouched at launch");
 for(int k=0;k<110;k++)player.stepComets(DT);
 int bangs=0;for(auto &e:gEvents.now)if(e.type==EV_EXPLODE)bangs++;
 achek(test.left<=0 && cars.v[id].wrecked && bangs==1,"impact reaches parked car with exactly one explosion, no duplicate impact");
 sandbox.unlimitedAmmo=true; hero.ammo[WP_RPG]=0; player.fireT=0;atap('J');achek(hero.ammo[WP_RPG]==0&&player.flashT>0,"RPG works with infinite ammo and zero reserve");
 sandbox.unlimitedAmmo=false;player.flashT=0;player.fireT=0;atap('J');achek(hero.ammo[WP_RPG]==0&&player.flashT==0,"empty normal RPG does not fire");
 atap('5');sandbox.unlimitedAmmo=true;hero.ammo[WP_RIFLE]=0;player.fireT=0;ak('J');adt(30);ak('J',false);achek(hero.ammo[WP_RIFLE]==0&&player.fireT>0,"rifle supports infinite ammo with empty reserve");
 int stock=0;for(auto &p:PICKS)if((p.kind==PU_RPG||p.kind==PU_RIFLE)&&p.price>0)stock++;
 achek(stock==2,"two distinct career shop slots");
 itemStudio(WP_RIFLE,1,"switchback-a");itemStudio(WP_RIFLE,-1,"switchback-b");
 itemStudio(WP_RPG,1,"comet-a");itemStudio(WP_RPG,-1,"comet-b");
 trace("GAMEPLAY_QA_PASS");
}

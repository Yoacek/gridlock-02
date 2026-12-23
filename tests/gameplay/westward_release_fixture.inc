// Integrated native Windows acceptance. Only staged into an isolated QA build by
// test-westward-release.py; never compiled into or used by the installed game.
static void wwCheck(bool ok,const char*what){trace((std::string(ok?"PASS ":"FAIL ")+what).c_str());if(!ok)throw std::runtime_error(what);}
static View wwTicks(int n){ View v;while(n-->0)v=game.advance(DT,true);return v; }
static View wwKey(WPARAM vk,bool down){auto s=key(vk);if(s<0)throw std::runtime_error("unmapped native key");held.set(s,down,game.in);return wwTicks(1);}
static View wwTap(WPARAM vk){wwKey(vk,true);return wwKey(vk,false);}
static void wwStand(vec3 p,float yaw=0){
  W.stream(p,{},true); p.y=W.ground(p.x,p.z,p.y+2.f).y+.04f;
  player.toFoot(p,yaw);wwTicks(5);
}
static void wwShot(View v,const char*label){
  const int w=std::min(width,1000),h=std::min(height,560);game.draw(v,DT,0,w,h);
  glFinish();glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glReadBuffer(GL_BACK);
  std::vector<uint8_t> rgb(size_t(w)*h*3);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
  const auto dst=std::filesystem::path(Saves::folder())/(std::string(label)+".ppm");FILE*f=_wfopen(dst.c_str(),L"wb");if(!f)throw std::runtime_error("screenshot file");
  fprintf(f,"P6\n%d %d\n255\n",w,h);for(int y=h-1;y>=0;--y)fwrite(rgb.data()+size_t(y)*w*3,1,w*3,f);fclose(f);
}
static void wwRoad(){
 auto nodeAt=[](vec3 q,float limit){int pick=-1;float best=limit;for(int i=0;i<(int)gMap.node.size();++i){float d=len(gMap.node[i].p-q);if(d<best){best=d;pick=i;}}return pick;};
 const int start=nodeAt({-1740,40,-760},4);int end=-1;float best=80;for(auto&r:gMap.road) for(auto p:r.p){float d=len(p-vec3{-2590,40,251});if(d<best){best=d;end=r.n0;}} wwCheck(start>=0&&end>=0,"airport service drive joins a real county through-road");
 std::vector<std::vector<int>> nb(gMap.node.size());for(auto&r:gMap.road){if(r.n0<0||r.n1<0)continue;if(!r.fwd.empty())nb[r.n0].push_back(r.n1);if(!r.back.empty())nb[r.n1].push_back(r.n0);}
 auto canReach=[&](int a,int b){std::vector<char> seen(nb.size());std::vector<int> todo{a};seen[a]=1;for(size_t i=0;i<todo.size();++i)for(int n:nb[todo[i]])if(!seen[n]){seen[n]=1;todo.push_back(n);}return seen[b];};
 wwCheck(canReach(start,end)&&canReach(end,start),"road graph routes both ways between the existing Hudson bridge approach and western airfield");
}
static void westwardReleaseQA(){
 wwTap(VK_RETURN);if(hero.mode==PM_BOARD) wwTap('G');wwTicks(45);
 wwCheck(game.mode==Game::PLAY&&hero.mode==PM_FOOT,"shipping title and controls reach on-foot world");
 gEnv.hour=15;gEnv.rain=gEnv.fog=gEnv.wet=0;
 wwRoad();
 wwCheck(westDrawActivity!=nullptr&&westFlightPainter!=nullptr&&westWeaponPainter!=nullptr,"activity, aircraft and inventory 3D callbacks linked to the playable game");
 WestVenue list[24]{};int n=westVenueList(list,24);wwCheck(n>=8,"all four activity types and five original lookout viewers registered");
 if(!player.gun[WP_GLIMMER].n)player.makeGuns();
 for(int i=WP_GLIMMER;i<WP_N;++i)wwCheck(player.gun[i].n>0,"new equipped arcade item has real uploaded art");
 for(auto kind:{WV_SCOPE,WV_TENNIS,WV_GOLF,WV_RANGE}){
   const WestVenue* v=nullptr;for(int i=0;i<n&&!v;i++)if(list[i].kind==kind)v=&list[i];wwCheck(v!=nullptr,"activity has a real venue");
   wwCheck(inPlayableCity(v->entry,1),"activity on playable side of county boundary");
   wwStand(v->entry,v->yaw);if(kind==WV_SCOPE)hero.cash=3;
   wwTap('E');wwCheck(westAct.stage==WestActivity::OFFER,"on-foot E opens correct venue offer");wwCheck(westAct.v.kind==kind,"correct venue is selected");
   wwTap(VK_RETURN);wwCheck(westAct.stage==WestActivity::PLAY,"native Enter accepts venue");
   if(kind==WV_SCOPE){wwCheck(hero.cash==2,"$1 charged once on accepting optical viewer");auto old=westAct.yaw;game.in.mx=75;auto view=wwTicks(2);wwCheck(fabsf(westAct.yaw-old)>.005f,"viewer responds to actual relative mouse");wwShot(view,"01-Hudson-viewer");}
   if(kind==WV_TENNIS){wwTap(VK_SPACE);wwShot(wwTicks(15),"02-Cider-Court");}
   if(kind==WV_GOLF){wwKey(VK_SPACE,true);wwTicks(35);wwKey(VK_SPACE,false);wwShot(wwTicks(10),"03-Quarry-Links");}
   if(kind==WV_RANGE){wwTap(VK_SPACE);wwShot(wwTicks(6),"04-Tin-Can-Alley");}
   wwTap('X');wwCheck(westAct.stage==WestActivity::OFF,"native X exits venue; street controls restored");
 }
 auto &heli=westStands[1];wwStand(heli.home+vec3{0,.05f,2.4f});wwCheck(westBoardNear()==1,"civil helicopter stand reachable by foot with authored terrain and props");
 wwTap('F');wwCheck(westPilot==1,"native F boards real civil airframe");
 wwKey(VK_SPACE,true);View air=wwTicks(300);wwKey(VK_SPACE,false);wwCheck(heli.agl>3&&!heli.landed,"native lift raises aircraft above authored airfield");
 wwShot(air,"05-Kingfisher-Field");wwTap('F');wwCheck(westPilot==1,"airborne exit safely refused");
 trace("GAMEPLAY_QA_PASS");
}

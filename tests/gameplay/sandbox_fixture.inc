// Native fixture for the isolated Windows test wrapper; uses real input bindings and the live renderer.
static void qcheck(bool ok,const char* s) {
  trace((std::string(ok?"PASS ":"FAIL ")+s).c_str());
  if(!ok) throw std::runtime_error(s);
}
static View qk(WPARAM v,bool down=true) {const int src=key(v);if(src<0) throw std::runtime_error("unmapped native test key");held.set(src,down,game.in);return game.advance(DT,true);}
static View qt(WPARAM v){qk(v);return qk(v,false);}
static View qgo(int n){View v;while(n-->0)v=game.advance(DT,true);return v;}
static void row(int n){for(int i=0;i<Front::CH_N && front.opt!=n;i++)qt(VK_DOWN);qcheck(front.opt==n,"row navigation");}
static void applyRow(int n){row(n);qt(VK_RETURN);}
static void qshot(const char* name,View v,int rw=1280,int rh=720){
  // Clamp readback to this isolated window: ink always draws at its native UI size.
  const int w=std::min(width,rw),h=std::min(height,rh);
  game.draw(v,.05f,0,w,h);glFinish();glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glReadBuffer(GL_BACK);
  std::vector<uint8_t> rgb(w*h*3);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
  const auto dst=std::filesystem::path(Saves::folder())/(std::string(name)+".ppm");
  FILE *f=_wfopen(dst.c_str(),L"wb");if(!f)throw std::runtime_error("screenshot file");
  fprintf(f,"P6\n%d %d\n255\n",w,h);for(int y=h-1;y>=0;--y)fwrite(rgb.data()+size_t(y)*w*3,1,w*3,f);fclose(f);
}
static void qc(int id){
  View v=qgo(20);game.draw(v,.016f,0,width,height);
  for(auto a:front.spots)if(a.id==id){
    front.mouse={a.x+a.w*.5f,a.y+a.h*.5f};front.click=true;game.advance(DT,true);return;
  }throw std::runtime_error("missing clickable target");
}
static std::string readCareer(){
  const auto p=std::filesystem::path(Saves::folder())/"save.txt";
  std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};
}
static void cheatQA(){
  qcheck(!sandbox.active && !sandbox.invulnerable&&!sandbox.unlimitedAmmo&&!sandbox.endlessStamina,"all cheats default off");
  qt(VK_F2);qcheck(game.mode==Game::TITLE && front.page==Front::HOME,"F2 cannot affect career from title");
  qt(VK_RETURN);qcheck(game.mode==Game::PLAY,"real title -> Play");
  if(hero.mode==PM_BOARD)qt('G');qgo(70);
  qcheck(hero.mode==PM_FOOT && !hero.dead&&!hero.busted,"isolated live player on foot");
  qt(VK_ESCAPE);
  for(int i=0;i<8 && front.items()[front.sel].second!=8;i++)qt(VK_DOWN);
  qcheck(front.items()[front.sel].second==8,"pause menu has Cheats before Quit");
  qt(VK_RETURN);qcheck(front.page==Front::CHEATS&&game.mode==Game::PAUSE,"Pause -> Cheats");
  qt(VK_ESCAPE);qcheck(front.page==Front::HOME&&game.mode==Game::PAUSE,"back to pause menu");
  qt(VK_ESCAPE);
  const long careerCash=hero.cash;const int careerGun=hero.weapon;const bool hadPistol=hero.has[WP_PISTOL];const int reserve=hero.ammo[WP_PISTOL];
  qt(VK_F2);float frozen=gTime;qgo(45);qcheck(gTime==frozen&&game.mode==Game::PAUSE,"F2 opens and freezes world");
  applyRow(Front::CH_GUNS);qcheck(front.cheatPrompt==Front::CH_GUNS&&!sandbox.active,"first action explicitly requires confirmation");
  qt(VK_ESCAPE);qcheck(!sandbox.active && hero.cash==careerCash && hero.has[WP_PISTOL]==hadPistol,"cancellation keeps career and inventory unchanged");
  // Test a genuinely unwritable target under this throwaway save directory.
  const std::string goodDir=saves.dir; saves.dir=goodDir+"/windows.log/invalid";
  applyRow(Front::CH_GUNS);qt(VK_RETURN);
  qcheck(!sandbox.active && !front.cheatMsg.empty() && hero.has[WP_PISTOL]==hadPistol,"failed checkpoint does not apply or unlock the cheat");
  saves.dir=goodDir;
  qc(800+Front::CH_GUNS);qcheck(front.cheatPrompt==Front::CH_GUNS,"mouse selects all weapons");
  qshot("confirm-sandbox",qgo(20));qc(898);
  qcheck(sandbox.active&&hero.has[0]&&hero.has[1]&&hero.has[2]&&hero.has[3]&&hero.ammo[WP_PISTOL]>=120&&hero.ammo[WP_SMG]>=300,"confirmed all owned weapons and ammo from real menu");
  const auto clean=readCareer();SaveData original;
  qcheck(!clean.empty() && Saves::parse(clean,original) && original.cash==careerCash && original.weapon==careerGun && original.ammo[WP_PISTOL]==reserve &&
         bool(original.guns&(1ull<<WP_PISTOL))==hadPistol,"checkpoint contains legitimate pre-cheat state");
  applyRow(Front::CH_AMMO);qcheck(sandbox.unlimitedAmmo,"infinite ammo toggle on");
  applyRow(Front::CH_GOD);qcheck(sandbox.invulnerable,"god mode on");float hp=hero.hp;hero.hurt(20);qcheck(hero.hp==hp&&!hero.dead,"lethal game damage cannot kill protected player");
  hero.hp=.24f;hero.armor=.1f;hero.stamina=.2f;applyRow(Front::CH_HEAL);qcheck(hero.hp==1&&hero.armor==1&&hero.stamina==1,"refill immediately restores health armor stamina");
  hero.stamina=.1f;player.windedT=2;applyRow(Front::CH_STAMINA);qcheck(sandbox.endlessStamina&&hero.stamina==1&&player.windedT==0,"infinite stamina clears fatigue");
  applyRow(Front::CH_CASH);qcheck(hero.cash==careerCash+1000,"cash action credits exactly $1000");
  applyRow(Front::CH_CLEAR);row(Front::CH_STARS);qt(VK_LEFT);qcheck(hero.stars()==5,"wanted decrement from 0 wraps to 5");qt(VK_RIGHT);qcheck(hero.stars()==0,"wanted increment from 5 clears");qt(VK_RIGHT);qcheck(hero.stars()==1,"set wanted level 1");
  police.calls.push_back({2,1,1,hero.p});applyRow(Front::CH_CLEAR);qcheck(hero.stars()==0&&police.calls.empty()&&!gDash.search,"clear removes pursuit and queued reports");
  row(Front::CH_AMMO);qshot("cheat-menu",qgo(25));qshot("cheat-menu-narrow",qgo(3),800,720);
  qt(VK_F2);qcheck(game.mode==Game::PLAY,"F2 resumes directly");
  qt('1');qk('W');qk(VK_SHIFT);qgo(110);
  qcheck(hero.stamina>.999f && flat(hero.v).x*flat(hero.v).x+flat(hero.v).z*flat(hero.v).z>1.f,"live sprint moves without draining stamina");
  qk('W',false);qk(VK_SHIFT,false);qgo(5);
  mcam.pitch=-.8f;qt('3');qgo(60);hero.ammo[WP_PISTOL]=0;player.fireT=0;player.flashT=0;qt('J');
  qcheck(hero.ammo[WP_PISTOL]==0 && player.flashT>0,"pistol fires with zero finite reserve");
  qt('4');qgo(35);hero.ammo[WP_SMG]=7;player.fireT=0;qk('J');qgo(60);qk('J',false);
  qcheck(hero.weapon==WP_SMG && hero.ammo[WP_SMG]==7,"automatic fire preserves owned SMG reserve");
  qt(VK_F2);applyRow(Front::CH_AMMO);qcheck(!sandbox.unlimitedAmmo,"ammo reverts");applyRow(Front::CH_GOD);qcheck(!sandbox.invulnerable,"god mode reverts");
  hp=hero.hp;hero.hurt(.15f);qcheck(hero.hp<hp,"damage restored");applyRow(Front::CH_STAMINA);qcheck(!sandbox.endlessStamina,"normal stamina restored");
  qt(VK_F2);qgo(45);hero.ammo[WP_SMG]=7;player.fireT=0;qt('J');qcheck(hero.ammo[WP_SMG]==6,"normal ammo consumption restored");
  qt('1');qgo(160);qk('W');qk(VK_SHIFT);qgo(130);
  qcheck(hero.stamina<.99f,"ordinary sprint consumes stamina again after switching cheat off");
  qk('W',false);qk(VK_SHIFT,false);
  qcheck(sandbox.active && saves.put(true),"protected autosave entry completed");saves.step(121);saves.quit();
  qcheck(readCareer()==clean,"even forced autosave and close leave original career untouched byte-for-byte");
  // Combined-release regression through real key bindings and the live renderer.
  // Leave the sandbox ready to discard; no code here can touch a normal profile.
  qt(VK_F2);applyRow(Front::CH_GUNS);
  qcheck(hero.has[WP_RIFLE]&&hero.has[WP_RPG]&&hero.ammo[WP_RIFLE]>0&&hero.ammo[WP_RPG]>0,"F2 arsenal kit includes both new slots and starting reserves");
  applyRow(Front::CH_AMMO);qcheck(sandbox.unlimitedAmmo,"infinite ammo on for new-slot checks");
  qt(VK_F2);if(hero.mode==PM_BOARD)qt('G');qgo(70);
  gEnv.hour=11.4f;mcam.pitch=-.6f;
  qt('5');qgo(45);qcheck(hero.weapon==WP_RIFLE,"Windows 5 selects Switchback, not a legacy menu alias");
  hero.ammo[WP_RIFLE]=0;player.fireT=0;qk('J');qgo(4);qcheck(player.holdT>0&&hero.ammo[WP_RIFLE]==0,"rifle fires with empty reserve in sandbox");qk('J',false);
  qgo(30);qt('6');qgo(45);qcheck(hero.weapon==WP_RPG,"Windows 6 selects Comet without triggering Enter");
  hero.ammo[WP_RPG]=0;player.fireT=0;qt('J');
  qcheck(hero.ammo[WP_RPG]==0&&player.fireT>.25f,"RPG launches in sandbox at zero reserve");
  qt(VK_F2);applyRow(Front::CH_AMMO);qcheck(!sandbox.unlimitedAmmo,"regular ammo consumption restored for new slots");qt(VK_F2);qgo(140);
  hero.ammo[WP_RPG]=2;player.fireT=0;qt('J');qcheck(hero.ammo[WP_RPG]==1,"one RPG launch consumes precisely one round");
  qgo(140);qt('5');qgo(38);hero.ammo[WP_RIFLE]=8;player.fireT=0;qk('J');qgo(60);qk('J',false);
  qcheck(hero.ammo[WP_RIFLE]<7&&hero.ammo[WP_RIFLE]>=0,"holding rifle fire consumes successive shots");
  qt('1');qgo(120);saves.put(true);saves.step(121);saves.quit();
  qcheck(readCareer()==clean,"additional kit and reserves never leak into protected save");

  trace("GAMEPLAY_QA_PASS");
}

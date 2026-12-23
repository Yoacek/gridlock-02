// Isolated native Windows input / rendering checks. No external profile or installed game.
static void kitCheck(bool ok,const char *label) {
  trace((std::string(ok?"PASS ":"FAIL ")+label).c_str());
  if (!ok) throw std::runtime_error(label);
}
static View kitFrame(int n=1) { View v; while(n-->0)v=game.advance(DT,true); return v; }
static View kitKey(WPARAM v,bool down=true) {
  const int src=key(v);
  if(src<0) throw std::runtime_error("native key binding not found");
  held.set(src,down,game.in);
  return kitFrame();
}
static View kitTap(WPARAM v) { kitKey(v);return kitKey(v,false); }
static View kitPoint(int slot) {
  const float a=StreetKit::angle(slot);
  game.in.mx=130*cosf(a);game.in.my=130*sinf(a);
  return kitFrame();
}
static void kitPicture(const char* name,View v) {
  game.draw(v,.032f,0,width,height);
  glFinish();glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glReadBuffer(GL_BACK);
  std::vector<uint8_t> rgb(width*height*3);
  glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
  const auto dst=std::filesystem::path(Saves::folder())/(std::string(name)+".ppm");
  FILE *f=_wfopen(dst.c_str(),L"wb");if(!f)throw std::runtime_error("screenshot file");
  fprintf(f,"P6\n%d %d\n255\n",width,height);
  for(int y=height-1;y>=0;--y)fwrite(rgb.data()+size_t(y)*width*3,1,width*3,f);
  fclose(f);
}
static void streetKitQA() {
  SaveData old;old.guns=15;old.weapon=WP_SMG;old.ammo[2]=8;old.ammo[3]=37;const auto legacy=Saves::text(old);
  SaveData back;kitCheck(legacy.find("ammo 0 0 8 37\n")!=std::string::npos && Saves::parse(legacy,back) &&
                         Saves::text(back)==legacy,"four-slot legacy save roundtrips byte-for-byte");
  auto modern=old;modern.guns|=1ull<<WP_KITE;modern.ammo[WP_KITE]=7;modern.weapon=WP_KITE;
  SaveData decoded;const auto modernText=Saves::text(modern);
  kitCheck(Saves::parse(modernText,decoded)&&decoded.weapon==WP_KITE&&decoded.ammo[WP_KITE]==7&&
           Saves::text(decoded)==modernText,"11-slot save preserves new owned equipped item and charge count");
  kitCheck(Saves::parse(legacy,decoded)&&decoded.ammo[WP_KITE]==0&&!((decoded.guns>>WP_KITE)&1),
           "old career does not inherit ownership or ammo from a destination object");

  kitTap(VK_RETURN);if(hero.mode==PM_BOARD)kitTap('G');kitFrame(90);
  kitCheck(hero.mode==PM_FOOT && game.kitEligible(),"real native title -> on foot entry");
  kitKey('I');kitCheck(streetKitWheelState.active,"native I opens the radial");
  kitPoint(WP_NEON);kitKey('I',false);
  kitCheck(hero.weapon==WP_FISTS&&!streetKitWheelState.active,"a locked sector cannot equip");
  kitKey('I');kitKey(VK_ESCAPE);
  kitCheck(game.mode==Game::PLAY&&!streetKitWheelState.active,"Esc cancels the radial without pausing");
  kitKey(VK_ESCAPE,false);kitKey('I',false);
  kitTap(VK_ESCAPE);kitCheck(game.mode==Game::PAUSE,"ordinary Esc still pauses");
  kitKey('I');kitCheck(!streetKitWheelState.active,"the radial cannot open in pause");
  kitKey('I',false);kitTap(VK_ESCAPE);kitFrame(3);

  const vec3 start=hero.p;const float yaw=hero.yaw;
  bool found=false;for(const auto &q:PICKS)if(q.kind==PU_BAT&&q.price){
    player.toFoot(onLand(q.p+vec3{.93f,0,0}),PI);kitFrame(7);found=true;break;
  }
  kitCheck(found,"reusing original Sal counter");
  hero.cash=0;kitTap('L');kitTap('E');
  kitCheck(!hero.has[WP_GLIMMER]&&hero.cash==0,"Sal does not grant stock without funds");
  hero.cash=100;kitTap('E');
  kitCheck(hero.has[WP_GLIMMER]&&hero.ammo[WP_GLIMMER]==16&&hero.cash==80&&hero.weapon==WP_GLIMMER,"cycling and buying arcade stock at Sal's");
  kitFrame(145);kitTap('E');
  kitCheck(hero.ammo[WP_GLIMMER]==32&&hero.cash==60,"Sal refills the same gadget at the same price");
  player.toFoot(start,yaw);kitFrame(14);

  hero.has[WP_SMG]=true;hero.ammo[WP_SMG]=90;
  hero.has[WP_SNOWDAY]=true;hero.ammo[WP_SNOWDAY]=10;
  hero.has[WP_NEON]=true;hero.ammo[WP_NEON]=12;
  for (int i=WP_FISTS;i<WP_N;i++) if (i!=WP_KITE)hero.has[i]=true;
  kitKey('I');kitPoint(WP_SMG);
  held.set(SRC_LEFT,true,game.in);kitFrame();kitKey('I',false);kitFrame(30);
  kitCheck(hero.weapon==WP_SMG&&hero.ammo[WP_SMG]==90,"click confirms the sector without leaking held fire");
  held.set(SRC_LEFT,false,game.in);kitFrame();
  kitTap('1');kitCheck(hero.weapon==WP_FISTS,"1 still equips the original unarmed slot");
  kitTap('6');kitCheck(hero.weapon==WP_RPG,"6 still equips the original Comet slot");

  kitKey('I');kitPoint(WP_SNOWDAY);kitKey('I',false);
  hero.stamina=.25f;player.fireT=0;
  kitTap('J');
  kitCheck(hero.weapon==WP_SNOWDAY&&hero.ammo[WP_SNOWDAY]==9&&hero.stamina>.55f&&hero.stars()==0,
           "fictional Snowday use restores personal stamina, spends one charge, and causes no heat");
  hero.ammo[WP_SNOWDAY]=0;player.fireT=0;sandbox.unlimitedAmmo=true;hero.stamina=.10f;
  kitTap('J');kitCheck(hero.ammo[WP_SNOWDAY]==0&&hero.stamina>.40f,"infinite charges never underflow reserve");
  sandbox.unlimitedAmmo=false;player.fireT=0;hero.stamina=.10f;
  kitTap('J');kitCheck(hero.ammo[WP_SNOWDAY]==0&&hero.stamina<.15f,"empty gadget cannot trigger its effect");

  game.in.wheelPadConnected=true;game.in.wheelPad=true;
  game.in.wheelPadX=cosf(StreetKit::angle(WP_NEON));game.in.wheelPadY=sinf(StreetKit::angle(WP_NEON));kitFrame();
  kitCheck(streetKitWheelState.active&&streetKitWheelState.hovered==WP_NEON,"controller frame opens and selects via stick vector");
  game.in.wheelPadCancel=true;kitFrame();game.in.wheelPad=false;kitFrame();
  kitCheck(!streetKitWheelState.active&&hero.weapon==WP_SNOWDAY,"controller cancel preserves equipped item");
  const auto mode=hero.mode;hero.mode=PM_CAR;
  game.in.down[K_HARD]=true;game.steerStreetKit();hero.mode=mode;game.in.down[K_HARD]=false;game.steerStreetKit();
  kitCheck(!streetKitWheelState.active,"driving blocks a radial hold without changing control state");

  const View marks=kitFrame();
  gDash.goalOn=false;gDash.pinOn=true;gDash.pin=hero.p+vec3{400,150,300};
  kitPicture("street-kit-personal-pin",marks);
  gDash.goalOn=true;gDash.goal=hero.p+vec3{1200,0,900};
  kitPicture("street-kit-mission-priority",marks);
  gDash.goalOn=gDash.pinOn=false;
  kitPicture("street-kit-no-pin",marks);
  game.in.wheelPadConnected=false;game.in.wheelPadX=game.in.wheelPadY=0;
  kitKey('I');kitPoint(WP_NEON);kitFrame(4);
  kitPicture("street-kit-wheel",kitFrame());
  kitKey('I',false);
  trace("GAMEPLAY_QA_PASS");
}

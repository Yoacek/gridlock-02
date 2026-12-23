// No render, sound, RNG, weapon, networking or career globals. The same 120 Hz model is used
// in normal play and by the deterministic gameplay fixture. A round never moves the street avatar.
static float terrainY(float,float);
struct WestActivity {
  enum Stage { OFF, OFFER, PLAY, FINAL } stage=OFF;
  WestVenue v{};
  int tennis[2]{},rally=0,last=0,bounces=0,aimSide=0;
  bool serving=true;
  vec3 human{},cpu{},ball{},vel{},prevBall{};
  float age=0,shotT=0,wait=0,swingN=0,swingF=0,buffer=0,aiDelay=0;
  int hole=0,card[3]{},club=0,picked=0;
  bool charging=false,flight=false,rolling=false,holeOver=false;
  float charge=0,power=0,yaw=0,pitch=0,fov=.45f; vec3 lie{};
  int score=0,hits=0,shots=0,streak=0,wave=0,slot=0; float clock=30,exposure=0,cool=0,paintT=0;
  vec3 paintFrom{},paintTo{};
  std::string notice;
  bool closed=false,charged=false;
  int record[3]{}; // tennis games won, best completed golf total (low), best range score (high).
  static float towards(float x,float y,float max){return x+clampf(y-x,-max,max);}
  vec3 fwd()const{return yawDir(v.yaw);}
  vec3 right()const{return {-sinf(v.yaw),0,cosf(v.yaw)};}
  vec3 world(vec3 l)const{return v.origin+right()*l.x+vec3{0,l.y,0}+fwd()*l.z;}
  static float floorAt(vec3 p){return westGolfGround?westGolfGround(p.x,p.z):terrainY(p.x,p.z);}
  void offer(const WestVenue &s){
    int keep[3]={record[0],record[1],record[2]};*this=WestActivity{};
    std::copy(keep,keep+3,record);v=s;stage=OFFER;yaw=v.yaw;
  }
  void close(){stage=OFF;closed=true;charging=flight=false;}
  void resetPoint(){
    serving=true;rally=bounces=aimSide=0;wait=0;buffer=0;human={0,0,-8.7f};cpu={0,0,8.7f};
    last=((tennis[0]+tennis[1])/2)%2;ball=(last?cpu:human)+vec3{.35f,1.1f,0};vel={};
  }
  void winPoint(int who){
    tennis[who]++;notice=who?"Point to the club pro":"Point to you!";
    if(tennis[who]>=5){stage=FINAL;if(!who)record[0]=std::min(999999,record[0]+1);}
    else resetPoint();
  }
  void strike(int who,float x,float depth){
    const float d=who?-1.f:1.f;
    float t=.87f+.012f*fabsf(depth*d-ball.z);
    const vec3 target={clampf(x,-3.95f,3.95f),.085f,d*depth};
    vel=(target-ball)/t;vel.y+=.5f*9.81f*t;
    last=who;serving=false;bounces=0;shotT=0;rally++;
    (who?swingF:swingN)=1;aiDelay=who?0.f:.22f;buffer=0;
  }
  bool contact(vec3 p)const{return fabsf(ball.x-p.x)<1.46f && fabsf(ball.z-p.z)<1.75f && ball.y<2.55f && ball.y>.05f;}
  void tennisTick(const Input &k,float dt){
    const float dx=(int)k.down[K_RIGHT]-(int)k.down[K_LEFT], dz=(int)k.down[K_UP]-(int)k.down[K_DOWN];
    const float speed=7.4f*dt/(dx && dz?1.4142f:1.f);
    human.x=clampf(human.x+dx*speed,-5.1f,5.1f);human.z=clampf(human.z+dz*speed,-11.2f,-1.3f);
    if(k.hit[K_Q])aimSide=-1;if(k.hit[K_V])aimSide=1;if(k.hit[K_T])aimSide=0;
    bool swing=k.hit[K_OLLIE]||k.hit[K_FIRE];
    if(swing)buffer=.19f;else buffer=std::max(0.f,buffer-dt);
    wait+=dt;
    if(serving){
      ball=(last?cpu:human)+vec3{.35f,1.2f,0};
      if(last && wait>1.3f)strike(1,((tennis[0]+tennis[1])%2?1.f:-1.f)*2.65f,7.4f);
      else if(!last && swing)strike(0,aimSide*3.85f,7.2f);
      return;
    }
    shotT+=dt;aiDelay-=dt;
    const float wantX=last==1?0.f:ball.x+vel.x*clampf((cpu.z-ball.z)/std::max(1.f,vel.z),0,.22f);
    if(aiDelay<=0)cpu.x=towards(cpu.x,clampf(wantX,-4.6f,4.6f),(last?1.7f:3.25f)*dt);
    prevBall=ball;ball+=vel*dt;vel.y-=9.81f*dt;
    if(prevBall.z*ball.z<=0 && prevBall.z!=ball.z && ball.y<.92f){winPoint(1-last);return;}
    if(ball.y<=.085f && vel.y<0){
      if((!bounces && (fabsf(ball.x)>4.12f || fabsf(ball.z)>11.885f || (last?ball.z>0:ball.z<0)))){winPoint(1-last);return;}
      if(++bounces>1){winPoint(last);return;}
      ball.y=.085f;vel.y=-vel.y*.78f;vel.x*=.88f;vel.z*=.88f;
    }
    if(!last && ball.z>1 && contact(cpu)){
      float target=human.x>1?-3.2f:human.x< -1?3.2f:((rally+tennis[0]+tennis[1])%4<2?-2.65f:2.65f);
      strike(1,target,7.6f);
    } else if(last && ball.z< -1 && buffer>0 && contact(human))strike(0,aimSide*3.92f,7.3f);
    else if(fabsf(ball.z)>16 || fabsf(ball.x)>8)winPoint(bounces?last:1-last);
  }
  float distCup()const{return len(flat(v.cup[hole]-ball));}
  float towardCup()const{vec3 d=v.cup[hole]-ball;return atan2f(d.z,d.x);}
  void chooseClub(){float d=distCup();club=d>42?0:d>11?1:2;}
  void newHole(){
    ball=v.tee[hole];ball.y=floorAt(ball)+.08f;lie=ball;vel={};flight=rolling=charging=holeOver=false;charge=0;
    yaw=towardCup();chooseClub();notice="At the tee";
  }
  int total()const{return card[0]+card[1]+card[2];}
  void endHole(bool capped){
    holeOver=true;flight=rolling=charging=false;vel={};if(capped)picked++;
    notice=capped?"Stroke limit: pick up":"In the cup!";
    if(hole==2){
      stage=FINAL;if(!picked && (!record[1]||total()<record[1]))record[1]=total();
    }
  }
  void settle(){
    flight=rolling=false;vel={};lie=ball;
    if(card[hole]>=9)endHole(true);else {yaw=towardCup();chooseClub();notice="Ball at rest";}
  }
  void golfStroke(float p){
    lie=ball;card[hole]++;charging=false;flight=true;rolling=club==2;charge=0;power=p;
    float u=.055f+.945f*clampf(p,0.f,1.f);
    const float horizontal[3]={31,18,9.3f},vertical[3]={15,8.5f,0};
    vel=yawDir(yaw)*(horizontal[club]*u);vel.y=vertical[club]*u;swingN=1;notice=rolling?"On the green":"Ball in play";
  }
  void golfTick(const Input &k,float dt){
    if(holeOver){if(k.hit[K_OK]){hole++;newHole();}return;}
    if(!flight){
      yaw=wrapPi(yaw+((int)k.down[K_RIGHT]-(int)k.down[K_LEFT])*dt*(club==2?.43f:.63f));
      if(!charging){
        if(k.hit[K_UP])club=(club+2)%3;if(k.hit[K_DOWN])club=(club+1)%3;
        if(k.hit[K_T])yaw=towardCup();
        if(k.hit[K_OLLIE]||k.hit[K_FIRE]){charging=true;charge=0;}
      }
      if(charging){
        charge+=dt;power=1-fabsf(fmodf(charge/.96f,2.f)-1.f);
        if(!k.down[K_OLLIE]&&!k.down[K_FIRE])golfStroke(power);
      }
      return;
    }
    prevBall=ball;
    if(!rolling){vel.y-=9.81f*dt;ball+=vel*dt;
      const float y=floorAt(ball)+.08f;
      if(ball.y<=y && vel.y<0){ball.y=y;vel.y=-vel.y*.24f;vel.x*=.77f;vel.z*=.77f;if(vel.y<1.6f){rolling=true;vel.y=0;}}
    }else{
      const float h=.26f,dx=floorAt(ball+vec3{h,0,0})-floorAt(ball-vec3{h,0,0}),dz=floorAt(ball+vec3{0,0,h})-floorAt(ball-vec3{0,0,h});
      vel.x-=clampf(dx/(2*h),-.45f,.45f)*4.3f*dt;vel.z-=clampf(dz/(2*h),-.45f,.45f)*4.3f*dt;
      float sp=len(flat(vel));vel*=sp>0?std::max(0.f,1-4.f*dt/sp):0;ball+=vel*dt;ball.y=floorAt(ball)+.08f;
      vec3 seg=flat(ball-prevBall),cup=flat(v.cup[hole]-prevBall);
      float t=clampf(dot(cup,seg)/std::max(1e-8f,dot(seg,seg)),0,1);
      if(len(cup-seg*t)<.36f && sp<5.7f){ball=v.cup[hole]+vec3{0,.04f,0};endHole(false);return;}
      if(sp<.10f){settle();return;}
    }
    vec3 line=flat(v.cup[hole]-v.tee[hole]),d=flat(ball-v.tee[hole]);
    float s=clampf(dot(d,line)/std::max(1.f,dot(line,line)),0,1);
    if(len(d-line*s)>29.f){ball=lie;card[hole]=std::min(9,card[hole]+1);settle();notice="Out of bounds: one penalty stroke";return;}
  }
  static constexpr float displayTime=1.65f;
  static int plateSlot(int n){static const int order[]={2,4,0,3,1,3,0,2,1,4,1,2,0,4,3};return order[n%15];}
  vec3 plate(int i)const{return world({(i-2)*3.f,1.5f,20});}
  vec3 lookDir()const{return yawDir(yaw)*cosf(pitch)+vec3{0,sinf(pitch),0};}
  void nextPlate(){slot=plateSlot(++wave);exposure=0;}
  void rangeTick(const Input &k,float dt){
    clock=std::max(0.f,clock-dt);if(!clock){stage=FINAL;record[2]=std::max(record[2],score);return;}
    exposure+=dt;cool=std::max(0.f,cool-dt);paintT=std::max(0.f,paintT-dt);
    yaw=wrapPi(v.yaw+clampf(wrapPi(yaw-v.yaw)+((int)k.down[K_RIGHT]-(int)k.down[K_LEFT])*dt*.54f,-.46f,.46f));
    pitch=clampf(pitch+((int)k.down[K_UP]-(int)k.down[K_DOWN])*dt*.42f,-.24f,.24f);
    if(exposure>=displayTime){streak=0;nextPlate();}
    if(!(k.hit[K_FIRE]||k.hit[K_OLLIE]) || cool>0)return;
    ++shots;cool=.21f;paintT=.15f;paintFrom=world({.0f,1.5f,0});vec3 d=lookDir();
    paintTo=paintFrom+d*(20/std::max(.1f,dot(d,fwd())));
    if(len(paintTo-plate(slot))<=.76f){
      hits++;streak++;score+=100+std::min(streak-1,5)*20;notice="POP!";nextPlate();
    }else{streak=0;notice="Paint splash / no plate";}
  }
  void look(float mx,float my){
    if(stage!=PLAY)return;
    if(v.kind==WV_RANGE || v.kind==WV_SCOPE){
      const float k=v.kind==WV_SCOPE?.0028f*fov/.45f:.0018f;
      float limit=v.kind==WV_SCOPE?1.12f:.46f;
      yaw=wrapPi(v.yaw+clampf(wrapPi(yaw-v.yaw)+mx*k,-limit,limit));
      pitch=clampf(pitch-my*k,v.kind==WV_SCOPE?-.29f:-.24f,v.kind==WV_SCOPE?.54f:.24f);
    }
  }
  void tick(const Input &k,float dt,long &wallet){
    closed=charged=false;if(stage==OFF)return;
    if(k.hit[K_X]||k.hit[K_PAUSE]){close();return;}
    if(stage==OFFER){
      if(!k.hit[K_OK])return;
      if(v.kind==WV_SCOPE && wallet<1){notice="You need $1. No charge.";return;}
      stage=PLAY;age=0;
      if(v.kind==WV_SCOPE){--wallet;charged=true;}
      if(v.kind==WV_TENNIS)resetPoint();
      if(v.kind==WV_GOLF)newHole();
      if(v.kind==WV_RANGE){slot=plateSlot(0);exposure=0;}
      return;
    }
    if(stage==FINAL){if(k.hit[K_OK])close();return;}
    age+=dt;swingN=std::max(0.f,swingN-dt/.35f);swingF=std::max(0.f,swingF-dt/.35f);
    if(v.kind==WV_TENNIS)tennisTick(k,dt);
    else if(v.kind==WV_GOLF)golfTick(k,dt);
    else if(v.kind==WV_RANGE)rangeTick(k,dt);
    else{
      float zoom=((int)k.down[K_V]-(int)k.down[K_Q])*dt*.32f;fov=clampf(fov+zoom,.095f,.58f);
      look(((int)k.down[K_RIGHT]-(int)k.down[K_LEFT])*dt*245.f,((int)k.down[K_DOWN]-(int)k.down[K_UP])*dt*160.f);
    }
  }
  WestActivityVisual visual()const{
    WestActivityVisual o;if(stage!=PLAY && stage!=FINAL)return o;
    o.active=true;o.kind=v.kind;o.venue=v;o.hole=hole;o.swingNear=swingN;o.swingFar=swingF;o.aimYaw=yaw;o.aimPitch=pitch;
    if(v.kind==WV_TENNIS){o.nearActor=world(human);o.farActor=world(cpu);o.ball=world(ball);o.ballVisible=true;}
    if(v.kind==WV_GOLF){o.nearActor=lie-yawDir(yaw)*.55f+vec3{sinf(yaw)*.55f,-.08f,-cosf(yaw)*.55f};o.ball=ball;o.ballVisible=true;o.marker=v.cup[hole];}
    if(v.kind==WV_RANGE){o.nearActor=v.origin;
      for(int i=0;i<5;i++){o.targets[i]=plate(i);o.targetVisible[i]=i==slot && stage==PLAY;}
      o.ballVisible=paintT>0;o.ball=lerp(paintFrom,paintTo,1-paintT/.15f);}
    return o;
  }
};
static WestActivity westAct;
static WestActivityVisual westActivityVisuals(){return westAct.visual();}

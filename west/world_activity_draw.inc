// Included by activities_game.inc. Use the same joint solver and character renderer as the street.
static void westActivityArtistDraw(MB &m,const WestActivityVisual &v) {
  const mat4 prior=m.X;
  const Finish material=m.st;
  m.X=mat4();
  const vec3 up{0,1,0};
  auto athlete=[&](vec3 feet,vec3 f,float swing,bool opponent,bool golf) {
    vec3 r=cross(f,up);
    BodyIn b;
    b.pelvis=feet+up*(.86f-.06f*swing);
    b.up=up;b.spine=norm(up+f*(golf?.34f:.17f));b.look=norm(f-up*(golf?.67f:.1f));
    b.shR=b.hipR=r;
    b.anL=feet+up*ANKLE-r*.24f+f*.08f;
    b.anR=feet+up*ANKLE+r*.24f-f*.08f;
    b.toeL=b.anL+f*.175f-r*.03f;b.toeR=b.anR+f*.175f+r*.03f;
    b.kneeL=b.kneeR=f;b.elbL=-r;b.elbR=r;
    b.haR=b.pelvis+f*(.34f+.21f*swing)+r*(golf?.17f:.42f-.38f*swing)+up*(golf?.023f:.22f+.22f*swing);
    b.haL=golf?b.haR-r*.083f:b.pelvis+f*.38f-r*.26f+up*.28f;
    b.pmR=f*.08f;b.pmL=f*.08f;
    auto pose=solveBody(b);
    Look kit{};
    kit.skin=rgb(opponent?0x935232:0xdfa678);kit.hair=rgb(0x392925);
    kit.hatT=2;kit.hat=kit.shoe=rgb(0xfff6df);kit.wear=golf?0:WR_SHORTS;
    kit.top=rgb(opponent?0xb73725:golf?0x278257:0x264584);kit.top2=rgb(0xffe6bc);
    kit.pants=rgb(golf?0xc99c62:0xe9e5d7);
    drawPerson(m,pose,kit,1);
    m.X=mat4();
    vec3 h=pose.j[J_HAR];
    if(golf) {
      vec3 end=lerp(feet+(f+r)*.55f+up*.09f,h+f*.85f+up*.54f,swing);
      m.st=S(0xbab9bb,M_METAL,.23f);
      m.cyl(h,end,.019f,.012f,8);
      m.st=S(0x303536,M_METAL,.3f); m.cyl(end-r*.048f,end+r*.1f,.046f,.059f,8);
    } else {
      vec3 d=norm(r*(1.f-swing)+f*(.2f+.8f*swing)+up*(.37f+swing));
      vec3 side=norm(cross(d,f));
      vec3 p=h+d*.54f;
      m.st=S(0x252731,M_RUBBER);m.cyl(h-d*.08f,h+d*.20f,.026f,.02f,7);
      m.st=S(0xff9928,M_PAINT);
      for(float s:{-1.f,1.f}) m.cyl(h+d*.19f,p-d*.174f+side*(s*.105f),.016f,.014f,6);
      auto oval=[&](float a){return p+d*(.228f*cosf(a))+side*(.158f*sinf(a));};
      for(int i=0;i<20;i++) m.cyl(oval(i*TAU/20),oval((i+1)*TAU/20),.015f,.015f,5,false);
      m.st=S(0xeae3d7,M_PLAIN);
      for(int j=-4;j<=4;j++) {
        float a=j*.20f,w=sqrtf(1-a*a);
        for(float c:{0.f,1.f}){
          vec3 u=(c?side*.158f:d*.228f),z=(c?d*.228f:side*.158f);
          m.cyl(p+u*a-z*w,p+u*a+z*w,.003f,.003f,3,false);
        }
      }
    }
  };
  if(v.kind==0) {
    athlete(v.nearActor,yawDir(v.venue.yaw),v.swingNear,false,false);
    athlete(v.farActor,-yawDir(v.venue.yaw),v.swingFar,true,false);
  }
  if(v.kind==1) athlete(v.nearActor,yawDir(v.aimYaw),v.swingNear,false,true);
  if(v.ballVisible && v.kind<=1) {
    float size=v.kind?.085f:.146f;
    m.st=S(v.kind?0xfffcea:0xe7ff35,M_GLOW,.62f,.34f);
    m.ball(v.ball,{size,size,size},12,8);
    vec3 p=v.ball; p.y=terrainY(p.x,p.z)+.074f;
    m.st=S(0x31372a,M_PLAIN);m.ball(p,{size,.006f,size},8,4);
  }
  if(v.kind==2) for(int i=0;i<5;i++) {
    vec3 p=v.targets[i];
    bool live=v.targetVisible[i];
    if(!live) p.y-=.78f;
    m.st=S(0x303744,M_METAL);
    m.cyl(p-up*(live?1.26f:.45f)-vec3{0,0,.115f},p-vec3{0,0,.115f},.075f,.075f,6);
    auto disc=[&](float r,unsigned color,float lift,float glow) {
      m.st=S(color,glow?M_GLOW:M_PAINT,.6f,glow);
      m.cyl(p+vec3{0,0,lift-.062f},p+vec3{0,0,lift},r,r,22);
    };
    float scale=live?1.f:.55f;
    disc(.76f*scale,live?0xffe99b:0x647787,0,live?.56f:0);
    disc(.61f*scale,live?0xf35235:0x203d54,.02f,0);
    disc(.40f*scale,live?0xffefcc:0x476172,.04f,0);
    disc(.25f*scale,live?0xfc5138:0x263e50,.065f,live?.46f:0);
    // Tin-cat ears, with alternate round bear silhouettes.
    for(float side:{-1.f,1.f}){
      vec3 q=p+vec3{side*.49f*scale,.52f*scale,0};
      m.st=S(live?0xf3b933:0x536879,M_PAINT);
      if(i%2) m.cyl(q,q+up*(.4f*scale),.22f*scale,.02f,5);
      else m.ball(q,{.23f*scale,.24f*scale,.075f},9,6);
    }
  }
  m.X=prior;
  m.st=material;
}

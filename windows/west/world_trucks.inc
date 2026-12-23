// A regular-cab stepside and the fairground's lifted exhibition truck.
// All hinges, lamps, glazing, hubs and occupant anchors stay in Garage body axes.
static void westTruck(int k,int lod,CarModel &o) {
  const auto &s=VEH[k];
  bool big=k==VK_MONSTER, fine=lod==0;
  float y=big?1.09f:0, w=big?1.12f:1, L=s.half.x;
  Finish paint=S(0xffffff,M_CARPAINT,.26f), trim=S(0x171b1e,M_PLAIN,.74f), steel=S(0xbcc4c5,M_METAL,.24f,0,.92f),
         decal=S(big?0xffbe24:0xe8dec2,M_PAINT,.45f), glass=fine?S(0x3e555a,M_PANE,.09f,0,.16f):S(0x233440,M_METAL,.16f);
  MB m(&o.body);
  auto box=[&](Mesh& d,vec3 p,vec3 h,Finish f,float radius=0.f){
    MB b(&d); b.st=f;
    if(fine && radius>0) b.roundBox(p,h,radius); else b.box(p,h);
  };
  auto rod=[&](Mesh& d,vec3 a,vec3 b,float r,Finish f){
    MB t(&d); t.st=f;t.cyl(a,b,r,r,fine?9:5);
  };
  auto body=[&](vec3 p,vec3 h,Finish f,float r=0.f){box(o.body,p,h,f,r);};
  body({0,y+.49f,0},{L-.16f,.14f,.67f},trim);
  body({-.02f,y+.59f,0},{1.04f,.16f,w-.06f},paint,.05f);
  body({1.73f,y+.91f,0},{L-1.82f,.24f,w},paint,.095f);
  box(o.part[VP_HOOD],{1.76f,y+1.195f,0},{L-1.88f,.075f,w-.08f},paint,.05f);
  o.pivot[VP_HOOD]={.99f,y+1.18f,0};
  body({L-.08f,y+.89f,0},{.06f,.265f,w-.045f},trim,.045f);
  for(int j=0;j<5;++j) body({L-.008f,y+.73f+j*.085f,0},{.018f,.012f,.51f},steel);
  body({L+.015f,y+.9f,0},{.017f,.071f,.12f},decal);
  // Open bed with ribbed liner, raised wheel tubs and articulated tailgate.
  body({-1.6f,y+.72f,0},{L-1.71f,.055f,w},trim);
  for(int j=-6;j<=6;++j) body({-1.64f,y+.781f,j*.13f},{L-1.78f,.012f,.026f},S(0x383b3c,M_METAL));
  box(o.part[VP_TRUNK],{-L+.1f,y+.93f,0},{.067f,.29f,w-.16f},paint,.03f);
  box(o.part[VP_TRUNK],{-L+.028f,y+1.10f,0},{.017f,.039f,.18f},steel);
  o.pivot[VP_TRUNK]={-L+.1f,y+.64f,0};
  for(int i=0;i<2;++i){
    float dir=i?-1:1;
    int bit=VP_BUMP_F+i;
    box(o.part[bit],{dir*(L-.06f),y+.547f,0},{.14f,.115f,w+.018f},big?trim:steel,.05f);
    o.plateOn[i]=bit;
    o.plate[i]=mTrans({dir*(L+.087f),y+.555f,0})*mQuat(qbasis({0,0,-dir},{0,1,0}));
  }
  body({-.565f,y+1.00f,0},{.067f,.34f,w},paint);
  body({.105f,y+1.896f,0},{.734f,.072f,w-.084f},paint,.055f);
  body({.9f,y+.98f,0},{.185f,.255f,w-.06f},trim);
  body({.02f,y+.678f,0},{.71f,.058f,w-.077f},trim);
  MB front(&o.pane[VP_GLASS_F]);front.st=glass;
  front.quad({1.116f,y+1.21f,w-.055f},{1.116f,y+1.21f,-w+.055f},{.78f,y+1.855f,-w+.13f},{.78f,y+1.855f,w-.13f});
  box(o.pane[VP_GLASS_R],{-.565f,y+1.56f,0},{.019f,.288f,w-.1f},glass);
  o.helm={.725f,y+1.157f,-.43f};o.floorY=y+.65f;o.roofY=y+1.808f;
  o.head={L,y+.96f,w-.24f};o.tail={-L,y+.91f,w-.08f};
  for(int i=0;i<2;++i) {
    float a=i?1:-1,z=a*w;
    auto &door=o.part[VP_DOOR_FL+i];
    o.pivot[VP_DOOR_FL+i]={1.02f,y+1,z};
    box(door,{.286f,y+.865f,z},{.742f,.35f,.047f},paint,.03f);
    box(door,{-.267f,y+1.106f,z+.057f*a},{.12f,.023f,.019f},steel);
    box(door,{.29f,y+.96f,z+.065f*a},{.738f,.049f,.009f},decal);
    box(door,{.97f,y+1.296f,z+.105f*a},{.10f,.078f,.135f},trim,.04f);
    body({-.49f,y+1.52f,z*.93f},{.118f,.39f,.075f},paint);
    rod(o.body,{1.09f,y+1.16f,z*.98f},{.737f,y+1.88f,z*.878f},.069f,paint);
    MB side(&o.dpane[i]);side.st=glass;
    vec3 bl{-.43f,y+1.20f,z*.978f},br{1.055f,y+1.20f,z*.978f},tr{.739f,y+1.85f,z*.878f},tl{-.47f,y+1.85f,z*.878f};
    if(i) side.quad(bl,br,tr,tl);else side.quad(br,bl,tl,tr);
    body({.20f,y+.767f,a*.43f},{.29f,.08f,.30f},trim,.055f);
    body({-.096f,y+1.068f,a*.43f},{.075f,.33f,.278f},trim,.07f);
    body({-1.62f,y+.97f,z*.938f},{L-1.68f,.273f,.095f},paint,.045f);
    body({-1.62f,y+.96f,z+.057f*a},{L-1.7f,.049f,.009f},decal);
    body({-1.64f,y+1.244f,z*.925f},{L-1.73f,.025f,.096f},steel);
    body({s.axR,y+.8f,z*.71f},{.51f,.12f,.18f},trim,.065f);
    rod(o.body,{-.7f,y+.406f,z*1.04f},{.98f,y+.406f,z*1.04f},.055f,steel);
    auto lamp=[&](vec3 p,vec3 h,int slot,unsigned col,Mesh& d) {
      box(d,p,h,S(col,M_METAL,.18f));
      box(o.lit[slot],p,h+vec3{.005f,.005f,.005f},S(col,M_GLOW,.38f,1));
    };
    lamp({L,y+.956f,z*.75f},{.026f,.104f,.176f},LT_HEAD_L+i,0xffefd0,o.part[VP_LAMP_L+i]);
    lamp({L,y+.786f,z*.75f},{.027f,.045f,.176f},LT_IND_L+i,0xff9320,o.part[VP_LAMP_L+i]);
    lamp({-L,y+1.037f,z*.927f},{.025f,.12f,.098f},LT_BRAKE,0xff1a13,o.body);
    lamp({-L,y+.825f,z*.927f},{.026f,.08f,.098f},LT_TAIL,0xbe1318,o.body);
    lamp({-L,y+.70f,z*.927f},{.026f,.04f,.098f},LT_REV,0xfff1d0,o.body);
    for(float x:{s.axF,s.axR}) {
      float r=s.wheelR;
      rod(o.body,{x,r,0},{x,r,a*s.track},.115f,trim);
      for(float u:{-1.f,1.f}) rod(o.body,{x,r,z*.68f},{x+u*.55f,y+.545f,z*.56f},.066f,big?decal:steel);
      if(big){
        rod(o.body,{x,r,z*.84f},{x,y+.84f,z*.82f},.084f,steel);
        for(int j=0;j<6;++j) rod(o.body,{x,r+.13f*j,z*.83f},{x,r+.13f*j+.046f,z*.83f},.125f,decal);
      }else{
        m.st=trim;
        for(int j=0;j<12;++j){
          auto edge=[&](int n){float b=PI*n/12;return vec3{x+.48f*cosf(b),r+.48f*sinf(b),z*1.028f};};
          rod(o.body,edge(j),edge(j+1),.064f,trim);
        }
      }
    }
    if(big) {
      rod(o.body,{-.86f,y+1.19f,a*.8f},{-.86f,y+2.12f,a*.8f},.073f,steel);
      rod(o.body,{-2.15f,y+1.18f,a*.8f},{-.86f,y+2.12f,a*.8f},.065f,steel);
      for(int j=0;j<3;++j) body({.29f,y+.89f-j*.12f,z+.076f*a},{.40f-j*.095f,.028f,.01f},decal);
    }
  }
  if(big){
    rod(o.body,{-.86f,y+2.12f,-.8f},{-.86f,y+2.12f,.8f},.073f,steel);
    for(int i=-2;i<=2;++i) {
      rod(o.body,{-.94f,y+2.22f,i*.3f},{-.75f,y+2.22f,i*.3f},.124f,trim);
      rod(o.lit[LT_HEAD_L],{-.748f,y+2.22f,i*.3f},{-.73f,y+2.22f,i*.3f},.105f,S(0xffedb5,M_GLOW,.4f,1));
    }
  }
}

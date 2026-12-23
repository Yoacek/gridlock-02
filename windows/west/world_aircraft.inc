// Contact frame shared by the flight replay and the police simulation.
// The high-wing Pip, bubble-canopy Glasswing and twin-turbine Air Four all face local +X.
static void westPip(Mesh &body,Mesh &prop) {
  MB m(&body);
  const unsigned cream=0xf5ebcc, wine=0x932a35;
  auto ring=[](float x,float y,float a,float b,unsigned c){
    return Ring{{x,y,0},{0,a,0},{0,0,b},rgb(c),M_CARPAINT,.32f};
  };
  Ring hull[]={ring(2.5f,1.31f,.40f,.48f,wine),ring(2.25f,1.31f,.49f,.55f,wine),
    ring(1.95f,1.31f,.51f,.57f,cream),ring(1.05f,1.32f,.52f,.61f,cream),
    ring(.08f,1.32f,.59f,.69f,cream),ring(-1,1.39f,.53f,.62f,cream),
    ring(-2,1.54f,.34f,.45f,cream),ring(-4.65f,1.76f,.145f,.14f,cream),ring(-5,1.78f,.11f,.09f,wine)};
  m.loft(hull,9,16,true,.80f);
  m.st=S(0x263e47,M_CARPAINT,.09f);
  m.ball({.01f,1.76f,0},{1.36f,.81f,.66f},22,14);
  m.st=S(cream,M_PAINT);
  m.cyl({1.34f,1.63f,0},{.80f,2.38f,0},.038f,.04f,7);
  for(float s:{-1.f,1.f}){
    m.st=S(cream,M_PAINT);
    m.cyl({.22f,1.7f,.65f*s},{.25f,2.43f,.53f*s},.045f,.055f,8);
    m.cyl({-.9f,1.61f,.52f*s},{-.68f,2.42f,.47f*s},.04f,.05f,8);
    m.cyl({.68f,.98f,.39f*s},{.37f,2.44f,3.8f*s},.053f,.052f,7);
    m.cyl({-.75f,.99f,.4f*s},{-.36f,2.42f,3.76f*s},.04f,.04f,7);
    m.st=S(wine,M_PAINT);
    m.cyl({1.98f,1.31f,.56f*s},{0,1.31f,.69f*s},.069f,.075f,6);
    m.cyl({0,1.31f,.69f*s},{-4.77f,1.77f,.12f*s},.078f,.033f,6);
    for(int i=0;i<5;++i) m.box({2.07f+i*.064f,1.49f,s*.538f},{.018f,.086f,.021f});
    // Airfoil with gently rising outer panels, painted tips and aileron seams.
    for(int i=0;i<4;i++){
      float span[]={0,3.95f,4.27f,5.28f,5.84f};
      float a=span[i],b=span[i+1];
      m.st=S(i%2?wine:cream,M_CARPAINT,.35f);
      m.X=mTrans({0,2.45f,0})*mQuat(qaxis({1,0,0},-s*.032f));
      m.roundBox({.12f,0,s*(a+b)*.5f},{.88f,.107f,(b-a)*.5f+.01f},.062f);
      m.X=mat4();
    }
    m.st=S(0x343b3c,M_METAL);
    m.cyl({-.27f,1,.43f*s},{-.55f,.29f,1.18f*s},.087f,.054f,8);
    m.st=S(s<0?0xff3f29:0x47efac,M_GLOW,.5f,1);
    m.ball({.41f,2.65f,5.85f*s},{.095f,.061f,.06f},8,5);
    m.st=S(cream,M_PAINT);
    m.roundBox({-4.36f,1.77f,s*.91f},{.52f,.056f,.92f},.044f);
    m.st=S(wine,M_PAINT);m.box({-4.36f,1.77f,1.72f*s},{.52f,.06f,.115f});
  }
  m.st=S(wine,M_PAINT);
  m.X=mTrans({-4.58f,2.35f,0})*mQuat(qaxis({0,0,1},.35f));
  m.roundBox({},{.42f,.82f,.075f},.065f);
  m.st=S(cream,M_PAINT);m.box({0,.5f,0},{.425f,.08f,.082f});
  m.X=mat4();m.st=S(0x5e6568,M_METAL);
  m.cyl({1.93f,.96f,0},{2.04f,.235f,0},.048f,.041f,9);
  for(float z:{-1.18f,0.f,1.18f}){
    float x=z?-.55f:2.04f,r=z?.287f:.235f;
    m.st=S(0x191b21,M_RUBBER);m.cyl({x,r,z-.108f},{x,r,z+.108f},r,r,16);
    m.st=S(0xbbbdbb,M_METAL);m.cyl({x,r,z-.115f},{x,r,z+.115f},r*.54f,r*.54f,14);
  }
  MB b(&prop);
  b.st=S(0xc9cbc5,M_METAL,.24f); b.cyl({-.13f,0,0},{.29f,0,0},.21f,.036f,14);
  for(float s:{-1.f,1.f}){
    b.st=S(0x20242a,M_METAL);b.roundBox({0,s*.60f,0},{.035f,.54f,.086f},.029f);
    b.st=S(0xffc42b,M_PAINT);b.box({0,s*1.076f,0},{.036f,.054f,.087f});
  }
}
static void westRotorcraft(Mesh &o,Mesh &blades,Mesh &tail,bool law) {
  MB m(&o);
  const vec3 navy = rgb(law ? 0x16233f : 0x1675b2), white = rgb(0xdadde2);
  auto ring = [&](float x, float y, float h, float w, vec3 c) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, c, M_CARPAINT, .28f}; };
  const Ring body[] = {ring(2.75f, 1.02f, .10f, .12f, navy), ring(2.5f, 1.06f, .36f, .42f, navy),   ring(1.9f, 1.18f, .62f, .74f, navy),
                       ring(1.0f, 1.32f, .84f, .94f, navy),  ring(.1f, 1.42f, .95f, 1.0f, navy),    ring(-.9f, 1.5f, .90f, .96f, navy),
                       ring(-1.7f, 1.68f, .62f, .66f, navy), ring(-2.4f, 1.92f, .34f, .32f, white), ring(-3.1f, 1.98f, .29f, .27f, white),
                       ring(-3.3f, 2.0f, .28f, .26f, navy),  ring(-4.6f, 2.1f, .22f, .20f, navy),   ring(-6.4f, 2.28f, .15f, .13f, navy)};
  m.loft(body, 12, 18, true, .82f);
  m.st = S(0x0a0f16, M_CARPAINT, .06f);
  m.ball({1.45f, 1.52f, 0}, {law?1.12f:1.26f, law?.66f:.76f, law?.82f:.90f}, 18, 10);
  for (float z : {-1.f, 1.f}) {
    m.quad({.75f, 1.35f, z * 1.057f}, {-.75f, 1.42f, z * 1.058f}, {-.75f, 1.98f, z * .997f}, {.75f, 1.95f, z * .985f});
    m.quad({.75f, 1.95f, z * .985f}, {-.75f, 1.98f, z * .997f}, {-.75f, 1.42f, z * 1.058f}, {.75f, 1.35f, z * 1.057f});
  }
  m.st = S(navy, M_CARPAINT, .3f);
  m.box({-.35f, 2.42f, 0}, {.85f, .24f, .36f});
  m.st = S(0x24272c, M_METAL, .4f, 0, .6f);
  m.cyl({0, 2.5f, 0}, {0, 3.02f, 0}, .10f, .08f, 10);
  m.ball({0, 3.02f, 0}, {.2f, .1f, .2f}, 10, 6);
  m.cyl({-1.0f, 2.45f, .28f}, {-1.6f, 2.5f, .34f}, .12f, .14f, 10);
  m.st = S(0x2a2d33, M_METAL, .45f, 0, .5f);
  for (float z : {-1.08f, 1.08f}) {
    m.tube({{-1.75f, .06f, z}, {1.55f, .06f, z}, {2.0f, .14f, z}, {2.25f, .34f, z}}, .045f, 8);
    for (float x : {-.95f, .85f}) m.cyl({x, .06f, z}, {x, .72f, z * .55f}, .04f, .05f, 8, false);
  }
  m.st = S(navy, M_CARPAINT, .3f);
  m.box({-6.25f, 2.9f, 0}, {.32f, .72f, .035f});
  m.box({-6.05f, 1.86f, 0}, {.22f, .34f, .03f});
  m.box({-5.2f, 2.2f, 0}, {.22f, .025f, 1.05f});
  if(law) {
  m.st = S(0x15171b, M_METAL, .4f, 0, .5f);
  m.cyl({1.9f, .48f, 0}, {2.15f, .36f, 0}, .17f, .2f, 14);
  m.st = S(0xfff4d8, M_GLOW, .5f, 5);
  m.cyl({2.15f, .36f, 0}, {2.16f, .355f, 0}, .17f, .17f, 14);
  for (float z : {-1.f, 1.f}) {
    m.st = S(0xffffff, M_SIGN, .45f);
    vec3 a{-.35f - .8f * z, 1.02f, z * 1.066f}, b{-.35f + .8f * z, 1.02f, z * 1.066f}, up{0, .36f, -z * .012f};
    m.quadUV(a, b, b + up, a + up, LawSigns::side);
    vec3 c{-4.0f - .5f * z, 2.0f, z * .235f}, d{-4.0f + .5f * z, 2.0f, z * .235f};
    m.quadUV(c, d, d + vec3{0, .24f, 0}, c + vec3{0, .24f, 0}, LawSigns::tail);
  }
  }
  MB r(&blades);
  r.st = S(0x17191d, M_METAL, .5f, 0, .4f);
  for (int i = 0; i < (law?4:2); i++) {
    r.X = mQuat(qaxis({0, 1, 0}, i * PI / (law?2:1)));
    r.box({2.55f, 0, 0}, {2.49f, .018f, .13f});
    r.st = S(i & 1 ? 0xd8b020 : 0x17191d, M_METAL, .5f, 0, .4f);
    r.box({4.95f, 0, 0}, {.12f, .019f, .132f});
    r.st = S(0x17191d, M_METAL, .5f, 0, .4f);
  }
  MB t(&tail);
  t.st=S(0x73787b,M_METAL,.34f);
  t.cyl({0,0,-.31f},{0,0,.09f},.076f,.075f,9);
  for(int i=0;i<3;i++){
    t.X=mQuat(qaxis({0,0,1},TAU*i/3));
    t.st=S(0x24262c,M_METAL);t.box({.46f,0,0},{.44f,.059f,.022f});
    t.st=S(0xffb523,M_PAINT);t.box({.86f,0,0},{.05f,.06f,.024f});
  }
  for(float s:{-1.f,1.f}){
    m.st=S(white,M_PAINT);
    m.cyl({-.97f,1.13f,1.061f*s},{-.81f,2,.992f*s},.039f,.046f,7);
    m.cyl({.78f,1.13f,1.061f*s},{.73f,2,.99f*s},.039f,.046f,7);
    m.cyl({.25f,.66f,.843f*s},{-1.73f,1.14f,.593f*s},.075f,.036f,8);
    m.st=S(law?0x17223e:0xf9aa25,M_PAINT);
    m.cyl({-2.36f,1.92f,0},{-3.10f,1.98f,0},.35f,.295f,12);
    m.st=S(s<0?0xff4431:0x43f5af,M_GLOW,.35f,1);
    m.ball({-5.2f,2.20f,s*1.06f},{.065f,.054f,.066f},8,6);
    if(law){
      m.st=S(0x293449,M_METAL,.38f);
      m.cyl({-.92f,2.27f,s*.52f},{.21f,2.32f,s*.49f},.24f,.18f,10);
      m.st=S(s<0?0xff302a:0x387eff,M_GLOW,.3f,1);
      m.box({-.45f,2.51f,.49f*s},{.155f,.049f,.077f});
    }else{
      m.st=S(0xffb429,M_PAINT);
      m.box({-.13f,1.091f,s*1.061f},{.89f,.061f,.019f});
      m.box({-6.25f,3.45f,0},{.33f,.17f,.041f});
      m.st=S(white,M_PAINT);
      m.box({-.13f,.97f,s*1.059f},{.89f,.065f,.019f});
    }
  }
  m.st=S(white,M_PAINT);
  m.cyl({2.59f,1.25f,0},{1.54f,2.22f,0},.035f,.038f,6);
}
static void westAircraft(int kind,vec3 contact,quat worldRotation,float rotorPhase) {
  if(kind<0 || kind>2) return;
  static GpuMesh body[3], blades[3], tail[3];
  if(!body[kind].n) {
    Mesh b,r,t;
    if(!kind) westPip(b,r);
    else westRotorcraft(b,r,t,kind==2);
    body[kind].upload(b); blades[kind].upload(r);
    if(kind) tail[kind].upload(t);
  }
  mat4 X=mTrans(contact)*mQuat(worldRotation);
  R.inst(&body[kind],X);
  vec3 pivot=kind?vec3{0,3.04f,0}:vec3{2.64f,1.31f,0};
  R.inst(&blades[kind],X*mTrans(pivot)*mQuat(qaxis(kind?vec3{0,1,0}:vec3{1,0,0},rotorPhase)));
  if(kind) R.inst(&tail[kind],X*mTrans({-6.25f,2.75f,.34f})*mQuat(qaxis({0,0,1},-4.3f*rotorPhase)));
}

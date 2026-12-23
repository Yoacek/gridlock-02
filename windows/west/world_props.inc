// Fictional boardwalk prize props in grip-local space. The caller supplies the hand transform.
static void westProp(MB &m,int kind) {
  if(kind<0 || kind>=5) return;
  const Finish saved=m.st;
  const unsigned shell[]={0xf28c35,0x4092bd,0x744498,0x198b77,0x344981};
  const unsigned band[]={0x70e2d5,0xf6f2d9,0xfdaebc,0xff6694,0xffce36};
  const float size[]={.17f,.44f,.53f,.24f,.62f};
  float l=size[kind];
  m.st=S(0x24283a,M_RUBBER);m.roundBox({0,-.013f,0},{.042f,.1f,.037f},.018f);
  m.st=S(shell[kind],M_PAINT,.35f);
  m.roundBox({l*.39f,.075f,0},{l*.62f,.067f,.058f},.038f);
  for(float z:{-.062f,.062f}){
    m.st=S(band[kind],M_PAINT);
    m.box({l*.38f,.072f,z},{l*.43f,.014f,.004f});
    m.st=S(0xfff0cc,M_GLOW,.5f,.39f);
    m.ball({.035f,.09f,z},{.031f,.031f,.01f},8,5);
  }
  if(kind==0) {
    m.st=S(0x8fead9,M_PAINT);m.ball({.145f,.08f,0},{.082f,.08f,.081f},10,8);
  } else if(kind==1) {
    m.st=S(band[kind],M_PAINT);m.cyl({.26f,.086f,0},{.49f,.086f,0},.081f,.135f,10);
    for(int i=0;i<5;i++) m.ball({.23f+.04f*i,.177f,0},{.035f,.038f,.04f},7,5);
  } else if(kind==2) {
    m.st=S(band[kind],M_PAINT);m.roundBox({-.137f,.075f,0},{.12f,.086f,.056f},.042f);
    for(int j=0;j<4;j++) m.box({.26f+j*.059f,.082f,0},{.015f,.08f,.067f});
  } else if(kind==3) {
    m.st=S(0xff5b9b,M_PAINT);m.ball({.098f,.198f,0},{.098f,.101f,.096f},10,8);
    m.st=S(0xffdc54,M_PAINT);m.cyl({.098f,.28f,0},{.098f,.309f,0},.05f,.046f,10);
  } else {
    m.st=S(0x75eecc,M_GLOW,.35f,.48f);m.ball({.57f,.085f,0},{.19f,.048f,.048f},10,7);
    m.st=S(band[kind],M_PAINT);
    for(float z:{-1.f,1.f}) m.cyl({.38f,.09f,z*.05f},{.71f,.15f,z*.14f},.043f,.018f,8);
  }
  m.st=saved;
}

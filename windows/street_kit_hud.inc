  static void kitGlyph(int slot, float x, float y, float z, vec4 color) {
    static constexpr int old[WP_QUICK_N] = {IC_FIST, IC_BAT, IC_PISTOL, IC_SMG, IC_RIFLE, IC_RPG};
    if (slot < 0 || slot >= WP_N) return;
    if (slot < WP_QUICK_N) { ink.icon(old[slot],x,y,z,color); return; }
    const float r = z / 2;
    auto line = [&](float ax,float ay,float bx,float by,float w=1.8f) {
      ink.line({x+r*ax,y+r*ay},{x+r*bx,y+r*by},w*r/14.f,color);
    };
    auto dot = [&](float ax,float ay,float s) { ink.disc(x+r*ax,y+r*ay,r*s,color); };
    if (slot == WP_GLIMMER) {
      line(-.7f,.7f,-.2f,-.45f); line(-.2f,-.45f,.45f,.15f); line(.45f,.15f,-.7f,.7f);
      line(-.15f,-.6f,.0f,-.86f); line(.30f,-.28f,.61f,-.59f); line(.57f,.0f,.84f,-.15f);
      dot(.10f,-.88f,.09f); dot(.79f,-.50f,.085f); dot(.81f,.25f,.10f);
    } else if (slot == WP_SNOWDAY) {
      for (int n=0;n<6;n++) {
        const float a=PI*n/3.f, c=cosf(a), s=sinf(a);
        line(0,0,c*.83f,s*.83f);
        line(c*.59f,s*.59f,c*.41f-s*.24f,s*.41f+c*.24f);
        line(c*.59f,s*.59f,c*.41f+s*.24f,s*.41f-c*.24f);
      }
    } else if (slot == WP_TAFFY) {
      line(-.85f,.12f,-.57f,.49f); line(-.57f,.49f,-.38f,.06f); line(-.38f,.06f,-.85f,.12f);
      line(.85f,-.12f,.57f,-.49f); line(.57f,-.49f,.38f,-.06f); line(.38f,-.06f,.85f,-.12f);
      ink.ring(x,y,r*.40f,r*.13f,color);
      line(-.24f,.27f,.27f,-.23f);
    } else if (slot == WP_NEON) {
      line(-.70f,.57f,-.49f,-.27f); line(-.49f,-.27f,-.36f,.25f); line(-.36f,.25f,-.08f,-.67f);
      line(-.08f,-.67f,.10f,.10f); line(.10f,.10f,.33f,-.43f); line(.33f,-.43f,.57f,.04f);
      dot(.73f,-.50f,.11f); dot(.84f,.22f,.13f);
    } else {
      line(0,-.8f,.59f,-.25f); line(.59f,-.25f,0,.32f); line(0,.32f,-.59f,-.25f); line(-.59f,-.25f,0,-.8f);
      line(-.27f,-.25f,.27f,-.25f); line(0,-.52f,0,.04f);
      line(0,.32f,.11f,.56f); line(.11f,.56f,-.17f,.83f);
    }
  }

  static void streetKitWheel(float dt, bool active) {
    static float ease = 0;
    ease = active ? std::min(ease + dt * 13, 1.f) : 0.f;
    if (!active) return;
    const auto &w = streetKitWheelState;
    const int sel = w.hovered;
    const auto &item = StreetKit::catalog[sel];
    const bool owned = hero.has[sel];
    const float x = ink.W*.5f, y = ink.H*.50f;
    const float scale = std::clamp(std::min(ink.W / 744.f, ink.H / 640.f),.60f,1.15f);
    const float s = scale * lerp(.95f,1.f,ease);
    ink.box(0,0,ink.W,ink.H,0,C(0x080c14,.55f*ease));
    Ink::Turn expand(ink,x,y,0,s);
    ink.shade(x-217,y-217,434,434,217,23,C(0x000514,.80f*ease));
    ink.disc(x,y,205,C(0x121c27,.95f),1.2f,C(0x88765e,.60f));
    ink.ring(x,y,197,1.f,C(0xe5a951,.42f));
    for (int i=0;i<WP_N*5;i++) {
      const float a = StreetKit::angle(0) + TAU*i/(WP_N*5);
      const bool major = i%5==0;
      ink.arc(x,y,204,major?7:2.5f,a-.005f,a+.005f,C(major?0xffbe56:0xb1a389,major?.88f:.45f));
    }
    for (int i=0;i<WP_N;i++) {
      const auto &q = StreetKit::catalog[i];
      const float a = StreetKit::angle(i), left = a-StreetKit::SLICE*.5f+.014f, right = a+StreetKit::SLICE*.5f-.014f;
      const bool hot = i == sel, have = hero.has[i];
      ink.arc(x,y,149,86,left,right,C(hot ? (have ? 0x433822 : 0x354352) : (have ? 0x273342 : 0x1c2531),.98f));
      ink.arc(x,y,189,hot?3.5f:1.2f,left,right,C(hot?(have?q.color:0x9ca8b9):q.color,hot?1.f:have?.61f:.28f));
      ink.arc(x,y,108,hot?2.3f:1.f,left,right,C(hot?q.color:0x8c939a,hot?.83f:.31f));
      const float ix=x+144*cosf(a), iy=y+144*sinf(a);
      const auto col = C(hot ? q.color : Ink::PAPER, have ? 1.f : .53f);
      kitGlyph(i,ix,iy-6,32,col);
      if (i < WP_QUICK_N) {
        char n[] = {char('1'+i),0};
        ink.text(FN_CAPS,12,ix,iy+20,C(Ink::PAPER,have?.88f:.45f),n,0);
      } else if (have) {
        ink.text(FN_DIN,12,ix,iy+20,col,sandbox.unlimitedAmmo?"INF":fmt("%02d",hero.ammo[i]),0);
      } else {
        ink.box(ix-4,iy+17,8,6,2,C(0x9ba8b5,.64f));
        ink.arc(ix,iy+17,2.4f,1.2f,PI,TAU,C(0x9ba8b5,.68f));
      }
      if (i == hero.weapon) ink.disc(x+178*cosf(a), y+178*sinf(a),3.7f,C(Ink::CAB),1.1f,C(0x172433));
    }
    if (w.x*w.x+w.y*w.y>16.f*16.f) {
      const float a=atan2f(w.y,w.x);
      const vec2 p{x+216*cosf(a),y+216*sinf(a)}, side{-sinf(a),cosf(a)}, rad{cosf(a),sinf(a)};
      ink.line(p+side*4+rad*4,p,1.9f,C(item.color));
      ink.line(p-side*4+rad*4,p,1.9f,C(item.color));
    }
    ink.disc(x,y,101,C(0x101a24),1.2f,C(0x566270));
    kitGlyph(sel,x,y-51,42,C(item.color,owned?1.f:.64f));
    Ink::Fx track; track.track = .08f;
    ink.text(FN_CAPS,11,x,y-21,C(item.color),item.category,0,track);
    ink.fit(FN_STEN,26,x,y,C(Ink::PAPER),item.name,167,0);
    ink.fit(FN_BODY,13,x,y+21,C(0xc0cddb),item.description,170,0);
    if (owned && StreetKit::charges(sel)) {
      const int n = hero.ammo[sel];
      ink.text(FN_CAPS,12,x,y+47,C(sandbox.unlimitedAmmo||n>0?item.color:0xff9080),
               sandbox.unlimitedAmmo?"INFINITE":fmt("%d %s",n,StreetKit::gadget(sel)?"CHARGES":"IN RESERVE"),0);
    } else {
      ink.text(FN_CAPS,11,x,y+47,C(owned?item.color:0x9bb0c6),
               owned?"READY":StreetKit::gadget(sel)?"SAL'S SURPLUS":"NOT OWNED",0);
    }
    const float heading = y-232;
    ink.box(x-119,heading-16,238,32,5,C(0x141d2a,.98f),{0,0,0,-1},1.f,C(0xffc64a,.78f));
    ink.text(FN_STEN,23,x,heading,C(Ink::CAB),"STREET KIT",0,track);
    const float hint = y+237;
    ink.box(x-244,hint-17,488,34,6,C(0x101925,.97f),{0,0,0,-1},1.f,C(0x738399,.64f));
    const bool pad=w.padOwner||w.padCursor;
    ink.text(FN_CAPS,12,x,hint,C(Ink::PAPER),pad
      ?"RIGHT STICK: PICK     RELEASE LB / A: EQUIP     B: CANCEL"
      :"MOUSE / A D: PICK     RELEASE I / CLICK: EQUIP     ESC / RMB: CANCEL",0);
  }

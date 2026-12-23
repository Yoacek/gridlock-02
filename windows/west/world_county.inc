// Inside Kit. Both levels of detail use the same heightfield, roads, landmarks and field boundaries.
  void county(const Rect &t,bool fine) {
    ground_mesh(t.x0,t.x1,t.z0,t.z1,15,18,west::ground,[](vec3 p,vec3 n) {
      float f=landNoise(.013f*p.x,.013f*p.z);
      if(n.y<.77f) return earth(p,n);
      return S(lerp(rgb(0x68763b),rgb(0x8e9149),f),M_GRASS,.94f);
    });
    MB m=mb();
    const float Y=NJ_Y;
    const Finish paint=S(0xf5ebca,M_PAINT,.72f), tar=S(0x444449,M_ASPHALT,.9f);
    auto slab=[&](float x,float z,float w,float d,float h,Finish f){
      m.st=f;
      m.quad({x-w,Y+h,z+d},{x+w,Y+h,z+d},{x+w,Y+h,z-d},{x-w,Y+h,z-d});
    };
    auto block=[&](vec3 c,vec3 h,Finish f,int sf=-1) {
      m.st=f;
      m.box(c,h);
      if(fine && sf>=0) solidBox(c-h,c+h,sf);
    };
    auto sign=[&](float x,float z,int i,float yaw,float w) {
      if(t.has(x,z)) poleSign({x,terrainY(x,z),z},yaw,w,w*.36f,tGreen[i],1.7f,fine);
    };
    static const std::vector<Way> paths=[] {
      std::vector<Way> p;
      for(auto &r:west::roads()) p.emplace_back(r.p);
      return p;
    }();
    for(auto &w:paths) for(size_t i=0;i+1<w.p.size();++i) {
      auto a=w.p[i], b=w.p[i+1], c=(a+b)*.5f;
      if(!t.has(c.x,c.z)) continue;
      bool crossing=len(flat(c-vec3{-2800,Y,-860}))<11 || len(flat(c-vec3{-2560,Y,705}))<11;
      ribbon(w,i,i+1,-7.5f,7.5f,.014f,S(0x998365,M_ROOF,.93f));
      ribbon(w,i,i+1,-6,6,.032f,tar);
      if(crossing) continue;
      for(float s:{-1.f,1.f}) {
        ribbon(w,i,i+1,5.4f*s-.09f,5.4f*s+.09f,.05f,paint);
        if(fine) ribbon(w,i,i+1,.18f*s-.07f,.18f*s+.07f,.051f,S(0xe4b347,M_PAINT,.76f));
        vec3 p=w.off(i,s*7.8f,0);
        if(i%5==1 && west::approach(p.x,p.z)>6 && west::roadDistance(p.x,p.z)>4) {
          m.st=S(0xe4e1d4,M_PAINT);
          m.box(p+vec3{0,.45f,0},{.072f,.46f,.072f});
          m.st=S(0xf9bd57,M_GLOW,.5f,.55f);
          m.box(p+vec3{0,.78f,0},{.08f,.062f,.08f});
        }
      }
    }
    for(auto q:west::drives) {
      vec3 a{q.x,Y,q.y},b{q.z,Y,q.w};
      int n=1+(int)(len(b-a)/30);
      for(int i=0;i<n;++i) {
        vec3 c=lerp(a,b,(i+.5f)/n);
        if(!t.has(c.x,c.z)) continue;
        vec3 v=norm(b-a)*(len(b-a)/n*.5f+.2f);
        Way lane({c-v,c+v});
        ribbon(lane,0,1,-3.65f,3.65f,.019f,S(0xa28661,M_ROOF,.9f));
        for(float s:{-1.f,1.f}) ribbon(lane,0,1,1.3f*s-.4f,1.3f*s+.4f,.024f,S(0x8f7759,M_ROOF,.95f));
      }
    }
    sign(-2018,-771,15,-PI/2,6);
    sign(-2743,-871,10,-PI/2,6);
    sign(-2320,-747,11,PI,5);
    sign(-3046,-714,12,PI,5);
    sign(-2716,-580,14,PI/2,5);
    sign(-2572,235,13,0,6);

    // Interrupted hedgerows. Keep the two runway approaches clear of crowns.
    Rng rng((int)(t.x0*73+t.z0*11)+400000);
    for(int i=0;i<48;++i) {
      float x=rng.r(t.x0,t.x1),z=rng.r(t.z0,t.z1),h=rng.r(5,14);
      unsigned leaf=fall(rng);
      if(west::clearZone(x,z) || west::roadDistance(x,z)<13 || west::approach(x,z)<10 ||
         fabsf(z-400)<65 || landNoise(x*.011f,z*.011f)<.42f) continue;
      float y=terrainY(x,z);
      grove(x,y,z,h,leaf,17*i+(int)fabsf(x),false);
      if(fine) solid(SOL_CYL,{x,y,z},{.22f,0,.22f},0,y-1,y+h*.54f,y+h*.54f,SF_WOOD,true);
    }
    // Field boundaries and small copses seen from the road.
    for(vec4 q:{vec4{-2631,-610,-2420,-610},vec4{-2422,-576,-2422,-406},
               vec4{-2780,-898,-3080,-898},vec4{-3400,-450,-2990,-450},
               vec4{-2340,-711,-2520,-695},vec4{-2698,202,-3380,202},
               vec4{-2060,440,-2190,480},vec4{-3500,590,-3100,590}}) {
      vec3 a{q.x,0,q.y},b{q.z,0,q.w};
      int n=int(len(b-a)/11);
      for(int i=0;i<n;++i) {
        Rng tree(1089+i);
        vec3 p=lerp(a,b,(i+.5f)/n)+vec3{tree.r(-3,3),0,tree.r(-3,3)};
        if(!t.has(p.x,p.z) || west::roadDistance(p.x,p.z)<13 || west::approach(p.x,p.z)<8) continue;
        p.y=terrainY(p.x,p.z);
        grove(p.x,p.y,p.z,tree.r(6,11),i%4?0x52632b:0xaf692d,603+i,fine);
      }
    }
    // Awns, tractor rows and round bales, stamped on level pasture only.
    for(vec4 f:{vec4{-3400,-390,-2940,-22},vec4{-2450,-242,-2100,180},vec4{-3500,763,-3140,900}}) {
      for(float x=f.x+3;x<f.z;x+=7) for(float z=f.y+12;z<f.w;z+=24) {
        if(!t.has(x,z)) continue;
        slab(x,z,3.5f,12,.013f,S(0x94662e,M_PLAIN));
        slab(x,z,2.4f,12,.031f,S(0xb68940,M_PLAIN));
        if(fine) for(float v:{-2.f,0.f,2.f})
          block({x+v,Y+.15f,z},{.43f,.15f,11.8f},S(0xb68843,M_PLAIN));
        if(((int)(x*17+z*13))%41==0) {
          m.st=S(0xd0a45f,M_WOOD);
          m.cyl({x-1,Y+1,z},{x+1,Y+1,z},1,1,12);
          if(fine) solidBox({x-1,Y,z-1},{x+1,Y+2,z+1},SF_WOOD);
        }
      }
    }
    // Split-rail fence. Leave a cart gate on the west and a footpath to the first tee.
    auto rails=[&](vec3 a,vec3 b) {
      int n=(int)ceilf(len(b-a)/4);
      m.st=paint;
      for(int i=0;i<n;++i) {
        vec3 p=lerp(a,b,float(i)/n), q=lerp(a,b,float(i+1)/n);
        if(!t.has(p.x,p.z)) continue;
        m.box(p+vec3{0,.61f,0},{.095f,.61f,.095f});
        for(float h:{.45f,1.f}) strut(m,p+vec3{0,h,0},q+vec3{0,h,0},.072f,.16f);
        if(fine) slope(p,q,.09f,.1f,1.16f,SF_WOOD,true);
      }
    };
    rails({-2640,Y,-390},{-2410,Y,-390});
    rails({-2640,Y,-390},{-2640,Y,-557});
    rails({-2640,Y,-581},{-2640,Y,-621});
    rails({-2410,Y,-390},{-2410,Y,-618});
    rails({-2299,Y,-742},{-2180,Y,-742});
    rails({-2299,Y,-590},{-2180,Y,-590});

    const Finish tin=S(0xb4bdba,M_CORRUGATE,.46f), wood=S(0x914531,M_WOOD), roof=S(0x3b4142,M_ROOF);
    // Cider barn, weather boards, painted X doors, paired silver silos.
    if(t.has(-2250,-670)) {
      vec3 c{-2250,Y,-670};
      block(c+vec3{0,4,0},{15,4,10},wood,SF_WOOD);
      for(float s:{-1.f,1.f}) {
        vec3 a=c+vec3{-16,7.95f,s*11}, b=c+vec3{16,7.95f,s*11};
        m.st=roof;
        strut(m,(a+b)*.5f,c+vec3{0,14,0},32,.35f);
        if(s>0) {
        m.st=wood;
        for(int i=0;i<10;++i) m.box(c+vec3{0,8.3f+i*.55f,0},{15,.28f,9.7f-i});
        }
        for(float x:{-14.9f,-3.3f,3.3f,14.9f}) block(c+vec3{x,4,s*10.08f},{.16f,4,.13f},paint);
        for(float x:{-1.6f,1.6f}) {
          vec3 p=c+vec3{x,0,s*10.23f};
          block(p+vec3{0,2.6f,0},{1.58f,2.6f,.12f},S(0x672c20,M_WOOD));
          m.st=paint;
          for(float u:{-1.f,1.f}) strut(m,p+vec3{1.5f*u,.1f,s*.15f},p+vec3{-1.5f*u,5.1f,s*.15f},.12f,.18f);
        }
        m.st=S(0xffffff,M_SIGN,.5f,.3f);
        decal(m,c+vec3{-3.6f*s,5.4f,10.3f*s},{7.2f*s,0,0},{0,2.5f,0},tGreen[11]);
        if(fine) wLamp(c+vec3{0,5.3f,12*s},{2.5f,1.6f,.7f},22);
      }
      block(c+vec3{0,.47f,-13},{12,.47f,3},S(0x856548,M_WOOD),SF_WOOD);
      if(fine) for(int i=0;i<9;++i) {
        vec3 q=c+vec3{-9.f+i*2.2f,1.3f,-14};
        block(q,{.93f,.38f,.76f},S(0xbb8643,M_WOOD));
        for(int k=0;k<15;++k) {
          m.st=S(k%3?0xb73417:0xd9b23a,M_PLAIN);
          m.ball(q+vec3{(k%5-2)*.34f,.39f,(k/5-1)*.38f},{.16f,.16f,.16f},5,4);
        }
      }
      for(float x:{-2278.f,-2290.f}) {
        vec3 p{x,Y,-669};
        m.st=tin; m.cyl(p,p+vec3{0,20,0},4.75f,4.75f,20);
        m.st=roof; m.cyl(p+vec3{0,20,0},p+vec3{0,23,0},5,.48f,20);
        if(fine) {
          for(int i=0;i<8;i++) m.cyl(p+vec3{0,2.5f*i,0},p+vec3{0,2.5f*i+.08f,0},4.8f,4.8f,20);
          for(float b:{-.32f,.32f}) m.cyl(p+vec3{b,0,4.95f},p+vec3{b,20,4.95f},.047f,.047f,6);
          for(int j=0;j<52;j++) m.box(p+vec3{0,.4f+j*.38f,4.95f},{.36f,.023f,.032f});
          for(int j=0;j<=4;j++) m.box(p+vec3{0,.4f+j*4.8f,4.81f},{.36f,.06f,.18f});
          solid(SOL_CYL,p,{4.75f,0,4.75f},0,Y,Y+20,Y+20,SF_METAL);
        }
      }
    }
    for(int i=0;i<5;i++) for(int j=0;j<12;j++) {
      float x=-2222+i*9,z=-714+j*10;
      if(t.has(x,z)) grove(x,Y,z,5.8f,0x597631,i*45+j,fine);
    }
    if(t.has(-2280,-620)) {
      vec3 p=west::court;
      slab(p.x,p.z,9.5f,18.6f,.019f,S(0x367d65,M_PLAIN));
      slab(p.x,p.z,5.49f,11.885f,.031f,S(0x30688a,M_PLAIN));
      for(float s:{-1.f,1.f}) {
        for(float x:{4.115f,5.49f}) slab(p.x+s*x,p.z,.045f,11.93f,.043f,paint);
        slab(p.x,p.z+11.885f*s,5.49f,.055f,.043f,paint);
        slab(p.x,p.z+6.4f*s,4.115f,.04f,.043f,paint);
        block(p+vec3{6.3f*s,.56f,0},{.056f,.56f,.056f},roof);
        if(fine) {
          fence(p+vec3{9.5f*s,0,-18.6f},p+vec3{9.5f*s,0,18.6f},3);
          fence(p+vec3{9.5f*s,0,18.6f},p+vec3{1.8f*s,0,18.6f},3);
          for(float z:{-14.f,14.f}) {
            vec3 q=p+vec3{10*s,0,z};
            block(q+vec3{0,4,0},{.09f,4,.09f},roof,SF_METAL);
            block(q+vec3{0,8,0},{.15f,.28f,.83f},roof);
            for(float b:{-.52f,0.f,.52f}) block(q+vec3{-.16f*s,7.96f,b},{.05f,.19f,.19f},S(0xfff4ce,M_GLOW,.4f,.64f));
            wLamp(q+vec3{-2*s,7,0},{4,4,3.6f},29);
          }
        }
      }
      slab(p.x,p.z,.04f,6.4f,.043f,paint);
      if(fine) {
        fence(p+vec3{-9.5f,0,-18.6f},p+vec3{9.5f,0,-18.6f},3);
        fence(p+vec3{-6.3f,0,0},p+vec3{6.3f,0,0},.96f);
        solidBox(p-vec3{9.5f,.1f,18.6f},p+vec3{9.5f,.025f,18.6f},SF_CONCRETE);
      }
      block(p+vec3{0,.98f,0},{6.36f,.04f,.035f},paint);
    }
    for(int i=0;i<3;i++) {
      vec3 a=west::tees[i], b=west::cups[i];
      if(!t.has(a.x,a.z)) continue;
      Way fairway({a,b});
      for(int k=-4;k<=4;k++) ribbon(fairway,0,1,2.4f*k-1.2f,2.4f*k+1.2f,.028f,S(k%2?0x628b41:0x71a047,M_PLAIN));
      vec3 sand=lerp(a,b,.72f)+fairway.s[0]*12.f;
      m.st=S(0x6a9c49,M_PLAIN);
      m.cyl(a,a+vec3{0,.046f,0},3.4f,3.4f,18);
      m.st=S(0xdac693,M_ROOF); m.ball(sand,{6,.16f,4},16,6);
      m.st=S(0x86b554,M_PLAIN); m.cyl(b,b+vec3{0,.052f,0},11,11,26);
      m.st=roof; m.cyl(b,b+vec3{0,.062f,0},.17f,.17f,12);
      m.st=paint; m.cyl(b,b+vec3{0,2.5f,0},.032f,.032f,6);
      block(b+vec3{.42f,2.21f,0},{.43f,.28f,.024f},S(i==1?0xf9bd29:0xda3823,M_PAINT));
      for(float s:{-1.f,1.f}) block(a+fairway.s[0]*(s*1.6f)+vec3{0,.13f,0},{.17f,.13f,.17f},paint);
    }
    if(t.has(-2540,-593)) {
      block({-2540,Y+3.4f,-593},{10,.22f,5},roof,SF_METAL);
      for(float x:{-2549.f,-2543.f,-2537.f,-2531.f}) for(float z:{-597.f,-589.f})
        block({x,Y+1.7f,z},{.13f,1.7f,.13f},paint,SF_WOOD);
      for(float x:{-2546.f,-2540.f,-2534.f}) {
        block({x,Y+.62f,-593},{1,.44f,1.5f},S(0x246e59,M_PAINT),SF_METAL);
        block({x,Y+2,-593},{1.07f,.065f,1.35f},paint);
        for(float s:{-1.f,1.f}) for(float v:{-1.f,1.f}) {
          block({x+.9f*s,Y+1.53f,-593+v},{.032f,.53f,.032f},roof);
          m.st=roof;
          m.cyl({x+.85f*s,Y+.32f,-593+v},{x+1.1f*s,Y+.32f,-593+v},.32f,.32f,9);
        }
      }
    }
    if(t.has(-3060,-600)) {
      // The activity painter draws the moving plates during play.
      vec3 p=west::range;
      slab(p.x,-602,11,15,.029f,S(0xa58c67,M_ROOF));
      block(p+vec3{0,3,-25},{11,3,.42f},S(0x214559,M_CORRUGATE),SF_WOOD);
      for(float s:{-1.f,1.f}) {
        block(p+vec3{11*s,1.8f,-11},{.25f,1.8f,14},wood,SF_WOOD);
        block(p+vec3{10*s,2,-1},{.12f,2,.12f},roof,SF_METAL);
      }
      for(int k=-5;k<=5;k++) block(p+vec3{2.f*k,4.1f,-1},{1,.18f,3.8f},k%2?paint:wood,SF_WOOD);
      block(p+vec3{0,4.9f,2.7f},{3.6f,1.26f,.13f},roof);
      decal(m,p+vec3{-3.5f,3.72f,2.85f},{7,0,0},{0,2.42f,0},tGreen[12],.4f);
      for(int k=0;k<5;k++) {
        auto q=west::plate(k);
        block(q-vec3{0,1.31f,0},{.77f,.19f,.42f},roof,SF_METAL);
        block(q+vec3{0,2.7f,-4.47f},{1.15f,.14f,.12f},S(k%2?0xf7b849:0x65ecde,M_GLOW,.5f,1));
      }
      if(fine) for(float z:{-592.f,-610.f}) wLamp({-3060,Y+4,z},{3,2.2f,1.6f},26);
    }
    if(t.has(-3510,-202)) {
      // The pull-out opens directly into the grandstand's old service bay.
      vec3 p=west::monster;
      for(float s:{-1.f,1.f}) for(int i=-2;i<=2;++i)
        block(p+vec3{i*6.f,3.55f+1.05f*s,s*6},{.2f,3.55f+1.05f*s,.2f},tin,SF_METAL);
      for(int i=0;i<9;++i) {
        float z=i*1.55f-6.2f;
        block(p+vec3{0,5+.52f*i,z},{15,.32f,.82f},i%3?wood:paint,SF_WOOD);
      }
      for(int i=-2;i<=2;++i){
        m.st=roof;
        strut(m,p+vec3{i*6.f,4.7f,-6.8f},p+vec3{i*6.f,8.94f,6.8f},.23f,.32f);
      }
      for(float x:{-14.f,0.f,14.f}) block(p+vec3{x,11,6},{.13f,2.25f,.13f},tin,SF_METAL);
      block(p+vec3{0,13.2f,1},{16,.18f,6},roof,SF_METAL);
      block(p+vec3{0,6.70f,0},{3,.07f,.13f},S(0xffbb60,M_GLOW,.5f,1));
      if(fine) wLamp(p+vec3{0,4,0},{3,1.6f,.7f},16);
    }

    // Runway 09/27. Stamp each section in its own streaming tile.
    for(int i=0;i<40;i++) {
      float x=-3550+20*i;
      if(!t.has(x,400)) continue;
      slab(x,400,10,16,.035f,tar);
      if(i>=2 && i<38) slab(x,400,5,.23f,.053f,paint);
      for(float s:{-1.f,1.f}) {
        slab(x,400+s*15,10,.18f,.05f,paint);
        block({x,Y+.13f,400+s*16.5f},{.16f,.12f,.16f},S(i<2||i>37?0xff4432:0xb8daff,M_GLOW,.4f,1));
        if(i==0||i==39) for(int j=0;j<5;++j) slab(x,400+s*(2+2.6f*j),6,.75f,.053f,paint);
        if(i==5||i==34) slab(x,400+s*7,8,2,.06f,paint);
      }
    }
    if(t.has(-3400,330)) {
      slab(-3400,325,80,32,.034f,S(0x88867c,M_ASPHALT,.91f));
      for(float x:{-3420.f,-3370.f}) {
        vec3 p{x,Y,330};
        m.st=tar; m.cyl(p,p+vec3{0,.045f,0},12,12,32);
        for(int i=0;i<32;i++) {
          float a=TAU*i/32, b=TAU*(i+1)/32;
          m.st=paint;
          strut(m,p+yawDir(a)*10+vec3{0,.064f,0},p+yawDir(b)*10+vec3{0,.064f,0},.45f,.016f);
          if(i%4==0) block(p+yawDir(a)*12+vec3{0,.08f,0},{.15f,.08f,.15f},S(0x57b8ff,M_GLOW,.5f,1));
        }
        for(float s:{-1.f,1.f}) slab(x+2*s,330,.52f,4,.063f,paint);
        slab(x,330,2,.56f,.063f,paint);
      }
      // Clear-span workshop with an open, lit south portal.
      vec3 p{-3397,Y,278};
      block(p+vec3{0,5,-12},{22,5,.28f},tin,SF_METAL);
      block(p+vec3{0,10,0},{23,.35f,13},roof,SF_METAL);
      for(float s:{-1.f,1.f}) {
        block(p+vec3{22*s,5,0},{.3f,5,12},tin,SF_METAL);
        block(p+vec3{18*s,5,12},{4,5,.3f},S(0x853330,M_CORRUGATE),SF_METAL);
        for(int j=0;j<5;++j) block(p+vec3{18*s,8.5f,j*4.f-9},{.1f,.1f,2},paint);
        if(fine) wLamp(p+vec3{10*s,8,4},{3.6f,3.3f,2.5f},28);
      }
      for(int j=-3;j<=3;++j) {
        float x=j*6.f;
        block(p+vec3{x,9.5f,0},{.11f,.19f,11.8f},tin);
        for(float side:{-1.f,1.f}) {
          vec3 q=p+vec3{x,0,side*11.4f};
          if(side<0 || fabsf(x)>15) block(q+vec3{0,4.7f,0},{.12f,4.7f,.12f},roof,SF_METAL);
        }
      }
      for(int j=0;j<7;++j) {
        block(p+vec3{-18.f+j*6,7.f,-11.63f},{2.5f,1.2f,.07f},S(0x7897ab,M_CARPAINT,.18f));
        block(p+vec3{-18.f+j*6,9.24f,0},{.1f,.075f,2.3f},S(0xffe6b4,M_GLOW,.5f,.72f));
      }
      block(p+vec3{0,9.3f,12},{14,.7f,.35f},tin,SF_METAL);
      decal(m,p+vec3{-5,8.5f,12.41f},{10,0,0},{0,3.6f,0},tGreen[13],.45f);
      slab(p.x,p.z+1.5f,22,13.5f,.04f,tar);
      vec3 w{-3300,Y,360};
      m.st=tin; m.cyl(w,w+vec3{0,11,0},.11f,.07f,8);
      for(int j=0;j<6;++j) {
        m.st=j%2?paint:S(0xe05328,M_PAINT);
        m.cyl(w+vec3{j*.7f,11-j*.16f,0},w+vec3{(j+1)*.7f,11-(j+1)*.16f,0},.6f-j*.06f,.54f-j*.06f,10);
      }
    }
  }

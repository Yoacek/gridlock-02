// Whole-model occupant fit: direct head/hat mesh vs authored roof and glass triangles.
// This native CPU-only check opens no window or player profile. Windows: tests/gameplay/test-windows.cmd.
#ifdef _WIN32
#define WinMain GridlockUnusedGuiEntry
#else
#define main GridlockUnusedGameEntry
#endif
#include "../../gridlock.cpp"
#ifdef main
#undef main
#endif
// Independent CPU geometry check. No renderer/window/profile. Uses shipped near model and character mesh generators.
namespace OQA {
struct Tri { vec3 a,b,c; float inv; };
struct Grid {
  vec3 half;int nx=120,nz=60;
  std::vector<Tri> tri;std::vector<std::vector<int>> cells;
  Grid(vec3 h):half(h),cells(nx*nz){}
  int X(float x)const{return std::clamp(int(nx*(x+half.x+.025f)/(2*half.x+.05f)),0,nx-1);}
  int Z(float z)const{return std::clamp(int(nz*(z+half.z+.025f)/(2*half.z+.05f)),0,nz-1);}
  void add(vec3 a,vec3 b,vec3 c){
    float den=(b.x-a.x)*(c.z-a.z)-(c.x-a.x)*(b.z-a.z);if(fabsf(den)<1e-8f)return;
    int i=(int)tri.size();tri.push_back({a,b-a,c-a,1/den});
    int x0=X(std::min({a.x,b.x,c.x})),x1=X(std::max({a.x,b.x,c.x}));
    int z0=Z(std::min({a.z,b.z,c.z})),z1=Z(std::max({a.z,b.z,c.z}));
    for(int iz=z0;iz<=z1;iz++)for(int ix=x0;ix<=x1;ix++)cells[iz*nx+ix].push_back(i);
  }
  template<class F> void scan(float x,float z,F fn)const{
    for(int i:cells[Z(z)*nx+X(x)]){
      const Tri&t=tri[i];float dx=x-t.a.x,dz=z-t.a.z;
      float u=(dx*t.c.z-dz*t.c.x)*t.inv,v=(dz*t.b.x-dx*t.b.z)*t.inv;
      if(u>=-.00003f && v>=-.00003f && u+v<=1.00003f)fn(t.a.y+u*t.b.y+v*t.c.y);
    }
  }
  template<class F> void skin(int n,int m,F fn){for(int i=0;i<n;i++)for(int j=0;j<m;j++){
    float u=float(i)/n,v=float(j)/m,a=float(i+1)/n,b=float(j+1)/m;auto p=fn(u,v),q=fn(u,b),r=fn(a,b),s=fn(a,v);
    add(p,q,r);add(p,r,s);}}
};
struct Shell {
 Grid fine,nom;int missed=0,loose=0;std::vector<vec3> examples;
 Shell(int k,const BodySkin& sh,const vec3 *dn=nullptr):fine(VEH[k].half),nom(VEH[k].half){
    auto bend=[&](vec3 p){return dn ? p+latticeAt(VEH[k],dn,p) : p;};
    auto fill=[&](auto &v){for(auto&t:v)fine.add(bend(t.a),bend(t.a+t.e),bend(t.a+t.f));};
    fill(carArt.shell[k]);fill(carArt.window[k]);
    // Nominal glasshouse identifies structural roof/glass among the actual triangles at the same x,z
    // (roof signage/antennae must never provide unearned clearance). Actual rendered triangle y is measured.
    nom.skin(48,40,[&](float s,float z){return bend(sh.roof(s,2*z-1));});
    for(int side:{0,1}){
      nom.skin(40,40,[&](float z,float h){return bend(sh.screen(side,2*z-1,h));});
      nom.skin(40,40,[&](float s,float h){auto p=sh.G(s,h);p.z*=side?1.f:-1.f;return bend(p);});
    }
 }
 float ceiling(vec3 p){
    float ref=-999;nom.scan(p.x,p.z,[&](float y){ref=std::max(ref,y);});
    float actual=-999,near=-999,delta=10000;
    fine.scan(p.x,p.z,[&](float y){actual=std::max(actual,y);float t=fabsf(y-ref);if(t<delta)delta=t,near=y;});
    if(actual<-990){
      // Tiny gaps exist where separate roof/glass panels meet. Sample the neighboring rendered
      // triangles (<1 cm) and choose the one nearest the continuous source skin at this x,z.
      missed++;if(examples.size()<3) examples.push_back(p);
      for(float rad:{.001f,.004f,.009f}){for(int j=0;j<8;j++){
       float a=j*TAU/8,xx=p.x+cosf(a)*rad,zz=p.z+sinf(a)*rad;
       fine.scan(xx,zz,[&](float y){float t=fabsf(y-ref);if(t<delta)delta=t,near=y;});}
       if(near>-990 && delta<.075f)return near;}
      if(ref>-990)return ref;return -900;
    }
    if(ref<-990 || delta>.065f){loose++;return actual;}
    return near;
 }
};
struct Range {
 long long n=0,neg=0;float low=100,high=-100;int what=0,kind=-1;vec3 p{};
 void take(float q,vec3 v,int look,int k){n++;if(q<-.001f)neg++;if(q<low)low=q,p=v,what=look,kind=k;high=std::max(high,q);}
 void plus(Range b){n+=b.n;neg+=b.neg;if(b.low<low)low=b.low,p=b.p,what=b.what,kind=b.kind;high=std::max(high,b.high);}
};
struct Totals {Range R[5]; long long orient=0;float err=0;};
void testMesh(int k, Shell &roof,Range &out,Skel s,const Look& l,int lod,int id,const Vehicle *dynamicWorld=nullptr){
 Mesh m;MB b(&m);drawPerson(b,s,l,lod);
 vec3 h=dynamicWorld ? dynamicWorld->local(s.j[J_HEAD]) : s.j[J_HEAD];float floor=h.y-.18f;
 // Restrict to actual head and headgear, not mirror-adjacent arms or steering-wheel rim.
 for(const auto &vx:m.v){auto p=dynamicWorld?dynamicWorld->local(vx.p):vx.p;if(p.y<floor || fabsf(p.x-h.x)>.38f || fabsf(p.z-h.z)>.30f)continue;
   out.take(roof.ceiling(p)-p.y,p,id,k);}
}
VehS make(const Vehicle &c,int driver=DR_CIVIL){VehS s;s.kind=c.kind;s.gen=c.gen;s.driver=driver;s.p=c.p;s.q=c.q;s.dent=c.dent;s.steer=c.steer;return s;}
// Damage comes from the real collision deformation function; both the body and the actual
// generated skater/NPC meshes are sampled with the same world pose as the renderer.
bool dentAndRoll(int k,Totals &all) {
  CarModel near;auto def=CarBuild::defOf(k);CarBuild build(k,0,def,near);build.build();
  Vehicle c{};c.kind=k;c.gen=19;c.q=quat();c.on=true;c.steer=.21f;
  auto l=skaterLook();l.hatT=8;auto nl=CarArt::crewLook(19,DR_COP);
  auto clean=player.seated(c,l).j[J_HEAD];
  vec3 hit={clean.x,CarArt::ceilingAt(build.sh,clean.x,clean.z),clean.z};
  float f=0,crushed=dent(c,-1,hit,norm(vec3{.07f,-1,.035f}),.32f,f);
  c.dent=gDents.put(c.d);const vec3 *dn=gDents.d[c.dent].d;
  carArt.captureCabin(k,near);Shell roof(k,build.sh,dn);
  CarModel mid;CarBuild(k,1,def,mid).build();carArt.captureCabin(k,mid);
  auto sunk=player.seated(c,l).j[J_HEAD]-clean;
  auto pr=carArt.seatPose(k,CarArt::proxySeat(k,0),0.f);
  auto at=carArt.seats[k][0].head+carArt.seatShift(k,0,dn),home=pr.j[J_HEAD];
  for(auto &j:pr.j)j+=at-home; // registered rigidly in this body's coordinate system
  Range r[3];float matrixErr=0;int poses=0;
  for(float roll:{-1.10f,0.f,.97f}) for(float yaw:{-.53f,2.4f}) {
    c.p={73,9,38};c.q=qmul(qaxis({0,1,0},yaw),qmul(qaxis({1,0,0},roll),qaxis({0,0,1},.29f)));
    testMesh(k,roof,r[0],player.seated(c,l),l,0,8,&c);
    testMesh(k,roof,r[1],driverSkel(make(c,DR_COP)),nl,0,19,&c);
    testMesh(k,roof,r[2],pr,nl,2,19);
    for(auto j:pr.j)matrixErr=std::max(matrixErr,len(c.local(c.at(j))-j));poses++;
  }
  printf("DENT+ROLL %-18s actual roof displacement %.3fm, player shift %.3fm, %d poses (up to 63 deg roll): player +%.4fm, live NPC +%.4fm, frozen NPC +%.4fm; samples %lld, out %lld, frozen matrix err %.7fm\n",VEH[k].name,crushed,sunk.y,poses,r[0].low,r[1].low,r[2].low,r[0].n+r[1].n+r[2].n,r[0].neg+r[1].neg+r[2].neg,matrixErr);
  return crushed>.09f && sunk.y<-.01f && r[0].low>.005f && r[1].low>.005f && r[2].low>.005f && matrixErr<.00015f;
}
void one(int k,Totals &all){
 CarModel model;auto def=CarBuild::defOf(k);CarBuild build(k,0,def,model);build.build();
 carArt.captureCabin(k,model);Shell roof(k,build.sh);
 CarModel mid;CarBuild(k,1,def,mid).build();carArt.captureCabin(k,mid);

 const auto &f=carArt.info[k];const auto&sp=VEH[k];Range r[5];Range stock;
 Vehicle c;c.kind=k;c.gen=19;c.q=quat();c.p={};c.on=true;c.dent=-1;
 const auto baseLook=skaterLook();
 for(float steer:{-.55f,0.f,.55f}){
  c.steer=steer;const auto near=player.seated(c,baseLook);
  for(int h=-1;h<=8;h++){Look l=baseLook;if(h>=0)l.hatT=h;
    testMesh(k,roof,r[0],player.seated(c,l),l,0,h);if(h==-1)testMesh(k,roof,stock,player.seated(c,l),l,0,h);}
  for(uint32_t seed:{1u,4u,19u,31u,51u,94u})for(int who:{int(DR_CIVIL),int(DR_COP),int(DR_GANG)}){
    c.gen=seed;VehS v=make(c,who);Look l=CarArt::crewLook(seed,who);auto live=driverSkel(v);
    testMesh(k,roof,r[1],live,l,0,int(seed)*100+who);
    testMesh(k,roof,r[1],live,l,1,int(seed)*100+who);
    v.driverDuck=1.f;testMesh(k,roof,r[1],driverSkel(v),l,1,int(seed)*100+who);
  }
 }
 c.steer=.21f;c.gen=29;Skel player0=player.seated(c,baseLook),npc0=driverSkel(make(c));
 for(float yaw:{-.4f,.55f,1.73f,3.10f})for(float pitch:{-.23f,0.f,.22f})for(float roll:{-.17f,0.f,.12f}){
   c.p={73,9,38}; c.q=qmul(qaxis({0,1,0},yaw),qmul(qaxis({1,0,0},roll),qaxis({0,0,1},pitch)));
   auto pl=player.seated(c,baseLook),npc=driverSkel(make(c));
   for(int j=0;j<J_N;j++)all.err=std::max({all.err,len(c.local(pl.j[j])-player0.j[j]),len(c.local(npc.j[j])-npc0.j[j])});all.orient++;
 }
 c.p={};c.q=quat();
 for(int h=-1;h<=8 && k==VK_CAB;h++){
   auto l=baseLook;if(h>=0)l.hatT=h;
   testMesh(k,roof,r[3],CabRide::rearPose(c),l,0,h);
 }
 // Garage::draw registers each true vehicle/role mesh at its baked head pivot.
 for(int i=0;i<CarArt::CREW;i++){
    auto l=CarArt::crewLook(i*31+5,i==CarArt::CREW-1?DR_COP:DR_CIVIL);
    for(int role=0;role<2;role++){
      if(role==1 && !(k==VK_CAB || k==VK_POLICE || k==VK_BUS))continue;
      int baked=CarArt::proxySeat(k,role);auto seated=carArt.seatPose(k,baked,0.f);auto home=seated.j[J_HEAD];
      int lo=role?(k==VK_POLICE?1:2):0,hi=role?CarArt::seatCount(k):1;
      for(int slot=lo;slot<hi;++slot){auto pose=seated;auto at=carArt.seats[k][slot].head+carArt.seatShift(k,slot,nullptr);for(auto&j:pose.j)j+=at-home;testMesh(k,roof,r[role?4:2],pose,l,2,i);}

    }
 }
 printf("   Stock red-hat player: %s %+.4fm (%lld out of %lld) roofY=%.3f highDetailRoof=%.3f\n",sp.name,stock.low,stock.neg,stock.n,f.roofY,model.roofY);
 auto flag=[](Range&r){return !r.n?"-":r.low<-.001f?"OUT":r.low<.02f?"<2cm":"OK";};
 printf("%2d %-18s player %+7.3f/%s h%d   NPC %+7.3f/%s   proxy %+7.3f/%s   cab rear %+7.3f/%s   occ.proxy %+7.3f/%s  | n=%lld missed=%d fallback=%d\n",
 k,sp.name,r[0].low,flag(r[0]),r[0].what,r[1].low,flag(r[1]),r[2].low,flag(r[2]),r[3].low,flag(r[3]),r[4].low,flag(r[4]),r[0].n+r[1].n+r[2].n+r[3].n+r[4].n,roof.missed,roof.loose);
 for(int i=0;i<5;i++){if(r[i].neg)printf("       role %d outside %lld vertices, worst at local %.3f,%.3f,%.3f look tag %d\n",i,r[i].neg,r[i].p.x,r[i].p.y,r[i].p.z,r[i].what);all.R[i].plus(r[i]);}
 fflush(stdout);
}
}
int main(){OQA::Totals all;for(int k=VK_CAB;k<=VK_BUS;k++)OQA::one(k,all);
puts("All units metres; negative clearance = protrusion through the rendered structural shell or glass.");bool ok=true;
for(int r=0;r<5;r++){auto&a=all.R[r];printf("ROLE %d: %lld head/headgear samples; min %.4fm (%s), outside samples %lld\n",r,a.n,a.low,VEH[a.kind].name,a.neg);ok&=a.neg==0;}
printf("36 transforms for both driver paths across %lld car/transforms: error %.7fm\n",all.orient,all.err);
gDents.init();for(int k:{int(VK_SPORT),int(VK_CAB),int(VK_MUSCLE)})ok=OQA::dentAndRoll(k,all)&&ok;
return ok&&all.err<.00015f?0:3;}


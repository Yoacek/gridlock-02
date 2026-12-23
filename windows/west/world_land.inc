// Ten-metre samples. The renderer and physics share the NW-SE diagonal.
// Distances are cached once, so tyre and pedestrian probes never walk the road graph.
namespace west {
struct Route {
  const char *name;
  int start, end; // 0 Bridge Plaza, 1 Edgewater St, 2/3 intersections on the loop
  std::vector<vec3> p;
};
static const std::vector<Route>& roads() {
  static const auto network = [] {
    std::vector<Route> out;
    auto road = [&](const char *name, int a, int b, std::vector<vec2> k) {
      Route r{name, a, b, {}};
      for (int i=0; i+1<(int)k.size(); ++i) {
        vec2 u=k[i], v=k[i+1], l=i ? k[i-1] : u, h=i+2<(int)k.size() ? k[i+2] : v;
        int n=(int)ceilf(len(v-u)/9);
        for (int j=0; j<n; ++j) {
          float t=float(j)/n, s=1-t;
          vec2 q=u*(s*s*(1+2*t))+v*(t*t*(1+2*s))+(v-l)*(.5f*t*s*s)-(h-u)*(.5f*s*t*t);
          r.p.push_back({q.x,NJ_Y,q.y});
        }
      }
      r.p.push_back({k.back().x,NJ_Y,k.back().y});
      out.push_back(std::move(r));
    };
    road("CIDER PIKE",0,2,{{-1740,-760},{-1960,-760},{-2110,-760},{-2310,-760},{-2550,-828},{-2680,-860},{-2800,-860}});
    road("BRAMBLE RIDGE RD",2,3,{{-2800,-860},{-2920,-860},{-3080,-736},{-3350,-850},{-3580,-765},{-3730,-522},
      {-3650,-324},{-3540,-250},{-3610,-100},{-3760,168},{-3770,510},{-3560,710},{-3190,670},{-2870,802},{-2680,705},{-2560,705}});
    road("KINGFISHER RD",3,1,{{-2560,705},{-2440,705},{-2350,585},{-2280,460},{-2130,400},{-1960,400},{-1740,400}});
    road("QUARRY LINKS RD",2,3,{{-2800,-860},{-2800,-740},{-2730,-570},{-2770,-180},{-2640,125},{-2560,360},{-2560,705}});
    return out;
  }();
  return network;
}
// Short farm lanes and the airfield approach are signed turnoffs, not through traffic.
constexpr vec4 drives[] = {
  {-2310,-765,-2310,-598}, {-2310,-699,-2245,-699}, {-2310,-598,-2260,-598},
  {-2740,-570,-2528,-570}, {-3036,-757,-3036,-578}, {-3036,-578,-3060,-578}, {-3540,-260,-3540,-202},
  {-3540,-202,-3500,-202}, {-2590,251,-3450,251}, {-3460,251,-3460,393},
  {-3345,251,-3345,318}, {-3460,312,-3330,312}
};
static float segment(float x,float z,vec4 q) {
  vec2 d{q.z-q.x,q.w-q.y}, v{x-q.x,z-q.y};
  return len(v-d*sat(dot(d,v)/dot(d,d)));
}
static float approach(float x,float z) {
  float d=1000;
  for (auto q:drives) d=std::min(d,segment(x,z,q));
  return d;
}
static bool clearZone(float x,float z) {
  return (z>=-915 && z<=-355 && x>=-2790 && x<=-2160) ||
         (z>=-825 && z<=-535 && x>=-3130 && x<=-2990) ||
         (z>=-315 && z<=-138 && x>=-3600 && x<=-3420) ||
         (z>180 && z<510 && x>=-3650 && x<=-2500) ||
         (z>=-435 && z<=35 && x>=-3440 && x<=-2900) ||
         (z>=-265 && z<=235 && x>=-2480 && x<=-2060) ||
         (z>=545 && z<=920 && x>=-3520 && x<=-3090);
}
struct Land {
  static constexpr int nx=211, nz=271;
  std::vector<float> h, dist;
  std::vector<vec4> nearest;

  Land() : h(nx*nz,NJ_Y), dist(nx*nz,200), nearest(nx*nz) {
    for (auto &r:roads()) for (int i=1;i<(int)r.p.size();++i) {
      vec3 a=r.p[i-1], b=r.p[i];
      int u=int((a.x+4060)/10), v=int((a.z+1500)/10);
      for (int j=std::max(v-11,0);j<=std::min(v+11,nz-1);++j)
        for (int k=std::max(u-11,0);k<=std::min(u+11,nx-1);++k) {
          float &d=dist[j*nx+k];
          vec4 line{a.x,a.z,b.x,b.z};
          float side=segment(k*10-4060,j*10-1500,line);
          if(side<d) {d=side;nearest[j*nx+k]=line;}
        }
    }
    for(int j=0;j<nz;++j) for(int i=0;i<nx;++i) {
      float x=i*10-4060,z=j*10-1500;
      float margin=std::min({seam-x,x+4060,z+1500,1200-z});
      float pad=90;
      for(int a=-6;a<=6;++a) for(int b=-6;b<=6;++b)
        if(clearZone(x+a*10,z+b*10)) pad=std::min(pad,sqrtf(float(a*a+b*b))*10);
      float shoulder=std::min(dist[j*nx+i],approach(x,z));
      float relief=landNoise(.0032f*x,.0032f*z);
      float crest=18+46*relief+9*landNoise(.012f*x,.012f*z);
      h[j*nx+i]+=crest*smooth(0,125,margin)*smooth(22,107,shoulder)*smooth(0,68,pad);
    }
  }
  float at(const std::vector<float>& g,float x,float z) const {
    return NjLand::tri(g,nx,nz,(x+4060)*.1f,(z+1500)*.1f);
  }
};
static const Land& land() { static const Land l; return l; }
static float ground(float x,float z) { return land().at(land().h,x,z); }
static float roadDistance(float x,float z) { return land().at(land().dist,x,z); }
static bool paved(float x,float z) {
  if(roadDistance(x,z)<14) {
    int u=std::clamp(int((x+4060)/10),0,Land::nx-2),v=std::clamp(int((z+1500)/10),0,Land::nz-2);
    for(int j:{0,Land::nx}) for(int i:{0,1})
      if(segment(x,z,land().nearest[v*Land::nx+u+i+j])<=6) return true;
  }
  return approach(x,z)<3.6f ||
         (x>=-3560 && x<=-2760 && fabsf(z-400)<16) ||
         (x>=-3480 && x<=-3320 && z>=293 && z<=357);
}

// Chart-only approaches. Keep through traffic away from tennis players, the
// flight line and the prize stalls. Each path is ordered from road to parking.
static std::vector<vec3> driveway(vec3 p) {
  if(p.x>seam) return {};
  static const std::vector<std::vector<vec3>> access={
    {{-2310,40,-760},{-2310,40,-598},{-2280,40,-598}},
    {{-2310,40,-760},{-2310,40,-699},{-2270,40,-699}},
    {{-2730,40,-570},{-2528,40,-570}},
    {{-3036,40,-748},{-3036,40,-578},{-3060,40,-578}},
    {{-3540,40,-250},{-3540,40,-202},{-3510,40,-202}},
    {{-2584,40,251},{-3345,40,251},{-3345,40,312},{-3420,40,312}},
    {{-2584,40,251},{-3460,40,251},{-3460,40,367}}
  };
  float best=68;
  std::vector<vec3> points;
  for(const auto &q:access) for(size_t j=1;j<q.size();++j) {
    vec3 d=q[j]-q[j-1],on=q[j-1]+d*sat(dot(d,p-q[j-1])/dot(d,d));
    float distance=len(flat(p-on));
    if(distance<best) {
      best=distance;
      points.assign(q.begin(),q.begin()+j);
      points.push_back(on);
    }
  }
  if(points.empty() || roadDistance(p.x,p.z)<10) return {};
  return points;
}
}

// Stable world registration and replay/presentation contract. Slots belong to stands,
// not traffic indices; hero.veh must never reference one. Body axes: +X nose, +Y up, +Z right.
enum FlightKind { FL_DODO, FL_CIVIL_HELI, FL_POLICE_HELI };
static constexpr int WEST_AIR_MAX=8;
struct FlightPose {
  vec3 p; quat q;
  float rotor=0;
  int8_t kind=-1;
  bool piloted=false;
};
struct FlightStand {
  FlightPose pose;
  vec3 home, v, normal{0,1,0};
  float heading=0, homeHeading=0, bank=0, pitch=0, speed=0, rpm=0, agl=0;
  bool landed=true, duty=false;
  void reset() {
    pose.p=home; heading=homeHeading; v={}; normal={0,1,0};
    speed=bank=pitch=rpm=agl=pose.rotor=0;
    landed=true; duty=pose.piloted=false; pose.q=qaxis({0,1,0},-heading);
  }
  bool rotorcraft() const { return pose.kind!=FL_DODO; }
  const char* name() const { return pose.kind==FL_DODO ? "Pip (light plane)" : pose.kind==FL_CIVIL_HELI ? "Glasswing (civil helicopter)" : "Air Four (police helicopter)"; }
};
static FlightStand westStands[WEST_AIR_MAX];
static int westPilot=-1;
static void (*westFlightPainter)(int,vec3,quat,float)=nullptr;
static void westFlightSpawn(int id,FlightKind kind,vec3 p,float yaw) {
  if(id<0 || id>=WEST_AIR_MAX || westStands[id].pose.kind>=0) return;
  auto &a=westStands[id]; a.home=p; a.homeHeading=yaw; a.pose.kind=kind; a.reset();
}
static void westFlightAirport() {
  westFlightSpawn(0,FL_DODO,{-3510,40,400},0);
  westFlightSpawn(1,FL_CIVIL_HELI,{-3420,40,330},0);
  westFlightSpawn(2,FL_POLICE_HELI,{-3370,40,330},0);
}
static bool westCanDispatch() {
  return westPilot<0 || westStands[westPilot].pose.kind!=FL_POLICE_HELI;
}
static void westDutyUpdate(bool active) {
  for(auto &a:westStands) if(a.pose.kind==FL_POLICE_HELI && !a.pose.piloted) {
    if(a.duty && !active) a.reset(); // the AI shift is over: unoccupied again at its own pad
    a.duty=active;
  }
}
static bool westFlightInput(const Input&,float);

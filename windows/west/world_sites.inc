// Bramble County. World axes +X east, +Y up, +Z south. At yaw zero the nose points east.
// Included after NJ_Y. Shared by terrain, the road graph, the map and activity overlays.
namespace west {
constexpr float seam = -1960, edge = -3900;
constexpr vec3 court{-2280,40,-620}, tennis{-2280,40,-606}, range{-3060,40,-590};
constexpr vec3 tees[] = {{-2520,40,-570},{-2590,40,-450},{-2450,40,-420}};
constexpr vec3 cups[] = {{-2600,40,-490},{-2470,40,-450},{-2500,40,-550}};
constexpr vec3 aircraft[] = {{-3510,40,400},{-3420,40,330},{-3370,40,330}};
constexpr vec3 pickup{-2270,40,-699}, monster{-3510,40,-202};
constexpr float scopes[] = {-580,-572,-564,-556,-540};
constexpr vec3 plate(int slot) { return {-3060.f + 3.f * (slot - 2), 41.5f, -610}; }
// Slots 0..4, west to east. westActivityArtistDraw consumes the activity packet.
// westAircraft(0 plane, 1 civilian, 2 police, position, attitude, rotorRadians)
// westProp(MB&,0 compact, 1 scatter, 2 carbine, 3 paint, 4 blaster) uses grip origin.
}

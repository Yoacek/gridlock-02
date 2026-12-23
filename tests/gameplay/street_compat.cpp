// GRIDLOCK '02 save compatibility. Synthetic copy of a canonical four-slot save,
// never a player's career. Exercises the shipping text encoder/decoder.
#define WinMain GridlockUnusedGuiEntry
#include "../../gridlock.cpp"
#include <cstdio>
static void require(bool yes, const char* message) {
  printf("%s %s\n",yes?"PASS":"FAIL",message);
  if (!yes) throw std::runtime_error(message);
}
int main() {
  try {
    const std::string old = R"career(GRIDLOCK 02 SAVE 1
# Written by the game while it runs. Lines it does not know are skipped; without this file it starts from the beginning.
jobs
cash 1267
seconds 14.5
rides
ride 0
murray 0
vesper_gone 0
murray_rang 0
guns 0 1 2 3
ammo 0 1 42 79
weapon 3
armor 0
tapes 1 6
jumps
races
spots
lap 0
wanted
hour 17.1013
score 0
combo 0
earned 0
meters 0 0 0 0
air 0
top 0
stolen 0
crashes 0
wrecks 0
busted 0
wiped_out 0
lessons
told 0 0 0 0 0 0 0 0 0 0
coach 0 0 0
pinned 0
pin 0 0
music 1
shake 1
invert 0
mouse 2
weather 0
radio_off 0
camera 0 0
end
)career";
    SaveData legacy;
    require(Saves::parse(old,legacy),"legacy pre-rifle save recognized");
    require(legacy.cash==1267 && legacy.tapes==66 && legacy.weapon==WP_SMG && legacy.ammo[WP_SMG]==79 &&
            legacy.guns==15 && legacy.ammo[WP_RIFLE]==0 && legacy.ammo[WP_RPG]==0,
            "original career values preserved, new items remain unowned");
    require(Saves::text(legacy)==old, "unchanged old career round-trips exactly (no false bad/save backup)");
    legacy.guns|=(1ULL<<WP_RIFLE)|(1ULL<<WP_RPG); legacy.ammo[WP_RIFLE]=62;legacy.ammo[WP_RPG]=3;legacy.weapon=WP_RPG;
    const auto fresh=Saves::text(legacy); SaveData read;require(Saves::parse(fresh,read),"new six-slot save recognized");
    require(read.weapon==WP_RPG && read.ammo[WP_RIFLE]==62 && read.ammo[WP_RPG]==3 && read.ammo[WP_SMG]==79 &&
            read.cash==1267 && read.tapes==66 && read.guns==63 && fresh==Saves::text(read),"new items round-trip without changing old progress");
    require(Saves::parse(old,read) && read.ammo[WP_RIFLE]==0 && read.ammo[WP_RPG]==0 &&
            read.guns==15 && read.weapon==WP_SMG,"reloading a four-slot save clears any newer reserves");
    return 0;
  } catch(const std::exception& e){fprintf(stderr,"FAIL %s\n",e.what());return 2;}
}

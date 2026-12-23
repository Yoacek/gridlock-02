# GRIDLOCK gameplay checks

`test-windows.cmd` builds and runs the traffic/taxi, pedestrian/car/police and vehicle-occupant fit regression fixtures using the same local LLVM-MinGW compiler as the Windows game. It creates a separate test profile under `build-windows/gameplay-tests` and does not open a window or read the player's save. These deterministic fixtures exercise the simulation; interactive Windows GPU tests were run separately.

Parking and city geometry use the same gameplay code in `gridlock.cpp`; test near the waterfront and dense New Jersey lots as well as the spawn block. Verify a takeaway car retains its identity when its parking tile streams out. The in-game Tab controls include the taxi passenger keys.

The occupant-fit fixture checks the player, live NPCs and simplified distant occupants against each enclosed vehicle's actual roof and glazing. It also checks vehicle roll, pitch and deformation.

For the cheat menu, run `python tests/gameplay/test-sandbox-windows.py` on Windows with the local compiler and a real OpenGL 4.1 driver. It copies the current game into a disposable build directory under `build-windows/sandbox-native-tests`, runs keyboard/mouse actions on a private desktop, and verifies gameplay effects plus byte-for-byte career protection after autosave/quit. Each run keeps its profile, log and screenshots there; it never uses the player's save. The shipping executable does not contain this test bridge.

## Street update regressions

* `door_transitions.cpp`: exercises the normal traffic, patrol, cab fare, bus and scooter transfer paths; checks matched visible endpoints, wardrobe, alternate doors, movement continuity and generation/replay ownership.
* `npc_reactions.cpp`: probes the visible poses of pedestrians and occupants; checks normal body hits, occlusion, a moving vs stationary disabled driver, passengers and crowd/police reactions.
* `street_compat.cpp`: reads and writes a real legacy-format four-slot career in a disposable profile, verifies its original serialized values (including byte identity), then checks the extended six-slot round trip.
* `python tests/gameplay/test-arsenal-windows.py`: checks actual native key bindings, early/late arcade effects, reserves, and shop purchases on a private Windows OpenGL desktop; exports the code-built model from two views and catches regression in held art. The test only uses its own profile.
* `cast_reactions.cpp`: checks named actors, mission retry, fare payment, crossing poses, host reappearance and story progression.

## Street response regressions

The headless runner includes street_sound, cast_sound and hit_marks: incidental gunfire, driver and crowd choices, mission actor continuity, injury-only marks, expiry and option isolation. On Windows with OpenGL 4.1, run **python tests/gameplay/test-arsenal-windows.py --visual** and **python tests/gameplay/test-hit-marks-windows.py** for native scene and effects checks. Both run on private desktops using isolated saves.

The officer_falls and civilian_falls checks cover animation-to-physics handoff, fall continuity, congestion and door transitions. Native versions can be launched with **python tests/gameplay/test-officer-falls-windows.py** and **python tests/gameplay/test-civilian-falls-windows.py**.

Yellow Shift regressions: yellow_shift.cpp covers driver shifts, passengers, routes, personalities, events and one-time fare payments; traffic_roles.cpp covers routine alighting, motorist reactions, pursuit roles and squad reboarding; cab_cinema.cpp covers passenger-only view/mix lifetimes and an offline mixer comparison; windows-frame-clock-test.cpp checks variable refresh/elapsed-time accounting.


## Cider Vale native camera checks

For a repeatable visual comparison, use a throwaway Windows profile. This example starts a child process with its own local data folder, renders the real game and leaves the images in that folder. Press Enter at the title, let the sequence finish and exit normally. The regular launcher disables this mode.

```powershell
$job = Join-Path $PWD ("build-windows/GridlockQA-" + [guid]::NewGuid())
$profileDir = New-Item -ItemType Directory -Path (Join-Path $job "GRIDLOCK 02") -Force
Copy-Item tests/gameplay/vale-views.txt (Join-Path $profileDir.FullName "frames.txt")
$game = [Diagnostics.ProcessStartInfo]::new((Resolve-Path build-windows/Gridlock02.exe).Path)
$game.UseShellExecute = $false
$game.EnvironmentVariables["LOCALAPPDATA"] = $job
$game.EnvironmentVariables["GRIDLOCK_SURVEY"] = "1"
[Diagnostics.Process]::Start($game)
```

Each line contains world x, z, heading in radians, hour, eye xyz, look-at xyz, frame count and wanted level. A negative hour preserves the ongoing session. A zero eye keeps the gameplay camera. The last two pairs are a quiet street and a five-star dispatch on the same street. Discard the opening frame, which can still be applying the career start.

Shots are raw RGBA8, bottom row first. The log columns are image index, width, height, game time, hero xyz, vehicle slot, selected weapon, heat, ordinary pool count, dispatch pool count, activity, points, rival, rally, aircraft, grounded and mean time in milliseconds spent submitting a game frame. This last number excludes the first four frames of each view, readback, swap and inactive-window sleep. It does not measure GPU completion or player-visible FPS.

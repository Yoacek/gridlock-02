# GRIDLOCK gameplay checks

`west_flight.cpp` checks both helicopter kinds, the light plane, physical boarding and exit, bank direction, clearance, replay poses, and the hands-off between the police pad and the original Air Four AI. The default headless course is independent of map art. Once the western map is present, also run `build-windows\gameplay-tests\west_flight.exe --airport` to test the three shipping stands, runway roll, landings and walkable exits against the actual near-tile solids. Neither mode opens a window or uses a save.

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

## Street Kit and waypoint regressions

* Build and run `tests/gameplay/street-kit-check.cpp` with C++17 for the GPU-free tests: all slot angles and boundaries, modal holds and cancels, controller unplug, the waypoint priority/units, and compatible reserve serialization widths.
* Run `python tests/gameplay/test-street-kit-windows.py` with LLVM-MinGW and OpenGL 4.1 for native key input, reserve/ownership save roundtrips, actual Sal stock/refills, no underlying fire on a wheel click, and captures of the wheel and waypoint badge. This uses a private desktop and a separate save profile.

### Vehicle population budgets

`traffic_budgets.cpp` uses the real map, traffic, physics, dispatcher and in-memory replay writer. The seeded `quota` mode saturates ordinary bodies, then reaches 12 pursuit units through the normal dispatch call without recycling any street generation. It fills the remaining law reserve, verifies that neither pool can borrow a slot, exercises a taken cruiser and arrest/cool-off, and checks reuse by generation. Dispatched poses are held during this saturation phase so changing road conditions cannot mask quota exhaustion. The `refill` mode runs the live traffic loop at zero and five stars without staged road obstructions, and `transfer` tests the same-car handoff from traffic to law and back, plus mission gang separation.

Run `build-windows/gameplay-tests/traffic_budgets.exe timing` for repeated native CPU-side samples (no window). It reports wall time per fixed simulation tick, including traffic, parking, pursuit AI, vehicle physics and replay snapshots. For an A/B, copy the reference revision’s `gridlock.cpp` into an ignored directory such as `build-windows/baseline`, then build this same fixture with the normal compiler flags plus `-DGRIDLOCK_TRAFFIC_BASELINE -I build-windows/baseline -I .`. Run the executables sequentially on the same machine. This is not a GPU frame-rate measurement.

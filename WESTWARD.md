# GRIDLOCK ’02 • Cider Vale

Start the branch with **play-vale.cmd** on Windows. The launcher runs the normal **build-windows/Gridlock02.exe** and isolates progress and graphics in **build-windows/vale-player/GRIDLOCK 02**. A new checkout starts with an empty profile. To continue a career, put copies of save.txt and graphics.txt there before first launch. Opening the executable directly uses your usual player profile. Older builds can discard new inventory entries when saving.

Build with **build-windows.cmd** as described in [WINDOWS.md](WINDOWS.md). The single C++ translation unit includes the procedural artwork and gameplay code in [vale](vale). Keep the source tree together.

## Head west

Cross the Hudson bridge and continue straight through Palisade Heights to Foundry Street. Highwood Avenue, Liberty Place and Pershing Road are the other connections. Use **M** to set a pin. The readout next to the radar shows straight-line distance to the current job, falling back to the pin. Hail a cab with **H** for Foundry Street, Kite Field, Ida Links or Fox Ridge.

* The racquet club is southeast of the Foundry shops, between Chapel Row and Mill Street. Compare the Tamarack S pickup and the original Tamarack XL in the west car park.
* Take Orchard Street to the dairy farms. The Ridge Runner is parked beside a red barn between Liberty Place and Meadow Lane.
* Follow Mill Street west for Bullseye, Sal’s second location and Ida Links. The airport is one road north of the clubhouse.
* South of Pershing Road, take East Shore to the boathouse trail. Follow the spillway and Pine Switch up to Skyline Drive for the overlook. The paths on the map are foot trails.

## Controls

| Activity | Controls |
| --- | --- |
| Tennis | Walk onto the court and press **E**. **A/D** move and direct a shot. **Space** or click serves and returns. Reach the ring and time your swing in the green zone. Hold **W** for a centre return. Win four points by two. |
| Ida Links | Press **E** near the first tee. Aim with the mouse or **A/D**, hold **Shift** for fine adjustment and cycle clubs with **W/S**. Hold **Space** or the mouse button to charge, then release. The marker on the meter shows the cup distance. Allow for bounce and roll. |
| Bullseye | **E** at the counter. Mouse or **WASD** moves the reticle. Click or press **Space**. Consecutive hits build a streak during the 45-second round. |
| Viewers | **E** costs $1 at the Palisade Heights promenade or Fox Ridge. Mouse or **A/D/Q/E** pans and **W/S** zooms. |
| Finish | **X** leaves an activity. **Enter** replays a finished game. |
| Aircraft | Walk up and press **F**. Use **W/S** for speed, **A/D** to turn, **Space** to climb and **Shift** to descend. The Kite needs about 45 mph to lift off. Mouse orbits, **C** recentres and **M** opens the map. Land and stop to exit with **F**. |
| Inventory | On foot, hold **I**, point the mouse at a sector or tap **A/D**, then release **I**. **X** cancels. **1–6** still select the original items. Sal’s sells the Marshal, Coach and Turbine. The **F2** full-kit cheat uses the existing sandbox. |

The old helicopter locations at the Midtown heliport, waterfront and carrier use the flyable models. Metro Air has a berth at the heliport and at Kite Field. Police pursuit uses the same model with its own AI. Parked aircraft locations, flights and sports rounds last for the current session.

## Implementation notes

The 87 road sections join the original lane graph. Terrain, tyre contact and ball height use the same triangle interpolation. The traffic budget retains 560 agents and 72 full vehicle slots for ordinary traffic, lots and jobs. Dispatch has 14 extra slots. Time, distance, congestion and available space still affect the number of cars.

The first six inventory IDs are unchanged. IDs 6–10 are reserved for the earlier county branch. Their ownership and reserves can round-trip through the new reader, and a retired equipped item falls back to fists. The new slots are 11–13. A four-slot save with no newer ammunition keeps its short ammunition row.
# GRIDLOCK '02 on Windows

Double-click **build-windows/Gridlock02.exe**. This native x64 build runs the original C++ game and needs no separately installed engine or assets. An OpenGL 4.1 core-capable graphics driver is required; Microsoft's generic fallback OpenGL driver is insufficient.

**To play:** Enter to select, W/A/S/D or arrow keys to move, mouse to look, G to toggle the board, Space for an ollie/jump, F to enter/exit vehicles. Tab shows the game's controls, Esc or P pauses, F11 or Alt+Enter toggles fullscreen. The player can also use the title and pause menus with the mouse.

**3D resolution:** From the title or pause menu, open **Options**. **Auto** keeps the original performance tuning; **Performance (50%)**, **Balanced (75%)**, **Sharp (90%)**, and **Native (100%)** follow the current window or fullscreen size. The HUD and menus always use full resolution. The options panel shows the actual world and UI dimensions. If the GPU cannot allocate the requested buffers, the renderer temporarily uses fewer world pixels without changing your preference. The setting is saved immediately to graphics.txt, separately from your game progress.

## Taxi and street gameplay

**Call a yellow cab:** In free roam, get off your board with **G**, walk to a street and press **H**. Your skater raises a hand and waves. Dispatch looks for the nearest vacant, working NPC taxi that can actually get to your curb by road, not just the closest dot in a straight line. If none can reach you, a new NPC cab can enter traffic out of view. Look for its marker and flashing lights. When it stops, stand near the curbside rear door and press **H**. The player walks up, opens the door and ducks into the back seat. **F** is still the separate take/drive action.

**Choose a destination:** On the checkerboard meter, **A/D** (or arrows) cycle landmarks and your map pin. Press **Enter** to accept the distance-based quote. To set a pin, open the city map with **M**, choose a location and press **Enter**. Watch the ride, change cameras with **C**, or press **Space** to skip to the booked destination for the same fare.

**Change of plans:** **X** cancels a hail, boarding or the destination menu for free. While riding, **X** asks the driver to pull over at a safe curb. You stay seated until the cab stops; on a bridge it keeps going until a legal exit. You pay only the portion of the fare you've ridden, rounded to whole dollars and never more than the quote. If the driver becomes unavailable, an interrupted trip costs nothing. Drivers won't take fares during other active jobs or while you're wanted; the optional opening skate lesson can wait.

**Drive a cab for money (Yellow Shift):** Take the driver's seat in a working, empty yellow cab; wait until you have no wanted stars and you're not on another job. Press **E** to clock in. Look for an arrow over a pedestrian: **Enter** takes the call; **X** passes. Stop beside the rider, leave room for their rear door and wait until they are seated. Open **M** for the route. Stop inside the destination ring to receive a fare and possible tip. **E** goes off duty; a rider already aboard must be released safely. Mid-shift progress is not a paid fare.

Listen to the portrait on the meter: the record collector dislikes hard braking, the courier hates idling, the sightseer prefers a smooth ride, and the thrill seeker gets bored creeping through town. Even the thrill seeker minds a smashed cab. Some riders offer optional extras: a birthday horn signal, a rolling Polaroid, or an alternate venue. The meter shows the exact request and its bonus. Let a fed-up rider out safely; they won't pay.

**Cinematic back seat:** As a *passenger* on a ride, press **Y** to sit inside the cab. Move the mouse to look around; **B** cycles the cab radio. **Y** returns to the exterior view; **C** changes the ordinary camera. **X** still asks for the next safe stop, and **Space** still skips. Letterboxing and quieter street audio are local to the cabin view; your normal music and camera settings are restored.

**Traffic and pursuit:** A routine cab drop-off is calm. Under stress most civilian motorists stay at the wheel, though a few may abandon a stopped car. Cruisers divide between following and blocking; if you drive away after officers dismount, they can board their original car again. These changes do not give searching units your hidden position.

**Five-star traffic:** Police reinforcements have their own vehicle reserve. The ordinary streets keep the same traffic and parking capacity; five stars can dispatch up to twelve pursuing units where roads and visibility allow, plus spare reserve space for stops and roadblocks. Fresh police units do not remove civilian cars to make room. Traffic still responds to sirens and blocked lanes, and police still retire once they leave the area.

**Window timing:** The Windows host uses the current display's refresh rate for presentation timing instead of assuming 60 Hz. This does not change your chosen 3D resolution, guarantee a particular FPS, or alter the fixed-rate driving physics.

**City limits and parked cars:** Marked construction barriers, fences and river markers separate the playable streets from background scenery. Parking lots and driveways now use the same enterable vehicle system as curbside parking. Walk up to a parked car and press **F** to drive it.

**Street reactions:** Bystanders react to nearby shots and damage to vehicles; occupants can react even if the body of their car is what was hit. A shot that hits the visible driver can injure or stop the driver instead of only damaging glass. Police investigate reports and keep searching around their last sighting longer. The wanted HUD now distinguishes an active chase from a search.

**Seating:** The skater and traffic occupants sit beneath each enclosed vehicle's own roof, including in the lower-detail traffic models.

## Street Kit and minimap distances

**On foot**, hold **I** to open the Street Kit wheel. Point with the mouse or use **A/D** to cycle owned items. Release **I**, click, or press **Enter** to equip; **Esc** or right-click cancels. On an XInput controller, hold **LB**, point with the **right stick**, then release **LB** or press **A**; **B** cancels. **1–6** still select the six original slots. The wheel stays out of driving, cab rides, skate tricks, cutscenes, and menus.

At **Sal's Surplus**, stand by the **bat counter** and cycle arcade stock with **L**. Press **E** to buy an item or refill its charges. Use **J** or left-click to use a selected gadget. Glimmer Pop's confetti briefly staggers nearby characters; Snowday slows characters ahead and restores your stamina; Taffy Relay springs back the nearest character ahead and briefly boosts your sprint; Neon Stencil traces your steps in light, and Kite Signal leaves a temporary sky lantern. **F2 > All weapons** includes these gadgets in the sandbox.

The minimap badge gives straight-line distance to the active mission waypoint, or to your personal pink pin when no mission waypoint is active. It switches from meters to kilometers and disappears when neither exists.

## Cheats (single-player sandbox)

Press **F2** while playing, or **Esc â†’ Cheats**. Use **W/S** or **Up/Down** to select; **Enter** or a click applies the selected item. **A/D** or **Left/Right** sets wanted stars. **F2** goes straight back to play; **Esc** goes back.

- **All weapons:** grants the bat, pistol, SMG, Switchback rifle and Comet RPG, with ammunition. On foot use **1** fists, **2** bat, **3** pistol, **4** SMG, **5** rifle or **6** RPG; **G** gets off the board.
- **Infinite ammo**, **God mode** and **Infinite stamina** toggle on/off. Infinite ammo works even at zero reserve without changing it. God mode blocks player damage, not arrest or mission rules.
- **Refill health & armor**, **Add $1,000**, **Wanted level (0â€“5)** and **Clear wanted** are immediate actions.

Opening the menu does not change anything. The first cheat asks for confirmation. It protects the normal career checkpoint; after that, no sandbox progress or cheats are written to the career save. Restart and choose Continue to return to normal play.

## Street update

**Two new items:** In a normal career, walk up to the second display at **Salâ€™s Surplus** and use **E** to buy the Switchback rifle ($2,200) or Comet RPG ($4,000). To try them immediately, use **F2 â†’ All weapons**, confirm sandbox mode, then **F2** to resume. On foot, hold **left click** or **J** with the Switchback for repeat fire; tap with the Comet to launch a visible arcade projectile. It bursts on contact. Weapons, HUD art and effects are built by the game from code.

**People and vehicles:** Occupants now reach, duck and pass through the correct vehicle door using the player's entry/exit poses; two-wheelers use a mount/dismount instead. Watch a patrol partner use the opposite door or bus riders file out. Their outfits stay consistent across the handoff.

A direct game hit to the visible head of a target defeats that NPC in one hit; body hits still use the ordinary damage rules, and solid cover still blocks hits. Use normal mouse free-aim for a head hit; Q lock-on aims at the torso. A moving car whose driver is disabled can steer off course and sound its horn as it coasts to a stop. A car already at rest stays put; hitting only a passenger doesn't disable its driver.

## Street sound and effects

A shot from the player, a police officer or a gang member is heard by nearby NPCs; not everybody reacts the same way. On foot some flee and some take cover. Civilian drivers usually escape in their vehicle and may ignore a traffic light. On-duty police and booked passenger taxis keep their jobs. Characters on a mission can react without forgetting where they were headed. NPC fire alone does not give the skater a wanted level.

**Fictional weapon effects:** The Switchback now sits against both hands. The Comet has a launch pulse, a follow-through pose and a distinct flash, sound and smoke at impact. The controls haven't changed: **5** for the Switchback, **6** for the Comet, **left click** or **J** on foot to use the selected item.

**Blood effects:** Actual character damage leaves stylized flecks and fading marks on nearby surfaces. An empty car or an ordinary wall hit doesn't produce blood. Use **Esc > Options > Blood effects** to turn the visuals off without changing combat or your career save.

When a character falls, the game carries the visible pose into the fall rather than jumping to a preset lying pose. A person already buckled into a vehicle stays in their seat.

## Rebuild

The tested portable compiler is [LLVM-MinGW 20261215, x86-64 UCRT](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215). On this PC it is already unpacked under **.windows-tools**; double-click **build-windows.cmd** (close the running game first). No administrator access needed. From another PC:

1. Download `llvm-mingw-20261215-ucrt-x86_64.zip` from the linked official release. Its SHA-256 is `3a8a99a53ba23f48e8f9c41214e3170a97aeb1b0b7d9dd2eb4e2c514669a2797`.
2. Extract into `.windows-tools` in the repository so the executable is at `.windows-tools\llvm-mingw-20261215-ucrt-x86_64\bin\clang++.exe`. Alternatively set `GRIDLOCK_CXX` to an absolute path to a compatible LLVM-MinGW targeting x86-64.
3. Run `build-windows.cmd`, then `build-windows\Gridlock02.exe`. The output is statically linked against the compiler's runtime and uses system Windows DLLs.

## Platform differences

Win32/WGL supplies the window, raw mouse, keyboard and OpenGL context. GDI+ draws the original procedural atlas and signs; installed Windows fonts approximate Apple's font families. The game's own audio mixer feeds stereo PCM to Windows waveOut. Saves, options and the startup log are in `%LOCALAPPDATA%\GRIDLOCK 02`. The macOS code path is retained.

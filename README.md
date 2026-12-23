# GRIDLOCK '02

New York City, fall 2002. Skate through Hell’s Kitchen, take a cab through Midtown, or cross the bridge into New Jersey. There are twelve jobs to play through and a whole city to explore between them.

<p align="center">
  <a href="hells-kitchen.jpg"><img src="hells-kitchen.jpg" width="49%" alt="Skating toward a block party in Hell’s Kitchen"></a>
  <a href="midtown.jpg"><img src="midtown.jpg" width="49%" alt="Driving a yellow cab through Midtown at dusk"></a>
</p>

This is the game from Bijan Bowen’s Claude Opus 5.6 test. The entire game lives in [`gridlock.cpp`](gridlock.cpp). It generates the streets, vehicles, people, sound effects and music at startup.

## Take the west road

Cross the Hudson Bridge from Manhattan and keep going west through Bridge Plaza. **Cider Pike** leads into **Bramble County**. Follow the country loop back via Kingfisher Road, or open **M** and pin a stop. The minimap shows distance to the active mission or, otherwise, your personal pin.

| Stop | What to do |
| --- | --- |
| Cider Court | Walk to the court entrance, press **E**, then **Enter**. Move with **WASD**; **Space** serves or swings. First to five wins against the club pro. |
| Quarry Links | Start beside the first tee. Aim with **A/D**, change club with **W/S**, then hold and release **Space** for power. Play all three holes for a card. |
| Tin Can Alley | Enter the 30-second paint-plate round. Aim with the mouse, then click or press **Space**. No inventory ammunition is required. |
| Hudson Lookout | The five blue binoculars on the Jersey cliff look back over Manhattan. **E** previews, **Enter** spends **$1**, **Q/V** zoom, and **X** leaves. |
| Kingfisher Field | **F** boards a parked aircraft. In the small plane, hold **W** to gather runway speed; **Space** lifts or climbs. In a helicopter, **Space** lifts and releasing the controls hovers. **A/D** turns, **Shift** descends, and **F** exits once safely stopped on the ground. |

A farm pickup works the cider loading area. For the monster truck, look around the old fairgrounds. On foot, hold **I** for the radial inventory (controller: **LB**). Release to equip, or cancel with **Esc**. Sal's Surplus sells the five new arcade gadgets; the existing six quick slots remain available. **Tab** opens the full controls.

There is no new traffic-density setting. Civilian traffic keeps its own 72 physical vehicle places; dispatched law vehicles have a separate 18-place budget. Existing careers still load.

## Run it on Windows

Open **build-windows/Gridlock02.exe** in the local Windows build. See [the Windows guide](WINDOWS.md) for graphics settings, rebuilding and the new city gameplay.

**H** on foot signals the nearest available yellow cab by road. Press **H** beside its rear passenger door and your skater climbs in. **A/D** chooses a landmark or map pin; **Enter** accepts the quote. Watch, press **Space** to skip to the destination, or **X** during the ride to ask for the next safe curb and pay only for distance ridden. **F** is still for driving.

## Run it on macOS

You’ll need Apple’s Command Line Tools. If you don’t have them, run `xcode-select --install` in Terminal first.

Choose **Code → Download ZIP**, unzip the folder, then open Terminal in the folder containing `gridlock.cpp` and run

```sh
clang++ -std=c++17 -O2 gridlock.cpp -o gridlock \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
./gridlock
```

The game uses macOS frameworks and needs no extra assets or libraries.

## First ride

Press **G** to grab your skateboard, **W** to push and **Space** to ollie. Land a trick or wreck a car, then hit **Z** to watch the replay.

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move or steer |
| Mouse | Look around |
| F | Get in or out of a vehicle |
| G | Get on or off the skateboard |
| Space | Jump, ollie, hop or use the handbrake |
| Shift | Sprint, manual or wheelie |
| E | Talk, buy something or answer the phone |
| M | Open the city map |
| Z | Replay the last trick, stunt or crash |
| Tab | Show all controls |
| Esc | Pause |
| F2 | Cheat menu (also under Pause) |

Progress is saved in `~/Library/Application Support/GRIDLOCK 02/save.txt`.

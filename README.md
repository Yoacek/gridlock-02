# GRIDLOCK '02

New York City, fall 2002. Skate through Hell’s Kitchen, take a cab through Midtown, or cross the bridge into New Jersey. There are twelve jobs to play through and a whole city to explore between them.

<p align="center">
  <a href="hells-kitchen.jpg"><img src="hells-kitchen.jpg" width="49%" alt="Skating toward a block party in Hell’s Kitchen"></a>
  <a href="midtown.jpg"><img src="midtown.jpg" width="49%" alt="Driving a yellow cab through Midtown at dusk"></a>
</p>

This is the game from Bijan Bowen’s Claude Opus 5.6 test. The game builds from [`gridlock.cpp`](gridlock.cpp) and its game-native includes in [`vale`](vale). It generates the streets, vehicles, people, sound effects and music at startup.

## Cider Vale development branch

After building, start **play-vale.cmd** to keep this branch’s progress separate from the installed game. See the [county guide and controls](WESTWARD.md).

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

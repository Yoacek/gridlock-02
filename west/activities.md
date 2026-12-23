# Bramble County recreation

Walk to the labeled venue and press **E** (step off a board with **G** first).
**Enter** starts the round; **X** or **Escape** leaves at any time. The river
viewer shows the price before accepting. A failed or declined admission costs
nothing; accepting costs $1 for the entire uninterrupted session.

- **Cider Court:** first to five points. Service changes every two points.
  WASD move, Space serve/swing; Q, T, V select left, center or right. Try
  placing the ball away from the pro after drawing them across the court.
- **Quarry Links:** finish three distinct fairways. A/D aim, W/S change club,
  T face the cup. Hold Space to build power and release to hit. The displayed
  distance is an estimate on level grass, not a guaranteed landing point.
  The ball flies, bounces and rolls; out-of-bounds adds one penalty stroke.
  Nine strokes ends a hole, and a pickup disqualifies a card from the best
  record. Press Enter to advance to the next tee after finishing a hole.
- **Tin Can Alley:** the lit plate stays up for 1.65 seconds. Mouse or WASD
  aims; click or Space throws paint. A miss or timeout ends the streak. A
  30-second round records the best completed score. No inventory ammunition,
  combat or police events are used.
- **Hudson Lookout:** all five viewers look across the river. Mouse or WASD
  pans, Q zooms in, V zooms out. No second charge for changing magnification.

The standard career file gains an optional `county_recreation` line only
after earning a record. In-flight balls and partial rounds are not persisted.
Normal save/sandbox rules apply.

## Model and rendering handoff

The actual venue positions come from the west-world artist's supplied layout,
adapted once by `westAuthoredVenues` in `activities_contract.inc`. The draw
integration in `activities_game.inc` automatically includes a sibling
`world_activity_draw.inc` when present and registers that file's
`static void westActivityArtistDraw(MB&,const WestActivityVisual&)`.
Actor positions are feet, and all positions are world metres. Telescope
origin is the eyepiece; positive yaw goes from +X toward +Z. Range target
positions are centers, not bases; only visible plates are hittable. The
tennis singles sidelines are ±4.12 m; the authored doubles court and net span
more width. The underlying player/camera remain at the entrance; the activity
camera and actor poses belong only to the current session.

Run `tests\gameplay\west-activities-windows.cmd` from the isolated worktree.
Use `--world` on the integrated branch to require artist registration and
exercise real terrain alignment. Both modes are headless. If the compiler
lives in a different checkout set `GRIDLOCK_CXX` to its full path. The
fixture stores everything under the ignored `build-windows\west-activity-qa` folder.

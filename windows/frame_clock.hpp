#pragma once
#include <algorithm>
#include <cmath>

// The chassis, camera, animated world and audio all sample the same display-time
// clock. Snap tiny scheduling noise to real display beats, not a hardcoded 60 Hz.
// 'sample' is absolute: any snapped fraction is paid back on the very next
// unsnapped frame, so variable refresh and missed vblanks never accumulate drift.
struct DriveFrameClock {
  double last = 0., sample = 0.;
  bool started = false;
  float step(double now, double hz) {
    const double period = 1. / (hz >= 24. && hz <= 500. ? hz : 60.);
    if (!started || now < last) { started = true; last = sample = now; return float(period); }
    const double elapsed = now - last;
    last = now;
    if (elapsed > .05) { sample = now; return .05f; } // existing pause/debugger safety cap
    const double delta = std::max(0., now - sample);
    const double beats = std::round(delta / period);
    const double ideal = beats * period;
    const bool locked = beats >= 1. && ideal <= .05 && std::abs(delta - ideal) <= std::min(.00075, .095 * period);
    const double dt = locked ? ideal : std::min(delta, .05);
    sample += dt; // stay monotonic even if a snapped sample leads the next timestamp
    return float(dt);
  }
};

#include "../../windows/frame_clock.hpp"
#include <cassert>
#include <cstdio>

int main() {
  constexpr double hz = 165., beat = 1. / hz;
  DriveFrameClock c;
  assert(std::abs(c.step(0., hz) - beat) < 1e-8);
  constexpr int gaps[] = {1, 1, 2, 1, 3, 2, 1, 4};
  constexpr double jitter[] = {.00023, -.00044, .00050, .0000, -.00031, .00007, .00038, -.00049};
  double ideal = 0., accumulated = 0., most = 0.;
  for (int i = 0; i < 8000; ++i) {
    const int gap = gaps[i % 8];
    ideal += beat * gap;
    const double now = ideal + jitter[i % 8];
    const float dt = c.step(now, hz);
    assert(std::abs(dt - beat * gap) < 1e-8);
    accumulated += dt;
    most = std::max(most, std::abs(accumulated - now));
    assert(most < .00051);
  }
  std::printf("165 Hz, 8000 mixed 1/2/3/4-beat frames: max elapsed error %.3f ms\n", most * 1000.);

  // Repeated same-timestamp frames just after an early snap must not move
  // the sample time backwards; non-vblank and mixed monitor rates must not drift.
  constexpr double variable[] = {beat - .0003, 0., .00001, .00314, .02555, .01362, .006, .00002, .04322, .02424};
  c = DriveFrameClock{};
  accumulated = 0.;
  double now = 0.;
  c.step(now, hz);
  most = 0.;
  for (int i = 0; i < 8000; ++i) {
    now += variable[i % 10];
    const double refresh = i < 4000 ? hz : i < 5000 ? 144. : 59.;
    const float dt = c.step(now, refresh);
    assert(dt >= 0. && dt <= .05f);
    accumulated += dt;
    most = std::max(most, std::abs(accumulated - now));
    assert(most < .000753);
  }
  std::printf("8000 variable, repeated-timestamp and monitor-switch frames: max elapsed error %.3f ms\n", most * 1000.);
  assert(std::abs(c.step(now + .5, hz) - .05f) < 1e-8);
  assert(std::abs(c.step(now + .5 + beat, hz) - beat) < 1e-8);
  assert(std::abs(c.step(1., hz) - beat) < 1e-8);
  DriveFrameClock legacyFallback;
  assert(std::abs(legacyFallback.step(50., 0.) - 1. / 60.) < 1e-8);
  std::puts("Long-pause clamp, resumed cadence, backward timer and fallback refresh: PASS");
}

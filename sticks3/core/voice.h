#pragma once

#include <M5Unified.h>

#include "sound.h"

// Listening to a sung note through the stick's microphone. The microphone and the speaker share one audio chip, so
// listening turns the speaker off until stop(). Nothing is recorded or kept: each 64 ms of sound is only measured for
// its loudness and its pitch, then overwritten.
//
// The pitch comes from the YIN method (de Cheveigné & Kawahara, 2002): find the shortest delay at which the sound
// best matches itself; the sound repeats at that period.

extern Sound sound;

namespace voice {

const int RATE = 16000, LEN = 1024;               // 64 ms windows
const int MIN_TAU = RATE / 1100, MAX_TAU = RATE / 80;  // voices from about 80 to 1100 Hz
const int QUIET = 250;                            // below this loudness (RMS) nobody is singing

inline int16_t buffers[3][LEN];
inline uint32_t queued = 0;
inline bool on = false;
inline float pitch = 0;  // Hz of the latest window, 0 when nothing clear is sung
inline int level = 0;    // its loudness (RMS)

// The pitch of one window, or 0.
inline float detect(const int16_t *x) {
  int64_t power = 0;
  for (int i = 0; i < LEN; i++) power += (int32_t)x[i] * x[i];
  level = sqrtf((float)(power / LEN));
  if (level < QUIET) return 0;
  // Cumulative mean normalised difference, for each delay tau.
  static float d[MAX_TAU + 1];
  const int width = LEN - MAX_TAU;
  float running = 0;
  d[0] = 1;
  for (int tau = 1; tau <= MAX_TAU; tau++) {
    float sum = 0;
    for (int j = 0; j < width; j++) {
      float diff = x[j] - x[j + tau];
      sum += diff * diff;
    }
    running += sum;
    d[tau] = running > 0 ? sum * tau / running : 1;
  }
  // The first dip under the threshold, followed down to its bottom.
  int best = 0;
  for (int tau = MIN_TAU; tau < MAX_TAU; tau++)
    if (d[tau] < 0.15f) {
      while (tau + 1 < MAX_TAU && d[tau + 1] < d[tau]) tau++;
      best = tau;
      break;
    }
  if (!best) return 0;
  // Between samples: fit a parabola through the bottom and its neighbours.
  float a = d[best - 1], b = d[best], c = d[best + 1], shift = (a - c) / (2 * (a - 2 * b + c));
  return RATE / (best + (fabsf(shift) < 1 ? shift : 0));
}

inline bool failed = false;  // the microphone wouldn't start or stopped taking sound

inline void stop() {
  if (!on) return;
  M5.Mic.end();
  on = false, pitch = 0;
  sound.muted = false;
  sound.begin(sound.volume);
}

// Hands the audio chip from the speaker to the microphone; false (speaker back on) when the microphone won't start.
inline bool start() {
  if (on) return true;
  sound.stop();
  sound.muted = true;
  M5.Speaker.end();
  on = true, queued = 0, pitch = 0, level = 0, failed = false;
  if (!M5.Mic.begin()) failed = true, stop();
  return !failed;
}

// Keeps two windows queued with the microphone; each time a new one is queued, the one queued two before it is full.
inline void update() {
  if (!on) return;
#ifdef SIM
  if (const int16_t *hummed = sim::hum(LEN, RATE)) {  // the simulator's hum key, instead of the microphone
    pitch = detect(hummed);
    return;
  }
#endif
  while (M5.Mic.isRecording() < 2) {
    if (!M5.Mic.record(buffers[queued % 3], LEN, RATE)) {
      failed = true;
      return;
    }
    queued++;
    if (queued >= 3) pitch = detect(buffers[(queued - 3) % 3]);
  }
}

// How many semitones `hz` is from `target`, in any octave: -6 .. 6, negative when it's too low.
inline float semitonesOff(float hz, float target) {
  float s = fmodf(12 * log2f(hz / target), 12);
  if (s > 6) s -= 12;
  if (s < -6) s += 12;
  return s;
}

}  // namespace voice

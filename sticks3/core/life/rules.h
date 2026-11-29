#pragma once

#include <stdint.h>

struct Pet;
namespace m5gfx { class M5Canvas; }

namespace life {

constexpr float PER_HOUR = 1 / 60.0f;
constexpr float KEEP_EGG_VALUE = -1;  // leave the saved value alone when hatching

// A minute can cross bedtime: some needs use the old sleep state, others the new one.
enum Decay { BEFORE_SLEEP, AFTER_SLEEP, BY_HOOK };
struct Need {
  const char *name;
  void (*icon)(m5gfx::M5Canvas &c, int x, int y, uint16_t color);
  uint16_t color;
  float Pet::*field;  // the need's value in memory
  float start;
  Decay decay;
  struct { float awake, asleep; } drops;
  float lowBelow;
  struct { float below, perHour; bool (*alsoWhen)(const Pet &) = nullptr; } hurt;
  struct { float below, resetAbove; } mistake;

  float drop(bool asleep) const { return asleep ? drops.asleep : drops.awake; }
  bool low(const Pet &p) const;
};

struct MoodInfo {
  uint8_t id;  // the pet defines what this number means
  const char *text;
};

struct MoodRule {
  MoodInfo mood;
  const Need *need = nullptr;
  bool (*when)(const Pet &) = nullptr;
};

enum MistakeKind { LOW_NEED, SICKNESS };
struct MistakeRule {
  MistakeKind kind;
  const Need *need = nullptr;  // required for LOW_NEED
};

struct AgeStage {
  const char *name;
  float startDay;
};

struct AdultForm {
  const char *name;
  const char *shortName;
  float minCare;
  int maxMistakes = -1;  // -1 means any number
};

struct Rules {
  const Need *needs;
  int needCount;
  const MoodRule *moods;  // first matching condition wins
  int moodCount;
  const MoodInfo &fallbackMood;
  const AgeStage *stages;  // unhatched first and adult last, in saved stage order
  int stageCount;  // at least two: unhatched and a living stage
  // Optional. Slot 0 is reserved for the plain adult (e.g. an old save); selection tests slots 1 onward.
  // List earned forms in priority order; the last is the fallback if none match.
  const AdultForm *forms;
  int formCount;
  const Need *const *hurts;
  int hurtCount;
  const MistakeRule *mistakes;  // in saved bit order
  int mistakeCount;
  float Pet::*const *care;  // at least one value; averaged in this order
  int careCount;
  void (*onHatch)(Pet &) = nullptr;
  void (*sleepMinute)(Pet &, uint32_t t) = nullptr;
  void (*extraMinute)(Pet &) = nullptr;
  void (*healthMinute)(Pet &) = nullptr;  // after this minute's health change, before sickness is decided
};

const MoodInfo &mood(const Pet &p, const Rules &rules);
void hatch(Pet &p, uint32_t now, const Rules &rules);
uint8_t catchUp(Pet &p, uint32_t now, const Rules &rules);
void checkHealth(Pet &p);
float ageDays(const Pet &p, uint32_t now);
float careScore(const Pet &p);
uint8_t likelyForm(const Pet &p, const Rules &rules);
float stageEnd(const Pet &p, const Rules &rules);
const char *stageName(const Pet &p, const Rules &rules);

}  // namespace life

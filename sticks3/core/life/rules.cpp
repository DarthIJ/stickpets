#include "rules.h"

#include <Arduino.h>
#include "pet.h"
#include "stickpets/registry.h"

namespace life {

bool Need::low(const Pet &p) const { return p.*field < lowBelow; }

const MoodInfo &mood(const Pet &p, const Rules &rules) {
  for (int i = 0; i < rules.moodCount; i++) {
    const MoodRule &rule = rules.moods[i];
    if ((rule.need && rule.need->low(p)) || (rule.when && rule.when(p))) return rule.mood;
  }
  return rules.fallbackMood;
}

void hatch(Pet &p, uint32_t now, const Rules &rules) {
  p.stage = 1;  // the first living stage
  p.born = p.last = now;
  for (int i = 0; i < rules.needCount; i++) {
    const Need &need = rules.needs[i];
    if (need.start != KEEP_EGG_VALUE) p.*(need.field) = need.start;
  }
  p.health = 100;
  if (rules.onHatch) rules.onHatch(p);
}

void checkHealth(Pet &p) {
  if (p.health < 35) p.sick = true;
  if (p.health >= 60) p.sick = false;
}

// One minute, ending at t. Keep the two decay passes around sleep transitions and run the special activities
// after the caps, before deciding health and care for this minute.
static void minute(Pet &p, uint32_t t, const Rules &rules) {
  for (int i = 0; i < rules.needCount; i++) {
    const Need &need = rules.needs[i];
    float drop = need.drop(p.asleep);
    if (need.decay != BEFORE_SLEEP || drop == 0) continue;
    // These rates used to be constants folded before subtraction. Round the product first, even with FMA.
    const volatile float change = drop * PER_HOUR;
    p.*(need.field) -= change;
  }
  if (rules.sleepMinute) rules.sleepMinute(p, t);
  stickpets::registry.runMinute(p, t);
  for (int i = 0; i < rules.needCount; i++) {
    const Need &need = rules.needs[i];
    if (need.decay == BY_HOOK) continue;
    float &value = p.*(need.field);
    if (need.decay == AFTER_SLEEP) value = constrain(value - need.drop(p.asleep) * PER_HOUR, 0, 100);
    else value = constrain(value, 0, 100);
  }
  if (rules.extraMinute) rules.extraMinute(p);

  // Recovery is faster while sick, so care makes the pet well in about three hours.
  float hurt = 0;
  for (int i = 0; i < rules.hurtCount; i++) {
    const Need &need = *rules.hurts[i];
    if (p.*(need.field) < need.hurt.below || (need.hurt.alsoWhen && need.hurt.alsoWhen(p))) hurt += need.hurt.perHour;
  }
  p.health = constrain(p.health + (hurt ? -hurt : p.sick ? 10 : 4) * PER_HOUR, 0, 100);
  if (rules.healthMinute) rules.healthMinute(p);
  checkHealth(p);

  // Each low counts once, until the need has recovered past its reset threshold.
  for (int bit = 0; bit < rules.mistakeCount; bit++) {
    const MistakeRule &rule = rules.mistakes[bit];
    bool low, fine;
    if (rule.kind == SICKNESS) {
      low = p.sick;
      fine = !p.sick;
    } else {
      const Need &need = *rule.need;
      low = p.*(need.field) < need.mistake.below;
      fine = p.*(need.field) > need.mistake.resetAbove;
    }
    if (low && !(p.lows & (1 << bit))) p.lows |= 1 << bit, p.mistakes++;
    if (fine) p.lows &= ~(1 << bit);
  }

  p.minutes++;
  float care = p.*(rules.care[0]);
  for (int i = 1; i < rules.careCount; i++) care += p.*(rules.care[i]);
  if (care / rules.careCount > 55 && !p.sick) p.goodMinutes++;
}

float ageDays(const Pet &p, uint32_t now) {
  return p.born && now > p.born ? (now - p.born) / 86400.0f : 0;
}

float careScore(const Pet &p) { return p.minutes ? (float)p.goodMinutes / p.minutes : 1; }

uint8_t likelyForm(const Pet &p, const Rules &rules) {
  if (!rules.formCount) return 0;
  float care = careScore(p);
  for (int f = 1; f < rules.formCount; f++) {
    const AdultForm &form = rules.forms[f];
    if (care >= form.minCare && (form.maxMistakes < 0 || p.mistakes <= form.maxMistakes)) return f;
  }
  return rules.formCount - 1;
}

// Catch up through whole minutes, then grow. Return the old stage so the caller can celebrate changes.
uint8_t catchUp(Pet &p, uint32_t now, const Rules &rules) {
  uint8_t before = p.stage;
  if (p.stage == 0 || !p.last || now <= p.last) {
    p.last = max(p.last, now);
    return before;
  }
  uint32_t steps = (now - p.last) / 60;
  for (uint32_t i = 0; i < steps; i++) minute(p, p.last + (i + 1) * 60, rules);
  p.last += steps * 60;

  float age = ageDays(p, now);
  int adult = rules.stageCount - 1;
  while (p.stage < adult && age >= rules.stages[p.stage + 1].startDay) {
    p.stage++;
    if (p.stage == adult) p.form = likelyForm(p, rules);
  }
  return before;
}

float stageEnd(const Pet &p, const Rules &rules) {
  int adult = rules.stageCount - 1;
  return rules.stages[p.stage > 0 && p.stage < adult ? p.stage + 1 : adult].startDay;
}

const char *stageName(const Pet &p, const Rules &rules) {
  return rules.formCount && p.stage == rules.stageCount - 1 ? rules.forms[p.form].name : rules.stages[p.stage].name;
}

}  // namespace life

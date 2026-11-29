#pragma once

// A stick's language: "language" in its setup file, English when it says "en". Words are written in English in the
// code, and that English is their key:
//   T("Feed")   marks words kept as data (menu labels, moods, stage names, a game's texts). They stay English in
//               memory, so /state and every check.sim read the same in each language.
//   tr(text)    is what the screen shows: the stick's language's words for that English, or the English itself.
//               Text helpers call it, so `drawBubble(c, T("Yum!"), ...)` shows "¡Ñam!" on a Spanish stick.
// A format is translated before it is filled in: snprintf(text, size, tr("%u stars"), n).
// stick.py collects every T("…") and tr("…") in the stick's core, pet and extensions and looks each up in the
// extension's own strings/<language>.json, then in the language pack's strings/<extension>.json
// (extensions/lang-<language>/), then keeps the English. An English stick has no table: both are the text itself.

inline constexpr const char *T(const char *english) { return english; }

#ifdef STICKPETS_LANGUAGE
inline constexpr bool TRANSLATED = true;  // a stick in another language than English
namespace stickpets {
const char *translate(const char *english);
extern const char LANGUAGE[];  // "es"
extern const char ALPHABET[];  // the language pack's letters, UTF-8: Spell It's letter cards
}  // namespace stickpets
inline const char *tr(const char *english) { return stickpets::translate(english); }
#else
inline constexpr bool TRANSLATED = false;
inline constexpr const char *tr(const char *english) { return english; }
#endif

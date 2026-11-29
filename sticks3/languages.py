#!/usr/bin/env python3
"""A stick's words in its language (core/stickpets/language.h). stick.py builds the table for one stick; stickpets
check lists the words each language pack is missing.

Words are written in English in the code, inside T("…") or tr("…"); that English is their key. A language pack is an
extension of kind "language" named lang-<code> (extensions/lang-es, or a family's own in family/extensions/):

    {"name": "lang-es", "version": "0.1.0", "kinds": ["language"], "language": "es",
     "alphabet": "ABCDEFGHIJKLMNÑOPQRSTUVWXYZ", "fonts": "latin1"}

Its strings/<unit>.json holds one unit's words, {"English": "translation"}: strings/core.json for core/, and
strings/<extension>.json for each pet and extension. An extension may also carry its own strings/<code>.json, which
wins over the pack's. A word the core has too ("Back") may be left to strings/core.json. A word without a
translation stays English on the screen.
"""

import json
import os
import re

PACK = re.compile(r"^lang-(?P<code>[a-z]{2,3}(?:-[a-z]{2})?)$")
FONTS = {"latin1": 0xFF}  # what a pack's "fonts" may ask for: the highest code point those fonts draw
ASCII = 0x7E
ALPHABET_MAX = 40  # core/games/spell_it.cpp's Alphabet
# Comments and other strings are matched too, so a T( inside them isn't taken for a word.
TOKENS = re.compile(
    r'//[^\n]*|/\*.*?\*/'
    r'|(?<![\w.>:])(?:T|tr)\(\s*(?P<word>(?:"(?:\\.|[^"\\\n])*"\s*)+)\)'
    r'|(?<![\w.>:])(?P<loose>(?:T|tr)\s*\((?:\s|/\*(?:[^*]|\*(?!/))*\*/|//[^\n]*\n)*")'  # T ("x"), a comment before it
    r'|"(?:\\.|[^"\\\n])*"|(?<!\w)\'(?:\\.|[^\'\\\n])*\'',
    re.DOTALL,
)
LITERAL = re.compile(r'"((?:\\.|[^"\\\n])*)"')
ESCAPES = {"n": "\n", "t": "\t", '"': '"', "\\": "\\", "'": "'", "?": "?", "a": "\a", "b": "\b", "f": "\f",
           "r": "\r", "v": "\v"}
FORMAT = re.compile(r"%(?:%|-?0?\d*(?:\.\d+)?(?:hh|h|ll|l|z)?[diouxXfFeEgGcs])")  # the formats marked words may use
SOURCES = (".c", ".cc", ".cpp", ".h", ".hpp")


class LanguageError(Exception):
    pass


def shown(path, project):
    relative = os.path.relpath(path, project)
    return path if relative.startswith("..") else relative


def decode(body):
    """A C string literal's bytes (UTF-8 source; \\x and octal escapes are bytes, as the compiler takes them)."""
    out, i = bytearray(), 0
    while i < len(body):
        ch = body[i]
        if ch != "\\":
            out += ch.encode("utf-8")
            i += 1
            continue
        nxt = body[i + 1]
        if nxt in ESCAPES:
            out += ESCAPES[nxt].encode()
            i += 2
        elif nxt == "x":
            digits = re.match(r"[0-9a-fA-F]+", body[i + 2:]).group(0)
            out.append(int(digits, 16) & 0xFF)
            i += 2 + len(digits)
        elif nxt in "01234567":
            digits = re.match(r"[0-7]{1,3}", body[i + 1:]).group(0)
            out.append(int(digits, 8) & 0xFF)
            i += 1 + len(digits)
        else:
            raise LanguageError(f"unknown escape \\{nxt} in \"{body}\"")
    return bytes(out)


def utf8(data):
    try:
        return data.decode("utf-8")
    except UnicodeDecodeError:
        raise LanguageError(f"marked words {data!r} aren't UTF-8")


def words(folder):
    """Every word marked T("…") or tr("…") in a folder's sources, in order, once each."""
    found = {}
    for root, dirs, files in os.walk(folder):
        dirs[:] = sorted(d for d in dirs if d not in ("strings", "fonts"))
        for name in sorted(files):
            if not name.endswith(SOURCES):
                continue
            path = os.path.join(root, name)
            source = open(path, encoding="utf-8").read()
            for token in TOKENS.finditer(source):
                if token.group("loose"):
                    line = source.count("\n", 0, token.start()) + 1
                    raise LanguageError(f"{path}:{line}: write marked words as T(\"…\") or tr(\"…\"), the "
                                        f"literals right inside, with nothing else between them")
                if token.group("word"):
                    text = utf8(b"".join(decode(m.group(1)) for m in LITERAL.finditer(token.group("word"))))
                    found.setdefault(text, path)
    return found


def read_object(path, project, words=True):
    try:
        with open(path, encoding="utf-8") as f:
            data = json.load(f)
    except FileNotFoundError:
        return None
    except json.JSONDecodeError as e:
        raise LanguageError(f"{shown(path, project)} isn't valid JSON: {e}")
    if not isinstance(data, dict) or (words and not all(isinstance(v, str) for v in data.values())):
        raise LanguageError(f"{shown(path, project)}: expected {{\"English\": \"translation\", …}}")
    return data


def read_pack(folder, code, project):
    where = shown(os.path.join(folder, "extension.json"), project)
    info = read_object(os.path.join(folder, "extension.json"), project, words=False)
    if info is None:
        raise LanguageError(f"no {where}")
    expected = {"name", "version", "kinds", "language", "alphabet"}
    missing, extra = expected - set(info), set(info) - expected - {"fonts"}
    if missing or extra:
        raise LanguageError(f"{where}: " + (f"missing {', '.join(sorted(missing))}" if missing
                                            else f"unknown {', '.join(sorted(extra))}"))
    if info["name"] != f"lang-{code}" or info["language"] != code or info["kinds"] != ["language"]:
        raise LanguageError(f"{where}: a language pack is named lang-<code>, with \"language\": \"<code>\" and "
                            f"\"kinds\": [\"language\"]")
    if "fonts" in info and info["fonts"] not in FONTS:
        raise LanguageError(f"{where}: fonts is one of {', '.join(sorted(FONTS))} (or leave it out: ASCII)")
    highest = FONTS.get(info.get("fonts"), ASCII)
    alphabet = info["alphabet"]
    if not 4 <= len(alphabet) <= ALPHABET_MAX or len(set(alphabet)) != len(alphabet) \
            or any(not c.isupper() or ord(c) > highest for c in alphabet):
        raise LanguageError(f"{where}: alphabet is its capital letters, 4 to {ALPHABET_MAX}, each once, that its fonts "
                            f"can draw (Spell It shows four different ones)")
    return {"code": code, "folder": folder, "alphabet": alphabet, "fonts": info.get("fonts"), "highest": highest}


def check_word(english, text, highest, where):
    if not text.strip():
        raise LanguageError(f"{where}: \"{english}\" has an empty translation")
    # Every % in marked words is a whole format snprintf takes the same way in both: a percent sign a label shows
    # goes outside them (String(tr("Ready")) + " 100%"), as "100% done" could be read as "% d".
    for side in (english, text):
        if "%" in FORMAT.sub("", side):
            raise LanguageError(f"{where}: \"{side}\" has a % that isn't one of the formats marked words may use "
                                f"(%d %u %s %lu %02d %.1f …, %% for a %); keep a shown % outside them")
    if FORMAT.findall(english) != FORMAT.findall(text):
        raise LanguageError(f"{where}: \"{text}\" must have the same formats as \"{english}\" "
                            f"({' '.join(FORMAT.findall(english)) or 'none'}), in that order")
    wrong = sorted({c for c in text if ord(c) > highest or (ord(c) < 32 and c != "\n")})
    if wrong:
        raise LanguageError(f"{where}: \"{text}\" has {' '.join(f'U+{ord(c):04X}' for c in wrong)}, which its "
                            f"language's fonts can't draw")


def translations(unit, folder, pack, project):
    """One unit's (core, a pet or an extension) words: its own strings/<code>.json, then the pack's
    strings/<unit>.json, then the pack's strings/core.json. Returns {english: text} for the words it marks, and the words with no translation."""
    marked = words(folder)
    own_path = os.path.join(folder, "strings", f"{pack['code']}.json")
    pack_path = os.path.join(pack["folder"], "strings", f"{unit}.json")
    shared = os.path.join(pack["folder"], "strings", "core.json")  # words such as "Back" are the core's too
    found, missing = {}, []
    paths = (own_path, pack_path) + ((shared,) if unit != "core" else ())
    sources = [(path, read_object(path, project)) for path in paths]
    for path, table in sources:
        for english, text in (table or {}).items():
            check_word(english, text, pack["highest"], shown(path, project))
    for english in marked:
        for path, table in sources:
            if table and english in table:
                found[english] = table[english]
                break
        else:
            missing.append(english)
    return found, missing


def c_string(text):
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n").replace("?", "\\?") + '"'


def table_source(units, pack, project, stick_file):
    """strings.cpp for a stick: units is [(unit, folder)] in priority order (pet, extensions, core)."""
    pairs, missing = {}, []
    for unit, folder in units:
        found, lost = translations(unit, folder, pack, project)
        for english, text in found.items():
            pairs.setdefault(english, text)
        missing += [(unit, english) for english in lost]
    missing = [(unit, english) for unit, english in missing if english not in pairs]
    ordered = sorted(pairs.items(), key=lambda pair: pair[0].encode("utf-8"))  # strcmp's order
    lines = [
        f"// Generated by stick.py from {shown(stick_file, project)} and lang-{pack['code']}. Don't edit: change those.",
        '#include "stickpets/language.h"',
        "",
        "#include <string.h>",
        "",
        "namespace stickpets {",
        f"const char LANGUAGE[] = {c_string(pack['code'])};",
        f"const char ALPHABET[] = {c_string(pack['alphabet'])};",
        "",
        "namespace {",
        "struct Word {",
        "  const char *english, *text;",
        "};",
        "const Word WORDS[] = {",
    ]
    lines += [f"  {{{c_string(english)}, {c_string(text)}}}," for english, text in ordered]
    lines += [
        "  {nullptr, nullptr},",
        "};",
        "}  // namespace",
        "",
        "const char *translate(const char *english) {",
        f"  int low = 0, high = {len(ordered)} - 1;",
        "  while (low <= high) {",
        "    int mid = (low + high) / 2, order = strcmp(WORDS[mid].english, english);",
        "    if (!order) return WORDS[mid].text;",
        "    if (order < 0) low = mid + 1;",
        "    else high = mid - 1;",
        "  }",
        "  return english;",
        "}",
        "}  // namespace stickpets",
        "",
    ]
    return "\n".join(lines), len(ordered), missing


def packs(project):
    """Every language pack: {code: folder}, a family's own winning over upstream's."""
    found = {}
    for root in ("extensions", os.path.join("family", "extensions")):
        base = os.path.join(project, root)
        for name in sorted(os.listdir(base)) if os.path.isdir(base) else []:
            match = PACK.match(name)
            if match and os.path.isdir(os.path.join(base, name)):
                found[match["code"]] = os.path.join(base, name)
    return found


def units(project):
    """Every unit with words: core, then each pet and extension (a family's own replacing upstream's), as
    [(name, folder, upstream)]."""
    found = {"core": (os.path.join(project, "core"), True)}
    for root, upstream in (("extensions", True), (os.path.join("family", "extensions"), False)):
        base = os.path.join(project, root)
        for name in sorted(os.listdir(base)) if os.path.isdir(base) else []:
            if not PACK.match(name) and os.path.isfile(os.path.join(base, name, "extension.json")):
                found[name] = (os.path.join(base, name), upstream)
    return [(name, folder, upstream) for name, (folder, upstream) in found.items()]


def report(project, only=()):
    """For each language pack and unit: the words still English and the translations nothing uses any more.
    Returns [(code, unit, upstream, missing, unused)]."""
    rows = []
    for code, folder in packs(project).items():
        pack = read_pack(folder, code, project)
        for unit, unit_folder, upstream in units(project):
            if only and unit not in only:
                continue
            found, missing = translations(unit, unit_folder, pack, project)
            marked = words(unit_folder)
            unused = []
            for path in (os.path.join(unit_folder, "strings", f"{code}.json"),
                         os.path.join(folder, "strings", f"{unit}.json")):
                unused += [english for english in read_object(path, project) or {} if english not in marked]
            rows.append((code, unit, upstream, missing, unused))
    return rows


def main():
    import argparse
    import sys

    parser = argparse.ArgumentParser(prog="languages.py", description="The words each language pack is missing.")
    parser.add_argument("units", nargs="*", help="core, a pet or an extension (default: all)")
    parser.add_argument("--language", help="only this pack, like es")
    parser.add_argument("--todo", action="store_true",
                        help="print the missing words as JSON to fill in: {\"English\": \"\"}")
    args = parser.parse_args()
    project = os.path.dirname(os.path.abspath(__file__))
    try:
        rows = [row for row in report(project, args.units) if not args.language or row[0] == args.language]
    except LanguageError as e:
        print(f"languages.py: {e}", file=sys.stderr)
        return 1
    if args.todo:
        todo = {english: "" for _, _, _, missing, _ in rows for english in missing}
        print(json.dumps(todo, ensure_ascii=False, indent=2))
        return 0
    for code, unit, upstream, missing, unused in rows:
        if missing:
            print(f"{code}: {unit}: {len(missing)} still English: " + ", ".join(json.dumps(m, ensure_ascii=False)
                                                                           for m in missing))
        if unused:
            print(f"{code}: {unit}: {len(unused)} translations of words no longer in its code: "
                  + ", ".join(json.dumps(u, ensure_ascii=False) for u in unused))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

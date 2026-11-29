# PlatformIO pre-script: builds one stick from its setup file. STICK names it: family/sticks/<STICK>.json (a family's
# own), else sticks/<STICK>.json (upstream's), or a path to one.
#
#   {"pet": "starter", "extensions": ["second-game", "fact-book"], "language": "en"}
#
# The pet is an extension too, of kind "pet". It checks the file, the pet and each extension, builds the pet's folder
# and each extension's folder (family/extensions/<x> before extensions/<x>) beside core/, and generates registry.cpp,
# which calls each extension's registerExtension() in this order. Anything wrong stops the build here with a message,
# before the compiler sees it.
import difflib
import json
import os
import re
import sys

Import("env")

PROJECT = env.subst("$PROJECT_DIR")
sys.path.insert(0, PROJECT)
import languages  # noqa: E402
NAME = re.compile(r"^[a-z][a-z0-9-]{0,11}$")  # unique, lowercase, at most 12 letters
KINDS = {"pet", "game", "feature"}
SHARED_RECORDS = {"life", "player", "save", "active"}
MAX_RECORDS = 16  # a save's limit: the pet's own records (unless it keeps its own save) and the extensions'


def shown(path):
    """A path as the message shows it: from sticks3/ when it is inside."""
    relative = os.path.relpath(path, PROJECT)
    return path if relative.startswith("..") else relative


def fail(message):
    env.Exit(f"stick.py: {message}")


def setup_path():
    stick = os.environ.get("STICK") or "starter"
    if stick.endswith(".json"):
        return os.path.abspath(stick)
    if not NAME.match(stick):
        fail(f"STICK={stick}: a stick's name is lowercase letters, digits or -, or a path ending in .json")
    family = os.path.join(PROJECT, "family", "sticks", f"{stick}.json")
    return family if os.path.isfile(family) else os.path.join(PROJECT, "sticks", f"{stick}.json")


def read_json(path, what):
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except FileNotFoundError:
        fail(f"no {what} {shown(path)}")
    except json.JSONDecodeError as e:
        fail(f"{shown(path)} isn't valid JSON: {e}")


def check_keys(data, required, where, optional=()):
    if not isinstance(data, dict):
        fail(f"{where}: expected an object")
    missing = sorted(set(required) - set(data))
    extra = sorted(set(data) - set(required) - set(optional))
    if missing:
        fail(f"{where}: missing {', '.join(missing)}")
    if extra:
        fail(f"{where}: unknown {', '.join(extra)} (expected {', '.join(required)})")


def listed(folder):
    return set(os.listdir(folder)) if os.path.isdir(folder) else set()


def extension_folder(name, what="extension"):
    family = os.path.join(PROJECT, "family", "extensions", name)
    upstream = os.path.join(PROJECT, "extensions", name)
    if os.path.isdir(family):
        if os.path.isdir(upstream):
            print(f"stick.py: family/extensions/{name} replaces extensions/{name}")
        return family
    if os.path.isdir(upstream):
        return upstream
    known = sorted(listed(os.path.join(PROJECT, "extensions")) | listed(os.path.join(PROJECT, "family", "extensions")))
    near = difflib.get_close_matches(name, known, 1)
    fail(f"no {what} '{name}' in family/extensions/ or extensions/" + (f" (did you mean '{near[0]}'?)" if near else ""))


def check_extension(name, folder, pet=False):
    """The extension's manifest: its namespace and record keys. A pet's records are its own (any key), an extension's
    start with its name."""
    where = shown(os.path.join(folder, "extension.json"))
    info = read_json(os.path.join(folder, "extension.json"), f"extension.json for '{name}':")
    check_keys(info, ["name", "version", "kinds"], where, ["records", "ownSave", "checkStick", "animal"])
    if "animal" in info and not (isinstance(info["animal"], str) and re.fullmatch(r"[a-z][a-z -]{0,23}", info["animal"])):
        fail(f"{where}: animal is the pet's animal in lower-case English words, like \"chicken\"")
    if "checkStick" in info and not (isinstance(info["checkStick"], str) and NAME.match(info["checkStick"])):
        fail(f"{where}: checkStick is the name of the stick its check.sim is written for")
    if info["name"] != name:
        fail(f"{where}: its name is '{info['name']}', but the folder and setup file say '{name}'")
    if not isinstance(info["version"], str) or not re.match(r"^\d+\.\d+\.\d+$", info["version"]):
        fail(f"{where}: version is major.minor.patch, like \"0.1.0\"")
    kinds = info["kinds"]
    if not isinstance(kinds, list) or not kinds or not set(kinds) <= KINDS:
        fail(f"{where}: kinds is a list of {', '.join(sorted(KINDS))}")
    if pet != (kinds == ["pet"]):
        fail(f"{where}: " + ("a stick's pet has kinds [\"pet\"]" if pet else "a pet goes in the setup file's \"pet\""))
    records = info.get("records", [])
    if not isinstance(records, list):
        fail(f"{where}: records is a list of record keys")
    for key in records:
        if not isinstance(key, str) or not re.fullmatch(r"[a-z0-9-]{1,13}", key):
            fail(f"{where}: record key '{key}': 1 to 13 lowercase letters, digits or -")
        if not pet and not re.fullmatch(rf"{re.escape(name)}(-[a-z0-9-]+)?", key):
            fail(f"{where}: record key '{key}' must be '{name}' or '{name}-something'")
    if not pet:
        sources = [f for f in os.listdir(folder) if f.endswith(".cpp")]
        namespace = "ext_" + name.replace("-", "_")
        text = "".join(open(os.path.join(folder, f), encoding="utf-8").read() for f in sources)
        if not re.search(rf"namespace {namespace}\b", text) or "void registerExtension(stickpets::Registry" not in text:
            fail(f"extension '{name}': no {namespace}::registerExtension(stickpets::Registry &r) in its .cpp files")
    elif not os.path.isfile(os.path.join(folder, "pet.h")):
        fail(f"pet '{name}': no {shown(os.path.join(folder, 'pet.h'))}")
    for file in sorted(listed(os.path.join(folder, "strings"))):
        code = file[:-5] if file.endswith(".json") else ""
        if not languages.PACK.match(f"lang-{code}"):
            fail(f"{shown(os.path.join(folder, 'strings', file))}: an extension's words in another language are "
                 f"strings/<language>.json, like strings/es.json; its English is in its code")
    return "ext_" + name.replace("-", "_"), records, info.get("ownSave", False) is True


def generate(stick_file, extensions):
    lines = [
        f"// Generated by stick.py from {shown(stick_file)}. Don't edit: change that file.",
        '#include "stickpets/registry.h"',
        "",
    ]
    lines += [f"namespace {ns} {{ void registerExtension(stickpets::Registry &r); }}" for _, ns in extensions]
    lines += ["", "void stickpets::registerExtensions(Registry &r) {"]
    for name, ns in extensions:
        lines += [f'  r.begin("{name}");', f"  {ns}::registerExtension(r);"]
    lines += ["}", ""]
    return "\n".join(lines)


stick_file = setup_path()
stick = read_json(stick_file, "setup file")
check_keys(stick, ["pet", "extensions", "language"], shown(stick_file))
pet = stick["pet"]
if not isinstance(pet, str) or not NAME.match(pet):
    fail(f"pet '{pet}': lowercase letters, digits or -, starting with a letter, at most 12")
# STICK_LANGUAGE builds the same stick in another language (stickpets check replays upstream's sticks in each pack's).
language = os.environ.get("STICK_LANGUAGE") or stick["language"]
if not isinstance(language, str) or not (language == "en" or languages.PACK.match(f"lang-{language}")):
    fail(f"language '{language}': \"en\", or the code of a language pack (extensions/lang-<code>), like \"es\"")
if not isinstance(stick["extensions"], list):
    fail("extensions is a list of extension names")

pet_folder = extension_folder(pet, "pet")
_, pet_keys, own_save = check_extension(pet, pet_folder, pet=True)
taken = {key: f"the pet '{pet}'" for key in pet_keys} | {key: "the save itself" for key in SHARED_RECORDS}
limit = MAX_RECORDS if own_save else MAX_RECORDS - len(pet_keys)
chosen, folders, count = [], [], 0
for name in stick["extensions"]:
    if not isinstance(name, str) or not NAME.match(name):
        fail(f"extension name '{name}': lowercase letters, digits or -, starting with a letter, at most 12")
    if name == pet or any(name == n for n, _ in chosen):
        fail(f"extension '{name}' is in the setup file twice")
    # Its records are keyed <name> or <name>-x whatever its manifest says (the core checks that much), so no key of the
    # pet's or the save's own may be one of those.
    covered = sorted(k for k in taken if k == name or k.startswith(name + "-"))
    if covered:
        fail(f"extension '{name}': its records would share the key '{covered[0]}' with {taken[covered[0]]}; rename it")
    folder = extension_folder(name)
    namespace, records, _ = check_extension(name, folder)
    for key in records:
        if key in taken:
            fail(f"extension '{name}': record key '{key}' is already used by {taken[key]}")
        taken[key] = f"extension '{name}'"
    count += len(records)
    chosen.append((name, namespace))
    folders.append(folder)
if count > limit:
    fail(f"{count} extension records; with the pet '{pet}' a stick has room for {limit}")

pack = None
if language != "en":
    try:
        pack = languages.read_pack(extension_folder(f"lang-{language}", "language pack"), language, PROJECT)
    except languages.LanguageError as e:
        fail(str(e))

# The shared code finds the pet's pet.h through a one-line header in the build folder, so only that file is on the
# include path: a pet's other headers can't hide a system one (a features.h did, on Linux), and the build still sees
# that shared code depends on pet.h and rebuilds it when the pet changes.
build = env.subst("$BUILD_DIR")
generated = os.path.join(build, "stickpets")
files = [
    (os.path.join(generated, "pet", "pet.h"), f'#include "{os.path.join(pet_folder, "pet.h")}"\n'),
    (os.path.join(generated, "registry", "registry.cpp"), generate(stick_file, chosen)),
]
if pack:
    # Its words: the pet's and the extensions' before the core's, where the same English differs.
    units = [(pet, pet_folder)] + [(n, f) for (n, _), f in zip(chosen, folders)] + [("core", os.path.join(PROJECT, "core"))]
    try:
        source, count, missing = languages.table_source(units, pack, PROJECT, stick_file)
    except languages.LanguageError as e:
        fail(str(e))
    files.append((os.path.join(generated, "registry", "strings.cpp"), source))
    print(f"stick.py: {language}: {count} words" + (f", {len(missing)} still English (stickpets check lists them)"
                                                   if missing else ""))
elif os.path.isfile(os.path.join(generated, "registry", "strings.cpp")):
    os.remove(os.path.join(generated, "registry", "strings.cpp"))
for path, text in files:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if not os.path.isfile(path) or open(path, encoding="utf-8").read() != text:
        with open(path, "w", encoding="utf-8") as f:
            f.write(text)

# The core, the pet, the generated registry and the extensions (paths from core/, PlatformIO's src_dir).
src = env.subst("$PROJECT_SRC_DIR")
extensions = [os.path.relpath(f, src) for f in [pet_folder] + folders]
registry = os.path.relpath(os.path.join(generated, "registry"), src)
env.Replace(SRC_FILTER=["+<*>", env.GetProjectOption("custom_sim_sources", ""), f"+<{registry}/>"]
            + [rule for folder in extensions for rule in (f"+<{folder}/>", f"-<{folder}/test/>")])
defines = [("PET_NAME", f'\\"{pet}\\"')]
if pack:
    defines.append(("STICKPETS_LANGUAGE", f'\\"{language}\\"'))
    if pack["fonts"] == "latin1":
        defines.append("STICKPETS_LATIN1")
env.Append(CPPPATH=[os.path.join(generated, "pet")], CPPDEFINES=defines)
print(f"stick.py: {shown(stick_file)}: {pet} with {', '.join(n for n, _ in chosen) or 'no extensions'}"
      + (f", in {language}" if pack else ""))

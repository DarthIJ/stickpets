# PlatformIO pre-script: bakes the Wi-Fi and OTA passwords into the firmware, and the commit it is built from
# (FIRMWARE_COMMIT, with a + when the checkout has changes). Each value comes from the environment or ultimate-secret.
# They go into a generated header in the build folder (.pio/, gitignored), never into git or a compiler command line.
# With WIFI_FROM_NVS=1 the Wi-Fi names are left out: the StickS3 uses the ones it saved (core/net.h).
# With STICK_PAIRING=1 the StickS3 also gets its Studio's address (STUDIO_URL), which it saves for the stick link
# (core/link.cpp); every other build uses the saved one. STICK_PAIRING=token also bakes the paired stick's STICK_TOKEN.
import json
import os
import shutil
import subprocess

Import("env")

NAMES = ["OTA_PASSWORD"] if os.environ.get("WIFI_FROM_NVS") == "1" else ["WIFI_SSID", "WIFI_PASSWORD", "OTA_PASSWORD"]
if os.environ.get("STICK_PAIRING") in ("1", "token"):
    NAMES += ["STUDIO_URL"]
if os.environ.get("STICK_PAIRING") == "token":
    NAMES += ["STICK_TOKEN"]
tool = shutil.which("ultimate-secret") or os.path.expanduser("~/bin/ultimate-secret")


def secret(name):
    if os.environ.get(name):
        return os.environ[name]
    try:
        result = subprocess.run([tool, name], capture_output=True, text=True)
        if result.returncode == 0 and result.stdout:
            return result.stdout
    except OSError:
        pass
    env.Exit(f"wifi_secrets.py: {name} is missing. Set the {name} environment variable or provide it with ultimate-secret.")


values = {name: secret(name) for name in NAMES}


def commit():
    run = lambda *args: subprocess.run(["git", *args], capture_output=True, text=True, cwd=env.subst("$PROJECT_DIR"))
    head = run("rev-parse", "--short=7", "HEAD").stdout.strip() or "unknown"
    return head + ("+" if run("status", "--porcelain", "--untracked-files=no").stdout.strip() else "")


values["FIRMWARE_COMMIT"] = commit()

# One #define per secret, as a C string. Rewritten only when it changes, so builds stay incremental.
header = "".join(f"#define {name} {json.dumps(value, ensure_ascii=False)}\n" for name, value in values.items())
include_dir = os.path.join(env.subst("$BUILD_DIR"), "secrets")
path = os.path.join(include_dir, "secrets.h")
os.makedirs(include_dir, exist_ok=True)
# Only its owner may read it: it holds the passwords and may hold the stick's token.
if os.path.exists(path):
    os.chmod(path, 0o600)
if not os.path.exists(path) or open(path, encoding="utf-8").read() != header:
    with os.fdopen(os.open(path, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600), "w", encoding="utf-8") as file:
        file.write(header)
env.Append(CPPPATH=[include_dir])

# Over-the-air uploads authenticate with the same password the firmware checks. It reaches espota.py through an
# environment variable the shell expands, so no quoting can break it and even `pio run -v` does not print it.
if env.subst("$UPLOAD_PROTOCOL") == "espota":
    env["ENV"]["OTA_PASSWORD"] = values["OTA_PASSWORD"]
    env.Append(UPLOAD_FLAGS=['--auth="$$OTA_PASSWORD"'])

# PlatformIO post-script for the ota environment: uploads without espota.py's --debug flag, which logs every option,
# the OTA password included.
Import("env")

env["UPLOADERFLAGS"] = [flag for flag in env["UPLOADERFLAGS"] if flag != "--debug"]

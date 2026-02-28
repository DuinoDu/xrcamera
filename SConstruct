#!/usr/bin/env python

from pathlib import Path
from SCons.Script import ARGUMENTS

ANDROID_CAMERA_MIN_API = 24
if ARGUMENTS.get("platform") == "android":
    # Camera APIs we rely on require Android API 24 or newer.
    android_api_level = ARGUMENTS.get("android_api_level")
    try:
        android_api_level_value = int(android_api_level) if android_api_level else ANDROID_CAMERA_MIN_API
    except ValueError:
        android_api_level_value = ANDROID_CAMERA_MIN_API
    if android_api_level_value < ANDROID_CAMERA_MIN_API or not android_api_level:
        ARGUMENTS["android_api_level"] = str(max(android_api_level_value, ANDROID_CAMERA_MIN_API))

env = SConscript("thirdparty/godot-cpp/SConstruct")

env.Append(CPPPATH=["#src"])

project_name = "xr_camera"
sources = [str(path) for path in Path("src").rglob("*.cpp")]

godot_target = "debug"
if env["target"] in ["template_release", "release"]:
    godot_target = "release"

arch = env.get("arch", "")
if not arch:
    arch = "universal"

binary_dir = Path("#addons/quest_pico_camera/bin") / env["platform"] / godot_target / arch
binary_dir_str = str(binary_dir).replace("\\", "/")

library_name = "{}/lib{}.{}.{}.{}{}".format(
    binary_dir_str,
    project_name,
    env["platform"],
    godot_target,
    arch,
    env["SHLIBSUFFIX"],
)

library = env.SharedLibrary(library_name, source=sources)

Default(library)

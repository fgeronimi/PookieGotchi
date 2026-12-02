# PlatformIO pre-build hook: regenerates src/assets/generated/ before compiling.
import subprocess

Import("env")  # noqa: F821  (injected by SCons)

result = subprocess.run([env.subst("$PYTHONEXE"), "tools/sprites.py"], cwd=env.subst("$PROJECT_DIR"))  # noqa: F821
if result.returncode != 0:
    env.Exit(1)  # noqa: F821

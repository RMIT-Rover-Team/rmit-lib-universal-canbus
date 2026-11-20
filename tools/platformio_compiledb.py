"""Export the embedded compiler's system includes for clangd."""

import json
import shlex
import subprocess

Import("env")

env.Replace(COMPILATIONDB_INCLUDE_TOOLCHAIN=True)


def _compiler_search_path(entry_args, build_env):
    """Ask the entry's own compiler for its real #include <...> search path."""
    target_flags = [a for a in entry_args if a.startswith(("-m", "-std="))]
    result = subprocess.run(
        [entry_args[0], *target_flags, "-xc++", "-E", "-v", "-"],
        input="",
        capture_output=True,
        text=True,
        env=build_env["ENV"],
    )
    lines = result.stderr.splitlines()
    try:
        start = lines.index("#include <...> search starts here:") + 1
        end = lines.index("End of search list.")
    except ValueError:
        return []
    return [line.strip() for line in lines[start:end]]


def _add_multilib_includes(target, source, env):
    # PlatformIO's toolchain include list omits GCC's multilib directories
    # (e.g. arm-none-eabi/include/c++/<ver>/arm-none-eabi/thumb on RP2040),
    # which hold bits/c++config.h, so clangd can't parse standard C++ headers.
    # Runs after the database is written, so it only affects editor tooling.
    path = env.subst("$COMPILATIONDB_PATH")
    with open(path) as f:
        db = json.load(f)

    cache = {}
    for entry in db:
        args = entry.get("arguments") or shlex.split(entry["command"])
        key = tuple(a for a in args if a.startswith(("-m", "-std="))) + (args[0],)
        if key not in cache:
            cache[key] = _compiler_search_path(args, env)
        for inc in cache[key]:
            args += ["-isystem", inc]
        entry.pop("command", None)
        entry["arguments"] = args

    with open(path, "w") as f:
        json.dump(db, f, indent=2)


# PlatformIO creates the compile_commands.json node only after extra scripts
# run, so attach to the `compiledb` alias, whose action runs once its source
# (the database) has been written.
if "compiledb" in COMMAND_LINE_TARGETS:
    env.Alias("compiledb", [], _add_multilib_includes)

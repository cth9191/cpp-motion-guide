"""Build a C++ motion guide on macOS with Apple Clang and the CPU renderer."""
import hashlib
import platform
import shutil
import subprocess as sp
import sys
import tempfile
import time
from pathlib import Path

import guide

# Clang accepts the existing Windows DLL declarations with -fdeclspec.
# Those attributes have no effect when both objects link into one Mac program.
FLAGS = ["-std=c++17", "-O3", "-fdeclspec", "-Wno-ignored-attributes",
         "-pthread", "-I", guide.engine]


def compiler():
    if sys.platform != "darwin":
        raise RuntimeError("Use this launcher on macOS. On Windows, use python guide.py starter.")
    if sys.version_info < (3, 9):
        raise RuntimeError("Use Python 3.9 or newer.")
    try:
        command = ["xcrun", "--sdk", "macosx", "clang++"]
        version = sp.check_output([*command, "--version"], text=True).strip()
    except (OSError, sp.CalledProcessError) as error:
        raise RuntimeError("Install the Apple command line tools with xcode-select --install.") from error
    return command, version


def check():
    clang, version = compiler()
    print("macOS", platform.mac_ver()[0], platform.machine())
    print("Python", platform.python_version())
    print(version.splitlines()[0])
    # A command line tools installation may exist while its SDK is unavailable.
    sp.run([*clang, *FLAGS, "-fsyntax-only", guide.engine / "cpu.cpp",
            guide.films / "starter" / "film.cpp"], check=True)
    for program in ("ffmpeg", "ffprobe"):
        if not shutil.which(program):
            raise RuntimeError("Cannot find " + program + ". See the Mac setup in README.md.")
        print(sp.check_output([program, "-version"], text=True).splitlines()[0])
    encoders = sp.check_output(["ffmpeg", "-hide_banner", "-encoders"], text=True)
    if not any(" libx264 " in line for line in encoders.splitlines()):
        raise RuntimeError("Install an FFmpeg build with the libx264 encoder.")
    print("Ready. Run python3 mac_guide.py starter")


def build(name):
    folder = guide.namecheck(name)
    source = folder / "film.cpp"
    if not source.is_file():
        raise ValueError("Unknown film. Try python3 mac_guide.py --list")
    clang, version = compiler()
    engine_src = guide.engine / "cpu.cpp"
    engine_hash = guide.key([engine_src, guide.engine / "api.hpp", Path(__file__).resolve()])
    tool_id = version + platform.machine() + platform.mac_ver()[0] + engine_hash
    cache = guide.cache / "mac" / hashlib.sha256(tool_id.encode()).hexdigest()[:16]
    cache.mkdir(parents=True, exist_ok=True)
    sources = [p for p in folder.rglob("*") if p.is_file()
               and p.suffix.lower() in (".cpp", ".h", ".hpp", ".inc", ".inl", ".hxx")]
    film_hash = guide.key([*sources, guide.engine / "scene.hpp", guide.engine / "film.hpp"])
    obj = cache / "cpu.o"
    target = cache / (name + "-" + film_hash[:16])
    record = dict(engine_source=engine_hash, film_source=film_hash,
                  engine_rebuilt=False, film_rebuilt=False,
                  architecture=platform.machine(), compiler=version.splitlines()[0])
    for kind, output, args in [("engine", obj, ["-c", engine_src]),
                               ("film", target, [source, obj])]:
        if (output.is_file() and output.stat().st_size and
                (kind == "engine" or not record["engine_rebuilt"])):
            print("Reusing", kind, flush=True)
            continue
        print("Building", kind, flush=True)
        start = time.perf_counter()
        # Never reuse a partially written executable after an interrupted build.
        with tempfile.TemporaryDirectory(dir=cache) as temp:
            tmp = Path(temp) / output.name
            sp.run([*clang, *FLAGS, *args, "-o", tmp], check=True)
            tmp.replace(output)
        record[kind + "_seconds"] = round(time.perf_counter() - start, 4)
        record[kind + "_rebuilt"] = True

    lines = sp.check_output([target], cwd=cache, text=True).splitlines()
    fps = int(lines.pop(0))
    first, shots = 0, []
    for index, line in enumerate(lines, 1):
        size, title = line.split("\t", 1)
        shots.append(dict(shot=index, name=title, first=first, frames=int(size),
                          seconds=round(first / fps, 5)))
        first += int(size)
    return target, dict(film=name, fps=fps, film_frames=first, shots=shots,
                        renderer_sha256=guide.digest(obj), film_exe_sha256=guide.digest(target),
                        **record)


def main():
    if sys.argv[1:] == ["--check"]:
        check()
        return
    if "--nv" in sys.argv:
        raise ValueError("Omit --nv on a Mac. The Mac version uses libx264.")
    # Keep the original Windows file intact. Only its build step needs replacing.
    # Frame ranges, CLI parsing, FFmpeg encoding and MP4 validation stay shared.
    guide.build = build
    guide.__doc__ = __doc__ + " Run with --check to check the required tools."
    guide.main()


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, ValueError, sp.CalledProcessError) as error:
        sys.exit(str(error))

"""Build a C++ motion guide on Linux using the portable CPU renderer."""
import argparse
from functools import partial
import hashlib
import platform
import shutil
import subprocess as sp
import sys
import tempfile
import time
from pathlib import Path

import guide

# The CPU renderer shares the existing Windows buffer declarations. -fdeclspec
# makes clang and GCC accept __declspec, which has no effect in one Linux program.
FLAGS = ["-std=c++17", "-O3", "-fdeclspec", "-Wno-ignored-attributes",
         "-pthread", "-I", str(guide.engine)]


def compiler():
    if sys.platform == "darwin":
        raise RuntimeError("Use mac_guide.py on macOS.")
    if sys.platform == "win32":
        raise RuntimeError("Use python guide.py on Windows.")
    if sys.platform != "linux":
        raise RuntimeError("Use this launcher on Linux.")
    if sys.version_info < (3, 9):
        raise RuntimeError("Use Python 3.9 or newer.")
    for tool in ("clang++", "g++"):
        path = shutil.which(tool)
        if path:
            break
    else:
        raise RuntimeError("Install a C++ compiler (e.g. apt install g++).")
    try:
        version = sp.check_output([path, "--version"], text=True).strip()
    except (OSError, sp.CalledProcessError) as error:
        raise RuntimeError("Install a C++ compiler (g++ or clang++).") from error
    return [path], version


def check(backend):
    command, version = compiler()
    src = guide.engine / "cpu.cpp"
    try:
        sp.run([*command, *FLAGS, "-fsyntax-only", str(src)], check=True)
    except sp.CalledProcessError as error:
        raise RuntimeError("The CPU renderer did not compile.") from error
    sp.run([*command, *FLAGS, "-fsyntax-only",
            str(guide.films / "starter" / "film.cpp")], check=True)
    for program in ("ffmpeg", "ffprobe"):
        if not shutil.which(program):
            raise RuntimeError("Cannot find " + program + ". See the Linux setup in README.md.")
        print(sp.check_output([program, "-version"], text=True).splitlines()[0])
    encoders = sp.check_output(["ffmpeg", "-hide_banner", "-encoders"], text=True)
    if not any(" libx264 " in line for line in encoders.splitlines()):
        raise RuntimeError("Install an FFmpeg build with the libx264 encoder.")
    print("Tools ready for", backend + ". Render the starter to verify the pipeline.")


def build(name, backend):
    folder = guide.namecheck(name)
    source = folder / "film.cpp"
    if not source.is_file():
        raise ValueError("Unknown film. Try python3 linux_guide.py --list")
    command, version = compiler()
    engine_src = guide.engine / "cpu.cpp"
    inputs = [engine_src, guide.engine / "api.hpp", Path(__file__).resolve()]
    engine_hash = guide.key(inputs)
    tool_id = version + platform.machine() + engine_hash
    cache = guide.cache / "linux" / hashlib.sha256(tool_id.encode()).hexdigest()[:16]
    cache.mkdir(parents=True, exist_ok=True)
    sources = [p for p in folder.rglob("*") if p.is_file()
               and p.suffix.lower() in (".cpp", ".h", ".hpp", ".inc", ".inl", ".hxx")]
    film_hash = guide.key([*sources, guide.engine / "scene.hpp", guide.engine / "film.hpp"])
    obj = cache / (backend + ".o")
    target = cache / (name + "-" + film_hash[:16])
    record = dict(renderer=backend, engine_source=engine_hash, film_source=film_hash,
                  engine_rebuilt=False, film_rebuilt=False,
                  architecture=platform.machine(), compiler=version.splitlines()[0])
    for kind, output, args in [("engine", obj, ["-c", engine_src]),
                               ("film", target, [source, obj])]:
        if (output.is_file() and output.stat().st_size and
                (kind == "engine" or not record["engine_rebuilt"])):
            print("Reusing", kind, flush=True)
            continue
        print("Building", backend, kind, flush=True)
        start = time.perf_counter()
        # Never reuse a partially written executable after an interrupted build.
        with tempfile.TemporaryDirectory(dir=cache) as temp:
            tmp = Path(temp) / output.name
            sp.run([*command, *FLAGS, *map(str, args), "-o", str(tmp)], check=True)
            tmp.replace(output)
        record[kind + "_seconds"] = round(time.perf_counter() - start, 4)
        record[kind + "_rebuilt"] = True

    lines = sp.check_output([str(target)], cwd=cache, text=True).splitlines()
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
    parser = argparse.ArgumentParser(add_help=False, allow_abbrev=False)
    parser.add_argument("--renderer", choices=("auto", "cpu"), default="auto")
    parser.add_argument("--check", action="store_true")
    options, rest = parser.parse_known_args()
    if options.check and rest:
        parser.error("Use --check by itself or with --renderer")
    if "--nv" in rest:
        raise ValueError("Omit --nv on Linux. FFmpeg encodes the MP4 with libx264.")
    sys.argv[1:] = rest
    guide.__doc__ = (__doc__ + " Use --check to verify the tools. "
                     "--renderer auto (default) and --renderer cpu both use the portable CPU renderer.")

    def run(backend):
        if options.check:
            return check(backend)
        # Share the Windows source scene selection, timing, encoder and file
        # validation. Only the compiler and renderer change on Linux.
        guide.build = partial(build, backend=backend)
        guide.main()

    # Only the portable CPU renderer exists on Linux. --renderer cpu and auto
    # both describe it, so report the concrete backend in the JSON like a Mac.
    return run("cpu")


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, ValueError, sp.CalledProcessError) as error:
        sys.exit(str(error))

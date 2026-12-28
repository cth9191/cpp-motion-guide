"""Build and render a C++ motion guide on Linux using the CPU renderer."""
import hashlib
import platform
import shutil
import subprocess as sp
import sys
import tempfile
import time
from pathlib import Path

import guide

FLAGS = ["-std=c++17", "-O3", "-pthread", "-I", guide.engine]
CPU = guide.engine / "cpu.cpp"


def compiler():
    if not sys.platform.startswith("linux"):
        raise RuntimeError("Use this launcher on Linux.")
    if sys.version_info < (3, 9):
        raise RuntimeError("Use Python 3.9 or newer.")
    if not shutil.which("g++"):
        raise RuntimeError("Install g++ with C++17 support.")
    return sp.check_output(["g++", "--version"], text=True).splitlines()[0]


def check():
    print("Linux", platform.machine(), "Python", platform.python_version())
    print(compiler())
    for source in (CPU, guide.films / "starter" / "film.cpp"):
        sp.run(["g++", *FLAGS, "-fsyntax-only", source], check=True)
    for program in ("ffmpeg", "ffprobe"):
        if not shutil.which(program):
            raise RuntimeError("Cannot find " + program + ". See the Linux setup in README.md.")
        print(sp.check_output([program, "-version"], text=True).splitlines()[0])
    encoders = sp.check_output(["ffmpeg", "-hide_banner", "-encoders"], text=True)
    if not any(" libx264 " in line for line in encoders.splitlines()):
        raise RuntimeError("Install an FFmpeg build with the libx264 encoder.")
    print("Tools ready. Render the starter to verify the complete pipeline.")


def build(name):
    folder = guide.namecheck(name)
    source = folder / "film.cpp"
    if not source.is_file():
        raise ValueError("Unknown film. Try python3 linux_guide.py --list")
    version = compiler()
    inputs = [CPU, guide.engine / "api.hpp", Path(__file__).resolve()]
    engine_hash = guide.key(inputs)
    tool_id = version + platform.machine() + engine_hash
    cache = guide.cache / "linux" / hashlib.sha256(tool_id.encode()).hexdigest()[:16]
    cache.mkdir(parents=True, exist_ok=True)
    sources = [p for p in folder.rglob("*") if p.is_file()
               and p.suffix.lower() in (".cpp", ".h", ".hpp", ".inc", ".inl", ".hxx")]
    film_hash = guide.key([*sources, guide.engine / "scene.hpp", guide.engine / "film.hpp"])
    obj = cache / "cpu.o"
    target = cache / (name + "-" + film_hash[:16])
    record = dict(renderer="cpu", engine_source=engine_hash, film_source=film_hash,
                  engine_rebuilt=False, film_rebuilt=False,
                  architecture=platform.machine(), compiler=version)
    for kind, output, args in [("engine", obj, ["-c", CPU]), ("film", target, [source, obj])]:
        if (output.is_file() and output.stat().st_size and
                (kind == "engine" or not record["engine_rebuilt"])):
            print("Reusing", kind, flush=True)
            continue
        print("Building", kind, flush=True)
        start = time.perf_counter()
        # Never reuse a partially written executable after an interrupted build.
        with tempfile.TemporaryDirectory(dir=cache) as temp:
            tmp = Path(temp) / output.name
            sp.run(["g++", *FLAGS, *args, "-o", tmp], check=True)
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
    if "--check" in sys.argv[1:]:
        if len(sys.argv) != 2:
            raise ValueError("Use --check by itself.")
        return check()
    if "--nv" in sys.argv[1:]:
        raise ValueError("Omit --nv on Linux. FFmpeg encodes the MP4 with libx264.")
    guide.__doc__ = __doc__ + " Use --check to verify the tools."
    guide.build = build
    guide.main()


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, ValueError, sp.CalledProcessError) as error:
        sys.exit(str(error))

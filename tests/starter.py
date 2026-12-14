"""End-to-end starter check. Runs in a temporary copy and leaves your films alone."""
import argparse
import hashlib
import json
import platform
import shutil
import subprocess as sp
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def check(ok, message):
    if not ok:
        raise RuntimeError(message)


def decode(path):
    # Compare positions after decoding the compressed movie. No image library required.
    raw = sp.check_output(["ffmpeg", "-v", "error", "-nostdin", "-i", path,
                           "-vf", "scale=192:108:flags=area", "-pix_fmt", "rgb24",
                           "-f", "rawvideo", "pipe:1"])
    size = 192*108*3
    return [raw[i:i+size] for i in range(0, len(raw), size)]


def ball(frame):
    x = y = count = 0
    for i in range(0, len(frame), 3):
        r, g, b = frame[i:i+3]
        if r > 115 and r > g+40 and g > b+6 and b < 105:
            x += (i//3) % 192
            y += (i//3) // 192
            count += 1
    return count, x/max(1, count), y/max(1, count)


def exercise(folder, samples, long_test):
    for file in ["guide.py", "mac_guide.py", "engine", "films/starter"]:
        p = ROOT/file
        dst = folder/file
        if p.is_dir():
            shutil.copytree(p, dst)
        else:
            shutil.copyfile(p, dst)
    mac = sys.platform == "darwin"
    launcher = folder/("mac_guide.py" if mac else "guide.py")

    def run(*args, fail=False):
        result = sp.run([sys.executable, "-B", launcher, *args], cwd=folder.parent,
                        text=True, capture_output=True, timeout=300)
        if (result.returncode != 0) != fail:
            raise RuntimeError("Failed check for " + repr(args) + "\n" + result.stdout + result.stderr)
        return result.stdout

    def movie(name, suffix, frames, *args):
        run(name, *args)
        base = folder/"renders"/name/(name+"-"+suffix)
        data = json.loads(base.with_suffix(".json").read_text(encoding="utf-8"))
        mp4 = base.with_suffix(".mp4")
        check(hashlib.sha256(mp4.read_bytes()).hexdigest() == data["mp4_sha256"], "Bad movie hash")
        check(data["frames"] == frames == int(data["video"]["nb_read_frames"]), "Wrong frame count")
        check(data["video"]["codec_name"] == "h264" and data["video"]["width"] == 1920 and
              data["video"]["height"] == 1080 and data["encoder"] == "libx264", "Wrong video format")
        streams = json.loads(sp.check_output(["ffprobe", "-v", "error", "-of", "json", "-show_entries",
                                              "stream=codec_type", mp4]))["streams"]
        check(streams == [{"codec_type": "video"}], "Expected silent video")
        print(mp4.name, frames, "frames,", data["fps"], "fps,", data["adapter"], flush=True)
        return mp4, data

    if mac:
        print(run("--check"), flush=True)
    check(run("--list").strip() == "starter", "Wrong film list")
    video, base = movie("starter", "guide", 96)
    check(base["engine_rebuilt"] and base["film_rebuilt"], "Expected a clean build")
    check(base["fps"] == 24 and [s["first"] for s in base["shots"]] == [0, 48], "Bad timing")
    check("Track" in run("starter", "--info"), "Shot list is missing")
    frames = decode(video)
    check(len(frames) == 96, "Expected 96 decoded frames")
    # Reference positions from the original Direct3D sample, reduced to 192 x 108.
    for index, x, y in [(0, 28, 66), (47, 154, 44), (48, 100, 31), (95, 98, 67)]:
        count, bx, by = ball(frames[index])
        print(f"Frame {index}: ball at {bx:.1f}, {by:.1f} ({count} orange pixels)", flush=True)
        check(count > 150 and abs(x-bx) < 4 and abs(y-by) < 4, "Ball missing or misplaced")
    check(ball(frames[48])[0] > 4*ball(frames[47])[0], "Expected a clear cut to the closer lens")

    second, track = movie("starter", "guide-shot02", 48, "--shot", "2")
    check(not track["engine_rebuilt"] and not track["film_rebuilt"], "Build cache missed")
    other = decode(second)
    for i in [0, 20, 47]:
        error = sum(abs(a-b) for a, b in zip(frames[48+i], other[i])) / len(other[i])
        check(error < 2, "The shot preview changed the action")
    hashes = set()
    for layer in ["clean", "wire", "ids", "depth"]:
        path, info = movie("starter", layer+"-f47-48", 2, "--pass", layer, "--start", "47", "--frames", "2")
        images = decode(path)
        check(len(images) == 2 and all(max(im)-min(im) > 10 for im in images), "Blank pass")
        if layer == "clean":
            check(ball(images[1])[0] < 5, "Clean pass retained the ball")
        hashes.add(info["mp4_sha256"])
    check(len(hashes) == 4, "Duplicate passes")
    if samples:
        samples.mkdir(parents=True, exist_ok=True)
        for p in [video, video.with_suffix(".json")]:
            shutil.copyfile(p, samples/p.name)

    run("--new", "test-take")
    src = folder/"films/test-take/film.cpp"
    original = src.read_text(encoding="utf-8")
    run("--new", "test-take", fail=True)
    check(src.read_text(encoding="utf-8") == original, "Overwrote existing film")
    changed = original.replace("{24,", "{30,").replace('Wide",48', 'Wide",59').replace(",34);", ",29);")
    src.write_text(changed, encoding="utf-8")
    _, revised = movie("test-take", "guide", 107)
    check(revised["fps"] == 30 and revised["film_rebuilt"] and not revised["engine_rebuilt"], "Revision failed")
    check(revised["renderer_sha256"] == base["renderer_sha256"], "Renderer changed")
    for args in [("--shot", "0"), ("--shot", "3"), ("--start", "95", "--frames", "2"),
                 ("--start", "-1"), ("--shot", "1", "--start", "3"), ("--out", str(video))]:
        run("starter", *args, fail=True)
    if mac:
        run("starter", "--nv", fail=True)
    run("--new", "../bad-name", fail=True)
    if long_test:
        # A synthetic 12-shot, 600-frame timeline checks a film-length export.
        cuts = ",".join('{"Angle %d",50,stage}' % i for i in range(1, 13))
        test = original.split("const Film film")[0].replace("t.shot==0", "t.shot%2==0")
        test = test.replace("2.4*t.seconds", "2.4*fmod(t.seconds,4.)")
        src.write_text(test + "const Film film{24,{" + cuts + "}};\n", encoding="utf-8")
        _, full = movie("test-take", "guide", 600)
        check(len(full["shots"]) == 12 and full["fps"] == 24 and
              float(full["video"]["duration"]) == 25 and
              full["film_rebuilt"] and not full["engine_rebuilt"], "Bad 25-second export")
    print("PASS", platform.system(), platform.machine(), "including cut, camera, passes, edits and invalid inputs.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--samples", type=Path, help="Keep a copy of the sample MP4 and JSON in this directory")
    parser.add_argument("--long", action="store_true", help="Also export a 25-second test film")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="motion guide test ") as path:
        exercise(Path(path), args.samples, args.long)

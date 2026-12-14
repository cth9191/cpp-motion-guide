# C++ Motion Guide

Block out a short film with simple 3D shapes, camera moves and cuts. Watch the timing before you spend video credits. This is the Windows starter used for the **WHITEOUT** comparison on Chase AI.

**[Download the starter ZIP](https://github.com/cth9191/cpp-motion-guide/releases/latest/download/cpp-motion-guide.zip)** &nbsp; / &nbsp; **[WHITEOUT prompts and templates](WHITEOUT.md)** &nbsp; / &nbsp; [Five-step walkthrough](WORKFLOW.md) &nbsp; / &nbsp; [What the benchmark measured](BENCHMARK.md)

**[On a Mac? Copy this conversion prompt](#mac-conversion-prompt)**

**The downloadable renderer is for Windows x64.** The sample renders a silent, 1920 × 1080 H.264 MP4 locally. It needs a hardware Direct3D 11 adapter and the tools below. No GitHub account, API key, AI subscription or video credits are needed to run the sample.

## 1. Get the Windows tools

| You need | What to install or check |
| --- | --- |
| Windows x64 and a GPU | Direct3D feature level 11.0 or higher. The renderer uses hardware graphics. The default encoder runs on the CPU. |
| [Microsoft C++ Build Tools](https://visualstudio.microsoft.com/visual-cpp-build-tools/) | In Visual Studio Installer select **Desktop development with C++**. Include MSVC for x64 and a Windows SDK. A [command-line installation](https://learn.microsoft.com/en-us/cpp/build/building-on-the-command-line) is enough. |
| [Python for Windows](https://www.python.org/downloads/windows/) | Python 3.9 or newer. Use a current 64-bit Python 3 release. There are no pip packages to install. |
| [FFmpeg for Windows](https://ffmpeg.org/download.html#build-windows) | Choose a Windows build with `libx264`. Make both `ffmpeg.exe` and `ffprobe.exe` available on PATH. Check with `ffmpeg -version` and `ffprobe -version` in a new terminal. |

## 2. Play your first four seconds

1. Extract the entire ZIP into a writable folder, for example `C:\Films`. Open the extracted folder containing `guide.py`.
2. Review the source, then double-click **Run Starter.cmd**. It checks your tools and builds and runs local code. It neither installs software nor uploads anything.
3. Open **`renders\starter\starter-guide.mp4`**. Look for an orange ball, one wide shot and a closer tracking shot. The cut lands at two seconds. Expect 96 frames at 24 fps.

Prefer PowerShell? Right-click inside the extracted folder, choose **Open in Terminal** and run these two commands. If your Python command is `py -3`, use that in place of `python` throughout.

```powershell
python doctor.py
python guide.py starter
```

The first run compiles the shared renderer and the sample. Run the second command again to see `Reusing engine` and `Reusing film`. The JSON file beside each MP4 contains its frame count, camera cut list, export time and checksums.

## 3. Direct a scene

**With a coding assistant** open this folder as a local workspace, paste [PROMPT.txt](PROMPT.txt) and add your shot list. The assistant needs permission to edit the folder and run local commands. Review generated C++ before running it. Use the [five-step walkthrough](WORKFLOW.md) if you need a shot list, image prompts or a video prompt.

**By hand** create a copy, then change the first lens in `films/my-film/film.cpp` from `34` to `50`. The ball should appear larger from the same camera position. Keep the original starter intact.

```powershell
python guide.py --new my-film
```

After saving the edit, run the following commands. The first prints the cuts, the second previews shot one, and the third exports the whole film.

```powershell
python guide.py my-film --info
python guide.py my-film --shot 1
python guide.py my-film
```

Open `renders/my-film/my-film-guide.mp4`. The default output is replaced on the next render. Use a fresh path with `--out` to keep a version.

## What the download includes

- The C++ renderer, shader, Python build helper, setup check, a two-shot bouncing ball scene, prompts and documentation. [MIT license](LICENSE).
- The eight benchmark source files are unchanged. Your PC builds its own binaries locally. The finished WHITEOUT scene, character art, paid video generations and account data stay outside the starter.
- The MP4 sets rough camera positions, framing, scale, shot length and movement. A person or coding assistant still stages the shots. The guide has no sound. A separate video model can add the final appearance, performance and sound. It can also change details or miss a cut.
- The measured speed and cost comparisons covered **one new scene and one edit with tools already installed**. Setup, renderer development, image generation and the finished film have separate costs. [Read the test and its limits](BENCHMARK.md).

## Work on one shot at a time

```powershell
python guide.py my-film --shot 2 --out renders/take-02.mp4
python guide.py my-film --start 0 --frames 24
python guide.py my-film --pass clean
python guide.py my-film --pass wire
python guide.py my-film --pass depth
python guide.py my-film --pass ids
```

Shots start at 1 on the command line. Frame numbers start at 0. The clean pass only hides subjects when your scene checks `s.empty`. The optional `--nv` flag uses a supported NVIDIA encoder. The sample defaults to `libx264`.

| Inside [film.cpp](films/starter/film.cpp) | Meaning |
| --- | --- |
| `t.frame`, `t.seconds` | Frame and time in the film |
| `t.shot`, `t.local`, `t.time` | Zero-based shot, frame and time since the cut |
| `t.u` | Progress from 0 to 1 in a multi-frame shot |
| `s.camera` | Position, target, focal length in mm on a 36 mm gate, optional roll in radians |
| `s.box`, `s.tube`, `s.ball` | Shapes in metres with Y up |
| `s.group` | Object group for the ID pass |

See [scene.hpp](engine/scene.hpp) for shapes and [film.hpp](engine/film.hpp) for timing. The renderer works on several frames at once. Calculate poses from the current time so the result works in any processing order.

## Mac conversion prompt

The [Windows ZIP](https://github.com/cth9191/cpp-motion-guide/releases/latest/download/cpp-motion-guide.zip) uses Direct3D 11. On a Mac, extract the ZIP and open the **folder containing `guide.py`** in Codex or another coding assistant. Paste this prompt first. It asks the assistant to make and test a local C++ version using your Mac's CPU. The Windows benchmark only applies to the original GPU version.

```text
I'm on macOS. Help me run this C++ motion guide locally.

Read guide.py, engine/api.hpp, engine/film.hpp, engine/scene.hpp,
engine/preview.hlsl and films/starter/film.cpp. Keep the Windows renderer
and sample film intact. If a Mac launcher already exists, test it first.

Check for Apple Clang with C++17, Python 3.9+, ffmpeg with libx264 and
ffprobe. If something is missing, show me the install steps and wait.
Keep everything local. No cloud video jobs.

If needed, add a separate mac_guide.py and a portable C++ CPU renderer.
Reuse the film's real geometry, camera math and shot list. Replace the
Windows DLL, Direct3D and HLSL path with a local build using clang++.
Handle the near plane, depth, flat shading and fog. Pipe RGB frames
into FFmpeg. Support --new, --info, --shot and full-film export.

Run the unmodified starter. Verify the MP4 with ffprobe. It should be
silent H.264, 1920x1080, 24 fps, exactly 96 frames. Inspect frames
0, 47, 48 and 95. The orange ball goes from a wide shot to a tracking
shot at 2 seconds. Export shot 2 alone and verify it has 48 frames.
Fix any issues. Give me the output path and commands for my own film.
```

Once the sample works, use the [shot list and reference prompts](WORKFLOW.md) with your Mac launcher. [Apple's command line tools](https://developer.apple.com/documentation/xcode/installing-the-command-line-tools/) and [FFmpeg](https://formulae.brew.sh/formula/ffmpeg) cover the compiler and video tools.

## If something goes wrong

- **A command is missing.** Close and reopen your terminal after installation. Run `python doctor.py` for the list of missing prerequisites. The sample itself checks the SDK, GPU and encoder together.
- **The compiler or SDK fails.** Modify the C++ workload in Visual Studio Installer. Try an **x64 Native Tools Command Prompt** with the same commands. If you updated the compiler, rename the local `.build` folder and run the sample again. Keep `films` intact.
- **FFmpeg fails.** Make sure both FFmpeg and FFprobe run in the same terminal. Try the default command without `--nv` and confirm your build has `libx264`.
- **Direct3D fails.** Check the adapter and driver on the local PC. Remote sessions and virtual machines may expose different hardware.
- **The sample works but your film fails.** Run `python guide.py --list`, check the film name, then use `--info`. Use whole positive frame counts. Keep the camera and its target apart and avoid looking straight up or down.

[Watch the original Rise walkthrough](https://www.youtube.com/watch?v=a23gfI0mVqw) for the earlier Three.js version of this workflow.

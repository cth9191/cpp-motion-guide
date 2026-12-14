# C++ Motion Guide

Plan a short film with simple 3D shapes, camera moves and cuts. Preview a silent 1920 × 1080 MP4 locally before spending video credits.

**[Download the starter for Mac and Windows](https://github.com/cth9191/cpp-motion-guide/archive/refs/heads/main.zip)**

[Mac quick start](#mac-quick-start) · [Windows quick start](#windows-quick-start) · [WHITEOUT prompts](WHITEOUT.md) · [Five-step workflow](WORKFLOW.md) · [Benchmark](BENCHMARK.md)

| Computer | Renderer | First command after setup |
| --- | --- | --- |
| Mac, Apple Silicon or Intel | Metal on the GPU, with a CPU fallback | `python3 mac_guide.py --check` |
| Windows x64 | Direct3D 11 on the GPU | `python doctor.py` |

Both use the same `films/starter/film.cpp`. The WHITEOUT speed and cost comparison used the **Windows GPU version**. The sample needs no GitHub login, API key, AI subscription or video credits.

## Mac quick start

1. [Download the full project](https://github.com/cth9191/cpp-motion-guide/archive/refs/heads/main.zip) and double-click the ZIP. If you already have the older starter, extract the new ZIP to a fresh folder. Copy your own film folders into `films/`. Keep the new `engine/` and `mac_guide.py` together.
2. Open Terminal. Type `cd` followed by a space, drag the extracted folder into Terminal and press Return. You should be in the folder containing `mac_guide.py`.
3. You need [Apple's command line tools](https://developer.apple.com/documentation/xcode/installing-the-command-line-tools/), Python 3.9+ and [FFmpeg](https://ffmpeg.org/download.html#build-mac) with `libx264` and `ffprobe`. If you already have them, go straight to the commands.

<details>
<summary>First time on a Mac? Install the tools</summary>

For Apple Clang, run `xcode-select --install` and let the installer finish. Check `python3 --version`. If needed, install [Python for macOS](https://www.python.org/downloads/macos/).

**Apple Silicon** (M-series). With [Homebrew](https://brew.sh/) installed, run `brew install ffmpeg`.

**Intel**. If you have a working FFmpeg build, keep it. We tested the [conda-forge](https://anaconda.org/conda-forge/ffmpeg) build with [micromamba](https://mamba.readthedocs.io/en/latest/installation/micromamba-installation.html). With micromamba installed and initialized, run the following in Terminal.

```sh
micromamba create -n movie-tools -c conda-forge 'ffmpeg=9=gpl_*'
micromamba activate movie-tools
```

Activate the environment again when you start a new Terminal session. To identify your Mac, choose Apple menu → About This Mac and look for the chip or processor.

</details>

Review the source and run these commands in the extracted folder.

```sh
python3 mac_guide.py --check
python3 mac_guide.py starter
open renders/starter/starter-guide.mp4
```

You should see a bouncing orange ball. At two seconds the wide view cuts to a close tracking shot. The sample lasts four seconds, 96 frames at 24 fps. The first run compiles the renderer and film. Later scene edits reuse the renderer.

**The default command uses Metal.** Terminal prints `Metal /` followed by the device name when the GPU draws the frames. If Metal is unavailable, you’ll see the reason and the launcher will retry on the CPU. The JSON file next to the MP4 records `renderer`, `adapter` and `export_seconds`. FFmpeg encodes the MP4 on the CPU in both modes.

<details>
<summary>Choose a renderer or check GPU support</summary>

The default is `--renderer auto`. To require the GPU, run the first command below. It stops with an error if Metal fails. The second command forces the CPU. Both use the same film, framing and cut times.

```sh
python3 mac_guide.py starter --renderer metal --out renders/metal.mp4
python3 mac_guide.py starter --renderer cpu --out renders/cpu.mp4
```

Use fresh filenames with `--out`. To check both renderers and the fallback in a temporary project, run `python3 tests/starter.py --compare-metal --long`.

</details>

[Mac tests](https://github.com/cth9191/cpp-motion-guide/actions/runs/49209557745) on macOS 15 and 26 covered Apple Silicon and Intel. We compared Metal and CPU frames, checked the fallback and exported a 25-second, 12-shot test film. The hosted Macs used Apple’s virtual GPU. On short clips the CPU sometimes finished first. To time your own Mac, render your scene once in each mode, repeat, then compare `export_seconds` in the JSON files.

### Mac prompt for your own film

Open the extracted folder in Codex or your coding assistant. Paste this with your [shot list](WORKFLOW.md).

```text
I'm on macOS. Read README.md, films/starter/film.cpp and engine/scene.hpp.
Run python3 mac_guide.py --check. If a tool is missing, tell me what I need.
Keep the engine, launcher and original starter unchanged.

Create a fresh film with python3 mac_guide.py --new my-film. If that name
is taken, pick a new one. Edit only the new film folder. Block the shots
with simple shapes. Prioritize framing, scale, movement and cut timing.
Plan the cuts in whole frames.

Run python3 mac_guide.py my-film --info, preview a shot with --shot 1,
then export the whole guide with python3 mac_guide.py my-film. Substitute
the name you chose. Inspect both sides of every cut in the actual MP4.
Fix unclear staging and render again. Give me the MP4 path, shot list,
replay command and the renderer and adapter recorded in the JSON file.
Keep this local and stop before any AI video generation.

My brief and shot list go here.
```

On Mac, use `python3 mac_guide.py` in place of `python guide.py` in the examples below. Only the Windows version supports `--nv`. If you only have the old ZIP, you can also use the [conversion prompt](#mac-conversion-prompt).

## Windows quick start

The [original v1.0.0 ZIP](https://github.com/cth9191/cpp-motion-guide/releases/download/v1.0.0/cpp-motion-guide.zip) is also available for anyone following the Windows benchmark.

| You need | What to install or check |
| --- | --- |
| Windows x64 and a GPU | Direct3D feature level 11.0 or higher. The renderer uses hardware graphics. The default encoder runs on the CPU. |
| [Microsoft C++ Build Tools](https://visualstudio.microsoft.com/downloads/#download_build_tools) | Choose **Build Tools for Visual Studio** under Tools. In Visual Studio Installer select **Desktop development with C++**. Include MSVC for x64 and a Windows SDK. A [command-line installation](https://learn.microsoft.com/en-us/cpp/build/building-on-the-command-line) is enough. |
| [Python for Windows](https://www.python.org/downloads/windows/) | Python 3.9 or newer. Use a current 64-bit Python 3 release. There are no pip packages to install. |
| [FFmpeg for Windows](https://ffmpeg.org/download.html#build-windows) | Choose a Windows build with `libx264`. Make both `ffmpeg.exe` and `ffprobe.exe` available on PATH. Check with `ffmpeg -version` and `ffprobe -version` in a new terminal. |

### Play your first four seconds on Windows

1. Extract the entire ZIP into a writable folder, for example `C:\Films`. Open the extracted folder containing `guide.py`.
2. Review the source, then double-click **Run Starter.cmd**. It checks your tools and builds and runs local code. It neither installs software nor uploads anything.
3. Open **`renders\starter\starter-guide.mp4`**. Look for an orange ball, one wide shot and a closer tracking shot. The cut lands at two seconds. Expect 96 frames at 24 fps.

Prefer PowerShell? Right-click inside the extracted folder, choose **Open in Terminal** and run these two commands. If your Python command is `py -3`, use that in place of `python` throughout.

```powershell
python doctor.py
python guide.py starter
```

The first run compiles the shared renderer and the sample. Run the second command again to see `Reusing engine` and `Reusing film`. The JSON file beside each MP4 contains its frame count, camera cut list, export time and checksums.

## Direct a scene

Open this folder in your coding assistant. Paste the [Mac prompt](#mac-prompt-for-your-own-film) or the [Windows prompt](PROMPT.txt) with your shot list. The assistant needs permission to edit the folder and run local commands. Review generated C++ before running it. Use the [five-step walkthrough](WORKFLOW.md) if you need a shot list, image prompts or a video prompt.

To try a manual edit, create a copy and change the first lens in `films/my-film/film.cpp` from `34` to `50`. The ball should appear larger from the same camera position. Keep the original starter intact.

```sh
# Mac
python3 mac_guide.py --new my-film
```

```powershell
# Windows
python guide.py --new my-film
```

After saving the edit, print the cuts, preview shot one and export the whole film.

```sh
# Mac
python3 mac_guide.py my-film --info
python3 mac_guide.py my-film --shot 1
python3 mac_guide.py my-film
```

```powershell
# Windows
python guide.py my-film --info
python guide.py my-film --shot 1
python guide.py my-film
```

Open `renders/my-film/my-film-guide.mp4`. The default output is replaced on the next render. Use a fresh path with `--out` to keep a version.

## What the download includes

- The Windows Direct3D 11 renderer, Mac Metal and CPU renderers, local build tools, two-shot ball scene, prompts and documentation. [MIT license](LICENSE).
- The Windows renderer and starter scene are unchanged. The shared exporter now preserves fractional milliseconds in short MP4 previews. Both launchers build locally. The finished WHITEOUT scene, character art, paid video generations and account data stay outside the starter.
- The MP4 sets rough camera positions, framing, scale, shot length and movement. A person or coding assistant still stages the shots. The guide has no sound. A separate video model can add the final appearance, performance and sound. It can also change details or miss a cut.
- The measured speed and cost comparisons covered **one new scene and one edit with tools already installed**. Setup, renderer development, image generation and the finished film have separate costs. [Read the test and its limits](BENCHMARK.md).

## Work on one shot at a time

These are the Windows commands. On Mac, replace `python guide.py` with `python3 mac_guide.py`.

```powershell
python guide.py my-film --shot 2 --out renders/take-02.mp4
python guide.py my-film --start 0 --frames 24
python guide.py my-film --pass clean
python guide.py my-film --pass wire
python guide.py my-film --pass depth
python guide.py my-film --pass ids
```

Shots start at 1 on the command line. Frame numbers start at 0. The clean pass only hides subjects when your scene checks `s.empty`. On Windows, the optional `--nv` flag uses a supported NVIDIA encoder. The sample defaults to `libx264`.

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

**Starting fresh?** The [current download](#mac-quick-start) already includes Metal and a CPU fallback. This prompt is for anyone who wants to adapt their own copy of the [older Windows-only ZIP](https://github.com/cth9191/cpp-motion-guide/releases/download/v1.0.0/cpp-motion-guide.zip). Open the folder containing `guide.py` in your coding assistant.

<details>
<summary>Copy the Windows-to-Mac conversion prompt</summary>

```text
I'm on macOS. Help me run this C++ motion guide locally.

Read guide.py, engine/api.hpp, engine/film.hpp, engine/scene.hpp,
engine/preview.hlsl and films/starter/film.cpp. Keep the Windows renderer
and sample film intact. If a Mac launcher already exists, test it first.

Check for Apple Clang with C++17, Python 3.9+, ffmpeg with libx264 and
ffprobe. If something is missing, show me the install steps and wait.
Keep everything local. No cloud video jobs.

If needed, add a separate mac_guide.py. Reuse the C++ scene geometry,
camera math and shots. Use Apple Clang and an offscreen Metal renderer
for the Mac. Port the HLSL shading to Metal, including depth, clipping,
shadows and fog. Pipe RGB frames into FFmpeg. Keep a C++ CPU fallback.
Support --new, --info, --shot and full-film export. Report which renderer
drew the frames. Make --renderer metal fail clearly if it cannot use the GPU.

Run the unmodified starter. Verify the MP4 with ffprobe. It should be
silent H.264, 1920x1080, 24 fps, exactly 96 frames. Inspect frames
0, 47, 48 and 95. The orange ball goes from a wide shot to a tracking
shot at 2 seconds. Export shot 2 alone and verify it has 48 frames.
Fix any issues. Give me the output path and commands for my own film.
```

</details>

## If something goes wrong

- **A command is missing.** Close and reopen your terminal after installation. Run `python3 mac_guide.py --check` on Mac or `python doctor.py` on Windows.
- **Mac cannot find the SDK.** Run `xcrun --sdk macosx clang++ --version`. If that fails, check your [Apple developer tools](https://developer.apple.com/documentation/xcode/installing-the-command-line-tools/) and make sure installation has finished.
- **Mac renders on the CPU.** Look for the Metal error above the retry message. Check that `engine/metal.mm` and `engine/preview.metal` are present. Test the device with `python3 mac_guide.py starter --renderer metal --frames 1`. The `--check` command alone verifies the tools.
- **The Windows compiler or SDK fails.** Modify the C++ workload in Visual Studio Installer. Try an **x64 Native Tools Command Prompt** with the same commands. If you updated the compiler, rename the local `.build` folder and run the sample again. Keep `films` intact.
- **FFmpeg fails.** Make sure both FFmpeg and FFprobe run in the same terminal. Try the default command without `--nv` and confirm your build has `libx264`.
- **Direct3D fails.** Check the adapter and driver on the local PC. Remote sessions and virtual machines may expose different hardware.
- **The sample works but your film fails.** Run `python3 mac_guide.py --list` on Mac or `python guide.py --list` on Windows, check the film name, then use `--info`. Use whole positive frame counts. Keep the camera and its target apart and avoid looking straight up or down.

[Watch the original Rise walkthrough](https://www.youtube.com/watch?v=a23gfI0mVqw) for the earlier Three.js version of this workflow.

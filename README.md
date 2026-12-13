# C++ Motion Guide

**Windows x64 · Direct3D 11 · 1080p · 24 fps example · local MP4**

A small Windows renderer for planning a short film before sending it to a video model. A scene describes where things are, when they move and which camera sees them. The renderer projects the scene, resolves depth, shades it and gives the frames to FFmpeg. The output is a silent H.264 movie.

This is the source used for the WHITEOUT C++ benchmark. The example is a bouncing ball from two angles. The archive contains no finished monster scene and requires no paid service.

## What you need

- Windows x64 with a Direct3D 11 GPU.
- Microsoft Visual Studio Build Tools 2019 or newer, with the Desktop development with C++ workload, the x64 compiler and a Windows SDK.
- Python 3.9 or newer and FFmpeg with FFprobe available on PATH. The default video encoder is libx264. NVIDIA users with supported hardware can add --nv to encode on the GPU.

## First run

Download and extract the ZIP, or clone this repository. Open PowerShell in the folder that contains [guide.py](guide.py). Check your installation, then run the sample. The first command checks for the tools. The second builds and runs C++ code on your PC. Review any changes from unfamiliar sources before running them.

    python doctor.py

    python guide.py starter

It will compile the shared library, compile the starter, and render four seconds. Play renders/starter/starter-guide.mp4. Expect two views of a ball and 96 frames at 24 fps. The matching JSON file records what was compiled and how long the export took.

Repeat the command. It should say “Reusing engine” and “Reusing film”. A code change inside a film recompiles that film automatically. The shared library remains available for the next project. The first run includes local compilation. Installing the development tools and designing the renderer are separate work.

## Make your own movie

Create a new folder for each film. Choose a short lowercase name.

    python guide.py --new my-film

Open films/my-film/film.cpp. [The original starter](films/starter/film.cpp) shows the format. Replace the sample shots and stage function, or give [the included prompt](PROMPT.txt) and your shot list to a coding agent. Keep engine and guide.py unchanged. Then run the commands below.

    python guide.py my-film --info
    python guide.py my-film

A shot starts with its name, frame count and staging function. The film sets a frame rate. Time inside a shot starts at zero, and the last frame is one frame before the next cut. A 25-second film at 24 fps has 600 frames. Use a lens in millimetres with a 36 mm gate. Positions use metres with Y up.

## Review one change

    python guide.py my-film --shot 2
    python guide.py my-film --start 0 --frames 24
    python guide.py my-film --pass clean
    python guide.py my-film --pass wire
    python guide.py my-film --pass depth
    python guide.py my-film --pass ids

Shots count from one and frame indices from zero. A clean pass depends on the scene respecting s.empty when drawing actors. The supplied starter demonstrates that choice. Default output names are replaced when you rerender. To keep a named version, add --out and a fresh MP4 path.

## What this includes

guide.py handles compiling, choosing a shot, encoding and validation. The six files inside engine supply triangle drawing, shapes, shading and camera math. films/starter/film.cpp contains the two-shot example. The initial compile creates the shared DLL, import library and local shader copy from this source. Binaries are deliberately built on your machine.

The renderer supplies no character designs, creature assets, performances, automatic rigging, story, AI generation or scoring. A user or coding agent still has to direct and stage the scene. Keep this tool for the camera and pacing. Use separate appearance references for the video model.

## Timing a comparison

For the WHITEOUT test we installed the renderer first. The clock included making the new scene from the written shot list, rendering it, inspecting it and making corrections. The first finished build and the requested edit were timed separately. The timing excludes developing and installing the renderer, building appearances and the final video generation. For a cold start, record tool installation and the first compilation separately.

## Read the sample

At 24 frames per second, the two 48-frame shots last four seconds. For an easy first change, copy the starter with the new-film command above and change the lens in your copy. The last argument in this line sets a 34 mm lens.

~~~cpp
if(t.shot==0) s.camera({-2.8+2*t.u,1.2,7},{-2.25,1,0},34);
~~~

Try 50 in its place. Render just the first shot. The ball should appear larger with the same travel and timing.

    python guide.py my-film --shot 1

| Inside a film | Meaning |
| --- | --- |
| t.frame, t.seconds | Frame and time since the start of the film |
| t.shot, t.local, t.time | Zero-based shot, local frame and seconds since this cut |
| t.u | Progress from 0 on the first frame to 1 on the last frame of a multi-frame shot |
| s.camera | Camera position, point to look at, lens in millimetres and optional roll in radians |
| s.box, s.tube, s.ball | Basic solid shapes for staging the scene |
| s.group | Assignment for the ID pass |

Use [scene.hpp](engine/scene.hpp) for the exact functions and [film.hpp](engine/film.hpp) for timing. The renderer samples frames on worker threads. Calculate an object's pose from the current time. Avoid relying on a previous frame being processed first.

## Taking a guide to a video model

Write the shot list first. Prepare the look of the characters and location independently. Use the MP4 to communicate movement, angles, geography and cuts. Ask the model to invent natural body motion and surfaces from the character and location references. If one shot fails, make a new version of that shot. The local renderer neither sends nor publishes anything.

## If a command fails

- If the compiler is missing, add Desktop development with C++ and a recent Windows SDK in Visual Studio Installer. Open a new terminal after installation.
- If you see an FFmpeg or FFprobe error, check that both commands run in the same terminal. The default encoder needs libx264. If the optional NVENC command fails, remove --nv.
- If the graphics device fails, try on Windows with a hardware adapter that supports Direct3D feature level 11.0. Remote sessions and virtual machines may expose a different device.
- If a toolchain update leaves an old build in use, rename the local .build folder and rerun the sample. Keep your films folder.
- If you have a Mac or Linux computer, this Windows back end would need a port. Three.js may be a better fit for a browser-based workflow.

The repository contains the original eight source files, a documentation and setup layer, and a checksum list. The source files match the WHITEOUT test. The compiled library, finished scenes, reference art and account data are outside this repository.

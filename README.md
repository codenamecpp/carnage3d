# Carnage3D #

![Carnage3D Logo](https://raw.githubusercontent.com/codenamecpp/carnage3d/master/carnage3d_logo.png)

This is open source Grand Theft Auto 1 remake project.

[![Build Status](https://travis-ci.org/codenamecpp/carnage3d.svg?branch=master)](https://travis-ci.org/codenamecpp/carnage3d)
[![Github Stars](https://img.shields.io/github/stars/codenamecpp/carnage3d?logo=github)](https://github.com/codenamecpp/carnage3d/stargazers)
![Platforms](https://img.shields.io/badge/platform-windows%20%7C%20linux-blue) ![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)

## Status ##
Currently it is in very early stage, a progress so far: https://youtu.be/KnqaO0YZzZY

Thanks to modern technologies, it is now possible to play directly in web browser! Try it https://codenamecpp.github.io/carnage3d/web/carnage3D_wasm.html (tested in Chrome v85 64 bits and Firefox v81.0.1 64 bits, will not work in Edge).

## Tools and technologies used ##
* [Box2D](https://github.com/erincatto/box2d)
* [cJSON](https://github.com/DaveGamble/cJSON)
* [Dear ImGui](https://github.com/ocornut/imgui)
* [STB](https://github.com/nothings/stb)
* [GLM](https://github.com/g-truc/glm)
* [GLFW](https://github.com/glfw/glfw)
* [GLEW](https://github.com/nigels-com/glew)
* [OpenAL-Soft](https://github.com/kcat/openal-soft)

## Compiling on Linux ##
At the moment, makefile configured so project will build with clang compiler.

Before build project make sure to install dependencies: 
* apt install libglew-dev libglm-dev libgl1-mesa-dev xorg-dev clang
* apt-get install libopenal-dev

Run these commands in terminal:
* git clone --recurse-submodules https://github.com/codenamecpp/carnage3d
* cd carnage3d
* make

## Compiling with CMake ##
CMake 3.13 or newer is required. The build must be out of source.

Install dependencies:
* Linux: apt install cmake libglew-dev libglfw3-dev libglm-dev libopenal-dev xorg-dev
* macOS: brew install cmake glew glfw glm

Run these commands in terminal:
* git clone --recurse-submodules https://github.com/codenamecpp/carnage3d
* cd carnage3d
* cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
* cmake --build build --parallel

The executable is __build/carnage3d__.

Options:
* __-DWITH_BOX2D=OFF__ - use Box2D 2.4 from the system instead of the bundled one (default is ON)
* __-DCMAKE_BUILD_TYPE=Performance__ - Release build with __-march=native__

## Compiling for Web ##
Install [Emscripten](https://emscripten.org/docs/getting_started/downloads.html), CMake and GLM. The build puts GTA1 game data in the output, by default the demo version from __gamedata/demoversions/GTAECTS/GTADATA__.

Run these commands in terminal:
* git clone --recurse-submodules https://github.com/codenamecpp/carnage3d
* cd carnage3d
* emcmake cmake -S . -B build/web -DCMAKE_BUILD_TYPE=Release
* cmake --build build/web --parallel
* python3 -m http.server -d build/web

Open http://localhost:8000/carnage3D_wasm.html in the browser.

Options:
* __-DWEB_GTADATA_DIR=path__ - use other game data
* __-DGLM_PARENT_DIR=path__ - directory that contains the __glm__ headers directory

## Compiling on Windows ##
You will need Visual Studio 2017 to build the project.
Before compile, add system environment variable __SDKDIR__ with path where all the dependencies lives. These dependencies are:
* GLEW
* GLM
* OpenAL-Soft

## Configure ##
Game needs to be configured before launch, there is example config document in __gamedata/config/sys_config.json.default__ - it must be copy-pasted to same directory but withoud ".default" suffix: __gamedata/config/sys_config.json__ .

Most important param there is __gta_gamedata_location__ - it is location of GTA1 gamedata resources.

## How To Run ##

**Original GTA1 game resources required in order to play (Full or DEMO)**. Demo version still available for download https://www.rockstargames.com/gta/extras/demos.html .

It is possible to download and play demo version of the game easily just typing a few commands in console:
* make get_demoversion
* make run_demoversion

Note that game must be compiled and configured before this step as described above.

Tested on Ubuntu Linux, Windows 7, Windows 10.

## Command Line Params ##

* To start a city at once, without the menu, add command line argument **-city**, for example: **-city san_andreas**. City ids are **liberty_city**, **san_andreas** and **vice_city** (see `gamedata/entities/cities.json`)
* To specify the game data location add argument **-gtadata** followed by path
* To enable split screen mode add **-numplayers**, for example **-numplayers 2**, max 4 players is supported

## Controls ##
It is similar to original:
* **Arrow** keys to walk/drive in directions
* **Space** to slide on car
* **Enter** to enter or exit car
* **Tab** to enable or disable car emergency lights (if it present)
* **Z**, **X** to change current weapon and **Ctrl** to shoot
* **F5** to change the radio station
* **F6** to pause the game
* **F7** to repeat the pager message, **F10** to repeat the mission message
* **F9** to show where you are

When in "Free Look" camera mode, moving with **W**, **S**, **A**, **D** keys. Hold the right mouse button to drag the map, hold the left mouse button to turn the camera.

To change the keys or enable gamepad controls on the desktop, copy `gamedata/config/inputs.json.default` to `gamedata/config/inputs.json`.
Edit `inputs.json` to change the key and button assignments.

Gamepad sticks and triggers always work:
* **Left stick** to walk, steer, drive a train, move a helicopter up and down, or lift the front wheel of a superbike
* **Right stick** to aim on foot, or to turn the tank gun or the fire hose
* **Triggers** to accelerate and to brake or reverse

If GLFW does not recognize your gamepad, download [gamecontrollerdb.txt](https://raw.githubusercontent.com/mdqinc/SDL_GameControllerDB/master/gamecontrollerdb.txt).
Save the file in `gamedata/config/` and restart the game.

## Documentation ##

* [Cities config](docs/cities.md)
* [Music config](docs/music.md)
* [Weapons config](docs/weapons.md)

## Other GTA 1/2 re-implementations ##
* [WebGL-GTA](https://github.com/niklasvh/WebGL-GTA)
* [OpenGTA](http://ogta.fifengine.de/download.html)
* [GTA2NET](https://github.com/andrecarlucci/gta2net)
* [WebGL-GTA2](https://github.com/Kajakklubben/gta2-webgl)
* [GTA2 level viewer](https://github.com/aalin/gta2-level-viewer)
* [gta2.js](https://github.com/aalin/gta2.js)
* [GTAViewer](https://github.com/GitExl/GTAViewer)
* [rust-theft-auto](https://github.com/gaudecker/rust-theft-auto)

## Screenshots ##
First test launch on Linux
![ScreenShot](https://raw.githubusercontent.com/codenamecpp/carnage3d/master/screenshots/WorksOnLinux.png)

Split screen test on Windows
![ScreenShot](https://raw.githubusercontent.com/codenamecpp/carnage3d/master/screenshots/SplitScreenTest.png)

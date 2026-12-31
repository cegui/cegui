# Crazy Eddie's GUI System Mk-2
[![CEGUI logo](https://github.com/cegui/cegui-promo/blob/master/logo/ceguilogo.png)](http://www.cegui.org.uk)

http://www.cegui.org.uk

Copyright ©2004 - 2026 Paul D Turner, The CEGUI Development Team and Contributing Authors

Visit http://static.cegui.org.uk/docs for all your documentation needs! The source of the documentation is in the `doc/doxygen` directory, so you can also generate it yourself with Doxygen.

What follows is just a quick-start guide, go to our doxygen docs for more detailed documentation.

## Features

CEGUI can be extended with modules. Most of them are built automatically if their library is found. The others, such as STB and TGA, can be enabled in CMake:

- **Renderers:** OpenGL, OpenGL ES 2/3, Direct3D 11, Ogre
- **XML parsers:** PugiXML, Expat, Xerces-C++, libxml2, TinyXML2
- **Image codecs:** SDL2, SDL3, STB, TGA, FreeImage, DevIL, SILLY, Corona, PVR

[CEED](https://github.com/cegui/ceed-cpp) is the editor for layouts, imagesets and skins.

## Getting help

Ask questions on our [Discord server](https://discord.com/invite/NJ3fgsw) and report bugs as [GitHub issues](https://github.com/cegui/cegui/issues).

## Available branches and versions

- The CEGUI repository consists of multiple branches:
    - `v0-8` provides the latest stable ABI compatible (to 0.8.X releases) version of CEGUI. Based on the C++03 standard. As this branch is ABI compatible, it is possible to replace CEGUI dynamic libraries of version 0.8.X with newer 0.8.X versions, or vice-versa, without having to recompile project. This branch is also the base for new 0.8.X releases.
    - `v0` is unmaintained. It was meant for the next minor release (0.9), which was never published. Use `v0-8` or `master` instead.
    - `master` is the main development branch for the next major version and requires a C++17 compiler. It **breaks ABI and API** compatibility with 0.8.X and may still change. Test it well before you use it in production.

The `v0-8` branch only gets bug fixes and small changes which do not break the ABI. For production usage we generally recommend a stable release version, see the [release tags](https://github.com/cegui/cegui/tags). However, `master` can be the better choice by now because it has hundreds of bug fixes that `v0-8` does not have. If in doubt which branch to use, feel free to ask us.

## Contributing

We are happiest with **clean pull requests** containing concise commits with **proper commit messages**. We also accept **plain patches** but making it easier for us to just accept your contribution with one click greatly speeds up the review process.

GitHub explains how to [create a pull request from a fork](https://docs.github.com/en/pull-requests/collaborating-with-pull-requests/proposing-changes-to-your-work-with-pull-requests/creating-a-pull-request-from-a-fork).

Please target the `master` branch, also for bug fixes. Changes for the old `v0-8` branch should not break the ABI. For information about ABI/API compatibility, please read this page: https://community.kde.org/Policies/Binary_Compatibility_Issues_With_C%2B%2B

If in doubt which branch to target, please contact us!


## Building CEGUI

The master branch requires CMake 3.10 or newer and a C++17 toolchain, such as Visual Studio 2017 version 15.7 or newer. The legacy scripts in `android/` target NDK r10e. Building master for Android requires a C++17-capable NDK and its CMake toolchain.
The following script is more or less universal for *NIX systems and Windows. Minor changes may be required.

```bash
cd $cegui_folder
# you can call the folder differently but "build" is customary
mkdir build/
cd build/
# run the configure step, or use "cmake-gui ../" to change the options in a GUI
# not all dependencies are required so if some are not found, don't panic and carry on!
cmake -DCMAKE_BUILD_TYPE=Release ../
cmake --build .
```

`CMAKE_BUILD_TYPE` can be one of:

- `Release`: optimized, used if nothing is specified
- `RelWithDebInfo`: optimized with debug information (`-O2 -g` with GCC)
- `Debug`: not optimized, the names of the libraries end with `_d` on Windows and macOS

Visual Studio ignores `CMAKE_BUILD_TYPE`. Open the generated solution and select the build type there, or use `cmake --build . --config RelWithDebInfo`.

## Installing CEGUI
This section only makes sense on *NIX-like systems.

Make sure you have the correct CMAKE_INSTALL_PREFIX set at configure time. Alternatively rerun cmake and set it. By default it should be `/usr/local/` but you may want `/usr/`.

```bash
cd $cegui_folder
cd build/
sudo make install
```

## Running CEGUI samples
If you installed CEGUI system-wide just call:
```bash
CEGUISampleBrowser-9999.0
```

`9999.0` is the version number of the `master` branch. It is preferable to call it from the command line because it will ask you to select a renderer in case you have more than 1 available.

If you have not installed it system-wide, it's a bit more involved and complicated.
```bash
cd $cegui_folder
cd build/bin/
CEGUI_SAMPLE_DATAPATH=../../datafiles ./CEGUISampleBrowser-9999.0
```

## Frequently asked questions

### Why are there so many dependencies?
Only GLM is always **required**, and Iconv on systems other than Windows and Android. All others are **optional** because CEGUI supports many rendering libraries, image codecs and XML parsers. You only need those that you want to use.

### CMake tells me something was not found, is this a problem?
If CMake tells you that **something** was not found, you **shall not panic** ;) ! Most probably it's a harmless message. You should only worry if a dependency you know you need is not found or if no dependencies are found at all. In the latter case, on Windows and macOS, you probably did not put the "dependencies" folder (including the compiled dependencies) into the folder containing all CEGUI files and folders. You can also specify another folder in CMake using the variable `CEGUI_DEPENDENCIES_DIR`.

### What are the version numbers in the DLLs and executables good for?
They serve a very important purpose, so please let us keep them! They allow Linux distributions (and others) to install multiple CEGUI API versions alongside, which eases the migration to new versions.

### Why is the CEGUI cursor slower than the OS cursor?
The CEGUI cursor is drawn with each frame of your application, so it can only move as often as you render. This is the same in every application that draws its own cursor.

### So many DLLs, is this the "DLL hell"? Can I link CEGUI statically?
"DLL hell" does not mean "I see many DLL files, this must be hell!", it is about conflicting versions. But yes, you can link statically with the CMake option `CEGUI_BUILD_STATIC_CONFIGURATION`. Static linking gives you a single executable without CEGUI DLLs, while dynamic linking lets you update CEGUI without linking your application again, as long as the ABI stays the same. We recommend dynamic linking because we test that regularly, so with static linking you may have to add some linked libraries yourself.

### Why is CEGUI slow in my application?
If used correctly, CEGUI performs extremely well, even with hundreds of windows. Measure a Release build first because Debug builds are much slower. Common causes are loading layouts or other resources every frame, updating CEGUI several times per frame and changing windows without need. If this does not help, describe your setup and use case in a [GitHub issue](https://github.com/cegui/cegui/issues).

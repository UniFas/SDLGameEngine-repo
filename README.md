# SDLGameEngine and Xenon 2000 Shooter

This repository contains a small C++20 game engine and a Xenon 2000: Project PCF vertical shooter clone. It is shared by Advanced Game Programming Topics (engine architecture) and Computer Graphics (OpenGL rendering).

## Prerequisites

- Windows 10 or later
- Visual Studio 2022 with **Desktop development with C++**
- Git and CMake 3.25 or newer
- vcpkg, with `VCPKG_ROOT` pointing to its checkout

To install vcpkg once in PowerShell, use the commands from the course toolchain reference:

```powershell
cd C:\
git clone https://github.com/microsoft/vcpkg.git
.\vcpkg\bootstrap-vcpkg.bat
setx VCPKG_ROOT "C:\vcpkg"
```

After `setx`, reopen the terminal or Visual Studio. If you use Visual Studio's bundled vcpkg, point `VCPKG_ROOT` to that installation and use it consistently.

## Build and run

```powershell
git clone <repo>
cd SDLGameEngine-repo
cmake --preset default
cmake --build --preset debug
```

The first configure can take a while because vcpkg builds the pinned dependencies. Run `build\Shooter\Debug\Shooter.exe` from the repository root. The game opens a 640×480 window; close it to exit.

In Visual Studio, choose **File → Open → Folder** and select the repository. CMake Presets configure the project and Shooter is the startup target.

## Controls

Move with the arrow keys or WASD. Hold **Space** to fire missiles. With a gamepad, use the left stick or D-pad to move and the **South** face button to fire (A on Xbox, X on PlayStation).

## Project structure and architecture

- `SDLGameEngine/` is a static library. Its public headers are under `include/engine`; SDL, OpenGL, GLAD, Box2D and GLM stay private to the engine implementation.
- `Shooter/` is the only game target. It links only to the engine and supplies `create_game()`.
- `main()` lives in the engine's `EntryPoint.cpp`. Engine and platform resources use RAII wrappers.
- Shaders (once added) and the complete Shooter assets folder are copied next to the executable after a successful build.

## AddressSanitizer build

```powershell
cmake --preset asan
cmake --build --preset asan
```

## Decisions

- This delivery contains Shooter only. The course toolchain reference shows a Platformer example, but the project brief requires no Platformer target or folder.
- Only gameplay BMPs selected by the brief will be used; other BMP layouts are not assumed. The build copies the full assets folder.
- `Thumbs.db` is ignored by Git.
- SDL3 is selected from the pinned vcpkg baseline without a separate minimum version requirement; this baseline resolved SDL3 3.4.18. Only BMP loading is planned.
- Logical resolution is 640×480 to match `galaxy2.bmp`.
- Background artwork and tiling will be chosen after visual inspection for Stage 5.

## Troubleshooting

- If vcpkg says the baseline is not a valid commit, update the vcpkg checkout with `git -C "$env:VCPKG_ROOT" pull` and retry.
- If dependencies are built twice, check that only one vcpkg installation is used and that `VCPKG_ROOT` points to it.
- If the toolchain file cannot be found, set `VCPKG_ROOT` to the vcpkg checkout and reopen the terminal.
- If configure fails, confirm CMake is at least 3.25 and Visual Studio's C++ workload is installed.

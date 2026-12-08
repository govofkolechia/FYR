# FYR

**FYR** is an independent graphical package manager prototype for openSUSE Tumbleweed.

The first milestone focuses on a clean desktop interface and read-only package discovery. It does not install, remove, or update packages.

## Current features

- Search packages with `zypper search --details`
- List installed packages
- Check available updates
- Native Qt 6 desktop interface

## Requirements

- openSUSE Tumbleweed
- CMake 3.21+
- C++17 compiler
- Qt 6 Widgets
- zypper

Install build dependencies:

```bash
sudo zypper install cmake gcc-c++ qt6-base-devel
```

## Build

```bash
git clone https://github.com/govofkolechia/FYR.git
cd FYR
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/fyr
```

## Safety boundary

This prototype only runs read-only zypper queries. Package-changing operations will require explicit user confirmation and a clear transaction preview before they are implemented.

## Project status

Early development. APIs, layout, and functionality may change.

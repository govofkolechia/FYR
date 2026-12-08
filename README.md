# FYR

**FYR** is an independent graphical package manager for openSUSE Tumbleweed, built with Qt 6 and C++.

The current milestone is a polished, read-only package browser. It queries zypper in the background and presents package information as native GUI rows—never as terminal output.

## Current features

- Discover packages by name or description
- Browse installed packages
- Review available updates
- Native Qt 6 interface with a light, modern visual design
- Friendly status and error messages
- Read-only operation: no package changes are performed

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

This milestone only runs read-only zypper queries. Installing, removing, or updating packages is not implemented. Future package-changing operations must show a transaction preview and require explicit confirmation.

## Project status

Early development. Package output parsing and behavior should be tested on openSUSE Tumbleweed before relying on it.

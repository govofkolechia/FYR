# FYR

**FYR — Package Observatory** is an independent graphical package manager for openSUSE Tumbleweed, built with Qt 6 and C++.

FYR is designed as a focused desktop instrument for inspecting software on your system: a distinctive graphite interface, restrained copper accents, clear package records, and no dashboard clutter.

## Current milestone

A read-only package browser backed by zypper.

- Search available packages by name or description
- Browse installed packages
- Review updates reported by zypper
- Open package records to inspect version, architecture, repository, and status
- Run queries in the background
- Present readable status and error messages instead of terminal output

## Safety boundary

This milestone does not install, remove, or update packages. Queries use `--no-refresh`, so FYR does not trigger a repository refresh. Future system-changing operations must show a transaction preview and require explicit user confirmation.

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

## Project status

Early development. The interface and package-output parsing need to be built and tested on openSUSE Tumbleweed. Package metadata and available fields depend on zypper's output and enabled repositories.

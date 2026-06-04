# FileMesh Parser

## Overview
A C++ 20 Mesh parser for roblox FileMesh meshes. Supports format versions from 1.00 up-to 7.00

## Quick Start

### Prerequisites

- Windows 10/11
- Visual Studio 2026 with C++ Desktop Development
- CMake 3.28+

### Running

#### Building the project:

Release

```powershell
cmake --preset msvc-release
cmake --build --preset build-msvc-release
```

#### Using it:

On the same directory run in powershell

```powershell
.\FileMeshParser.exe --mesh "path\to\mesh"
```

## Info 
V7 Parsing is disabled by default. This is due to draco not compiling in debug. To enable please go to the cmake list and follow the instructions or modify the FileMeshParser.cpp file

## Credits 
@Trinyxt - coder of this project (discord: @trinyxt)

Mesh specifications - [Roblox FileMesh Format Specification](https://devforum.roblox.com/t/roblox-filemesh-format-specification/326114?page=3)

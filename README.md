# Rayfins Studio upgrade

This is an update based on the uploaded **Project Rayfins** archive and keeps the existing layout:

- `Header Files/` contains the project headers and the supplied Raylib SDK headers/library.
- `Source/` contains all C++ source files.
- `RuntimeCore.h` is the umbrella include for `main.cpp`.
- Individual `.cpp` files include their own module headers rather than including `RuntimeCore.h`.

## Included editor features

### Viewport and editing
- Fullscreen on startup; press **F11** to toggle windowed/fullscreen.
- The top-right axis tabs snap the camera to `+X`, `-X`, `+Y`, `-Y`, `+Z`, and `-Z`.
- **Z** cycles four viewport modes:
  1. Wireframe
  2. Solid grey geometry, with no object textures or lighting
  3. Color/material preview, with no lighting or shadows
  4. Rendered preview, with point lights and face-level shadowing
- Move, rotate, and scale gizmos have wider screen-space hit areas and axis-colored hover/selection feedback.
- Vertex picking ray-tests the same 3D sphere radius used to draw each handle, so picking follows the visible handle instead of an unrelated 2D radius.
- **TAB** enters/exits Vertex Editor. **Loop Cut** is only shown on the left shelf in Vertex Editor. Press **K** to toggle it, then click near a quad edge to insert a loop cut.
- Loop Cut follows connected quad faces and subdivides them. It does not plane-slice the mesh into two halves. It works on continuous quad topology; triangle-only/non-quad areas are not loop-cut candidates.

### Creation and scene editing
- Create cube, cylinder, UV sphere, and ground plane primitives.
- Add point lights.
- Hold **Shift** while clicking objects to multi-select; use **Join Selected** to combine selected mesh geometry.
- The right-side Properties panel adjusts an object's RGB base color and assigns a texture image from a path.

### Import and export
- OBJ import is built in and does not need an additional library.
- FBX import/export uses **Assimp**.
- FBX export contains mesh geometry, UV coordinates, diffuse colors, and external texture paths. It does not serialize Raylib headers, library code, or Raylib runtime structures.

### Font
- The application loads Arial from the Windows system font path `C:/Windows/Fonts/arial.ttf` into the variable `editor::arialfont`.
- UI drawing uses `DrawTextEx(arialfont, ...)`.
- No Arial font file is bundled. If Windows cannot find Arial at that path, the UI falls back to Raylib's default font.

## Importing and assigning files

There is no platform-specific file dialog in this patch. Click the path box in the right panel, type or paste a full file path, then click the corresponding action button.

Examples:
- `E:/Assets/house.obj`
- `E:/Assets/house.fbx`
- `E:/Assets/brick_albedo.png`
- `E:/Exports/level_map.fbx`

For a texture, select the mesh, enter the image path under **TEXTURE IMAGE PATH**, and click **Load / Apply Texture**.

## Enabling FBX support with Assimp

The project includes `vcpkg.json` with the `assimp` dependency. With Visual Studio's vcpkg integration/manifest mode enabled, reconfigure CMake so vcpkg installs the dependency.

Manual install:

```powershell
vcpkg install assimp:x64-windows
```

Then configure using your vcpkg toolchain file, for example:

```powershell
cmake -S . -B out/build `
  -DCMAKE_TOOLCHAIN_FILE="C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake"

cmake --build out/build --config Debug
```

If Assimp is not found, the project still configures and builds with OBJ import enabled; the FBX buttons report that Assimp is required.

## Build

Open this folder as a CMake project in Visual Studio, or run:

```powershell
cmake -S . -B out/build
cmake --build out/build --config Debug
```

`CMakeLists.txt` recursively discovers `.cpp` files under `Source/`, so the added modules are included automatically. The CMake file keeps the supplied Raylib paths and sets the MSVC runtime to `/MD` to match the `raylib.lib` CRT noted by the previous `LNK4098` warning.

## Lighting and performance note

Rendered mode uses CPU ray tests from each face center toward point lights to detect occlusion. This produces real hard-shadow visibility changes across low-poly faces and onto the ground plane, but it is a lightweight preview technique rather than a GPU shadow map, soft shadows, or a full PBR renderer. Very dense imported maps can make this mode slower; use Color mode while doing large geometry edits.

## Verification performed

- All project `.cpp` files passed a C++17 syntax-only compile using the Raylib 6.2 headers from the uploaded project.
- CMake configuration completed successfully in this environment.
- A cube-topology check confirmed that an edge loop traverses four connected quad faces and subdivides all four.
- A complete Windows/MSVC link and runtime test could not be performed in this environment.

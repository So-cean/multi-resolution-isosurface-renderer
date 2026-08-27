# CPU reference renderer

The CPU renderer is the correctness baseline for later CUDA, OptiX, and WebGPU implementations. It is deliberately headless and self-contained: CMake, a C++20 compiler, and the standard library are sufficient. OpenMP is detected and used when available.

## Historical behavior reproduced

The implementation preserves the relevant algorithmic structure of the 2022 project:

1. overlapping coarse and fine scalar grids;
2. a bitmap KD-tree that returns all grids contributing at a world-space position;
3. selection of the finest available grid followed by trilinear interpolation;
4. ray/volume-bounds intersection and resolution-dependent marching steps;
5. sign-change detection and adaptive binary refinement of the iso-surface hit;
6. central-difference gradients, surface shading, deterministic supersampling, sRGB conversion, and PNG output.

The historical repositories do not contain the VDB datasets referenced by their JSON files (`single-res small.vdb`, `multi-res small.vdb`, and the corresponding large datasets), nor `sphere.obj`. Consequently, their checked-in `result.png` cannot be reproduced pixel-for-pixel from the repositories alone. The new baseline uses a deterministic analytic field sampled into two overlapping resolution levels. This makes the complete CPU execution path reproducible now while leaving the input layer replaceable when the original datasets become available.

## Build and test

Run the complete configure/build/test workflow from the repository root:

```sh
cmake --workflow --preset cpu-release
```

Or use explicit CMake commands:

```sh
cmake -S . -B build/cpu-release -DISOVIZ_ENABLE_CUDA=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build/cpu-release --config Release
ctest --test-dir build/cpu-release -C Release --output-on-failure
```

## Render

On Windows with the default Visual Studio generator:

```powershell
.\build\cpu-release\native\Release\isoviz_cpu_render.exe assets\cpu-reference.png 640 640 4
```

On a single-config generator such as Unix Makefiles:

```sh
./build/cpu-release/native/isoviz_cpu_render assets/cpu-reference.png 640 640 4
```

The optional arguments are width, height, and samples per pixel. The executable reports primary-ray, volume-sample, KD-query, and elapsed-time counters.

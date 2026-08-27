# IsoViz

[Live WebGPU demo](https://so-cean.github.io/multi-resolution-isosurface-renderer/)

IsoViz is a clean-room modernization of a 2022 computer graphics course project on ray-traced, multi-resolution iso-surface rendering. The project uses two focused GPU backends:

- CUDA for native performance experiments and a high-throughput reference backend;
- WebGPU/WGSL for an interactive browser release.

The repository now includes a deterministic multi-resolution CPU renderer, a versioned dense interchange format, a CUDA volume-generation path checked against the CPU result, and a runnable WebGPU 3D-texture ray marcher. OpenVDB ingestion, sparse brick conversion, and GPU multi-resolution traversal will be added incrementally.

## Current milestone

- `IVOL` v1 float32 volume read/write and trilinear CPU sampling;
- a headless CPU reference renderer with overlapping resolution levels, bitmap KD-tree selection, adaptive iso-surface intersection, gradient shading, deterministic supersampling, and PNG output;
- a native `isoviz_volume_tool` for deterministic IVOL generation and inspection;
- CUDA generation of the shared reference field with CPU/GPU error measurement;
- WebGPU upload of a `64³` scalar texture, box intersection, iso-crossing refinement, gradient normals, and interactive iso-value control;
- native, web, and data-layout tests in CI.

## Historical reference

This is a new repository with independent history. It references, but does not modify, the original course repositories:

- [rhfeiyang/CG-project-2022-fall](https://github.com/rhfeiyang/CG-project-2022-fall)
- [LeeeeTX/CG-project-2022-fall](https://github.com/LeeeeTX/CG-project-2022-fall)

The two historical snapshots contain the same project source; the `rhfeiyang` snapshot additionally includes an Apache 2.0 license file.

## Quick start

### WebGPU prototype

Use a browser with WebGPU support:

```sh
cd web
npm install
npm run dev
```

### Native scaffold

The initial native target has no GPU SDK dependency:

```sh
cmake -S . -B build
cmake --build build
```

For the reproducible CPU baseline, configure, build, and test with one command:

```sh
cmake --workflow --preset cpu-release
```

Then render the reference image (the executable is under `Release/` on Visual Studio builds):

```sh
./build/cpu-release/native/isoviz_cpu_render assets/cpu-reference.png 640 640 4
```

Generate or inspect an IVOL asset with the native tool:

```sh
./build/native/isoviz_volume_tool generate web/public/assets/reference.ivol 64
./build/native/isoviz_volume_tool inspect web/public/assets/reference.ivol
```

The CUDA integration is opt-in:

```sh
cmake -S . -B build -DISOVIZ_ENABLE_CUDA=ON
```

See [CPU reference renderer](docs/CPU_REFERENCE.md), [Architecture](docs/ARCHITECTURE.md), and [Roadmap](docs/ROADMAP.md) for implementation and migration details.

The temporary dense interchange contract is documented in [IVOL format](docs/IVOL_FORMAT.md).

## License

Licensed under the MIT License. See [LICENSE](LICENSE).

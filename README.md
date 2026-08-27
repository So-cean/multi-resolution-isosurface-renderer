# IsoViz

IsoViz is a clean-room modernization of a 2022 computer graphics course project on ray-traced, multi-resolution iso-surface rendering. The project targets three GPU backends:

- CUDA for native performance experiments and a high-throughput reference backend;
- Vulkan compute for portable native rendering;
- WebGPU/WGSL for an interactive browser release.

The repository starts with a small native C++ scaffold and a runnable WebGPU ray-marching prototype. OpenVDB ingestion, sparse brick conversion, multi-resolution traversal, and cross-backend validation will be added incrementally.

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

CUDA and Vulkan integration points are opt-in:

```sh
cmake -S . -B build -DISOVIZ_ENABLE_CUDA=ON -DISOVIZ_ENABLE_VULKAN=ON
```

See [Architecture](docs/ARCHITECTURE.md) and [Roadmap](docs/ROADMAP.md) for the planned migration.

## License

Licensed under the MIT License. See [LICENSE](LICENSE).


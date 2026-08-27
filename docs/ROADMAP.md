# Roadmap

## M0 · Repository bootstrap

- Native CMake target and optional backend switches.
- Browser WebGPU/WGSL proof of life.
- Automated native and web builds.

## M1 · Correctness baseline

- Formalize camera, transfer-function, interpolation, and compositing behavior.
- Add deterministic CPU reference images and image-difference tests.
- Port the original procedural and small VDB-derived scenes.

## M2 · Data pipeline

- Convert OpenVDB into fixed-size sparse bricks and a compact hierarchy.
- Define a versioned binary container shared by native and web clients.
- Add range requests, decompression, and progressive loading.

## M3 · GPU backends

- CUDA ray-marching backend with profiling benchmarks.
- Vulkan compute backend with validation-layer coverage.
- WebGPU backend using the same packed layouts and golden scenes.

## M4 · Rendering quality and performance

- Empty-space skipping and multi-resolution traversal.
- Adaptive sampling, opacity correction, gradients, and transfer-function editing.
- Temporal accumulation and camera-motion quality controls.

## M5 · Web release

- Dataset picker, camera controls, metrics, and graceful capability checks.
- Static deployment with compressed sample datasets.
- Cross-browser visual regression and performance budgets.


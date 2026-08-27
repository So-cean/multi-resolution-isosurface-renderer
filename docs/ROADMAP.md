# Roadmap

## M0 · Repository bootstrap

- [x] Native CMake target and optional backend switches.
- [x] Browser WebGPU/WGSL proof of life.
- [x] Automated native and web builds.

## M1 · Correctness baseline

- [ ] Formalize camera, transfer-function, interpolation, and compositing behavior.
- [x] Add a deterministic CPU scalar-field and trilinear-sampling reference.
- [ ] Add CPU reference images and image-difference tests.
- [ ] Port the original small VDB-derived scenes.

## M2 · Data pipeline

- Convert OpenVDB into fixed-size sparse bricks and a compact hierarchy.
- Define a versioned binary container shared by native and web clients.
- Add range requests, decompression, and progressive loading.

## M3 · GPU backends

- [x] CUDA device path with a CPU/GPU volume-generation correctness check.
- [ ] CUDA ray-marching backend with profiling benchmarks.
- [x] Vulkan instance and physical-device selection.
- [ ] Vulkan compute backend with validation-layer coverage.
- [x] WebGPU dense 3D-texture ray marching.
- [ ] WebGPU sparse-brick traversal using the same packed layouts and golden scenes.

## M4 · Rendering quality and performance

- Empty-space skipping and multi-resolution traversal.
- Adaptive sampling, opacity correction, gradients, and transfer-function editing.
- Temporal accumulation and camera-motion quality controls.

## M5 · Web release

- Dataset picker, camera controls, metrics, and graceful capability checks.
- Static deployment with compressed sample datasets.
- Cross-browser visual regression and performance budgets.

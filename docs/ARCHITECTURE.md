# Architecture

IsoViz separates data preparation, rendering semantics, and GPU backends so that the native and browser implementations can be validated against the same inputs.

## Components

- **Asset pipeline** converts OpenVDB datasets into a web-friendly, versioned brick representation with bounds, level-of-detail metadata, and optional gradients.
- **Render specification** defines camera, transfer function, interpolation, adaptive stepping, shading, and numerical tolerances independent of a shader language.
- **CUDA backend** is the high-throughput native reference and profiling target.
- **Vulkan backend** is the portable native compute/graphics implementation.
- **WebGPU backend** implements the same rendering model in WGSL for browsers.

CUDA, Vulkan, and WebGPU do not share shader source directly. They share test scenes, packed data layouts, parameter definitions, and expected images. This keeps each backend idiomatic and makes cross-backend regressions measurable.

## Intended frame flow

1. Update camera and render settings.
2. Select visible bricks and an appropriate resolution level.
3. Upload or stream missing bricks.
4. Ray march the active volume with empty-space skipping and adaptive steps.
5. Accumulate progressively and tone-map into the presentation surface.


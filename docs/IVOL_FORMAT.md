# IVOL volume format, version 1

IVOL is the small, deterministic interchange format used while the sparse-brick container is being developed. All integers and scalar samples are little-endian.

| Offset | Type | Meaning |
| ---: | --- | --- |
| 0 | `char[4]` | ASCII magic `IVOL` |
| 4 | `uint32` | Version, currently `1` |
| 8 | `uint32` | Width |
| 12 | `uint32` | Height |
| 16 | `uint32` | Depth |
| 20 | `uint32` | Scalar type, `1` means float32 |
| 24 | `float32[]` | X-major voxels: `((z * height) + y) * width + x` |

Coordinates passed to render backends are normalized to `[0, 1]³`. Sampling is trilinear and values outside this box are treated as empty. Version 1 intentionally favors clarity and cross-backend golden tests; the later streaming format will add sparse bricks, per-brick ranges, compression, and level-of-detail metadata.

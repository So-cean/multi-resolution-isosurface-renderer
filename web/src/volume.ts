export interface VolumeData {
  size: number;
  rgba8: Uint8Array<ArrayBuffer>;
}

export function referenceField(x: number, y: number, z: number): number {
  const d1 = (x + 0.25) ** 2 + y ** 2 + z ** 2;
  const d2 = (x - 0.28) ** 2 + 1.21 * y ** 2 + z ** 2;
  const envelope = Math.exp(-2 * (x ** 2 + y ** 2 + z ** 2));
  const waves = 0.12 * envelope * Math.sin(5 * x) * Math.sin(5 * y) * Math.sin(5 * z);
  return Math.min(Math.max((Math.exp(-4 * d1) + 0.85 * Math.exp(-5 * d2) + waves) / 1.4, 0), 1);
}

export function createReferenceVolume(size = 64): VolumeData {
  if (size < 2) throw new Error('Volume size must be at least 2.');
  const rgba8 = new Uint8Array(new ArrayBuffer(size * size * size * 4));
  for (let z = 0; z < size; z += 1) {
    for (let y = 0; y < size; y += 1) {
      for (let x = 0; x < size; x += 1) {
        const px = 2 * x / (size - 1) - 1;
        const py = 2 * y / (size - 1) - 1;
        const pz = 2 * z / (size - 1) - 1;
        const scalar = Math.round(referenceField(px, py, pz) * 255);
        const index = ((z * size + y) * size + x) * 4;
        rgba8[index] = scalar;
        rgba8[index + 1] = scalar;
        rgba8[index + 2] = scalar;
        rgba8[index + 3] = 255;
      }
    }
  }
  return { size, rgba8 };
}

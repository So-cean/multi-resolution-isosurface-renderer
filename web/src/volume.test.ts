import { describe, expect, it } from 'vitest';

import { createReferenceVolume, referenceField } from './volume';

describe('reference volume', () => {
  it('contains a strong center signal and empty corners', () => {
    expect(referenceField(0, 0, 0)).toBeGreaterThan(0.5);
    expect(referenceField(-1, -1, -1)).toBeLessThan(0.05);
  });

  it('packs x-major RGBA voxels for WebGPU upload', () => {
    const volume = createReferenceVolume(8);
    expect(volume.rgba8).toHaveLength(8 * 8 * 8 * 4);
    for (let index = 0; index < volume.rgba8.length; index += 4) {
      expect(volume.rgba8[index + 1]).toBe(volume.rgba8[index]);
      expect(volume.rgba8[index + 2]).toBe(volume.rgba8[index]);
      expect(volume.rgba8[index + 3]).toBe(255);
    }
  });
});

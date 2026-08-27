import { describe, expect, it } from 'vitest';

import { parseIvol, volumeToRgba8 } from './ivol';

function makeIvol(): ArrayBuffer {
  const values = [0, 0.25, 0.5, 0.75, 1, 0.125, 0.625, 0.875];
  const buffer = new ArrayBuffer(24 + values.length * 4);
  const bytes = new Uint8Array(buffer);
  bytes.set([0x49, 0x56, 0x4f, 0x4c]);
  const view = new DataView(buffer);
  view.setUint32(4, 1, true);
  view.setUint32(8, 2, true);
  view.setUint32(12, 2, true);
  view.setUint32(16, 2, true);
  view.setUint32(20, 1, true);
  values.forEach((value, index) => view.setFloat32(24 + index * 4, value, true));
  return buffer;
}

describe('IVOL parser', () => {
  it('reads the versioned little-endian payload', () => {
    const volume = parseIvol(makeIvol());
    expect([volume.width, volume.height, volume.depth]).toEqual([2, 2, 2]);
    expect(Array.from(volume.values)).toEqual([0, 0.25, 0.5, 0.75, 1, 0.125, 0.625, 0.875]);
  });

  it('converts float samples into a filterable WebGPU texture payload', () => {
    const texture = volumeToRgba8(parseIvol(makeIvol()));
    expect(texture.rgba8).toHaveLength(32);
    expect(Array.from(texture.rgba8.slice(0, 8))).toEqual([0, 0, 0, 255, 64, 64, 64, 255]);
  });

  it('rejects corrupt headers and truncated payloads', () => {
    const corrupt = makeIvol();
    new Uint8Array(corrupt)[0] = 0;
    expect(() => parseIvol(corrupt)).toThrow(/magic/i);
    expect(() => parseIvol(makeIvol().slice(0, 28))).toThrow(/payload size/i);
  });
});

export interface DenseVolume {
  width: number;
  height: number;
  depth: number;
  values: Float32Array<ArrayBuffer>;
}

export interface TextureVolume {
  width: number;
  height: number;
  depth: number;
  rgba8: Uint8Array<ArrayBuffer>;
}

const HEADER_BYTES = 24;
const VERSION = 1;
const FLOAT32_SCALAR = 1;

export function parseIvol(buffer: ArrayBuffer): DenseVolume {
  if (buffer.byteLength < HEADER_BYTES) throw new Error('IVOL header is truncated.');
  const bytes = new Uint8Array(buffer, 0, 4);
  if (bytes[0] !== 0x49 || bytes[1] !== 0x56 || bytes[2] !== 0x4f || bytes[3] !== 0x4c) {
    throw new Error('IVOL magic is invalid.');
  }

  const view = new DataView(buffer);
  const version = view.getUint32(4, true);
  const width = view.getUint32(8, true);
  const height = view.getUint32(12, true);
  const depth = view.getUint32(16, true);
  const scalarType = view.getUint32(20, true);
  if (version !== VERSION) throw new Error(`Unsupported IVOL version: ${version}.`);
  if (scalarType !== FLOAT32_SCALAR) throw new Error(`Unsupported IVOL scalar type: ${scalarType}.`);
  if (width < 2 || height < 2 || depth < 2) throw new Error('IVOL dimensions must each be at least 2.');

  const voxelCount = width * height * depth;
  const expectedBytes = HEADER_BYTES + voxelCount * 4;
  if (!Number.isSafeInteger(voxelCount) || expectedBytes !== buffer.byteLength) {
    throw new Error(`IVOL payload size mismatch: expected ${expectedBytes}, received ${buffer.byteLength}.`);
  }

  const values = new Float32Array(new ArrayBuffer(voxelCount * 4));
  for (let index = 0; index < voxelCount; index += 1) {
    values[index] = view.getFloat32(HEADER_BYTES + index * 4, true);
  }
  return { width, height, depth, values };
}

export function volumeToRgba8(volume: DenseVolume): TextureVolume {
  const rgba8 = new Uint8Array(new ArrayBuffer(volume.values.length * 4));
  for (let index = 0; index < volume.values.length; index += 1) {
    const scalar = Math.round(Math.min(Math.max(volume.values[index], 0), 1) * 255);
    const target = index * 4;
    rgba8[target] = scalar;
    rgba8[target + 1] = scalar;
    rgba8[target + 2] = scalar;
    rgba8[target + 3] = 255;
  }
  return { width: volume.width, height: volume.height, depth: volume.depth, rgba8 };
}

export async function loadIvol(url: string): Promise<DenseVolume> {
  const response = await fetch(url);
  if (!response.ok) throw new Error(`Could not load volume (${response.status} ${response.statusText}).`);
  return parseIvol(await response.arrayBuffer());
}

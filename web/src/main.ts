import './style.css';
import shaderSource from './shader.wgsl?raw';
import { loadIvol, volumeToRgba8 } from './ivol';

function requireElement<T extends Element>(selector: string): T {
  const element = document.querySelector<T>(selector);
  if (!element) throw new Error(`Required UI element is missing: ${selector}`);
  return element;
}

const canvas = requireElement<HTMLCanvasElement>('#viewport');
const status = requireElement<HTMLParagraphElement>('#status');
const isoInput = requireElement<HTMLInputElement>('#iso');
const isoOutput = requireElement<HTMLOutputElement>('#iso-output');

async function start(): Promise<void> {
  if (!navigator.gpu) {
    status.textContent = 'WebGPU is unavailable in this browser.';
    return;
  }

  const adapter = await navigator.gpu.requestAdapter();
  if (!adapter) {
    status.textContent = 'No compatible GPU adapter was found.';
    return;
  }

  const device = await adapter.requestDevice();
  const maybeContext = canvas.getContext('webgpu');
  if (!maybeContext) throw new Error('Could not create a WebGPU canvas context.');
  const context: GPUCanvasContext = maybeContext;

  status.textContent = 'Loading shared IVOL asset…';
  const denseVolume = await loadIvol(`${import.meta.env.BASE_URL}assets/reference.ivol`);
  const volume = volumeToRgba8(denseVolume);
  const format = navigator.gpu.getPreferredCanvasFormat();
  const volumeTexture = device.createTexture({
    label: 'reference scalar volume',
    size: [volume.width, volume.height, volume.depth],
    dimension: '3d',
    format: 'rgba8unorm',
    usage: GPUTextureUsage.TEXTURE_BINDING | GPUTextureUsage.COPY_DST,
  });
  device.queue.writeTexture(
    { texture: volumeTexture },
    volume.rgba8,
    { bytesPerRow: volume.width * 4, rowsPerImage: volume.height },
    [volume.width, volume.height, volume.depth],
  );
  const volumeSampler = device.createSampler({
    label: 'trilinear volume sampler',
    addressModeU: 'clamp-to-edge',
    addressModeV: 'clamp-to-edge',
    addressModeW: 'clamp-to-edge',
    magFilter: 'linear',
    minFilter: 'linear',
  });
  const uniformBuffer = device.createBuffer({
    label: 'frame uniforms',
    size: 32,
    usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST,
  });

  const module = device.createShaderModule({ label: 'iso-surface shader', code: shaderSource });
  const pipeline = device.createRenderPipeline({
    label: 'iso-surface pipeline',
    layout: 'auto',
    vertex: { module, entryPoint: 'vertexMain' },
    fragment: { module, entryPoint: 'fragmentMain', targets: [{ format }] },
    primitive: { topology: 'triangle-list' },
  });
  const bindGroup = device.createBindGroup({
    layout: pipeline.getBindGroupLayout(0),
    entries: [
      { binding: 0, resource: { buffer: uniformBuffer } },
      { binding: 1, resource: volumeTexture.createView() },
      { binding: 2, resource: volumeSampler },
    ],
  });

  function resize(): void {
    const scale = Math.min(window.devicePixelRatio, 2);
    canvas.width = Math.max(1, Math.floor(canvas.clientWidth * scale));
    canvas.height = Math.max(1, Math.floor(canvas.clientHeight * scale));
    context.configure({ device, format, alphaMode: 'opaque' });
  }

  const startedAt = performance.now();
  function frame(now: number): void {
    const isoValue = Number(isoInput!.value);
    isoOutput!.value = isoValue.toFixed(2);
    device.queue.writeBuffer(
      uniformBuffer,
      0,
      new Float32Array([
        canvas.width,
        canvas.height,
        (now - startedAt) / 1000,
        isoValue,
        1 / Math.max(volume.width, volume.height, volume.depth),
        0,
        0,
        0,
      ]),
    );

    const encoder = device.createCommandEncoder({ label: 'frame encoder' });
    const pass = encoder.beginRenderPass({
      colorAttachments: [{
        view: context.getCurrentTexture().createView(),
        clearValue: { r: 0.01, g: 0.02, b: 0.02, a: 1 },
        loadOp: 'clear',
        storeOp: 'store',
      }],
    });
    pass.setPipeline(pipeline);
    pass.setBindGroup(0, bindGroup);
    pass.draw(3);
    pass.end();
    device.queue.submit([encoder.finish()]);
    requestAnimationFrame(frame);
  }

  resize();
  window.addEventListener('resize', resize);
  status.textContent = `WebGPU active · ${volume.width}×${volume.height}×${volume.depth} IVOL`;
  requestAnimationFrame(frame);
}

start().catch((error: unknown) => {
  console.error(error);
  status.textContent = error instanceof Error ? error.message : 'WebGPU startup failed.';
});

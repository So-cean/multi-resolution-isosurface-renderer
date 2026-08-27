struct Uniforms {
  resolution: vec2f,
  time: f32,
  isoValue: f32,
  voxelStep: f32,
  _padding0: f32,
  _padding1: f32,
  _padding2: f32,
}

@group(0) @binding(0) var<uniform> uniforms: Uniforms;
@group(0) @binding(1) var volumeTexture: texture_3d<f32>;
@group(0) @binding(2) var volumeSampler: sampler;

struct VertexOutput {
  @builtin(position) position: vec4f,
}

@vertex
fn vertexMain(@builtin(vertex_index) index: u32) -> VertexOutput {
  let positions = array<vec2f, 3>(
    vec2f(-1.0, -1.0),
    vec2f(3.0, -1.0),
    vec2f(-1.0, 3.0),
  );
  var output: VertexOutput;
  output.position = vec4f(positions[index], 0.0, 1.0);
  return output;
}

fn sampleVolume(p: vec3f) -> f32 {
  return textureSampleLevel(volumeTexture, volumeSampler, p + vec3f(0.5), 0.0).r;
}

fn normalAt(p: vec3f) -> vec3f {
  let e = uniforms.voxelStep;
  let dx = sampleVolume(p + vec3f(e, 0.0, 0.0)) - sampleVolume(p - vec3f(e, 0.0, 0.0));
  let dy = sampleVolume(p + vec3f(0.0, e, 0.0)) - sampleVolume(p - vec3f(0.0, e, 0.0));
  let dz = sampleVolume(p + vec3f(0.0, 0.0, e)) - sampleVolume(p - vec3f(0.0, 0.0, e));
  return normalize(vec3f(dx, dy, dz));
}

fn intersectBox(origin: vec3f, direction: vec3f) -> vec2f {
  let inverseDirection = 1.0 / direction;
  let t0 = (-vec3f(0.5) - origin) * inverseDirection;
  let t1 = (vec3f(0.5) - origin) * inverseDirection;
  let near3 = min(t0, t1);
  let far3 = max(t0, t1);
  return vec2f(max(max(near3.x, near3.y), near3.z), min(min(far3.x, far3.y), far3.z));
}

@fragment
fn fragmentMain(@builtin(position) coord: vec4f) -> @location(0) vec4f {
  let uv = (coord.xy * 2.0 - uniforms.resolution) / uniforms.resolution.y;
  let angle = uniforms.time * 0.12;
  let rayOrigin = vec3f(1.75 * sin(angle), 0.3, 1.75 * cos(angle));
  let forward = normalize(-rayOrigin);
  let right = normalize(cross(forward, vec3f(0.0, 1.0, 0.0)));
  let cameraUp = cross(right, forward);
  let rayDirection = normalize(forward * 1.65 + right * uv.x + cameraUp * uv.y);
  let hitRange = intersectBox(rayOrigin, rayDirection);
  var distanceAlongRay = max(hitRange.x, 0.0);
  var hit = false;
  var hitPoint = vec3f(0.0);
  var previousValue = sampleVolume(rayOrigin + rayDirection * distanceAlongRay);
  let stepSize = 0.006;

  for (var i = 0; i < 320; i++) {
    if (distanceAlongRay > hitRange.y) { break; }
    hitPoint = rayOrigin + rayDirection * distanceAlongRay;
    let currentValue = sampleVolume(hitPoint);
    if ((previousValue - uniforms.isoValue) * (currentValue - uniforms.isoValue) <= 0.0
        && abs(currentValue - previousValue) > 0.00001) {
      let blend = clamp((uniforms.isoValue - previousValue) / (currentValue - previousValue), 0.0, 1.0);
      hitPoint -= rayDirection * stepSize * (1.0 - blend);
      hit = true;
      break;
    }
    previousValue = currentValue;
    distanceAlongRay += stepSize;
  }

  let background = mix(vec3f(0.018, 0.055, 0.047), vec3f(0.055, 0.14, 0.11), max(uv.y * 0.5 + 0.5, 0.0));
  if (!hit) { return vec4f(background, 1.0); }

  let normal = normalAt(hitPoint);
  let light = normalize(vec3f(-0.5, 0.8, 0.7));
  let diffuse = max(dot(normal, light), 0.0);
  let rim = pow(1.0 - max(dot(normal, -rayDirection), 0.0), 2.5);
  let depthFade = 1.0 - 0.25 * clamp(distanceAlongRay / 2.5, 0.0, 1.0);
  let color = (vec3f(0.14, 0.68, 0.44) * (0.18 + diffuse * 0.82) + vec3f(0.28, 0.9, 0.65) * rim) * depthFade;
  return vec4f(color, 1.0);
}

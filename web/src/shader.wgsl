struct Uniforms {
  resolution: vec2f,
  time: f32,
  isoValue: f32,
}

@group(0) @binding(0) var<uniform> uniforms: Uniforms;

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

fn scalarField(p: vec3f) -> f32 {
  let wobble = 0.09 * sin(p.x * 5.0 + uniforms.time * 0.7)
             * cos(p.y * 4.0 - uniforms.time * 0.4);
  return length(p) - 0.78 + wobble;
}

fn normalAt(p: vec3f) -> vec3f {
  let e = 0.002;
  let dx = scalarField(p + vec3f(e, 0.0, 0.0)) - scalarField(p - vec3f(e, 0.0, 0.0));
  let dy = scalarField(p + vec3f(0.0, e, 0.0)) - scalarField(p - vec3f(0.0, e, 0.0));
  let dz = scalarField(p + vec3f(0.0, 0.0, e)) - scalarField(p - vec3f(0.0, 0.0, e));
  return normalize(vec3f(dx, dy, dz));
}

@fragment
fn fragmentMain(@builtin(position) coord: vec4f) -> @location(0) vec4f {
  let uv = (coord.xy * 2.0 - uniforms.resolution) / uniforms.resolution.y;
  let rayOrigin = vec3f(0.0, 0.0, 2.7);
  let rayDirection = normalize(vec3f(uv, -1.7));
  var distanceAlongRay = 0.0;
  var hit = false;
  var hitPoint = vec3f(0.0);

  for (var i = 0; i < 128; i++) {
    hitPoint = rayOrigin + rayDirection * distanceAlongRay;
    let distanceToSurface = scalarField(hitPoint) - uniforms.isoValue;
    if (abs(distanceToSurface) < 0.0015) {
      hit = true;
      break;
    }
    distanceAlongRay += max(abs(distanceToSurface) * 0.55, 0.004);
    if (distanceAlongRay > 6.0) { break; }
  }

  let background = mix(vec3f(0.018, 0.055, 0.047), vec3f(0.055, 0.14, 0.11), max(uv.y * 0.5 + 0.5, 0.0));
  if (!hit) { return vec4f(background, 1.0); }

  let normal = normalAt(hitPoint);
  let light = normalize(vec3f(-0.5, 0.8, 0.7));
  let diffuse = max(dot(normal, light), 0.0);
  let rim = pow(1.0 - max(dot(normal, -rayDirection), 0.0), 2.5);
  let color = vec3f(0.14, 0.68, 0.44) * (0.18 + diffuse * 0.82) + vec3f(0.28, 0.9, 0.65) * rim;
  return vec4f(color, 1.0);
}


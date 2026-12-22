#version 450

// Replace the lookup tables with vertex attributes when loading a mesh.
const vec2 positions[3] = vec2[](
    vec2(0.0, 0.72), vec2(-0.64, -0.56), vec2(0.64, -0.56)
);

const vec3 colors[3] = vec3[](
    vec3(1.0, 0.68, 0.36), vec3(0.18, 0.88, 0.82), vec3(0.43, 0.46, 1.0)
);

layout(location = 0) out vec3 color;

void main()
{
    gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
    gl_Position.y *= -1.0; // Vulkan viewport coordinates increase downwards.
    color = colors[gl_VertexIndex];
}

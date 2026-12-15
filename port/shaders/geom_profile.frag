#version 450
layout(location = 0) out vec4 color;
layout(location = 1) out vec2 velocity;
layout(location = 2) out vec4 coverage;

void main()
{
    color = vec4(0.5);
    velocity = vec2(0.0);
    coverage = vec4(1.0);
}

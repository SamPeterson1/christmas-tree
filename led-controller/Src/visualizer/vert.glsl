#version 330 core
layout (location = 0) in vec3 in_pos;
layout (location = 1) in vec3 in_color;
layout (location = 2) in int in_index;

uniform mat4 proj;
uniform mat4 view;

uniform float pointSize;
uniform float width;
uniform float height;

out vec2 pos;
out vec3 color;
out float zCoord;
flat out int passIndex;

void main()
{
    passIndex = in_index;

    vec4 transformed_pos = proj * view * vec4(in_pos, 1.0);
    transformed_pos -= vec4(pointSize / width, pointSize / height, 0.0, 0.0) * transformed_pos.w;

    pos = transformed_pos.xy / transformed_pos.w;
    color = in_color;
    zCoord = (view * vec4(in_pos, 1.0)).z;

    gl_Position = transformed_pos;
}
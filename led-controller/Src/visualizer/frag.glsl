#version 330 core

in vec2 pos;
in vec3 color;
in float zCoord;
flat in int passIndex;

uniform float pointSize;
uniform float width;
uniform float height;
uniform int selectedIndex;

uniform bool isLine;

out vec4 FragColor;

void main()
{
    if (isLine) {
        if (selectedIndex != passIndex) {
            discard;
        }

        FragColor = vec4(1.0, 0.0, 0.0, 1.0);
        return;
    }

    if (selectedIndex != -1 && selectedIndex != passIndex) {
        discard;
    }

    vec2 distVec = gl_FragCoord.xy - vec2((pos.x + 1) * width / 2, (pos.y + 1) * height / 2);
    
    float dist = sqrt(dot(distVec, distVec));

    if (dist > pointSize) {
        discard;
    }

    FragColor = mix(vec4(color, 1.0f), vec4(0.3, 0.3, 0.3, 1.0), smoothstep(pointSize - 1.0, pointSize, dist));
} 
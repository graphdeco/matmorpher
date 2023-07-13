#version 450 core

layout (binding = 0) uniform sampler2D mixmap;
layout (binding = 1) uniform sampler2D aTexture;

uniform int showTexture;
uniform float pencilRadius;
uniform vec2 mousePos;
uniform bool showPencilRadius;

in vec2 texCoords;

out vec4 fragColor;


void main()
{   
    vec3 col = vec3(0.);
    switch(showTexture) {
    case 6: col = texture(mixmap, texCoords).rgb; break;
    default: col = texture(aTexture, texCoords).rgb;
    }

    if(showPencilRadius) {
        float r = pencilRadius;
        float d = distance(mousePos, texCoords);
        float w = 0.005;
        float s = smoothstep(r-w,r,d)*smoothstep(r+w,r,d) * 0.75;
        col = mix(col, vec3(1.,1.,0.2), s);
    }

    fragColor = vec4(col, 1.);
}
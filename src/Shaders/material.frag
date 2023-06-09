#version 450 core

layout (binding = 0) uniform sampler2D color;
layout (binding = 1) uniform sampler2D gcolor;
layout (binding = 2) uniform sampler2D height;
layout (binding = 3) uniform sampler2D metallic;
layout (binding = 4) uniform sampler2D normal;
layout (binding = 5) uniform sampler2D roughness;
layout (binding = 6) uniform sampler2D warpmap;
layout (binding = 7) uniform sampler2D mixMask;

uniform int what;
uniform float pencilRadius;
uniform vec2 mousePos;

in vec2 texCoords;
in vec2 warpOffset;

out vec4 fragColor;


float lineDist(vec2 p, vec4 line) {
    vec2 a = line.xy;
    vec2 u = line.zw;
    vec2 ap = p - a;
    return length(ap - dot(ap, u) * u);
}

vec3 warpgrid(){
    vec4 hline = vec4(0.5, 0.5, 1., 0.);
    vec2 uv = texCoords;
    float n = 100.;
    float d = 1.;
    for(float i = 0.; i < n; ++i){
        vec4 h = vec4(0.5, i/n+0.5/n, 1., 0.);
        vec4 v = h.yxwz;
        d = min(d, lineDist(uv, h));
        d = min(d, lineDist(uv, v));
    }
    float s = smoothstep(0.002, 0.001, d);
    return mix(vec3(1.), vec3(1.,0.,0.), s);
}

void main()
{   
    vec3 col = vec3(0.);
    switch(what){
        case 0: col = texture(color, texCoords).rgb; break;
        case 1: col = texture(gcolor, texCoords).rgb; break;
        case 2: col = texture(height, texCoords).rrr; break;
        case 3: col = texture(metallic, texCoords).rrr; break;
        case 4: col = texture(normal, texCoords).xyz; break;
        case 5: col = texture(roughness, texCoords).rrr; break;
        case 6: col = warpgrid(); break;
        case 7: col = texture(mixMask, texCoords+warpOffset).rgb; break;
        default: col = vec3(1.,0.,0.);
    }

    // pencil radius
    float r = pencilRadius;
    float d = distance(mousePos, texCoords+warpOffset);
    float w = 0.005;
    float s = smoothstep(r-w,r,d)*smoothstep(r+w,r,d) * 0.75;
    col = mix(col, vec3(1.,0.4,0.1), s);

    fragColor = vec4(col, 1.);
}
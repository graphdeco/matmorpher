#version 450 core

layout (binding = 0) uniform sampler2D previous;

in vec2 texCoords;

out vec4 fragColor;

uniform vec2 mousePos;
uniform vec4 globalVal;
uniform float increment;
uniform float radius;
uniform int material;
uniform bool wrap;


void main()
{
    if(globalVal.x >= 0.) {
        fragColor = globalVal;
        return;
    }

    vec4 prev = texture(previous, texCoords);

    float dst = length(texCoords - mousePos);
    if(wrap){
        dst = min(dst, length(texCoords - vec2(1.,0.) - mousePos));
        dst = min(dst, length(texCoords + vec2(1.,0.) - mousePos));
        dst = min(dst, length(texCoords - vec2(0.,1.) - mousePos));
        dst = min(dst, length(texCoords + vec2(0.,1.) - mousePos));
        dst = min(dst, length(texCoords + vec2(1.,1.) - mousePos));
    }
    float add = increment * smoothstep(radius, 0., dst);

    vec4 m = vec4(0.);
    switch(material){
        case 0: m.x = 1.; break;
        case 1: m.y = 1.; break;
        case 2: m.z = 1.; break;
        case 3: m.w = 1.; break;
    }
    vec4 new = prev;
    float k = dot(1.-m, prev);
    if(k > 0.){
        new += m*add - (1.-m)*(prev/k)*add;
        new = clamp(new, 0., 1.);
    }

    fragColor = new;
}
#version 450 core

layout (binding = 0) uniform sampler2D previous;

in vec2 texCoords;

out vec4 fragColor;

uniform vec2 mousePos;
uniform vec4 globalVal;
uniform float increment;
uniform float radius;
uniform int material;

void main()
{
    if(globalVal.x >= 0.) {
        fragColor = globalVal;
        return;
    }

    vec4 prev = texture(previous, texCoords);

    float dst = length(texCoords - mousePos);
    float add = increment * smoothstep(radius, 0., dst);
    
    float count = dot(vec4(greaterThan(prev, vec4(0.))), vec4(1.));

    float sub = -add/count;
    vec4 diff = vec4(0.);

    switch(material){
        case 0: diff = vec4(add, sub, sub, sub); break;
        case 1: diff = vec4(sub, add, sub, sub); break;
        case 2: diff = vec4(sub, sub, add, sub); break;
        case 3: diff = vec4(sub, sub, sub, add); break;
    }

    vec4 new = clamp(prev + diff, 0., 1.);
    fragColor = new;
}
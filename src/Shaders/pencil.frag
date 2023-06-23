#version 450 core

layout (binding = 0) uniform sampler2D previous;

in vec2 texCoords;

out vec4 fragColor;

uniform vec2 mousePos;
uniform vec4 globalVal;
uniform float increment;
uniform float radius;
uniform int material;

float getComponent(vec4 v, int i){
    switch(i){
        case 0: return v.x;
        case 1: return v.y;
        case 2: return v.z;
        case 3: return v.w;
    }
    return 0.;
}

void setComponent(inout vec4 v, int i, float x){
    switch(i){
        case 0: v.x = x;
        case 1: v.y = x;
        case 2: v.z = x;
        case 3: v.w = x;
    }
}

void main()
{
    if(globalVal.x >= 0.) {
        fragColor = globalVal;
        return;
    }

    vec4 prev = texture(previous, texCoords);

    float dst = length(texCoords - mousePos);
    float add = increment * smoothstep(radius, 0., dst);
    
    float count = 0.;
    for(int i = 0; i < 4; i++){
        if(i != material && getComponent(prev, i) > 0.)
            count++;
    }

    float sub = -add/(count-1.);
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
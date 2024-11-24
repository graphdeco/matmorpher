#version 450 core

#extension GL_ARB_enhanced_layouts : enable

#define PI 3.14159265


layout (binding = 0) uniform sampler2D gDepth;
layout (binding = 1) uniform sampler2D gWorldPos;
layout (binding = 2) uniform sampler2D gTexCoords;
layout (binding = 3) uniform sampler2D gColor;
layout (binding = 4) uniform sampler2D gMetallic;
layout (binding = 5) uniform sampler2D gRoughness;
layout (binding = 6) uniform sampler2D gNormal;
layout (binding = 7) uniform sampler2D ssaoTexture;
layout (binding = 8) uniform samplerCube irradianceMap;
layout (binding = 9) uniform samplerCube prefilterMap;
layout (binding = 10) uniform sampler2D brdfLUT; 

in vec2 texCoords;

out vec4 fragColor;

uniform bool colorOnly;
uniform bool colorIsGrayscale;

uniform vec3 camPos;

uniform bool ssaoEnabled;

vec3 worldPos;
vec2 worldTexCoords;

// lighting from https://learnopengl.com/code_viewer_gh.php?code=src/6.pbr/2.2.2.ibl_specular_textured/2.2.2.pbr.fs


// vec3 F_Schlick(vec3 f0, float f90, float u) {
//     return f0 + (f90 - f0) * pow(1.f - u, 5.f);
// }

// float Fr_DisneyDiffuse(float NdotV, float NdotL, float LdotH, float linearRoughness) {
//     float energyBias = mix(0., 0.5, linearRoughness);
//     float energyFactor = mix(1.0, 1.0 / 1.51, linearRoughness);
//     float fd90 = energyBias + 2.0 * LdotH * LdotH * linearRoughness;
//     vec3 f0 = vec3(1.0f, 1.0f, 1.0f);
//     float lightScatter = F_Schlick(f0, fd90, NdotL).r;
//     float viewScatter = F_Schlick(f0, fd90, NdotV).r;
//     return lightScatter * viewScatter * energyFactor;
// }

// float V_SmithGGXCorrelated(float NdotL, float NdotV, float alphaG) {
//     // Optimized version of G_SmithGGX Correlated
//     float alphaG2 = alphaG * alphaG;
//     // Caution : the " NdotL *" and " NdotV *" are explicitely inversed , this is not a mistake .
//     float Lambda_GGXV = NdotL * sqrt((-NdotV * alphaG2 + NdotV) * NdotV + alphaG2);
//     float Lambda_GGXL = NdotV * sqrt((-NdotL * alphaG2 + NdotL) * NdotL + alphaG2);

//     return 0.5f / (Lambda_GGXV + Lambda_GGXL);
// }

// float D_GGX(float NdotH, float m) {
//     // Divide by PI is applied later
//     float m2 = m * m;
//     float f = (NdotH * m2 - NdotH) * NdotH + 1;
//     return m2 / (f * f);
// }


// linear to sRGB approximation
// see http://chilliant.blogspot.com/2012/08/srgb-approximations-for-hlsl.html
vec3 lineartosRGB(vec3 color)
{
    return pow(color, vec3(1./2.2));
}

vec3 sRGBtoLinear(vec3 color)
{
    return pow(color, vec3(2.2));
}

vec3 simpleReinhardToneMapping(vec3 color)
{
    float exposure = 2.5;
    float gamma = 1.0;
    
    color *= exposure/(1. + color / exposure);
    color = pow(color, vec3(1. / gamma));
    return color;
}

vec3 filmicToneMapping(vec3 color)
{
    color = max(vec3(0.), color - vec3(0.004));
    color = (color * (6.2 * color + .5)) / (color * (6.2 * color + 1.7) + 0.06);
    return color;
}

// Uncharted 2 tone map
// see: http://filmicworlds.com/blog/filmic-tonemapping-operators/
vec3 toneMapUncharted2Impl(vec3 color)
{
    const float A = 0.15;
    const float B = 0.50;
    const float C = 0.10;
    const float D = 0.20;
    const float E = 0.02;
    const float F = 0.30;
    return ((color*(A*color+C*B)+D*E)/(color*(A*color+B)+D*F))-E/F;
}

vec3 toneMapUncharted(vec3 color)
{
    const float W = 11.2;
    color = toneMapUncharted2Impl(color * 2.0);
    vec3 whiteScale = 1.0 / toneMapUncharted2Impl(vec3(W));
    return lineartosRGB(color * whiteScale);
}

// Hejl Richard tone map
// see: http://filmicworlds.com/blog/filmic-tonemapping-operators/
vec3 toneMapHejlRichard(vec3 color)
{
    color = max(vec3(0.0), color - vec3(0.004));
    return (color*(6.2*color+.5))/(color*(6.2*color+1.7)+0.06);
}


vec3 fresnelSchlickRoughness(float cosTheta, vec3 F0, float roughness)
{
    return F0 + (max(vec3(1.0 - roughness), F0) - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float DistributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness*roughness;
    float a2 = a*a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH*NdotH;

    float nom   = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return nom / denom;
}

float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = (roughness + 1.0);
    float k = (r*r) / 8.0;

    float nom   = NdotV;
    float denom = NdotV * (1.0 - k) + k;

    return nom / denom;
}

float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);

    return ggx1 * ggx2;
}

vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

void main() {
    if(texture(gDepth, texCoords).r == 1.0) {
        discard;
        return;
    }

    if(colorOnly){
        vec4 col = texture(gColor, texCoords);
        if(colorIsGrayscale) {
            fragColor = vec4(col.rrr, 1.);
        } else {
            fragColor = vec4(col.rgb, 1.);
        }
        return;
    }

    // Get data from G-buffer
    worldPos = texture(gWorldPos, texCoords).xyz;
    worldTexCoords = texture(gTexCoords, texCoords).xy;

    vec3 N = texture(gNormal, texCoords).xyz; // Get the normal at the point
    vec3 V = normalize(camPos - worldPos); // View vector from point to camera
    vec3 R = reflect(-V, N); // Reflected vector

    // PBR
    vec3 color = vec3(0.);

    // Get the properties of the material at the point
    vec3 albedo = texture(gColor, texCoords).rgb;
    float metallic = texture(gMetallic, texCoords).r;
    float alphaRoughness = texture(gRoughness, texCoords).r;
    float roughness = sqrt(alphaRoughness);

    float ao = 1.0;
    if(ssaoEnabled) {
        ao = texture(ssaoTexture, texCoords).r;
    }

    vec3 F0 = vec3(0.04); 
    F0 = mix(F0, albedo, metallic);


    const vec3 lightDirections[2] = {normalize(vec3(0., 1., 1.)), normalize(vec3(1., 3., 1.))};
    const vec3 lightColors[2] = {vec3(0.7, 0.5, 0.5), vec3(0.6, 0.5, 0.5)};
    // reflectance for direct lights
    vec3 Lo = vec3(0.0);
    for(int i = 0; i < 2; ++i) 
    {
        // calculate per-light radiance
        vec3 L = lightDirections[i];
        vec3 H = normalize(V + L);
        vec3 radiance = lightColors[i];

        // Cook-Torrance BRDF
        float NDF = DistributionGGX(N, H, roughness);   
        float G   = GeometrySmith(N, V, L, roughness);    
        vec3 F    = fresnelSchlick(max(dot(H, V), 0.0), F0);        
        
        vec3 numerator    = NDF * G * F;
        float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001; // + 0.0001 to prevent divide by zero
        vec3 specular = numerator / denominator;
        
         // kS is equal to Fresnel
        vec3 kS = F;
        // for energy conservation, the diffuse and specular light can't
        // be above 1.0 (unless the surface emits light); to preserve this
        // relationship the diffuse component (kD) should equal 1.0 - kS.
        vec3 kD = vec3(1.0) - kS;
        // multiply kD by the inverse metalness such that only non-metals 
        // have diffuse lighting, or a linear blend if partly metal (pure metals
        // have no diffuse light).
        kD *= 1.0 - metallic;	                
            
        // scale light by NdotL
        float NdotL = max(dot(N, L), 0.0);        

        // add to outgoing radiance Lo
        Lo += (kD * albedo / PI + specular) * radiance * NdotL; // note that we already multiplied the BRDF by the Fresnel (kS) so we won't multiply by kS again
    }

    vec3 F = fresnelSchlickRoughness(max(dot(N, V), 0.0), F0, roughness);

    vec3 kS = F;
    vec3 kD = 1.0 - kS;
    kD *= 1.0 - metallic;	  
    
    vec3 irradiance = texture(irradianceMap, N).rgb;
    vec3 diffuse    = irradiance * albedo;
    
    const float MAX_REFLECTION_LOD = 4.0;
    vec3 prefilteredColor = textureLod(prefilterMap, R,  roughness * MAX_REFLECTION_LOD).rgb;   
    vec2 envBRDF  = texture(brdfLUT, vec2(max(dot(N, V), 0.0), roughness)).rg;
    vec3 specular = prefilteredColor * (F * envBRDF.x + envBRDF.y);
    
    vec3 ambient = (kD * diffuse + specular) * ao; 

    color = ambient + Lo;
    color = color / (color + vec3(1.0));

    // tone mapping
    color = simpleReinhardToneMapping(color);

    fragColor = vec4(color, 1.);
}
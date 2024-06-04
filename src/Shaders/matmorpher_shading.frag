#version 450 core

#extension GL_ARB_enhanced_layouts : enable

#define M_PI 3.14159265

#define MAX_MATERIALS 4


layout (binding = 0) uniform sampler2D gDepth;
layout (binding = 1) uniform sampler2D gWorldPos;
layout (binding = 2) uniform sampler2D gTexCoords;
layout (binding = 3) uniform sampler2D gColor;
layout (binding = 4) uniform sampler2D gMetallic;
layout (binding = 5) uniform sampler2D gRoughness;
layout (binding = 6) uniform sampler2D gNormal;

in vec2 texCoords;

out vec4 fragColor;

uniform bool ycbcr;
uniform bool wireframe;
uniform vec3 camPos;

uniform int showTexture;
uniform int warpMethod;

uniform bool useLinear;

uniform vec4 backgroundColor;

uniform int numMaterials;

const int histogramSize = 4096;
const float sigmaGauss = 1.0 / 6.0;

vec2 UVs[MAX_MATERIALS];
float weights[MAX_MATERIALS];

vec3 worldPos;
vec2 worldTexCoords;


vec3 F_Schlick(vec3 f0, float f90, float u) {
    return f0 + (f90 - f0) * pow(1.f - u, 5.f);
}

float Fr_DisneyDiffuse(float NdotV, float NdotL, float LdotH, float linearRoughness) {
    float energyBias = mix(0., 0.5, linearRoughness);
    float energyFactor = mix(1.0, 1.0 / 1.51, linearRoughness);
    float fd90 = energyBias + 2.0 * LdotH * LdotH * linearRoughness;
    vec3 f0 = vec3(1.0f, 1.0f, 1.0f);
    float lightScatter = F_Schlick(f0, fd90, NdotL).r;
    float viewScatter = F_Schlick(f0, fd90, NdotV).r;
    return lightScatter * viewScatter * energyFactor;
}

float V_SmithGGXCorrelated(float NdotL, float NdotV, float alphaG) {
    // Optimized version of G_SmithGGX Correlated
    float alphaG2 = alphaG * alphaG;
    // Caution : the " NdotL *" and " NdotV *" are explicitely inversed , this is not a mistake .
    float Lambda_GGXV = NdotL * sqrt((-NdotV * alphaG2 + NdotV) * NdotV + alphaG2);
    float Lambda_GGXL = NdotV * sqrt((-NdotL * alphaG2 + NdotL) * NdotL + alphaG2);

    return 0.5f / (Lambda_GGXV + Lambda_GGXL);
}

float D_GGX(float NdotH, float m) {
    // Divide by PI is applied later
    float m2 = m * m;
    float f = (NdotH * m2 - NdotH) * NdotH + 1;
    return m2 / (f * f);
}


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



void main() {
    if(texture(gDepth, texCoords).r == 1.0) {
        fragColor = backgroundColor;
        return;
    }

    if(showTexture >= 0){
        fragColor = vec4(texture(gColor, texCoords).rgb, 1.);
        return;
    }

    if(wireframe) {
        fragColor = vec4(1., 1., 1., 1.);
        return;
    }

    // Get data from G-buffer
    worldPos = texture(gWorldPos, texCoords).xyz;
    worldTexCoords = texture(gTexCoords, texCoords).xy;

    // PBR
    vec3 color = vec3(0.);

    vec3 lightDir = normalize(vec3(0., 1., 1.));
    vec3 lightCol = vec3(1.);

    // Get the properties of the material at the point
    vec3 baseColor = texture(gColor, texCoords).rgb;
    float metallic = texture(gMetallic, texCoords).r;
    float alphaRoughness = texture(gRoughness, texCoords).r;

    vec3 f0 = vec3(0.04);
    vec3 diffuseColor = baseColor.rgb * (vec3(1.0) - f0);
    diffuseColor *= 1.0 - metallic;
    vec3 specularColor = mix(f0, baseColor.rgb, metallic);

    // Compute reflectance.
    float reflectance = max(max(specularColor.r, specularColor.g), specularColor.b);

    // For typical incident reflectance range (between 4% to 100%) set the grazing
    // reflectance to 100% for typical fresnel effect.
    // For very low reflectance range on highly diffuse objects (below 4%),
    // incrementally reduce grazing reflecance to 0%.
    float reflectance90 = clamp(reflectance * 25.0, 0.0, 1.0);

    vec3 specularEnvironmentR0 = specularColor.rgb;
    // Anything less than 2% is physically impossible and is instead considered to be shadowing. Compare to "Real-Time-Rendering" 4th editon on page 325.
    float specularEnvironmentR90 = reflectance90;

    vec3 n = texture(gNormal, texCoords).xyz; // Get the normal at the point
    vec3 v = normalize(camPos - worldPos); // View vector from point to camera
    vec3 l = lightDir; // normalize(lightPos - worldPos); // Vector from surface point to light
    vec3 h = normalize(l + v); // Half vector between l and v
    
    // float dist = length(lightPos - worldPos);
    // float attenuation = 1.0 / (dist * dist);
    // vec3 radiance = lightCol * attenuation;
    
    vec3 radiance = lightCol;

    float NdotL = clamp(dot(n, l), 0.001, 1.0);
    float NdotV = clamp(abs(dot(n, v)), 0.001, 1.0);
    float NdotH = clamp(dot(n, h), 0.0, 1.0);
    float LdotH = clamp(dot(l, h), 0.0, 1.0);
    float VdotH = clamp(dot(v, h), 0.0, 1.0);

    // Specular BRDF
    vec3 F = F_Schlick(specularEnvironmentR0 , specularEnvironmentR90 , LdotH);
    float Vis = V_SmithGGXCorrelated ( NdotV , NdotL , alphaRoughness );
    float D = D_GGX ( NdotH , alphaRoughness );
    vec3 Fr = D * F * Vis / M_PI ;

    // Diffuse BRDF
    vec3 Fd = diffuseColor * Fr_DisneyDiffuse ( NdotV , NdotL , LdotH , alphaRoughness ) / M_PI ;

    // Obtain final intensity as reflectance (BRDF) scaled by the energy of the light (cosine law)
    color = NdotL * radiance * (Fd + Fr);

    // ambiant
    color += vec3(0.15) * baseColor;

    // tone mapping
    color = simpleReinhardToneMapping(color);

    fragColor = vec4(color, 1.);
}
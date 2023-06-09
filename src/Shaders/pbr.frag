#version 450 core

#define M_PI 3.14159265

layout (binding = 0) uniform sampler2D colorTexture;
layout (binding = 1) uniform sampler2D normalMap;
layout (binding = 2) uniform sampler2D metallicMap;
layout (binding = 3) uniform sampler2D roughnessMap;

uniform bool wireframe;
uniform vec3 camPos;

in vec2 texCoords;
in mat3 TBN;
in vec3 worldPos;

out vec4 fragColor;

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
    // Divide by PI is apply later
    float m2 = m * m;
    float f = (NdotH * m2 - NdotH) * NdotH + 1;
    return m2 / (f * f);
}


void main()
{
    if(wireframe){
        fragColor = vec4(1., 1., 1., 1.);
        return;
    }

    vec3 color = vec3(0.);

    vec3 lightDir = normalize(vec3(0., 1., 1.));
    vec3 lightCol = vec3(1.);

    // Get the properties of the material at the point
    vec3 baseColor = texture(colorTexture, texCoords).rgb;
    float metallic = texture(metallicMap, texCoords).r;
    float alphaRoughness = texture(roughnessMap, texCoords).r;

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

    // Get the normal at the point
    vec3 n = texture(normalMap, texCoords).rgb;
    // n = vec3(0.,0.,1.);
    n = n * 2. - 1.;
    n = normalize(TBN * n);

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
    color += vec3(0.5) * baseColor;

    fragColor = vec4(color, 1.);
}
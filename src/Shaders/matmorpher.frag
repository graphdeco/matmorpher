#version 450 core

#define M_PI 3.14159265

layout (binding = 0)  uniform sampler2D mixmap;
// layout (binding = 1)  uniform sampler2D inverse_w2_12;
// layout (binding = 2)  uniform sampler2D inverse_w3_13;
// layout (binding = 3)  uniform sampler2D inverse_w1_21;
// layout (binding = 4)  uniform sampler2D inverse_w3_23;
// layout (binding = 5)  uniform sampler2D inverse_w1_31;
// layout (binding = 6)  uniform sampler2D inverse_w2_32;
layout (binding = 1)  uniform sampler2D inverses[6];

layout (binding = 7)  uniform sampler2D gcolor1;
layout (binding = 8)  uniform sampler2D invCDF1;
layout (binding = 9)  uniform sampler2D metallic1;
layout (binding = 10) uniform sampler2D roughness1;
layout (binding = 11) uniform sampler2D height1;
layout (binding = 12) uniform sampler2D normal1;
layout (binding = 13) uniform sampler2D normalDetails1;

layout (binding = 14) uniform sampler2D gcolor2;
layout (binding = 15) uniform sampler2D invCDF2;
layout (binding = 16) uniform sampler2D metallic2;
layout (binding = 17) uniform sampler2D roughness2;
layout (binding = 18) uniform sampler2D height2;
layout (binding = 19) uniform sampler2D normal2;
layout (binding = 20) uniform sampler2D normalDetails2;

layout (binding = 21) uniform sampler2D gcolor3;
layout (binding = 22) uniform sampler2D invCDF3;
layout (binding = 23) uniform sampler2D metallic3;
layout (binding = 24) uniform sampler2D roughness3;
layout (binding = 25) uniform sampler2D height3;
layout (binding = 26) uniform sampler2D normal3;
layout (binding = 27) uniform sampler2D normalDetails3;

in vec2 texCoords;
in mat3 TBN;
in vec3 worldPos;

out vec4 fragColor;

uniform bool ycbcr;
uniform bool wireframe;
uniform vec3 camPos;
uniform float textureSize;
uniform float hf1;
uniform float hf2;

uniform int showTexture;
uniform int warpMethod;

const int histogramSize = 4096;
const float sigmaGauss = 1.0 / 6.0;
float invTexSize = 1.0 / textureSize;

vec2 UV1, UV2, UV3;
float t1, t2, t3;


float sqr(float x) {
    return x*x;
}

// from https://benedikt-bitterli.me/histogram-tiling/
float softClipping(float x, float W) {
    float u = x > 0.5 ? 1.0 - x : x;
    float result;
    if (u >= 0.5 - 0.25*W)
        result = (u - 0.5)/W + 0.5;
    else if (W >= 2.0/3.0)
        result = 8.0*(1.0/W - 1.0)*sqr(u/(2.0 - W)) + (3.0 - 2.0/W)*u/(2.0 - W);
    else if (u >= 0.5 - 0.75*W)
        result = sqr((u - (0.5 - 0.75*W))/W);
    else
        result = 0.0;
    if (x > 0.5)
        result = 1.0 - result;
    return result;
}

float Erf(float x) {
    // Save the sign of x
    float s = sign(x);
    x = abs(x);
    // A&S formula 7.1.26
    float t = 1.0f / (1.0f + 0.3275911f * x);
    float y = 1.0f - (((((1.061405429f * t + -1.453152027f) * t) + 1.421413741f)
        * t + -0.284496736f) * t + 0.254829592f) * t * exp(-x * x);
    return s * y;
}

float CDFTruncated(float x, float mu, float sigma) {
    float U = 0.5f * (1 + Erf((x - mu) / (sigma * sqrt(2.0f))) / Erf(1 / (2.0f * sigma * sqrt(2.0f))));
    return U;
}

float WfromT(float t) {
    return sqrt(pow(1.0f - t, 2.0f) + pow(t, 2.0f));
}

float interpolationBurleyY(float gcol1, float gcol2, float t) {
    float Gmix = mix(gcol1, gcol2, t);
    float W = WfromT(t);
    Gmix = softClipping(Gmix, W);
    return clamp(Gmix, 0.f, 1.f);
}

vec3 interpolationBurleyRGB(vec3 gcol1, vec3 gcol2, float t) {
    vec3 Gmix = mix(gcol1, gcol2, t);
    float W = WfromT(t);
    Gmix = vec3(
        softClipping(Gmix.x, W),
        softClipping(Gmix.y, W),
        softClipping(Gmix.z, W));
    return clamp(Gmix, 0.f, 1.f);
}

vec3 getGaussian(vec2 UV1, vec2 UV2, float t){
    vec3 gcol1 = texture(gcolor1, UV1).rgb;
    vec3 gcol2 = texture(gcolor2, UV2).rgb;
    if (ycbcr) {
        float y = interpolationBurleyY(gcol1.x, gcol2.x, t);
        vec2 cbcr = mix(gcol1.yz, gcol2.yz, t);
        return vec3(y, cbcr);
    } else {
        return interpolationBurleyRGB(gcol1, gcol2, t);
    }
}

float fetchInvCDF(in sampler2D invCDF, float val, int channel) {
    float idx = float(histogramSize - 1) * CDFTruncated(val, 0.5f, sigmaGauss);
    return texelFetch(invCDF, ivec2(idx, channel), 0).r;
}

vec3 ycbcr2rgb(vec3 ycbcr) {
    ycbcr -= vec3(0.f, 0.5f, 0.5f);
    return vec3(
        ycbcr.x	+ 1.402f * ycbcr.z,
        ycbcr.x - 0.344136f * ycbcr.y - .714136f * ycbcr.z,
        ycbcr.x	+ 1.772f * ycbcr.y
    );
}

vec3 getColor(vec2 UV1, vec2 UV2, float t){
    vec3 gcol = getGaussian(UV1, UV2, t);
    if(ycbcr) {
        float y = mix(fetchInvCDF(invCDF1, gcol.x, 0), fetchInvCDF(invCDF2, gcol.x, 0), t);
        return ycbcr2rgb(vec3(y, gcol.yz));
    } else {
        vec3 col = vec3(
            mix(fetchInvCDF(invCDF1, gcol.x, 0), fetchInvCDF(invCDF2, gcol.x, 0), t),
            mix(fetchInvCDF(invCDF1, gcol.y, 1), fetchInvCDF(invCDF2, gcol.y, 1), t),
            mix(fetchInvCDF(invCDF1, gcol.z, 2), fetchInvCDF(invCDF2, gcol.z, 2), t));
        return col;
    }
}

float getMetallic(vec2 UV1, vec2 UV2, float t){
    float m1 = texture(metallic1, UV1).r;
    float m2 = texture(metallic2, UV2).r;
    float m = mix(m1, m2, t);
    return clamp(m, 0.0, 1.0);
}

float getRoughness(vec2 UV1, vec2 UV2, float t){
    float r1 = texture(roughness1, UV1).r;
    float r2 = texture(roughness2, UV2).r;
    float r = mix(r1*r1, r2*r2, t);
    return clamp(r, 0.04, 1.0);
}

float getHeight(vec2 UV1, vec2 UV2, float t){
    float h1 = texture(height1, UV1).r;
    float h2 = texture(height2, UV2).r;
    float h = mix(h1, h2, t);
    return clamp(h, 0.0, 1.0);
}

float getHeight(){
    float h1 = texture(height1, UV1).r;
    float h2 = texture(height2, UV2).r;
    float h3 = texture(height3, UV3).r;
    float h = t1*h1 + t2*h2 + t3*h3;
    return clamp(h, 0.0, 1.0);
}


vec3 addNormalDetails(vec3 baseNormal, vec3 normalDetails) {
    vec3 t = baseNormal + vec3(0, 0, 1);
    vec3 u = normalDetails * vec3(-1, -1, 1);
    return normalize(t * dot(t, u) / t.z - u);
}
    
vec3 Slerp(vec3 start, vec3 end, float percent)  {
    float angle = acos(clamp(dot(start, end), -0.99999f, 0.99999f));
    float sinTotal = sin(angle);

    float ratioA = sin((1 - percent) * angle) / sinTotal;
    float ratioB = sin(percent * angle) / sinTotal;
    vec3 res = ratioA * start + ratioB * end;
    return normalize(res);
}

vec3 getNormal(vec2 UV1, vec2 UV2, float t){
    // return normalize(cross(dFdx(worldPos), dFdy(worldPos)));
    // vec3 n1 = texture(normal1, UV1).xyz*2.-1.;
    // vec3 n2 = texture(normal2, UV2).xyz*2.-1.;
    // return Slerp(n1, n2, t);

    vec3 base = normalize(cross(dFdx(worldPos), dFdy(worldPos)));
    
    vec3 details1 = texture(normalDetails1, UV1).xyz*2.-1.;
    vec3 details2 = texture(normalDetails2, UV2).xyz*2.-1.;
    vec3 details = Slerp(details1, details2, t);

    return addNormalDetails(base, details);
}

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
    // vec2 UV1, UV2;
    float mixVal;


    if(warpMethod == 0) {
        UV1 = texture(inverses[0], texCoords).xy;
        UV2 = texture(inverses[2], texCoords).xy;
        mixVal = texture(mixmap, UV1).y;
    } else {
        vec4 mixVal4 = texture(mixmap, texCoords);
        t1 = mixVal4.x;
        t2 = mixVal4.y;
        t3 = mixVal4.z;

        vec2 w2f12 = texture(inverses[0], texCoords).xy - texCoords;
        vec2 w3f13 = texture(inverses[1], texCoords).xy - texCoords;
        vec2 w1f21 = texture(inverses[2], texCoords).xy - texCoords;
        vec2 w3f23 = texture(inverses[3], texCoords).xy - texCoords;
        vec2 w1f31 = texture(inverses[4], texCoords).xy - texCoords;
        vec2 w2f32 = texture(inverses[5], texCoords).xy - texCoords;

        UV1 = texCoords + w2f12 + w3f13;
        UV2 = texCoords + w1f21 + w3f23;
        UV3 = texCoords + w1f31 + w2f32;

        fragColor = vec4(getHeight().xxx, 1.);
        return;
    }

    if(showTexture >= 0){
        vec3 col = vec3(0.);
        switch(showTexture){
            case 0: col = getColor(UV1, UV2, mixVal).rgb; break;
            case 1: col = getGaussian(UV1, UV2, mixVal).rgb; break;
            case 2: col = getHeight(UV1, UV2, mixVal).rrr; break;
            case 3: col = getMetallic(UV1, UV2, mixVal).rrr; break;
            case 4: col = getNormal(UV1, UV2, mixVal)*0.5+0.5; break;
            case 5: col = getRoughness(UV1, UV2, mixVal).rrr; break;
            default: col = vec3(1.,0.,0.);
        }
        fragColor = vec4(col, 1.);
        return;
    }

    if(wireframe) {
        fragColor = vec4(1., 1., 1., 1.);
        return;
    }

    // PBR
    vec3 color = vec3(0.);

    vec3 lightDir = normalize(vec3(0., 1., 1.));
    vec3 lightCol = vec3(1.);

    // Get the properties of the material at the point
    vec3 baseColor = getColor(UV1, UV2, mixVal);
    float metallic = getMetallic(UV1, UV2, mixVal);
    float alphaRoughness = getRoughness(UV1, UV2, mixVal);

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
    vec3 n = getNormal(UV1, UV2, mixVal);
    n = normalize(/* TBN * */ n);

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
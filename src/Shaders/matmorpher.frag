#version 450 core

#extension GL_ARB_enhanced_layouts : enable

#define M_PI 3.14159265

#define MAX_MATERIALS 4
#define N_INVERSES (MAX_MATERIALS-1)*MAX_MATERIALS

#define GCOLORS N_INVERSES+1
#define INV_CDFS GCOLORS+MAX_MATERIALS
#define HMR_MAPS INV_CDFS+MAX_MATERIALS
#define NORMAL_DETAILS HMR_MAPS+MAX_MATERIALS

layout (binding = 0)              uniform sampler2D mixmap;
layout (binding = 1)              uniform sampler2D inverses[N_INVERSES];
layout (binding = GCOLORS)        uniform sampler2D gcolors[MAX_MATERIALS];
layout (binding = INV_CDFS)       uniform sampler2D invCDFs[MAX_MATERIALS];
layout (binding = HMR_MAPS)       uniform sampler2D hmrs[MAX_MATERIALS];
layout (binding = NORMAL_DETAILS) uniform sampler2D normalDetails[MAX_MATERIALS];

in vec2 texCoords;
in mat3 TBN;
in vec3 worldPos;

out vec4 fragColor;

uniform bool ycbcr;
uniform bool wireframe;
uniform vec3 camPos;

uniform int showTexture;
uniform int warpMethod;

uniform bool useLinear;

const int histogramSize = 4096;
const float sigmaGauss = 1.0 / 6.0;

uniform int numMaterials;
vec2 UVs[MAX_MATERIALS];
float weights[MAX_MATERIALS];

vec4 combineLinear(sampler2D[MAX_MATERIALS] texs) {
    vec4 res = vec4(0.);
    for(int i = 0; i < numMaterials; ++i){
        res += weights[i] * texture(texs[i], UVs[i]);
    }
    return res;
}

float getComponent(vec4 v, int i){
    switch(i){
        case 0: return v.x;
        case 1: return v.y;
        case 2: return v.z;
        case 3: return v.w;
    }
    return 0.;
}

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

float WfromT() {
    // return sqrt(pow(1.0f - t, 2.0f) + pow(t, 2.0f));
    float sqSum = 0.;
    for(int i = 0; i < numMaterials; i++){
        sqSum += pow(weights[i], 2.);
    }
    return sqrt(sqSum);
}

float interpolationBurleyY() {
    float Gmix = combineLinear(gcolors).x;
    float W = WfromT();
    Gmix = softClipping(Gmix, W);
    return clamp(Gmix, 0.f, 1.f);
}

vec3 interpolationBurleyRGB() {
    vec3 Gmix = combineLinear(gcolors).xyz;
    float W = WfromT();
    Gmix = vec3(
        softClipping(Gmix.x, W),
        softClipping(Gmix.y, W),
        softClipping(Gmix.z, W));
    return clamp(Gmix, 0.f, 1.f);
}

vec3 getGaussian(){
    if(useLinear){
        return combineLinear(gcolors).xyz;
    }

    if (ycbcr) {
        float y = interpolationBurleyY();
        vec2 cbcr = combineLinear(gcolors).yz;
        return vec3(y, cbcr);
    } else {
        return interpolationBurleyRGB();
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

vec3 getColor(){
    if(useLinear) {
        if(ycbcr) {
            float y = 0.;
            vec2 cbcr = vec2(0.);
            for(int i = 0; i < numMaterials; ++i){
                vec3 gcol = texture(gcolors[i], UVs[i]).rgb;
                float w = weights[i];
                y += w * fetchInvCDF(invCDFs[i], gcol.x, 0);
                cbcr += w * gcol.yz;
            }
            return ycbcr2rgb(vec3(y, cbcr));
        } else {
            vec3 col = vec3(0.);
            for(int i = 0; i < numMaterials; ++i){
                vec3 gcol = texture(gcolors[i], UVs[i]).rgb;
                float w = weights[i];
                col.r += fetchInvCDF(invCDFs[i], gcol.r, 0) * w;
                col.g += fetchInvCDF(invCDFs[i], gcol.g, 1) * w;
                col.b += fetchInvCDF(invCDFs[i], gcol.b, 2) * w;
            }
            return col;
        }
    }

    vec3 gcol = getGaussian();
    if(ycbcr) {
        float y = 0.;
        for(int i = 0; i < numMaterials; ++i){
            y = weights[i] * fetchInvCDF(invCDFs[i], gcol.x, 0);
        }
        return ycbcr2rgb(vec3(y, gcol.yz));
    } else {
        vec3 col = vec3(0.);
        for(int i = 0; i < numMaterials; ++i){
            float w = weights[i];
            col.r += fetchInvCDF(invCDFs[i], gcol.r, 0) * w;
            col.g += fetchInvCDF(invCDFs[i], gcol.g, 1) * w;
            col.b += fetchInvCDF(invCDFs[i], gcol.b, 2) * w;
        }
        return col;
    }
}

float getMetallic(){
    float m = combineLinear(hmrs).y;
    return clamp(m, 0.0, 1.0);
}

#define P0 0.062511315492697
#define P1 0.039120758967145
#define P2 0.880443180680444
#define P3 1.118615811570759
#define P4 -4.280213095575128
#define Q0 4.894549426661904
#define Q1 -6.875101250309577
#define Q2 2.240268420585049
#define P6 (Q0+Q1+Q2-P0-P1-P2-P3-P4)

float getLinearRoughness(float roughness){
    float a = 0.;
    float b = 1.;
    float x;
    for(int i = 0; i < 10; i++){
        x = (a + b)*0.5;
        float Px = (((((P6*x + P4)*x + P3)*x + P2)*x + P1)*x + P0)*x;
        float Qx = (Q2*x + Q1)*x + Q0;
        if(Px/Qx > roughness){
            b = x;
        } else {
            a = x;
        }
    }
    return x;
}

float reparametrizeRoughness(float roughLinear){
    float x = roughLinear;
    float Px = (((((P6*x + P4)*x + P3)*x + P2)*x + P1)*x + P0)*x;
    float Qx = (Q2*x + Q1)*x + Q0;
    return Px/Qx;
}

float getRoughness(){
    if(useLinear) {
        float res = 0.;
        for(int i = 0; i < numMaterials; ++i){
            float r = texture(hmrs[i], UVs[i]).z;
            res += weights[i] * r * r;
        }
        return res;
    }

    float res = 0.;
    for(int i = 0; i < numMaterials; ++i){
        float r = texture(hmrs[i], UVs[i]).z;
        res += weights[i] * getLinearRoughness(r * r);
    }
    res = reparametrizeRoughness(res);
    // for(int i = 0; i < numMaterials; ++i){
    //     float r = texture(hmrs[i], UVs[i]).z;
    //     res += weights[i] * r * r;
    // }
    return clamp(res, 0.04, 1.0);
}

float getHeight(){
    float h = combineLinear(hmrs).x;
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


// Returns a righthanded orthonormal basis to complement vector u
void GetOrtho(vec3 u, inout vec3 v, inout vec3 w) {
    if (u.x > 0.5 || u.x < -0.5 || u.y > 0.5 || u.y < -0.5) {
        v = vec3(u.y, -u.x, 0.0);
    }
    else {
        v = vec3(0.0, u.z, -u.y);
    }
    v = normalize(v);
    w = u;
    w *= v;
    w = normalize(w); // This is unnecessary if u is a unit vector
    return;
}

// Returns the projection of u onto the plane perpindicular to the unit vector v
//    This one is more stable when u and v are nearly equal.
vec3 ProjectPerpUnitDiff(vec3 u, vec3 v) {
    vec3 ans = u;
    ans -= v;
    ans -= (dot(ans, v) * v);
    return ans;				// ans = (u-v) - ((u-v)^v)*v
}

// Rotate unit vector x in the direction of "dir": length of dir is rotation angle.
//		x must be a unit vector.  dir must be perpindicular to x.
vec3 RotateUnitInDirection(inout vec3 inV, vec3 dir) {
    float theta = dot(dir, dir);
    if (theta == 0.0) {
        return inV;
    }
    else {
        theta = sqrt(theta);
        float costheta = cos(theta);
        float sintheta = sin(theta);
        vec3 dirUnit = dir / theta;
        inV = costheta * inV + sintheta * dirUnit;
        return inV;
    }
}

float MaxAbs(vec3 inV) {
    float m = 0;
    m = (inV.x > 0.0) ? inV.x : -inV.x;
    if (inV.y > m) m = inV.y;
    else if (-inV.y > m) m = -inV.y;
    if (inV.z > m) m = inV.z;
    else if (-inV.z > m) m = -inV.z;
    return m;
}

vec3 fetchNormal(int matId){
    return texture(normalDetails[matId], UVs[matId]).xyz*2.-1.;
}

vec3 ComputeMeanSphere(int Num,
    vec3 InitialVec,
    float tolerance, float bkuptolerance)
{
    // InitialVec is the initial estimate for the value of the weighted average.

    // Loop, doing Newton-style iterations to improve the estimate.

    vec3 xVec = vec3(InitialVec);
    //const vec3* vvPtr = vv;
    vec3 Clocalx, Clocaly;		// Local basis at xVec.
    vec3 vPerp;
    float costheta, sintheta, theta;
    float sinthetaInv;
    mat2 Hlocal;
    mat2 Hessian;
    vec2 gradient;
    vec2 gradlocal;
    float w;
    vec3 vi;
    float cosphi, sinphi;
    float cosphiSq, sinphiSq;
    float tt, offdiag;
    vec2 xDisplocal;
    vec3 xDisp;

    int iter = 0;

    vec3 weightedSum = vec3(0.);
    for(int i = 0; i < Num; i++){
        weightedSum += weights[i] * fetchNormal(i);
    }

    while (true) {

        // Get local basis for estimate c = xVec.:
        GetOrtho(xVec, Clocalx, Clocaly);

        // For each vv vector, compute the tangent vector from xVec 
        //		towards the vv vector -- its length is the spherical length 
        //		from xVec to the vv vector.  
        //	Then compute its contribution to the Hessian
        int i;
        gradient = vec2(0);
        Hessian = mat2(0);
        for ( i=0; i<Num; i++ ) {
            vi = fetchNormal(i); //vv[i];
            w = weights[i];
            vPerp = ProjectPerpUnitDiff ( vi, xVec );
            sintheta = length(vPerp);
            if ( sintheta==0.0 ) {
                Hessian += mat2( w, 0.0, 0.0, w );
            }
            else {
                costheta = dot(vi, xVec);
                theta = atan( sintheta, costheta ); // Angle from xVec to vi
                sinthetaInv = 1.0/sintheta;
                vPerp *= sinthetaInv; // Normalize
                cosphi = dot(vPerp, Clocalx);
                sinphi = dot(vPerp, Clocaly);
                gradlocal = vec2(cosphi, sinphi);
                gradient += (w*theta)*gradlocal; // Added on weighted discrepancy to gradient
                //Hlocal.Set( cosphi, sinphi, -sinphi, cosphi);
                //Hlocal *= LinearMapR2( w, 0.0, 0.0, w*(theta*sinthetaInv)*costheta );
                //Hlocal *= LinearMapR2( cosphi, -sinphi, sinphi, cosphi);
                sinphiSq = sinphi*sinphi;
                cosphiSq = cosphi*cosphi;
                tt = w*(theta*sinthetaInv)*costheta;
                offdiag = cosphi*sinphi*(w-tt);
                Hlocal = mat2(w*cosphiSq+tt*sinphiSq, 
                            offdiag, offdiag,
                            w*sinphiSq+tt*cosphiSq);
                Hessian += Hlocal;
            }
        }

        xDisplocal = inverse(Hessian) * gradient;
        xDisp = xDisplocal.x*Clocalx + xDisplocal.y*Clocaly;

        // Step 2c: rotate xVec in direction xDisp, for new estimate.

        vec3 xVecOld = xVec;
        xVec = RotateUnitInDirection(xVec, xDisp);

        xVec = normalize(xVec);	// Avoid roundoff error problems

        float errorAmt = MaxAbs(xVec-xVecOld);

        if (iter > 10)
        {
            xVec = normalize(weightedSum); // Initial estimate for the mean.
            break;
        }
            

        if ( errorAmt <= tolerance ) {
            break; // return xVec as answer
        }
        else {
            if (errorAmt <= bkuptolerance) {
                tolerance = bkuptolerance;
            }
        }

        iter++;
    }

    return xVec;
}

vec3 getNormal(){
    vec3 base = normalize(cross(dFdx(worldPos), dFdy(worldPos)));

    vec3 init = vec3(0.);
    for(int i = 0; i < numMaterials; ++i){
        init += fetchNormal(i) * weights[i];
    }
    init = normalize(init);

    if(useLinear){
        return addNormalDetails(base, init);
    }

    vec3 details = ComputeMeanSphere(numMaterials, init, 1., 1.);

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
    vec4 mixVals = texture(mixmap, texCoords);
    for(int i = 0; i < numMaterials; i++){
        weights[i] = getComponent(mixVals, i);
    }
    for(int i = 0; i < numMaterials; i++){
        UVs[i] = texCoords;
    }
    if(!useLinear){
        for(int i = 0; i < numMaterials; i++){
            for(int j = 0; j < numMaterials-1; j++){
                int k = i*(numMaterials-1) + j;
                UVs[i] += texture(inverses[k], texCoords).xy;
            }
        }
    }

    // vec2 w2f12 = texture(inverses[0], texCoords).xy - texCoords;
    // vec2 w3f13 = texture(inverses[1], texCoords).xy - texCoords;
    // vec2 w1f21 = texture(inverses[2], texCoords).xy - texCoords;
    // vec2 w3f23 = texture(inverses[3], texCoords).xy - texCoords;
    // vec2 w1f31 = texture(inverses[4], texCoords).xy - texCoords;
    // vec2 w2f32 = texture(inverses[5], texCoords).xy - texCoords;
    // UVs[0] = texCoords + w2f12 + w3f13;
    // UVs[1] = texCoords + w1f21 + w3f23;
    // UVs[2] = texCoords + w1f31 + w2f32;

    if(showTexture >= 0){
        vec3 col = vec3(0.);
        switch(showTexture){
            case 0: col = getColor().rgb; break;
            case 1: col = getGaussian().rgb; break;
            case 2: col = getHeight().rrr; break;
            case 3: col = getMetallic().rrr; break;
            case 4: col = getNormal()*0.5+0.5; break;
            case 5: col = getRoughness().rrr; break;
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
    vec3 baseColor = getColor();
    float metallic = getMetallic();
    float alphaRoughness = getRoughness();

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
    vec3 n = getNormal();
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
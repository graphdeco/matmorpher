#version 450 core

#extension GL_ARB_enhanced_layouts : enable

#define M_PI 3.14159265

#define MAX_MATERIALS 4


in vec2 texCoords;
in vec3 worldPos;
in vec3 viewPos;
in vec3 viewNormal;

layout (location = 0) out vec3 outWorldPos;
layout (location = 1) out vec2 outTexCoords;
layout (location = 2) out vec3 outColor;
layout (location = 3) out float outMetallic;
layout (location = 4) out float outRoughness;
layout (location = 5) out vec3 outNormal;
layout (location = 6) out vec3 outViewPos;
layout (location = 7) out vec3 outViewNormal;

layout (binding = 3) uniform sampler2D mixmap;
layout (binding = 4) uniform sampler2DArray inverses;
layout (binding = 5) uniform sampler2DArray gcolors;
layout (binding = 6) uniform sampler2DArray invCDFs;
layout (binding = 7) uniform sampler2DArray hmrs;
layout (binding = 8) uniform sampler2DArray normalDetails;

uniform bool ycbcr;

uniform int showTexture;

uniform bool useLinear;

uniform int numMaterials;

uniform bool wireframe;

const int histogramSize = 4096;
const float sigmaGauss = 1.0 / 6.0;

vec2 UVs[MAX_MATERIALS];
float weights[MAX_MATERIALS];


vec4 combineLinear(sampler2DArray texs) {
    vec4 res = vec4(0.);
    for(int i = 0; i < numMaterials; ++i){
        res += weights[i] * texture(texs, vec3(UVs[i], float(i)));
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

float fetchInvCDF(in sampler2DArray invCDFs, float val, int channel, int layer) {
    float idx = float(histogramSize - 1) * CDFTruncated(val, 0.5f, sigmaGauss);
    return texelFetch(invCDFs, ivec3(idx, channel, layer), 0).r;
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
                vec3 gcol = texture(gcolors, vec3(UVs[i], float(i))).rgb;
                float w = weights[i];
                y += w * fetchInvCDF(invCDFs, gcol.x, 0, i);
                cbcr += w * gcol.yz;
            }
            return ycbcr2rgb(vec3(y, cbcr));
        } else {
            vec3 col = vec3(0.);
            for(int i = 0; i < numMaterials; ++i){
                vec3 gcol = texture(gcolors, vec3(UVs[i], float(i))).rgb;
                float w = weights[i];
                col.r += fetchInvCDF(invCDFs, gcol.r, 0, i) * w;
                col.g += fetchInvCDF(invCDFs, gcol.g, 1, i) * w;
                col.b += fetchInvCDF(invCDFs, gcol.b, 2, i) * w;
            }
            return col;
        }
    }

    vec3 gcol = getGaussian();
    if(ycbcr) {
        float y = 0.;
        for(int i = 0; i < numMaterials; ++i){
            y = weights[i] * fetchInvCDF(invCDFs, gcol.x, 0, i);
        }
        return ycbcr2rgb(vec3(y, gcol.yz));
    } else {
        vec3 col = vec3(0.);
        for(int i = 0; i < numMaterials; ++i){
            float w = weights[i];
            col.r += fetchInvCDF(invCDFs, gcol.r, 0, i) * w;
            col.g += fetchInvCDF(invCDFs, gcol.g, 1, i) * w;
            col.b += fetchInvCDF(invCDFs, gcol.b, 2, i) * w;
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
            float r = texture(hmrs, vec3(UVs[i], float(i))).z;
            res += weights[i] * r * r;
        }
        return res;
    }

    float res = 0.;
    for(int i = 0; i < numMaterials; ++i){
        float r = texture(hmrs, vec3(UVs[i], float(i))).z;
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
    return texture(normalDetails, vec3(UVs[matId], float(matId))).xyz*2.-1.;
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


void main() {
    if(wireframe) {
        outWorldPos = worldPos;
        outTexCoords = texCoords;
        outViewPos = viewPos;
        outViewNormal = viewNormal;
        outColor = vec3(1.);
        return;
    }

    vec4 mixVals = texture(mixmap, texCoords);
    for(int i = 0; i < numMaterials; i++){
        weights[i] = getComponent(mixVals, i);
    }
    for(int i = 0; i < numMaterials; i++){
        UVs[i] = texCoords;
    }
    if(!useLinear){
        int layer = 0;
        for(int i = 0; i < numMaterials; i++){
            for(int j = 0; j < numMaterials-1; j++){
                UVs[i] += texture(inverses, vec3(texCoords, float(layer))).xy;
                layer++;
            }
        }
    }

    if(showTexture >= 0){
        vec3 col = vec3(0.);
        switch(showTexture){
            case 0: col = getColor().rgb; break;
            case 1: col = getGaussian().rgb; break;
            case 2: col = getHeight().rrr; break;
            case 3: col = getMetallic().rrr; break;
            case 4: col = getNormal()*0.5+0.5; break;
            case 5: col = getRoughness().rrr; break;
            case 6: col = texture(mixmap, texCoords).rgb; break;
            default: col = vec3(1.,0.,0.);
        }
        outColor = col;
    } else {
        outColor = getColor();
    }

    outWorldPos = worldPos;
    outTexCoords = texCoords;
    outViewPos = viewPos;
    outViewNormal = viewNormal;
    outMetallic = getMetallic();
    outRoughness = getRoughness();
    outNormal = getNormal();
}
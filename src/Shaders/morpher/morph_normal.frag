#version 450 core

layout (binding = 0) uniform sampler2D warpmap;
layout (binding = 1) uniform sampler2D mixTexture;
layout (binding = 2) uniform sampler2D height1;
layout (binding = 3) uniform sampler2D height2;
layout (binding = 4) uniform sampler2D normal1;
layout (binding = 5) uniform sampler2D normal2;
layout (binding = 6) uniform sampler2D morphedHeight;

in vec2 texCoords;
in vec2 warpOffset;

out vec4 fragColor;

uniform float hf_1;
uniform float hf_2;

uniform float textureSize;
float inv_texSize = 1.0f / textureSize;


void get_values_from_height(out float tab[9], sampler2D sampler_, vec2 tex_coord, float w, float h)
{
	tab[0] = texture(sampler_, tex_coord + vec2( -w, -h) ).x;
	tab[1] = texture(sampler_, tex_coord + vec2( 0., -h) ).x;
	tab[2] = texture(sampler_, tex_coord + vec2(  w, -h) ).x;
	tab[3] = texture(sampler_, tex_coord + vec2( -w, 0.) ).x;
	tab[4] = texture(sampler_, tex_coord + vec2( 0., 0.) ).x;
	tab[5] = texture(sampler_, tex_coord + vec2(  w, 0.) ).x;
	tab[6] = texture(sampler_, tex_coord + vec2( -w, h) ).x;
	tab[7] = texture(sampler_, tex_coord + vec2( 0., h) ).x;
	tab[8] = texture(sampler_, tex_coord + vec2(  w, h) ).x;
}

vec3 get_normal_sobel(vec2 tex_coord, int mat_idx, float hf1_, float hf2_)
{
	float w = inv_texSize;
    float h = inv_texSize;

    float n[9];
	if (mat_idx == 1)
		get_values_from_height(n, height1, 	tex_coord, w, h);
	else if (mat_idx == 2)
		get_values_from_height(n, height2, tex_coord, w, h);

    float sobel_x = n[2] + (2.0f * n[5]) + n[8] - (n[0] + (2.0f * n[3]) + n[6]);
  	float sobel_y = n[0] + (2.0f * n[1]) + n[2] - (n[6] + (2.0f * n[7]) + n[8]);

    if (mat_idx == 1)
		return vec3(-sobel_x, sobel_y, hf1_);
	else if (mat_idx == 2)
		return vec3(-sobel_x, sobel_y, hf2_);
    else
        return vec3(0);
}

float fetch_mix_height(vec2 warpTexCoord1, vec2 warpTexCoord2, vec2 delta, float mix_height_)
{
    return mix(
        texture(height1,     warpTexCoord1 + delta).r,
        texture(height2,   warpTexCoord1 + delta).r,
        mix_height_);
}
    
vec3 get_geometric_normal()
{
    float mixVal = texture(mixTexture,texCoords+warpOffset).r;
    float hf = mix(hf_1, hf_2, mixVal);
    float h = texture(morphedHeight, texCoords+warpOffset).r*hf;
    vec3 worldPos = vec3(texCoords, h);
    return normalize(cross(dFdx(worldPos), dFdy(worldPos)));
}

vec3 addDetailRNM(vec3 baseNormal, vec3 detailNormal)
{
    vec3 t = baseNormal + vec3(0, 0, 1);
    vec3 u = detailNormal * vec3(-1, -1, 1);
    return normalize(t * dot(t, u) / t.z - u);
}

vec3 getDetailRNM(vec3 baseNormal, vec3 detailNormal)
{
    vec3 t = baseNormal + vec3(0, 0, 1);
    vec3 u = detailNormal * vec3(-1, -1, 1);
    t.z *= -1.0f;
    return normalize(t * dot(t, u) / (-t.z) - u);
}

vec3 Slerp(vec3 start, vec3 end, float percent) 
{
    float angle = acos(clamp(dot(start, end), -0.99999f, 0.99999f));
    float sinTotal = sin(angle);

    float ratioA = sin((1 - percent) * angle) / sinTotal;
    float ratioB = sin(percent * angle) / sinTotal;
    vec3 out_vec = ratioA * start + ratioB * end;

    return normalize(out_vec);
}

// #define use_RNM

vec3 getNormal(vec2 warpTexCoord1, vec2 warpTexCoord2, float mix_normal_)
{
    vec3 n1 = 2 * texture(normal1, warpTexCoord1).rgb - 1;
    vec3 n2 = 2 * texture(normal2, warpTexCoord2).rgb - 1;
    vec3 n = Slerp(n1, n2, mix_normal_);

    // get normals from heights
    vec3 nFromH1 = normalize(get_normal_sobel(warpTexCoord1, 1, hf_1, hf_2));
    vec3 nFromH2 = normalize(get_normal_sobel(warpTexCoord2, 2, hf_1, hf_2));

    // get details maps from original normals and n_fH
    vec3 detailNormal1 = getDetailRNM(nFromH1, n1);
    vec3 detailNormal2 = getDetailRNM(nFromH2, n2);

    // interpolate details
    vec3 detail_normal = Slerp(detailNormal1, detailNormal2, mix_normal_);
    
    // interpolate height and get normals
    vec3 nFromHeight_mix = get_geometric_normal();
    
    // add details
    n = addDetailRNM(nFromHeight_mix, detail_normal);

    return n;
}

void main()
{
    vec2 uv = texCoords;
    vec2 uv1 = uv;
    vec2 uv2 = texture(warpmap, uv).xy;
    float mixVal = texture(mixTexture, uv2).r;
    vec3 n = getNormal(uv1, uv2, mixVal);
    n = n*0.5 + 0.5;
    fragColor = vec4(n, 1.);
}
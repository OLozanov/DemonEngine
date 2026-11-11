#include "Random.hlsl"

struct ViewConstantBuffer
{
    float3 topleft;
    float3 xdir;
    float3 ydir;
    float3 eyepos;
    float3 prev_topleft;
    float3 prev_xdir;
    float3 prev_ydir;
    float3 prev_eyepos;
    uint frame;
    float3 sky_color;
    float3 light_color;
    uint enable_dir_light;
    float4x4 reprojectionMat;
};

struct ShadowData
{
    float4x4 shadowMat[3];
};

RaytracingAccelerationStructure scene : register(t0, space0);

ConstantBuffer<ViewConstantBuffer> cb : register(b0);
ConstantBuffer<ShadowData> shadowData : register(b1);

cbuffer Material : register(b2)
{
    uint matid;
}

static const float3 matcolor[3] = {{0.25, 1.0, 0.95},
                                   {1.0, 0.5, 0.0},
                                   {0.2, 1.0, 0.0}};

RWTexture2D<half4> renderTarget : register(u0);
RWTexture2D<uint> spp : register(u1);
Texture2D<float> depth : register(t1);
Texture2D<float3> prevFrame : register(t2);
Texture2D<uint> prevspp : register(t3);
Texture2D<float> prev_depth : register(t4);
Texture2D normal : register(t5);
Texture2D prev_normal : register(t6);
Texture2D params : register(t7);

Texture2D<float3> noise_mask : register(t8);

Texture2DArray shadow : register(t9);

SamplerState clampSampler : register(s0);
SamplerComparisonState  cmpSampler : register(s1);

typedef BuiltInTriangleIntersectionAttributes Attributes;

struct RayPayload
{
    float3 color;
    float dist;
};

float ExtractZCoord(float d)
{
    const float far = 5000.0;
    const float near = 0.1;

    const float A = far / (far - near);
    const float B = -far * near / (far - near);

    return B / (d - A);
}

float3 GetWorldPos(uint2 screen_pos, float z)
{
    float3 screen_vec = cb.topleft + cb.xdir * (screen_pos.x + 0.5) + cb.ydir * (screen_pos.y + 0.5);
    return cb.eyepos + screen_vec * z;
}

float3 GetPrevWorldPos(float2 screen_pos, float z)
{
    float3 screen_vec = cb.prev_topleft + cb.prev_xdir * (screen_pos.x + 0.5) + cb.prev_ydir * (screen_pos.y + 0.5);
    return cb.prev_eyepos + screen_vec * z;
}

float2 reproject(in float3 pos)  // return clip coords 
{
    float4 prevPos = mul(cb.reprojectionMat, float4(pos, 1.0));
    prevPos.xyz /= prevPos.w;

    return float2(prevPos.x + 1.0, 1.0 - prevPos.y) * 0.5;
}

float SpecularReflectFactor(float NdotV, float roughness)
{
    float a = 0.298475 * log(39.4115 - 39.0029 * roughness);
    float f = pow(saturate(1.0 - NdotV), 10.8649) * (1.0 - a) + a;
    
    return saturate(f);
}

float hash(float3 p)
{
    p = frac(p * 0.3183099 + .1);
    p *= 17.0;
    return frac(p.x * p.y * p.z * (p.x + p.y + p.z));
}

RayPayload TraceIncidentRays(in float3 pos, in float3 normal, float a)
{   
    const float pi = 3.14;

    float3 right = 0.3f * normal + float3(-0.72f, 0.56f, -0.34f);
    float3 tangent = normalize(cross(normal, right));
    float3 binormal = normalize(cross(tangent, normal));

    uint2 screen_pos = DispatchRaysIndex().xy;

    float2 noiseValue = noise_mask[screen_pos % 64].xy;
    float3 dir;

    noiseValue = frac(noiseValue + 0.61803398875 * (cb.frame % 64));
  
    float cosTheta = sqrt((1.0 - noiseValue[0]) / ((a * a - 1) * noiseValue[0] + 1));
    float sinTheta = sqrt(1.0 - cosTheta * cosTheta);
    float phi = 6.28 * noiseValue[1];
       
    dir.x = cos(phi) * sinTheta;
    dir.y = sin(phi) * sinTheta;
    dir.z = cosTheta;
    
    dir = normalize(dir);
    
    RayPayload payload = { float3(0, 0, 0), 50.0 };

    RayDesc ray;
    ray.Origin = pos + normal * 0.01;
    ray.Direction = normal * dir.z + tangent * dir.x + binormal * dir.y;
    ray.TMin = 0.001;
    ray.TMax = 50.0;

    TraceRay(scene, RAY_FLAG_CULL_BACK_FACING_TRIANGLES, ~0, 0, 1, 0, ray, payload);

    return payload;
}

[shader("raygeneration")]
void RaygenShader()
{
    float2 dim = DispatchRaysDimensions().xy;
    float2 rdim = 1.0 / dim;

    uint2 screen_pos = DispatchRaysIndex().xy;

    float d = depth[screen_pos];

    if (d == 1.0)
    {
        spp[screen_pos] = 0;
        return;
    }

    uint2 screen_posx = uint2(screen_pos.x + 1, screen_pos.y);
    uint2 screen_posy = uint2(screen_pos.x, screen_pos.y + 1);

    float z = ExtractZCoord(d);
    
    float3 eyevec = cb.topleft + cb.xdir * (screen_pos.x + 0.5) + cb.ydir * (screen_pos.y + 0.5);
    float3 world_pos = cb.eyepos + eyevec * z;

    float3 geometry_norm = normal[screen_pos].xyz * 2.0 - 1.0; 
    
    float3 reflvec = eyevec - dot(eyevec, geometry_norm) * geometry_norm * 2.0;
      
    float weight;
    float3 prevColor;
    
    float roughness = params[screen_pos].g;
    
    if (WaveActiveAllTrue(roughness > 0.99))
    {
        spp[DispatchRaysIndex().xy] = 0;
        renderTarget[DispatchRaysIndex().xy] = half4(0.0, 0.0, 0.0, 1.0);
        return;
    }
    
    RayPayload payload = TraceIncidentRays(world_pos, reflvec, roughness);
    
    float sfactor = SpecularReflectFactor(dot(-eyevec, geometry_norm), roughness);
    
    float3 virtual_pos = world_pos + eyevec * payload.dist * sfactor;

    float2 reprojected_pos = reproject(virtual_pos);
    float2 prev_screen_pos = floor(reprojected_pos * dim - 0.5); // top-left corner

    float2 prev_pos = (prev_screen_pos + 0.5) * rdim;

    float2 pixel_offset = reprojected_pos * dim - 0.5 - prev_screen_pos;
    
    if (prev_pos.x > 0.0 && prev_pos.x < 1.0 &&
        prev_pos.y > 0.0 && prev_pos.y < 1.0)
    {
        const int2 index_offsets[4] = { {0, 0}, {1, 0}, {0, 1}, {1, 1} };

        float4 bilinear_weights = float4((1.0 - pixel_offset.x) * (1.0 - pixel_offset.y),
                                         pixel_offset.x * (1.0 - pixel_offset.y),
                                         (1.0 - pixel_offset.x) * pixel_offset.y,
                                         pixel_offset.x * pixel_offset.y);

        float4 d = prev_depth.GatherRed(clampSampler, prev_pos).wzxy;

        float4 pos_weights;
        float4 norm_weights;

        [unroll]
        for (int i = 0; i < 4; i++)
        {
            uint2 offset_screen_pos = prev_screen_pos + index_offsets[i];

            //  position weights
            float prevz = ExtractZCoord(d[i]);
            float3 prev_world_pos = GetPrevWorldPos(offset_screen_pos, prevz);
            pos_weights[i] = saturate(1.0 - length(world_pos - prev_world_pos) / 0.1 / z);
        
            // normal weights
            float3 prev_norm = prev_normal[offset_screen_pos].xyz * 2.0 - 1.0;

            norm_weights[i] = pow(saturate(dot(geometry_norm, prev_norm)), 128);
        }

        float4 weights = bilinear_weights * pos_weights * norm_weights;

        float weight_sum = dot(1, weights);

        if (weight_sum > 0.001)
        {
            weights /= weight_sum;
            uint sampnum = min(spp[round(prev_screen_pos + pixel_offset)] + 1, 15);
            
            spp[screen_pos] = sampnum;

            float4 red = prevFrame.GatherRed(clampSampler, prev_pos).wzxy;
            float4 green = prevFrame.GatherGreen(clampSampler, prev_pos).wzxy;
            float4 blue = prevFrame.GatherBlue(clampSampler, prev_pos).wzxy;

            prevColor.x = dot(weights, red);
            prevColor.y = dot(weights, green);
            prevColor.z = dot(weights, blue);

            if (isnan(prevColor.x)) prevColor.x = 1.0;
            if (isinf(prevColor.x)) prevColor.x = 1.0;

            if (isnan(prevColor.y)) prevColor.y = 1.0;
            if (isinf(prevColor.y)) prevColor.y = 1.0;

            if (isnan(prevColor.z)) prevColor.z = 1.0;
            if (isinf(prevColor.z)) prevColor.z = 1.0;

            weight = 1.0 / sampnum;
        }
        else
        {
            spp[screen_pos] = 1;
            weight = 1.0;
        }
    }
    else
    {
        spp[screen_pos] = 1;
        weight = 1.0;
    }

    float3 result = lerp(prevColor, payload.color, weight);
    
    renderTarget[DispatchRaysIndex().xy] = half4(result, 1.0);
}

[shader("closesthit")]
void ClosestHitShader(inout RayPayload payload, in Attributes attr)
{
    payload.color = matid == 0 ? float3(0.0, 0.0, 0.0) : matcolor[matid - 1];
    payload.dist = RayTCurrent();
}

[shader("miss")]
void MissShader(inout RayPayload payload)
{
    payload.color = cb.sky_color;
    payload.dist = 500.0f;
}
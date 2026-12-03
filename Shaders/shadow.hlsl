#include "material.hlsl"

cbuffer SceneConstantBuffer : register(b0)
{
    float4x4 shadowMat;
};

cbuffer ObjectConstantBuffer : register(b1)
{
    float4x4 modelMat;
};

cbuffer MaterialConstantBuffer : register(b2)
{
    uint matid;
};

struct PSInput
{
    float4 position : SV_POSITION;
    float2 tcoord : TEXCOORD;
};

StructuredBuffer<Material> materials : register(t0);
Texture2D image[] : register(t1);

SamplerState g_sampler : register(s0);

PSInput VSMain(float4 position : POSITION, float2 tcoord : TEXCOORD)
{
    PSInput result;

    result.position = mul(shadowMat, mul(modelMat, position));
    result.tcoord = tcoord;
    
    return result;
}

void PSMain(PSInput input)
{  
	if (materials[matid].diffuse_map != InvalidImage && (materials[matid].flags & ShadowMask) != 0)
	{
		float alpha = image[materials[matid].diffuse_map].Sample(g_sampler, input.tcoord).w;
		if (alpha < 0.2) discard;
	}
}

#include "MasterShaderIncludes.hlsli"

cbuffer FogBuffer : register(b1)
{
    FogData fogData;
}

TextureCube SkyTexture : register(t0);
SamplerState BasicSampler : register(s0);

float4 main( SkyVertexToPixel input ) : SV_TARGET
{
    float4 colorRaw = SkyTexture.Sample(BasicSampler, input.sampleDir);
    
    float3 normalDir = normalize(input.sampleDir);
    float4 factor = 1 - smoothstep(0, 0.4, normalDir.y);
    
    return lerp(colorRaw, fogData.color, factor);
}
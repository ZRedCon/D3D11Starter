#include "MasterShaderIncludes.hlsli"

cbuffer FogBuffer : register(b1)
{
    FogData fogData;
}

TextureCube SkyTexture : register(t0);
SamplerState BasicSampler : register(s0);

float4 main( SkyVertexToPixel input ) : SV_TARGET
{
    return calcFog(fogData, SkyTexture.Sample(BasicSampler, input.sampleDir), input.position, input.position);
}
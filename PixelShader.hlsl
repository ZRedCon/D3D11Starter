#include "MasterShaderIncludes.hlsli"

cbuffer PixelColorBuffer : register(b0)
{
    Light light1[5];
    float4 color;
    float2 uvScale;
    float2 uvOffset;
    float3 cameraPosition;
    float elaspedTime;
    float3 ambiantColor;
}

cbuffer FogBuffer : register(b1)
{
    FogData fogData;
}

Texture2D SurfaceTexture    : register(t0);
Texture2D NormalMap         : register(t1);
Texture2D RoughnessMap      : register(t2);
Texture2D MetalnessMap      : register(t3);
Texture2D ShadowMap         : register(t4);

SamplerState BasicSampler   : register(s0);
SamplerComparisonState ShadowSampler  : register(s1);

float4 main(VertexToPixel input) : SV_TARGET
{    
    // Perform the perspective divide (divide by W) ourselves
    input.shadowMapPos /= input.shadowMapPos.w;
    
    // Convert the normalized device coordinates to UVs for sampling
    float2 shadowUV = input.shadowMapPos.xy * 0.5f + 0.5f;
    shadowUV.y = 1 - shadowUV.y; // Flip the Y
    
    // Grab the distances we need: light-to-pixel and closest-surface
    float distToLight = input.shadowMapPos.z;
    
    // Get a ratio of comparison results using SampleCmpLevelZero()
    float shadowAmount = ShadowMap.SampleCmpLevelZero(
        ShadowSampler,
        shadowUV,
        distToLight).r;
    
    float2 adjustedUV = input.uv * uvScale + uvOffset;
     
    float3 unpackedNormals = normalize(NormalMap.Sample(BasicSampler, adjustedUV).rgb * 2.0f - 1.0f);
    float3 normals = normalize(input.normal);
    float3 tangents = normalize(input.tangent - dot(input.tangent, normals) * normals);
    float3 biTangents = cross(tangents, normals);
    float3x3 tanBiNorms = float3x3(tangents, biTangents, normals);
    input.normal = mul(unpackedNormals, tanBiNorms);
    
    float roughness = RoughnessMap.Sample(BasicSampler, adjustedUV).r;
    float metalness = MetalnessMap.Sample(BasicSampler, adjustedUV).r;
    float4 surfaceColor = SampleTexture(SurfaceTexture, BasicSampler, adjustedUV) * AS_4(color.rgb);
    float3 f0 = lerp(0.04, surfaceColor.rgb, metalness);
    
    float3 ambientTerm = ambiantColor * surfaceColor.rgb * (1 - metalness);
    
    float3 sumOfLights = float3(0, 0, 0);
    for (int i = 0; i < 5; i++)
    {
        sumOfLights += lightCalc(light1[i], input, cameraPosition, surfaceColor.rgb, roughness, metalness, f0);
        if (i == 0)
        {
            sumOfLights *= shadowAmount;
        }
    }
    
    return calcFog(fogData, gammaCorrect(AS_4(ambientTerm + sumOfLights)), cameraPosition, input.worldPosition);
}

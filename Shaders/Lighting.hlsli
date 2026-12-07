#pragma once

#define LIGHT_DIRECTIONAL 0
#define LIGHT_POINT 1
#define LIGHT_SPOT 2

#define MAX_LIGHTS 8

static const uint GRAYSCALE = 1, INVERT = 2, TINT = 4, GRAIN = 8, SCANLINE = 16, VIGNETTE = 32, POSTERIZE = 64, PIXELATE = 128, WAVE = 256;

struct Material
{
    float4 baseColor;
    
    float3 specularColor;
    float shininess;
    
    float3 emissiveColor;
    float normalStrength;
    
    float2 tiling;
    float2 offset;
    
    float4 fParams;
    uint4 iParams;
};

struct Light
{
    uint type;
    float3 position;
    
    float4 color; // xyz -> rgb, w -> intensity
    
    float4 direction; // w -> range
    
    float innerCutoff;
    float outerCutoff;
    float2 padding1;
};

struct Lights
{
    Light lights[MAX_LIGHTS];
    uint numLights;
    float3 ambient;
};

float calculateAttenuation(float distance, float range)
{
    return pow(saturate(1 - (distance / range)), 2);
}

float3 getLightVector(Light light, float3 pos, out float attenuation)
{
    float3 L;
    attenuation = 1.0f;
    
    if (light.type == LIGHT_DIRECTIONAL)
    {
        L = -normalize(light.direction.xyz);
    }
    else if (light.type == LIGHT_POINT)
    {
        float LL = length(light.position - pos);
        L = (light.position - pos) / LL;
        attenuation = calculateAttenuation(LL, light.direction.w);
    }
    else if (light.type == LIGHT_SPOT)
    {
        float LL = length(light.position - pos);
        L = (light.position - pos) / LL;
        attenuation = smoothstep(
            light.outerCutoff, light.innerCutoff,
            dot(normalize(light.direction.xyz), -L)
        ) * calculateAttenuation(LL, light.direction.w);
    }
    
    return L;
}
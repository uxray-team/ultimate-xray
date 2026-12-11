#include "common.hlsli"

float pxRange = 2.0f;
float median(float r, float g, float b)
{
    return max(min(r, g), min(max(r, g), b));
}

float screenPxRange(float2 uv)
{
    uint width, height;
    s_base.GetDimensions(width, height);
    float2 unitRange = float2(pxRange, pxRange) / float2(width, height);
    float2 screenTexSize = float2(1.0, 1.0) / fwidth(uv);
    return max(0.5 * dot(unitRange, screenTexSize), 1.0);
}

// Pixel
float4 main(p_TL I) : SV_Target
{
    float3 msd = s_base.Sample(smp_base, I.Tex0).rgb;
    float sd = median(msd.x, msd.y, msd.z);

    float screenPxDistance = screenPxRange(I.Tex0) * (sd - 0.5);
    float opacity = clamp(screenPxDistance + 0.5, 0.0, 1.0);
    
    return float4(I.Color.xyz, I.Color.w * opacity);
}

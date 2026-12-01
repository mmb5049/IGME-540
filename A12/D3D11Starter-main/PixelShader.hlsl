
#include "ShaderStruct.hlsli"

Texture2D AlbedoTexture : register(t0);
Texture2D NormalMap : register(t1);
Texture2D RoughnessMap : register(t2);
Texture2D MetalnessMap : register(t3);
Texture2D ShadowMap : register(t4);


SamplerState BasicSampler : register(s0);
SamplerComparisonState ShadowSampler : register(s1);

cbuffer externalData : register(b0)
{
    float4 colorTint;
    float totalTime;
    float3 padding;
    float2 UVScale;
    float2 UVOffset;
    float3 cameraPosition;
    float cameraPadding;

    float3 ambientColor;
    float ambientPadding;

    Light lights[6];
}


float CalculateShadow(float4 shadowMapPosition)
{
    // Convert from clip space to normalized device coordinates
    float3 shadowCoords = shadowMapPosition.xyz /
                          shadowMapPosition.w;

    // Convert X and Y from [-1, 1] to [0, 1]
    float2 shadowUV;
    shadowUV.x = shadowCoords.x * 0.5f + 0.5f;
    shadowUV.y = -shadowCoords.y * 0.5f + 0.5f;

    // Pixels outside the shadow map are considered lit
    if (shadowUV.x < 0.0f || shadowUV.x > 1.0f ||
        shadowUV.y < 0.0f || shadowUV.y > 1.0f ||
        shadowCoords.z < 0.0f || shadowCoords.z > 1.0f)
    {
        return 1.0f;
    }

    // Small depth bias to reduce shadow acne
    float depth = shadowCoords.z - 0.001f;

    // Compare the current pixel's depth against the shadow map
    return ShadowMap.SampleCmpLevelZero(
        ShadowSampler,
        shadowUV,
        depth
    );
}


float4 main(VertexToPixel input) : SV_TARGET
{
    // UV transformations
    float2 uv = input.uv * UVScale + UVOffset;

    // Albedo - convert from gamma space to linear space
    float3 albedo = pow(
        AlbedoTexture.Sample(BasicSampler, uv).rgb,
        2.2f
    );

    albedo *= colorTint.rgb;

    // Normal map - no gamma correction
    float3 normalSample = NormalMap.Sample(
        BasicSampler, uv
    ).rgb;

    float3 tangentNormal = normalize(
        normalSample * 2.0f - 1.0f
    );

    // TBN matrix
    float3 N = normalize(input.normal);
    float3 T = normalize(input.tangent);

    T = normalize(T - N * dot(T, N));

    float3 B = normalize(cross(N, T));

    float3x3 TBN = float3x3(T, B, N);

    float3 normal = normalize(mul(tangentNormal, TBN));

    // Roughness - no gamma correction
    float roughness = RoughnessMap.Sample(
        BasicSampler, uv
    ).r;

    // Prevent zero roughness from causing unstable calculations
    roughness = max(roughness, 0.04f);

    // Metalness - no gamma correction
    float metalness = MetalnessMap.Sample(
        BasicSampler, uv
    ).r;

    // Ambient lighting - reduced by metalness
    float3 totalLight =
        ambientColor * albedo * (1.0f - metalness);

    // Calculate direct lighting
    for (int i = 0; i < 6; i++)
    {
        if (lights[i].Type == LIGHT_TYPE_DIRECTIONAL)
        {
            if (lights[i].Type == LIGHT_TYPE_DIRECTIONAL)
            {
                float3 directionalContribution = CalculateDirectionalLight(
                    lights[i],
                    normal,
                    albedo,
                    roughness,
                    metalness,
                    input.worldPosition,
                    cameraPosition
                );

                // Apply shadows only to the first directional light
                if (i == 0)
                {
                    float shadow = CalculateShadow(input.shadowMapPosition);
                    directionalContribution *= shadow;
                }

                totalLight += directionalContribution;
            }
        }
        else if (lights[i].Type == LIGHT_TYPE_POINT)
        {
            totalLight += CalculatePointLight(
                lights[i],
                normal,
                albedo,
                roughness,
                metalness,
                input.worldPosition,
                cameraPosition
            );
        }
        else if (lights[i].Type == LIGHT_TYPE_SPOT)
        {
            totalLight += CalculateSpotLight(
                lights[i],
                normal,
                albedo,
                roughness,
                metalness,
                input.worldPosition,
                cameraPosition
            );
        }
    }

    // Gamma correction
    return float4(
        pow(max(totalLight, 0.0f), 1.0f / 2.2f),
        1.0f
    );
}


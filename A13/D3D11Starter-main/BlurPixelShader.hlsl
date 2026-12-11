
cbuffer externalData : register(b0)
{
    int blurRadius;
    float pixelWidth;
    float pixelHeight;
    float padding;
};

struct VertexToPixel
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

Texture2D Pixels : register(t0);
SamplerState ClampSampler : register(s0);

float4 main(VertexToPixel input) : SV_TARGET
{
    float4 total = 0;
    int sampleCount = 0;
    int radius = clamp(blurRadius, 0, 5);
    // Sample pixels surrounding the current pixel
    for (int x = -radius; x <= radius; x++)
    {
        for (int y = -radius; y <= radius; y++)
        {
            float2 uv = input.uv;

            uv += float2(
                x * pixelWidth,
                y * pixelHeight
            );

            total += Pixels.Sample(ClampSampler, uv);
            sampleCount++;
        }
    }

    // Return the average color
    return total / sampleCount;
}

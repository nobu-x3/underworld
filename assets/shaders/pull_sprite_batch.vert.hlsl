#pragma pack_matrix(column_major)
struct SpriteData
{
    float Transform[9];
    float _pad1, _pad2, _pad3;
    float TexU, TexV, TexW, TexH;
    float4 Color;
};

struct Output
{
    float2 Texcoord : TEXCOORD0;
    float4 Color    : TEXCOORD1;
    float4 Position : SV_Position;
};

StructuredBuffer<SpriteData> DataBuffer : register(t0, space0);

cbuffer UniformBlock : register(b0, space1)
{
    float4x4 ViewProjectionMatrix : packoffset(c0);
};

static const uint triangleIndices[6] = {0, 1, 2, 3, 2, 1};
static const float2 vertexPos[4] = {
    {0.0f, 0.0f},
    {1.0f, 0.0f},
    {0.0f, 1.0f},
    {1.0f, 1.0f}
};

Output main(uint id : SV_VertexID)
{
    uint spriteIndex = id / 6;
    uint vert = triangleIndices[id % 6];

    SpriteData sprite = DataBuffer[spriteIndex];

    float2 texcoord[4] = {
        {sprite.TexU,               sprite.TexV              },
        {sprite.TexU + sprite.TexW, sprite.TexV              },
        {sprite.TexU,               sprite.TexV + sprite.TexH},
        {sprite.TexU + sprite.TexW, sprite.TexV + sprite.TexH}
    };

    float2 local = vertexPos[vert];

    float3x3 mat = float3x3(
            sprite.Transform[0], sprite.Transform[3], sprite.Transform[6], // Col 0
            sprite.Transform[1], sprite.Transform[4], sprite.Transform[7], // Col 1
            sprite.Transform[2], sprite.Transform[5], sprite.Transform[8]  // Col 2
            );
    float3 transformed = mul(mat, float3(local, 1.0f));
    Output o;
    o.Position = mul(ViewProjectionMatrix, float4(transformed, 1.0f));
    o.Texcoord = texcoord[vert];
    o.Color = sprite.Color;
    return o;
}

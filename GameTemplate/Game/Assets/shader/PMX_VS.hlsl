cbuffer VSPerDraw : register(b0)
{
    float4x4 g_world;
    float4x4 g_viewProj;
    // ★追加: 1フレーム前の World * View * Proj 行列
    float4x4 g_oldWorldViewProj;
};

StructuredBuffer<float4x4> g_boneMatrices : register(t1);

struct VSInput
{
    float3 pos : POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD;
    uint4 boneIdx : BLENDINDICES;
    float4 boneW : BLENDWEIGHT;
};

struct VSOutput
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD0;
    float3 worldPos : TEXCOORD1;

    // ★追加: ベロシティ計算用の座標
    float4 curPos : TEXCOORD3; // 現在のクリップ空間座標
    float4 prevPos : TEXCOORD4; // 1フレ前のクリップ空間座標
};

VSOutput VSMain(VSInput vin)
{
    VSOutput vout;

    float4 skinned = float4(0, 0, 0, 0);

    // スキニング計算
    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        uint idx = vin.boneIdx[i];
        float w = vin.boneW[i];
        if (w <= 0)
            continue;

        float4x4 m = g_boneMatrices[idx];
        skinned += mul(float4(vin.pos, 1.0f), m) * w;
    }

    // --- 現在の座標計算 ---
    float4 worldPos = mul(skinned, g_world); // ワールド座標
    vout.pos = mul(worldPos, g_viewProj); // クリップ座標 (SV_POSITION)
    
    vout.worldPos = worldPos.xyz;
    vout.uv = vin.uv;

    // --- ★追加: ベロシティ用の座標保存 ---
    // 1. 現在のクリップ座標を保存 (vout.posと同じもの)
    vout.curPos = vout.pos;

    // 2. 過去のクリップ座標を計算
    // スキニング後のローカル座標(skinned)に対して、過去の行列(World*View*Proj)を掛ける
    vout.prevPos = mul(skinned, g_oldWorldViewProj);

    return vout;
}
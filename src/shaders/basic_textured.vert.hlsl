// basic_textured.vert.hlsl — Vertex shader for 2D and 3D textured geometry.
// Story 4.3.2: Shader Programs [VS1-RENDER-SHADERS]
// Story 7.9.7: fogFactor computed from eye-space distance (clip-space w).
// Inputs: pos(float3), uv(float2), color(ubyte4_norm).
//   2D pipeline sends float2 pos — GPU fills z=0 automatically.
//   3D pipeline sends float3 pos — full world-space position.
// MVP matrix + fog params pushed per-draw: ortho for 2D, perspective*view for 3D.
cbuffer Transform : register(b0, space1) { float4x4 mvp; float fogStart; float fogEnd; float2 fogPad; };
struct VSInput { float3 pos : TEXCOORD0; float2 uv : TEXCOORD1; float4 color : TEXCOORD2; };
struct VSOutput
{
    float4 pos : SV_Position;
    float2 uv : TEXCOORD0;
    float4 color : TEXCOORD1;
    float fogFactor : TEXCOORD2;
    // Eye-space depth for per-pixel (Enhanced) fog; basic_textured.frag ignores it.
    float eyeDepth : TEXCOORD3;
#ifndef MU_NO_CLIP_DISTANCE
    float clipDist : SV_ClipDistance0;
#endif
};
VSOutput main(VSInput input)
{
    VSOutput o;
    o.pos = mul(mvp, float4(input.pos, 1.0));
    o.uv = input.uv;
    o.color = input.color;

    // Near-plane user clip: fragments with clipDist < 0 are discarded by the GPU.
    // For perspective, clip-space w = -eye_z. Positive w = in front of camera.
    // Clip at w = near threshold to discard geometry behind or too close to camera.
    // This replaces OpenGL's automatic guard-band near-plane clipping.
    // MU_NO_CLIP_DISTANCE (Android's SPIR-V, for GPUs without the ClipDistance capability) leaves it out. What
    // that changes: only surfaces less than 1 unit in front of the eye. 2D, UI and sun-shadow projections are
    // orthographic (w = 1, or 2 for the sun), which this never clips; every perspective (scene, login, item and
    // photo previews) has its near plane at 20 or more. The pipelines clamp depth instead of clipping it, so
    // surfaces between 1 and 20 units already draw at depth 0 with or without this; without it the sliver under
    // 1 unit does too, and the GPU still clips what is behind the eye (w <= 0). On a device without depth
    // clamping the pipelines clip depth at the near plane, which removes all of it anyway.
#ifndef MU_NO_CLIP_DISTANCE
    o.clipDist = o.pos.w - 1.0;
#endif

    // Story 7.9.7 (AC-7): Linear fog using eye-space distance.
    float dist = abs(o.pos.w);
    float range = fogEnd - fogStart;
    o.fogFactor = (range > 0.001) ? saturate((fogEnd - dist) / range) : 1.0;
    o.eyeDepth = dist;
    return o;
}

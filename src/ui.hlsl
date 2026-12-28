// Um atlas em tons de cinza com texto e um bloco branco para as formas. Posicoes ja chegam em coordenadas de tela.
Texture2D<float> atlas : register(t0); SamplerState smp : register(s0);
struct V { float4 pos : SV_Position; float2 uv : TEXCOORD0; float4 col : COLOR0; };
V vs(float2 pos : POSITION, float2 uv : TEXCOORD0, float4 col : COLOR0) { V o; o.pos = float4(pos, 0, 1); o.uv = uv; o.col = col; return o; }
float4 ps(V i) : SV_Target { return float4(i.col.rgb, i.col.a * atlas.Sample(smp, i.uv)); }

sampler2D tex : register(s0);
float4 blurcol : register(c10);
// xy: inverse scene-buffer size; zw: last valid screen pixel in the buffer.
float4 sceneSize : register(c11);

//float4 blurcols[10] : register(c15);


float4 main(in float2 texcoord : TEXCOORD0) : COLOR0
{
	float a = blurcol.a;

	float4 doublec = saturate(blurcol*2);
	float4 dst = tex2D(tex, texcoord.xy);
	float4 prev = dst;
	for(int i = 0; i < 5; i++){
//		float4 doublec = saturate(blurcol*2);
		float4 tmp = dst*(1-a) + prev*doublec*a;
		tmp += prev*blurcol;
		tmp += prev*blurcol;
		prev = saturate(tmp);
	}
	// A small, highlight-only glow leaves the underlying scene sharp. Clamp to
	// the copied screen area because the backing raster may be larger than it.
	float2 lo = sceneSize.xy * 0.5;
	float2 hi = sceneSize.zw;
	float2 stepX = float2(sceneSize.x * 4.0, 0.0);
	float2 stepY = float2(0.0, sceneSize.y * 4.0);
	float3 glow = max(tex2D(tex, clamp(texcoord + stepX, lo, hi)).rgb - 0.72, 0.0);
	glow += max(tex2D(tex, clamp(texcoord - stepX, lo, hi)).rgb - 0.72, 0.0);
	glow += max(tex2D(tex, clamp(texcoord + stepY, lo, hi)).rgb - 0.72, 0.0);
	glow += max(tex2D(tex, clamp(texcoord - stepY, lo, hi)).rgb - 0.72, 0.0);
	glow *= 0.25;
	prev.rgb = saturate(prev.rgb + glow * 0.16);
	prev.a = 1.0;
	return prev;
}

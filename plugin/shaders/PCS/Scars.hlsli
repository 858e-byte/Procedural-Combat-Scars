// Procedural Combat Scars - the scars on the skin (Lighting.hlsl, colour pass)
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The scars are painted beforehand, once, when they change (Bake.hlsl): here they are only read. Up to the 0.8.0 all of it was worked out
// at every pixel, every frame: 83 registers asked of the graphics card for each skin of the game, scarred or not, instead of 24, and
// minutes of compiling. The DLL binds the textures only for the draws of a skin that has scars: elsewhere the slots read 0.
// A tattoo (RaceMenu's overlays) gets the first one alone: the scar cuts through it.
// 0.9.2: like a tattoo, the wound is IN the skin: the skin's own grain (pores, freckles, its fine shades), read from its texture, goes on
// through the colours laid over it; and the painting is read sharper (it has half the texels of a body's 4K texture).

#ifndef PCS_SCARS_HLSLI
#define PCS_SCARS_HLSLI

Texture2D<float4> PCSTint : register(t122);
Texture2D<float4> PCSOver : register(t123);
Texture2D<float4> PCSForm : register(t124);

static bool   PCS_On = false;
static float4 PCS_Tint = 0.5, PCS_Over = 0;
static float  PCS_Gloss = 0, PCS_Grey = 0;
static float3 PCS_Grain = 1;   // the skin here against the skin around it

#	define PCS_SHARP 0.6        // the painting's gradients x this: about 0.7 of a mip sharper

// 1. Right after the normal map was read: the relief. normalColor as in the texture.
void PCS_Relief(float3 mp, float2 uv, inout float4 baseColor, inout float4 normalColor)
{
	const float2 tx = ddx(uv), ty = ddy(uv);
	PCS_Tint = PCSTint.SampleGrad(SampColorSampler, uv, tx * PCS_SHARP, ty * PCS_SHARP);
	const float3 px = ddx(mp), py = ddy(mp);
	[branch] if (PCS_Tint.r + PCS_Tint.g + PCS_Tint.b > 0.002)
	{
		const float4 form = PCSForm.SampleGrad(SampColorSampler, uv, tx, ty);
		if (form.x + form.y < 0.002)                 // a tattoo: no ink in the scar
			baseColor.a *= 1.0 - 0.9 * PCS_Tint.a;
		// 0.9.11: every skin, not only a person's (FACEGEN, FACEGEN_RGB_TINT, TRUE_PBR): an animal's or a monster's body is drawn
		// without them, and its marks were taken for a tattoo's (0.9.10's log: a troll's scars painted, never seen). The DLL binds the
		// textures only on a skin with scars, and a tattoo gets no form: it stays above
		else {
			if (PCS_Tint.r > 0.8 && PCS_Tint.g < 0.2)  // the gap of a split ear
				discard;
#		if defined(DO_ALPHA_TEST)
			// 0.9.18: a coat of fur shells (alpha-tested strands; an opaque body's texels are whole) opens along the cut, by the game's own
			// alpha test: the wound under it shows (15/12: a bear's, a sabre cat's wounds only a dark line under the fur)
			if (baseColor.a < 0.99)
				baseColor.a *= 1.0 - 0.9 * smoothstep(0.25, 0.75, PCS_Tint.a);
#		endif
			PCS_On = true;
			PCS_Over = PCSOver.SampleGrad(SampColorSampler, uv, tx * PCS_SHARP, ty * PCS_SHARP);
			// the skin's grain: its texture here, against the same four mips coarser (a sixteenth as fine)
			{
				const float  lod = TexColorSampler.CalculateLevelOfDetail(SampColorSampler, uv);
				const float3 here = TexColorSampler.SampleGrad(SampColorSampler, uv, tx, ty).rgb, around = TexColorSampler.SampleLevel(SampColorSampler, uv, lod + 4.0).rgb;
				PCS_Grain = clamp((here + 0.02) / (around + 0.02), 0.55, 1.6);
			}
			PCS_Gloss = form.z * 0.9 - 0.6;
			PCS_Grey = form.w;
			const float2 e = form.xy * 2.0 - 1.0, slope = e * abs(e) * 256.0;
			const float  hx = dot(slope, tx), hy = dot(slope, ty);
#		if defined(MODELSPACENORMALS)
			// skin of the game, CBBE / 3BA, HIMBO: the normal is told in the same space as the position (Lighting.hlsl reads it .xzy)
			const float3 g = cross(px, py);
			float3       lean = (cross(py, g) * hx + cross(g, px) * hy) / max(dot(g, g), 1e-20);
			lean *= min(1.0, 1.5 / max(length(lean), 1e-4));
			normalColor.xzy = normalize(normalize(normalColor.xzy * 2.0 - 1.0) - lean) * 0.5 + 0.5;
#		else
			// UBE: along the texture
			float2 s = slope * (length(float2(tx.x, ty.x)) + length(float2(tx.y, ty.y))) / max(length(px) + length(py), 1e-6);
			s = clamp(s, -1.5, 1.5);
			float3 nrm = normalColor.xyz * 2.0 - 1.0;
			nrm.xy -= s;
			normalColor.xyz = normalize(nrm) * 0.5 + 0.5;
			normalColor.a = saturate(normalColor.a + 0.5 * PCS_Gloss);
#		endif
		}
	}
}

// 2. After the game tinted the skin: the colour. a_c in the game's own (gamma) colours.
float3 PCS_Colour(float3 a_c)
{
	a_c = lerp(a_c, dot(a_c, 0.3333).xxx, PCS_Grey);
	// 0.9.6: scar tissue has no pores, nor freckles: where the wound is, the skin's fine grain is smoothed away
	a_c = lerp(a_c, a_c / PCS_Grain, 0.75 * saturate(PCS_Tint.a));
	// what is laid over keeps the skin's grain, as ink does; not a bandage's linen (its gloss: -0.6)
	const float  ink = 0.85 * smoothstep(-0.58, -0.45, PCS_Gloss);
	const float3 grain = lerp(1.0, lerp(dot(PCS_Grain, 0.3333).xxx, PCS_Grain, 0.5), ink);
	return saturate(a_c * PCS_Tint.rgb * 2.0) * (1.0 - PCS_Over.w) + saturate(PCS_Over.rgb * grain);
}

#endif  // PCS_SCARS_HLSLI

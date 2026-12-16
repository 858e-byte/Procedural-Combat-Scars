// Procedural Combat Scars - the 120 shapes of Plaies120 (0.9.9). Included by Field.hlsli, skins only.
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The shapes are Codex's (formes.txt, the user's study), turned into capsules by tools\formes\import_formes.py (FormsData.h); how
// each matter looks at each stage follows his atelier.py, painted here at the skin's own resolution, through its grain, with the
// four ages blended and every wound a little different (the noise of its place). Kinds 100 to 219 = his models 0 to 119.
//   PCSForms (t126): [m] = first capsule, count, matter, threads (they follow the shape's); [120 + 2c], [121 + 2c] = x0 y0 r0, x1 y1 r1
// A mark: [1].xyz the middle, [2].xyz the square's x and .w its half size, [3].xyz the skin's facing and .w the half size along y.

#ifndef PCS_FORMS_HLSLI
#define PCS_FORMS_HLSLI

Buffer<float4> PCSForms : register(t126);

float PCS_Capsules(float2 p, uint a_first, uint a_count)
{
	float d = 99.0;
	[loop] for (uint c = 0; c < a_count; ++c)
	{
		const float4 a = PCSForms[120 + 2 * (a_first + c)], b = PCSForms[121 + 2 * (a_first + c)];
		const float2 ab = b.xy - a.xy;
		const float  t = saturate(dot(p - a.xy, ab) / max(dot(ab, ab), 0.0001));
		d = min(d, length(p - a.xy - t * ab) / max(0.45, lerp(a.z, b.z, t)));
	}
	return d;
}

float3 PCS_C(float r, float g, float b) { return float3(r, g, b) / 255.0; }
// a colour of his, laid on the skin as a change of its own colour (healed stages, bruises): the skin's grain and race stay
float3 PCS_AsTint(float3 a_c) { return clamp(a_c / float3(0.72, 0.50, 0.39), 0.0, 1.6); }

float PCS_Forms(float3 mp, float a_px, float4 P, float4 A, float4 N, float4 S)
{
	const uint   model = (uint)(P.w + 0.5) - 100u;
	const float3 d3 = mp - P.xyz;
	const float  hx = max(A.w, 0.3), hy = max(N.w, 0.3);
	const float  o = dot(d3, N.xyz), lay = smoothstep(-3.0, -2.0, o) * (1.0 - smoothstep(3.0, 5.0, o)) * S.z;
	const float3 B = cross(N.xyz, A.xyz);
	float2       g = 50.0 + 50.0 * float2(dot(d3, A.xyz) / hx, dot(d3, B) / hy);       // his square, 0..100
	if (model >= 120u || lay < 0.003 || any(g < -3.0) || any(g > 103.0))
		return 0.0;
	const float4 e = PCSForms[model];
	const uint   first = (uint)e.x, count = (uint)e.y, matter = (uint)(e.z + 0.5), threads = (uint)e.w;
	const bool   gore = model >= 60u;
	// his noises: standard ones, about -1..1
	const float cloud = 2.0 * PCS_Cloud(mp * 0.35 + S.y) - 1.0, mid = 2.0 * PCS_Cloud(mp * 1.3 + S.y + 9.0) - 1.0, fine = 2.0 * PCS_Noise(mp * 4.0 + S.y) - 1.0;
	const bool  smooth = matter == 0 || matter == 10 || matter == 20;                     // bleu, or, fil
	const float rough = smooth ? 0.47 : (gore || matter == 2 || matter == 9) ? 1.1 : 0.65;
	const float2 w = g + rough * float2(2.4 * (PCS_Cloud(mp * 0.5 + S.y + 3.0) - 0.5) + 1.3 * (PCS_Noise(mp * 2.2 + S.y) - 0.5), 2.4 * (PCS_Cloud(mp * 0.5 + S.y + 7.0) - 0.5) + 1.3 * (PCS_Noise(mp * 2.2 + S.y + 5.0) - 0.5)) * 2.0;
	const float d = PCS_Capsules(w, first, count) * max(0.55, 1.0 + rough * (0.1 * mid + 0.06 * fine));
	const float f = threads ? PCS_Capsules(g, first + count, threads) : 99.0;
	float       fade = saturate((49.0 - max(abs(g.x - 50.0), abs(g.y - 50.0))) / 10.0);
	fade = fade * fade * (3.0 - 2.0 * fade) * lay;
	if (d > 4.0 && f > 4.0)
		return 0.0;
	const float grain = mid * 0.12 + fine * 0.09 + cloud * 0.075;
	const float vein = sin(0.6 * w.x + 1.1 * w.y + cloud * 2.0 + 0.7 * mid);
	const float crack = saturate(1.3 - abs(2.0 * PCS_Noise(mp * 0.8 + S.y + 13.0) - 1.0 + mid * 0.14 + fine * 0.045) * 6.0);
	const float halo = exp(-0.78 * pow(max(0.0, d - 0.74), 2.0)) * fade;
	const float a = clamp(S.x, 0.0, 3.0);
	const float ag[4] = { saturate(1.0 - a), saturate(1.0 - abs(a - 1.0)), saturate(1.0 - abs(a - 2.0)), saturate(a - 2.0) };
	const bool  burnt = matter == 9 || matter == 12 || matter == 13 || matter == 15 || matter == 14 || matter == 17 || matter == 11 || matter == 10 || matter == 16;
	const bool  flesh = matter == 4 || matter == 5 || matter == 6 || matter == 7 || matter == 8 || matter == 3;
	float       h = 0.0, core_ = 0.0;

	[unroll] for (int s = 0; s < 4; ++s)
	{
		const float k = ag[s];
		if (k < 0.002)
			continue;
		float width = s == 0 ? 1.0 : s == 1 ? 0.88 : s == 2 ? 0.61 : (gore ? 0.32 : 0.43);
		if (burnt)
			width = s == 0 ? 1.0 : s == 1 ? 0.96 : s == 2 ? 0.79 : 0.61;
		if (matter == 8)
			width += s * 0.045;
		const float q = d / width, core = saturate((1.09 - q) * 5.0) * fade, rim = exp(-pow((q - 1.0) / 0.27, 2.0)) * fade;
		float       hs = 0.0;
		core_ = max(core_, core * k);
		[branch] if (matter == 0 || matter == 18 || matter == 19)                          // bleu, points, ride: under the skin
		{
			const float power = s == 0 ? 0.91 : s == 1 ? 0.76 : s == 2 ? 0.43 : 0.0;
			if (matter == 0) {
				const float3 hal[3] = { PCS_C(191, 53, 52), PCS_C(123, 72, 57), PCS_C(177, 160, 62) };
				const float3 pal[3] = { PCS_C(106, 34, 65), PCS_C(68, 44, 91), PCS_C(171, 133, 44) };
				const float  m = saturate((1.48 - d + 0.26 * cloud + 0.18 * mid) * 0.78) * fade;
				PCS_Blue *= lerp(1.0, PCS_AsTint(hal[min(s, 2)]), saturate(halo * power * 0.53 * k));
				PCS_Blue *= lerp(1.0, PCS_AsTint(pal[min(s, 2)] * (1.0 + grain * 0.5)), saturate(m * power * 0.76 * k));
				hs = 0.19 * m * power;
				core_ = max(core_, m * power * k);
			} else {
				const float3 pal = matter == 18 ? (s == 0 ? PCS_C(132, 3, 19) : s == 1 ? PCS_C(92, 45, 31) : PCS_C(200, 111, 85)) : (s == 0 ? PCS_C(87, 75, 71) : s == 1 ? PCS_C(107, 92, 85) : PCS_C(176, 121, 104));
				PCS_Tint(PCS_AsTint(PCS_C(139, 50, 74)), halo * power * 0.41 * k);
				PCS_Tint(PCS_AsTint(pal * (1.0 + grain * 0.65)), core * power * k);
				hs = core * power * (0.19 + grain * 0.4) * (matter == 19 ? -1.0 : 1.0);
			}
		}
		else [branch] if (s == 0)
		{
			PCS_Tint(PCS_AsTint(PCS_C(157, 24, 34)), halo * 0.55 * k);                         // red around
			if (matter == 2 || matter == 17) {                                                // a graze, frost: the skin itself, raw or white
				const float3 c = matter == 2 ? PCS_C(159, 39, 28) : PCS_C(214, 229, 229);
				PCS_Paint(c * (1.0 + grain * 0.65), core * 0.9 * k);
				hs = core * (0.19 + grain * 0.4);
			} else {
				PCS_Paint(PCS_C(235, 113, 89) * (1.0 + grain * 0.6), rim * 0.81 * k);
				PCS_Paint(PCS_C(112, 8, 17) * (1.0 + grain), core * k);
				PCS_Paint(PCS_C(88, 11, 15) * (1.0 + grain), core * saturate(1.15 - q) * k);  // 0.9.18: was (43, 3, 12), black in the game
				hs = 0.31 * rim - core * (0.72 - 0.47 * q + grain * 0.32);
				if (flesh) {
					PCS_Paint(PCS_C(196, 52, 48) * (1.0 + grain), core * saturate(0.4 + vein * 0.35 + grain) * (matter == 3 ? 0.36 : 1.0) * k);
					hs += core * vein * 0.075;
					PCS_Paint(PCS_C(255, 186, 113), rim * saturate((mid + cloud * 0.5 - 1.0) * 1.8) * 0.87 * k);    // fat at the edge
					if (matter == 7) {
						const float bone = saturate((0.54 - q + 0.13 * cloud + 0.07 * mid) * 9.0) * fade;
						PCS_Paint(PCS_C(232, 208, 165) * (1.0 + 0.35 * grain), bone * k);
						hs += bone * 0.86;
					}
					if (matter == 6) {
						const float flap = core * saturate((q - 0.28) * 5.0) * smoothstep(-0.2, 0.4, mid);
						PCS_Paint(PCS_C(216, 142, 106) * (1.0 + 0.45 * grain), flap * k);
						hs += flap * 0.62;
					}
					if (matter == 8)
						PCS_Paint(PCS_C(212, 188, 83) * (1.0 + grain * 0.3), core * saturate(0.43 + cloud * 0.4 + grain) * k);
				}
				if (matter >= 12 && matter <= 16) {
					const float3 tone = matter == 14 ? PCS_C(99, 97, 84) : matter == 13 ? PCS_C(53, 44, 45) : matter == 15 ? PCS_C(38, 30, 46) : matter == 12 ? PCS_C(38, 26, 25) : PCS_C(47, 41, 39);
					PCS_Paint(tone * (1.0 + grain * 1.6), core * k);
					PCS_Paint(matter == 13 ? PCS_C(254, 90, 20) : PCS_C(164, 39, 29), core * crack * (matter == 13 || matter == 12 ? 1.0 : 0.29) * k);
					hs = core * (0.33 + grain - crack * 0.31) + rim * 0.1;
				}
				if (matter == 9 || matter == 10 || matter == 11) {
					PCS_Paint(PCS_C(186, 65, 36) * (1.0 + grain), core * k);
					PCS_Paint(PCS_C(255, 225, 156) * (1.0 + grain * 0.32), rim * 0.89 * k);
					if (matter == 10)
						PCS_Paint(PCS_C(255, 191, 66), core * 0.87 * k);
					if (matter == 9)
						hs += core * saturate(cloud + 0.3) * 0.56;
				}
				if (flesh || matter == 1 || matter == 20)
					PCS_Paint(PCS_C(242, 131, 115), core * saturate((fine + mid * 0.6 - 1.2) * 2.0) * 0.83 * k);   // wet points
				if (!burnt)
					PCS_Paint(PCS_C(80, 8, 10), PCS_Blood(mp, d3, N.xyz, A.xyz, hx * 0.5, S.y) * S.z * smoothstep(3.0, 1.0, d) * 0.8 * k);
			}
		}
		else [branch] if (s == 1)
		{
			PCS_Tint(PCS_AsTint(PCS_C(161, 62, 48)), halo * 0.39 * k);
			PCS_Paint(PCS_C(221, 133, 95) * (1.0 + grain), rim * 0.68 * k);
			const float3 tone = matter == 14 ? PCS_C(84, 80, 72) : matter == 15 ? PCS_C(41, 30, 38) : matter == 12 ? PCS_C(47, 29, 25) : matter == 13 ? PCS_C(59, 41, 35) :
			                    matter == 8 ? PCS_C(120, 90, 41) : matter == 11 ? PCS_C(161, 110, 46) : matter == 17 ? PCS_C(68, 44, 91) : matter == 2 ? PCS_C(121, 67, 32) : PCS_C(91, 36, 24);
			PCS_Paint(tone * (1.0 + grain * 1.55), core * k);
			PCS_Paint(PCS_C(49, 14, 12), core * crack * 0.69 * k);
			hs = core * (0.36 + grain * 0.7 - crack * 0.23) + rim * 0.09;
		}
		else
		{
			const bool pink = s == 2;
			PCS_Tint(PCS_AsTint(PCS_C(207, 86, 87)), halo * (pink ? 0.26 : 0.035) * k);
			PCS_Tint(PCS_AsTint(pink ? PCS_C(214, 128, 118) : PCS_C(238, 200, 176)) * (1.0 + grain * 0.18), core * (pink ? 0.60 : 0.50) * k);   // 0.9.9: less sweet than his
			PCS_Tint(PCS_AsTint(PCS_C(255, 204, 174)), rim * (pink ? 0.38 : 0.23) * k);
			hs = (rim * 0.115 - core * (gore ? 0.19 : 0.09)) * (pink ? 1.0 : 0.69);
			if (matter == 16)
				PCS_Paint(PCS_C(62, 53, 53), core * saturate(0.8 - q) * k);
			if (matter == 13)
				PCS_Paint(PCS_C(45, 39, 36), core * saturate((mid - 0.6) * 3.0) * 0.72 * k);
			PCS_Gloss += 0.08 * core * k;
		}
		if (threads) {                                                                        // the stitches' thread
			float strand = saturate((1.35 - f) * 2.0) * fade;
			if (s >= 2)
				strand *= saturate((abs(g.y - 50.0) - 6.0) / 2.0);
			const float3 sc = s == 0 ? PCS_C(30, 19, 17) : s == 1 ? PCS_C(58, 31, 24) : s == 2 ? PCS_C(224, 114, 110) : PCS_C(249, 209, 177);
			if (s < 2)
				PCS_Paint(sc, strand * 0.95 * k);
			else
				PCS_Tint(PCS_AsTint(sc), strand * 0.95 * k);
			hs += strand * (s < 2 ? 0.31 : -0.12);
			core_ = max(core_, strand * k);
		}
		h += k * clamp(hs, -1.0, 1.0);
	}
	PCS_Core = max(PCS_Core, core_);
	return 0.28 * h;
}

#endif  // PCS_FORMS_HLSLI

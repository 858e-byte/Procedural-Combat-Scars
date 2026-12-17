// Procedural Combat Scars - puts the scars' code into Community Shaders' Lighting.hlsl (text only, no game code:
// tools\inject_test.cpp builds it alone). From Procedural Armor Destruction's InjectCore.h.
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>
#include <string_view>
#include <initializer_list>
#include <utility>
#include <vector>

namespace PCS::Inject
{
	inline constexpr std::string_view kMark = "PCS/Scars.hlsli";

	struct Result
	{
		bool        injected = false;
		bool        already = false;  // the source has our code already
		std::string text;
		std::string note;  // why not
	};

	inline bool IsLighting(std::string_view a_path)
	{
		const auto slash = a_path.find_last_of("\\/");
		auto       name = slash == std::string_view::npos ? a_path : a_path.substr(slash + 1);
		constexpr std::string_view want = "lighting.hlsl";
		if (name.size() != want.size())
			return false;
		for (std::size_t i = 0; i < want.size(); ++i) {
			char c = name[i];
			if (c >= 'A' && c <= 'Z')
				c = static_cast<char>(c - 'A' + 'a');
			if (c != want[i])
				return false;
		}
		return true;
	}

	namespace detail
	{
		inline std::string Unix(std::string_view a_src)
		{
			std::string out;
			out.reserve(a_src.size());
			for (std::size_t i = 0; i < a_src.size(); ++i) {
				if (a_src[i] == '\r') {
					out.push_back('\n');
					if (i + 1 < a_src.size() && a_src[i + 1] == '\n')
						++i;
				} else {
					out.push_back(a_src[i]);
				}
			}
			return out;
		}

		// whitespace-blind search: every run of blanks in the anchor matches any run of blanks in the text
		inline bool Blank(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

		inline std::vector<std::size_t> FindEnds(const std::string& t, std::string_view a, bool a_before = false)
		{
			std::vector<std::size_t> ends;
			while (!a.empty() && Blank(a.front()))
				a.remove_prefix(1);
			while (!a.empty() && Blank(a.back()))
				a.remove_suffix(1);
			if (a.empty())
				return ends;
			for (std::size_t start = t.find(a[0]); start != std::string::npos; start = t.find(a[0], start + 1)) {
				std::size_t p = start, i = 0;
				bool        ok = true;
				while (i < a.size()) {
					if (Blank(a[i])) {
						while (i < a.size() && Blank(a[i]))
							++i;
						if (p >= t.size() || !Blank(t[p])) {
							ok = false;
							break;
						}
						while (p < t.size() && Blank(t[p]))
							++p;
					} else {
						if (p >= t.size() || t[p] != a[i]) {
							ok = false;
							break;
						}
						++p;
						++i;
					}
				}
				if (ok) {
					// the block goes after the rest of the anchor's last line; or (a_before) at the start of its first line
					if (a_before) {
						const auto nl = start == 0 ? std::string::npos : t.rfind('\n', start - 1);
						ends.push_back(nl == std::string::npos ? 0 : nl + 1);
					} else {
						const auto nl = t.find('\n', p);
						ends.push_back(nl == std::string::npos ? t.size() : nl + 1);
					}
				}
			}
			return ends;
		}

		// 0.9.16: the first of several anchors found exactly once (Community Shaders' Lighting.hlsl changes from version to version)
		inline bool InsertAt(std::string& t, std::initializer_list<std::pair<std::string_view, bool>> a_anchors, const std::string& a_block, const char* a_what, std::string& o_note)
		{
			std::string tried;
			for (auto& [anchor, before] : a_anchors) {
				const auto at = FindEnds(t, anchor, before);
				if (at.size() == 1) {
					t.insert(at[0], a_block);
					return true;
				}
				tried += (tried.empty() ? "" : ", ") + std::to_string(at.size());
			}
			o_note = std::string(a_what) + ": no anchor found once (found " + tried + " times)";
			return false;
		}

		inline bool InsertAfter(std::string& t, std::string_view a_anchor, const std::string& a_block, const char* a_what, std::string& o_note)
		{
			const auto ends = FindEnds(t, a_anchor);
			if (ends.size() != 1) {
				o_note = std::string(a_what) + ": anchor found " + std::to_string(ends.size()) + " times";
				return false;
			}
			t.insert(ends[0], a_block);
			return true;
		}

		// a scar is only ever on what bones carry: skins, and the tattoos over them. Walls, weapons, trees, hair and eyes are compiled
		// without a line of ours (Community Shaders compiles Lighting.hlsl some 600 times)
		// 0.9.25: and a body's skin told by its technique (FACEGEN_RGB_TINT, FACEGEN): a skin whose normal map is along the texture (UBE)
		// has its pixel shader compiled without SKINNED (only a model space normal needs it there), and had no line of ours
		inline const std::string kGate = "#\tif (defined(SKINNED) || defined(FACEGEN_RGB_TINT) || defined(FACEGEN)) && !defined(HAIR) && !defined(EYE) && !defined(TREE_ANIM) && !defined(LANDSCAPE) && !defined(LODLANDSCAPE) && !defined(LOD) && !defined(WORLD_MAP)\n";

		inline const std::string kInclude =
			"\n" + kGate + "#\tinclude \"PCS/Scars.hlsli\"  // Procedural Combat Scars\n#\tendif\n";

		// the relief, where the normal map is read
		inline const std::string kRelief = kGate +
			"\t// Procedural Combat Scars: the relief\n"
			"\t{\n"
			"\t\tPCS_Relief(input.ModelPosition.xyz, uv, baseColor, normalColor);\n"
			"\t}\n"
			"#\tendif\n";

		// the colour, after the skin was tinted (before, a red would be tinted too)
		inline const std::string kColour = kGate +
			"\t[branch] if (PCS_On)  // Procedural Combat Scars: the colour\n"
			"\t{\n"
			"\t\tif (!SharedData::linearLightingSettings.enableLinearLighting)\n"
			"\t\t\tbaseColor.xyz = PCS_Colour(baseColor.xyz);\n"
			"\t\telse\n"
			"\t\t\tbaseColor.xyz = Color::SkyrimGammaToLinear(PCS_Colour(Color::LinearToSkyrimGamma(baseColor.xyz)));\n"
			"\t\tglossiness = saturate(glossiness + 0.5 * PCS_Gloss);\n"
			"\t}\n"
			"#\tendif\n";

		// 0.9.16: the same for Community Shaders 2 (2.0.6, Bottled Shaders 2.0.14): linear lighting is a variant there (ENABLE_LL), and the
		// colour is already in its working space: told to gamma and back (2.2) around ours
		inline const std::string kColour2 = kGate +
			"\t[branch] if (PCS_On)  // Procedural Combat Scars: the colour\n"
			"\t{\n"
			"#\t\tif defined(ENABLE_LL)\n"
			"\t\tbaseColor.xyz = pow(saturate(PCS_Colour(pow(saturate(baseColor.xyz), 1.0 / 2.2))), 2.2);\n"
			"#\t\telse\n"
			"\t\tbaseColor.xyz = PCS_Colour(baseColor.xyz);\n"
			"#\t\tendif\n"
			"\t\tglossiness = saturate(glossiness + 0.5 * PCS_Gloss);\n"
			"\t}\n"
			"#\tendif\n";
	}

	// 0.9.23: Open Shaders 2.27 (a fork of Community Shaders): linear lighting set in game, and its colours may be in ACEScg there: told
	// back to the skin's gamma colours and forth around ours, as its own FaceGen tint does
	inline const std::string kColourOpen = detail::kGate +
		"\t[branch] if (PCS_On)  // Procedural Combat Scars: the colour\n"
		"\t{\n"
		"\t\tif (!SharedData::linearLightingSettings.enableLinearLighting)\n"
		"\t\t\tbaseColor.xyz = PCS_Colour(baseColor.xyz);\n"
		"\t\telse {\n"
		"\t\t\tfloat3 pcsSrgb = ENABLE_ACEScg ? AP1TosRGB(baseColor.xyz) : baseColor.xyz;\n"
		"\t\t\tbaseColor.xyz = Color::GamutTransform(Color::SkyrimGammaToLinear(PCS_Colour(Color::LinearToSkyrimGamma(pcsSrgb))));\n"
		"\t\t}\n"
		"\t\tglossiness = saturate(glossiness + 0.5 * PCS_Gloss);\n"
		"\t}\n"
		"#\tendif\n";

	inline Result Run(std::string_view a_src)
	{
		Result r;
		if (a_src.find(kMark) != std::string_view::npos) {
			r.already = true;
			r.note = "already has the scars' code";
			return r;
		}
		std::string t = detail::Unix(a_src);
		std::string note;
		// the relief: where the normal map was read, before it is used; the colour: after the skin's tint. Several versions' anchors
		// (0.9.16): Community Shaders 1, its Lite build (normalColor read in one line), 2.0.6 and Bottled Shaders 2.0.14
		bool ok = detail::InsertAfter(t, "cbuffer AlphaTestRefBuffer : register(b11)\n{\n\tfloat AlphaTestRefRS : packoffset(c0);\n}\n",
		                              detail::kInclude, "include", note) &&
		          detail::InsertAt(t,
		              { { "baseColor = float4(Color::Diffuse(rawBaseColor.rgb), rawBaseColor.a);\n\tfloat4 normalColor;\n"
		                  "\tMESH_TV_SAMPLE_BIAS(normalColor, TexNormalSampler, SampNormalSampler, uv);\n", false },
		                  { "\tnormal = normalColor;\n", true } },
		              detail::kRelief, "relief", note);
		if (ok) {
			std::string none;
			ok = detail::InsertAt(t,
			         { { "baseColor.xyz = Color::SkyrimGammaToLinear(GetFacegenRGBTintBaseColor(Color::LinearToSkyrimGamma(baseColor.xyz), uv));\n"
			             "\t}\n#\tendif  // FACEGEN\n", false } },
			         detail::kColour, "colour", none) ||
			     detail::InsertAt(t,
			         { { "#\telif defined(FACEGEN_RGB_TINT) && !defined(ENABLE_LL)\n\tbaseColor.xyz = GetFacegenRGBTintBaseColor(baseColor.xyz, uv);\n"
			             "#\tendif  // FACEGEN\n", false } },
			         detail::kColour2, "colour", none) ||
			     detail::InsertAt(t,
			         { { "baseColor.xyz = Color::GamutTransform(Color::SkyrimGammaToLinear(GetFacegenRGBTintBaseColor(Color::LinearToSkyrimGamma(linearSrgbBaseColor), uv)));\n"
			             "\t}\n#\tendif  // FACEGEN\n", false } },
			         kColourOpen, "colour", note);
		}
		if (!ok) {
			r.note = note;
			return r;
		}
		r.injected = true;
		r.text = std::move(t);
		return r;
	}
}

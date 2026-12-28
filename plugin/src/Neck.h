// Procedural Combat Scars - a wound that goes on across the neck's seam, from the body's skin to the head's or back
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// 0.9.55 (a player's report): it stopped dead where the body's skin ends and the head's begins (109 at the throat to 115 at the nape: 3BA, UBE,
// HIMBO, the game's own). Both are told from the ground, at rest (Skin::Lift): one near that seam is laid on the other skin too, and its painting
// goes on across. 0.9.57: at the very place its own side shows it. On a body it was not made on, that is not where it was made: the same cut
// was two or three units further on the head than on the neck. And a mace's bruise is as wide as it is painted. No game in here (work/cou)
#pragma once

#include "Magic.h"
#include "Skin.h"

namespace PCS::Neck
{
	inline constexpr float kLow = 109.0f, kHigh = 115.5f, kSide = 7.0f;  // the seam; the shoulders are further out

	// how far it shows on each side of its line
	inline float Width(const Skin::Mark& m, const Skin::Placed& p) { return m.chop == Rules::kCrush ? (std::max)(p.wide, 1.4f * m.deep) : p.wide; }
	// how far the blood of a fresh one runs below it
	inline float Runs(const Skin::Mark& m, const Skin::Placed& p) { return m.age < 1.0f && !Magic::IsZone(m.chop) ? 2.2f * (std::min)(p.half, 5.0f) : 0.0f; }

	// quick: could any body show it near the seam (another body moves it by a unit or two)
	inline bool Near(const Skin::Mark& m) { return std::fabs(m.at.z - 0.5f * (kLow + kHigh)) < m.half + 1.4f * (std::min)(m.deep, 12.0f) + 16.0f; }
	// may it be seen on the other side of the seam. p: where its own side shows it
	inline bool Crosses(const Skin::Mark& m, const Skin::Placed& p)
	{
		const bool zone = Magic::IsZone(m.chop);
		if (zone && p.half > 8.0f)
			return false;
		const float far_ = (zone ? 0.3f * p.half : Width(m, p)) + 2.0f;
		if (std::fabs(p.at.x) - p.half * (zone ? 1.0f : std::fabs(p.way.x)) - far_ > kSide)
			return false;
		const float up = p.half * (zone ? 1.0f : std::fabs(p.way.z)) + far_;
		return m.head ? p.at.z - up - Runs(m, p) < kHigh : p.at.z + up > kLow;
	}
	// does that skin come near enough. A blade's, a mace's: painted through the skin along `face`, from its depth to some units above it (Field.hlsli):
	// a long cut is straight, and the head is not always on its line
	inline bool Reaches(const Skin::Mesh& a_skin, const Skin::Mark& m, const Skin::Placed& p)
	{
		const bool  zone = Magic::IsZone(m.chop);
		const float far_ = (zone ? 1.3f * p.half : Width(m, p)) + (m.rate > 1.01f ? 4.5f : 1.5f);  // bandaged: the linen is wider
		const float runs = Runs(m, p);
		return std::ranges::any_of(a_skin.pos, [&](const Skin::V3& v) {
			const Skin::V3 d = v - p.at;
			Skin::V3       e = zone ? d : d - p.way * std::clamp(Skin::Dot(d, p.way), -p.half, p.half);
			if (e.z < 0.0f)
				e.z = (std::min)(0.0f, e.z + runs);
			const float out = Skin::Dot(e, p.face), all = Skin::Dot(e, e);
			return all < far_ * far_ || (!zone && out > -m.deep && out < 4.0f && all - out * out < far_ * far_);
		});
	}

	// the same place, so that it need not be painted again. a_face: told by a face, which moves a little as it speaks
	inline bool Same(const Skin::Placed& a, const Skin::Placed& b, bool a_face)
	{
		return std::fabs(a.half - b.half) < 0.02f && std::fabs(a.wide - b.wide) < 0.02f && Skin::Len(a.at - b.at) < (a_face ? 0.35f : 0.05f) &&
		       Skin::Dot(a.way, b.way) > (a_face ? 0.995f : 0.9999f) && Skin::Dot(a.face, b.face) > (a_face ? 0.98f : 0.999f);
	}
	// a number for it: another one when it moved enough to be looked at again
	inline std::uint64_t PrintOf(const Skin::Placed& p, bool a_face)
	{
		std::uint64_t h = 1469598103934665603ull;
		const auto    add = [&](float a_v, float a_step) { h = (h ^ static_cast<std::uint64_t>(std::llround(a_v / a_step))) * 1099511628211ull; };
		for (const float x : { p.at.x, p.at.y, p.at.z, p.half, p.wide })
			add(x, a_face ? 1.0f : 0.05f);
		for (const float x : { p.way.x, p.way.y, p.way.z, p.face.x, p.face.y, p.face.z })
			add(x, a_face ? 0.1f : 0.01f);
		return h;
	}
}

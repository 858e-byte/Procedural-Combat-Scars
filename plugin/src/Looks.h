// Procedural Combat Scars - shapes given by other plugins (0.9.53, CombatScarsLooks.h): their list, how the painter reads them, and how
// a mark goes around the body. No game code (tools\skin_test compiles it too).
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A shape is a drawing in a square from 0 to 100, made of capsules (a line with a thickness at each end), like those of FormsData.h. Its
// number is its place in the list + 220, and may change from one game to the next: a save tells each number's key (Scars.cpp, 'PCSL').
#pragma once

#include "FormsData.h"
#include "Rules.h"
#include "Skin.h"

#include <array>
#include <atomic>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace PCS::Looks
{
	inline constexpr std::uint32_t kFirst = Rules::kGiven, kSlots = Rules::kGivenMost, kLinesMost = 128, kMatterRaised = 21;
	// where the painter finds them, after the 120 shapes (Forms.hlsli's PCS_GIVEN): two float4 each, then their capsules
	inline constexpr std::uint32_t kAt = Forms::kModels + 2 * Forms::kCapsules, kFirstLine = Forms::kCapsules + kSlots;
	static_assert(kAt == 6092, "Forms.hlsli: PCS_GIVEN");

	inline bool Is(std::uint32_t a_shape) { return a_shape >= kFirst && a_shape < kFirst + kSlots; }

	using Line = std::array<float, 6>;  // x0 y0 r0, x1 y1 r1
	struct Shape
	{
		std::string       key, en, fr;
		std::uint32_t     matter = 0;
		bool              broken = true;  // the skin is open: it can be bandaged, fester, weigh
		std::vector<Line> lines, splits;  // splits: where a raised one is open
		bool              there = false;  // given in this game, not only told by a save
	};

	class List
	{
	public:
		// a shape given: its number. The same key again: its new drawing. 0: refused (not sane, or no room)
		std::uint32_t Give(Shape a_s)
		{
			const auto sane = [](const std::vector<Line>& a_l) {
				for (auto& l : a_l)
					for (int i = 0; i < 6; ++i)
						if (!std::isfinite(l[i]) || (i % 3 == 2 ? l[i] < 0.0f || l[i] > 60.0f : l[i] < -50.0f || l[i] > 150.0f))
							return false;
				return true;
			};
			if (a_s.key.empty() || a_s.key.size() > 63 || a_s.lines.empty() || a_s.lines.size() + a_s.splits.size() > kLinesMost || a_s.matter > kMatterRaised || !sane(a_s.lines) || !sane(a_s.splits))
				return 0;
			std::scoped_lock l(_lock);
			const int        at = Slot(a_s.key);
			if (at < 0)
				return 0;
			a_s.there = true;
			_all[at] = std::move(a_s);
			Changed();
			return kFirst + static_cast<std::uint32_t>(at);
		}
		// the number of a key a save tells: the one given, or a place kept for it (0: no room)
		std::uint32_t Keep(const std::string& a_key)
		{
			if (a_key.empty() || a_key.size() > 63)
				return 0;
			std::scoped_lock l(_lock);
			const int        at = Slot(a_key);
			if (at < 0)
				return 0;
			_all[at].key = a_key;
			Changed();
			return kFirst + static_cast<std::uint32_t>(at);
		}
		// another save is loaded: the places kept for the last one are free
		void Drop()
		{
			std::scoped_lock l(_lock);
			for (auto& s : _all)
				if (!s.there)
					s = {};
			Changed();
		}
		std::string Key(std::uint32_t a_shape) const
		{
			std::scoped_lock l(_lock);
			return Is(a_shape) ? _all[a_shape - kFirst].key : std::string();
		}
		std::string Name(std::uint32_t a_shape, bool a_french) const
		{
			std::scoped_lock l(_lock);
			if (!Is(a_shape))
				return {};
			const auto& s = _all[a_shape - kFirst];
			const auto& n = a_french && !s.fr.empty() ? s.fr : s.en;
			return n.empty() ? s.key : n;
		}
		bool There(std::uint32_t a_shape) const
		{
			std::scoped_lock l(_lock);
			return Is(a_shape) && _all[a_shape - kFirst].there;
		}
		std::uint32_t Version() const { return _version; }
		// what the painter reads after the 120 shapes, four floats at a time (Forms.hlsli)
		std::vector<float> Packed() const
		{
			std::scoped_lock   l(_lock);
			std::vector<float> f(4 * 2 * kSlots, 0.0f);
			std::uint32_t      line = kFirstLine;
			for (std::uint32_t i = 0; i < kSlots; ++i) {
				const auto& s = _all[i];
				const float v[4]{ static_cast<float>(line), static_cast<float>(s.lines.size()), static_cast<float>(s.matter), static_cast<float>(s.splits.size()) };
				std::memcpy(&f[4 * 2 * i], v, sizeof(v));
				for (auto* all : { &s.lines, &s.splits })
					for (auto& k : *all) {
						f.insert(f.end(), { k[0], k[1], k[2], 0, k[3], k[4], k[5], 0 });
						++line;
					}
			}
			return f;
		}

	private:
		int Slot(const std::string& a_key) const
		{
			int free = -1;
			for (int i = 0; i < static_cast<int>(kSlots); ++i) {
				if (_all[i].key == a_key)
					return i;
				if (free < 0 && _all[i].key.empty())
					free = i;
			}
			return free;
		}
		void Changed()
		{
			std::uint64_t whole = 0;
			for (std::uint32_t i = 0; i < kSlots; ++i)
				if (!_all[i].there || !_all[i].broken)  // not known: it weighs nothing
					whole |= 1ull << i;
			Rules::g_whole = whole;
			++_version;
		}
		mutable std::mutex         _lock;
		std::array<Shape, kSlots>  _all;
		std::atomic<std::uint32_t> _version{ 1 };
	};
	inline List& All()
	{
		static List all;
		return all;
	}

	// ---- around the body. Where the mark is, the body is taken for an ellipse: half its thickness under the mark, and its half width on
	// each side along the mark's way. The three are told to the painter in the mark's depth, in quarters of a unit, seven bits each
	struct Girth
	{
		float along = 0, back = 0, in = 0;  // half axes: the way's side, the other side, under the mark
		bool  Known() const { return in > 0; }
	};
	inline constexpr float kBentFrom = 1000.0f;  // a depth above it is a girth (Forms.hlsli)
	inline float Told(const Girth& g)
	{
		const auto q = [](float x) { return static_cast<std::uint32_t>(std::clamp(std::lround(x * 4.0f), 6l, 127l)); };
		return static_cast<float>(q(g.along) | q(g.back) << 7 | q(g.in) << 14);
	}
	inline bool Bent(float a_deep) { return a_deep > kBentFrom; }
	inline Girth GirthOf(float a_deep)
	{
		if (!Bent(a_deep))
			return {};
		const auto b = static_cast<std::uint32_t>(a_deep + 0.5f);
		return { static_cast<float>(b & 127u) * 0.25f, static_cast<float>(b >> 7 & 127u) * 0.25f, static_cast<float>(b >> 14 & 127u) * 0.25f };
	}
	// how far around it goes, on a side, until the other face's middle
	inline float HalfWay(float a_side, float a_in) { return 1.5707963f * (a_side + a_in); }
	// measured on the skin at rest. in = 0: not a limb nor a trunk there (nothing met behind)
	inline Girth Measure(const Skin::Mesh& m, const Skin::V3& a_at, const Skin::V3& a_face, const Skin::V3& a_way)
	{
		const auto out = [&](const Skin::V3& a_from, const Skin::V3& a_dir) {  // the first skin that faces that way
			float best = 1e9f;
			for (auto& t : m.tris) {
				const Skin::V3 e1 = m.pos[t[1]] - m.pos[t[0]], e2 = m.pos[t[2]] - m.pos[t[0]], h = Skin::Cross(a_dir, e2);
				const float    det = Skin::Dot(e1, h);
				if (std::fabs(det) < 1e-10f || Skin::Dot(Skin::Cross(e1, e2), a_dir) <= 0.0f)
					continue;
				const Skin::V3 s = a_from - m.pos[t[0]];
				const float    u = Skin::Dot(s, h) / det;
				if (u < 0 || u > 1)
					continue;
				const Skin::V3 q = Skin::Cross(s, e1);
				const float    v = Skin::Dot(a_dir, q) / det;
				if (v < 0 || u + v > 1)
					continue;
				if (const float d = Skin::Dot(e2, q) / det; d > 0 && d < best)
					best = d;
			}
			return best;
		};
		const float thick = out(a_at - a_face * 0.3f, a_face * -1.0f) + 0.3f;
		if (thick < 2.0f || thick > 45.0f)
			return {};
		const Skin::V3 middle = a_at - a_face * (0.5f * thick);
		const float    a = out(middle, a_way), b = out(middle, a_way * -1.0f), in = 0.5f * thick;
		// a side not met (an open edge, a neighbour's skin): as thick as it is
		return { std::clamp(a > 60.0f ? in : a, 1.5f, 31.0f), std::clamp(b > 60.0f ? in : b, 1.5f, 31.0f), std::clamp(in, 1.5f, 31.0f) };
	}

	// what a blow leaves, told by the plugin that knows its weapon
	struct Mark
	{
		std::uint32_t shape = 0;                // its number; 0: nothing
		float         half = 4.0f, wide = 1.0f;  // half the sides of its square, in the game's units
		bool          around = false;           // it follows the body around
		std::uint32_t level = 0;                // Rules::Level
	};
	inline bool Sane(const Mark& m)
	{
		return Is(m.shape) && std::isfinite(m.half) && std::isfinite(m.wide) && m.half >= 0.3f && m.half <= 40.0f && m.wide >= 0.3f && m.wide <= 9.5f && m.level <= 2;
	}
}

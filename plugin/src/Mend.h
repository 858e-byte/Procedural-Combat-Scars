// Procedural Combat Scars - what a healing potion or spell does to the wounds, by how strong it is (0.9.57, 0.9.58)
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Weak: the bleeding stops, and more of it brings the scab, as any heal did before. Medium: closed at once, a scar is left. Strong: healed,
// a faint one. The best: not a trace. Told by the points of health it gives, whatever its name (every mod names its potions its own way), and
// by the level of a spell. What is wholly healed already is an old scar: it stays, balms are for those. No game in here (work/soins tests it)
#pragma once

#include "Rules.h"

namespace PCS::Mend
{
	enum Rank : int
	{
		kNothing,
		kSlowly,  // food; every heal when [Care] bByStrength is off: a little nearer to the scab, never further
		kStops,   // weak: the blood that ran is gone, the flesh sets; and a little nearer to the scab, each time
		kCloses,  // medium: a scar, as large and as red as the wound makes it
		kMends,   // strong: a pale scar, half as strong; a scratch or a bruise leaves nothing
		kWhole    // the best: nothing left
	};
	struct Steps  // points of health from which each begins. The game's own potions: 25, 50, 75, 100, 150, all of it
	{
		float closes = 45.0f, mends = 90.0f, whole = 200.0f;
	};
	inline constexpr float kSet = 0.6f;    // the age of a wound that no longer bleeds (0 open, 1 a scab)
	inline constexpr float kFaint = 0.5f;  // how much of the scar a strong one takes away
	// 0.9.58: fewer points than that in all are no healing: mods use such an effect, of 0 or 1 point, to remember something (who was struck by a
	// spear, who was spoken to), or to have an object used up as a potion is (a repair powder)
	inline constexpr float kLeast = 5.0f;

	inline int ByPoints(float a_points, const Steps& s)
	{
		return !(a_points >= kLeast) ? kNothing : a_points >= s.whole ? kWhole : a_points >= s.mends ? kMends : a_points >= s.closes ? kCloses : kStops;
	}
	// a spell's level, told by the skill it asks for: novice 0, apprentice 25, adept 50, expert 75, master 100
	inline int BySkill(int a_skill) { return a_skill >= 100 ? kWhole : a_skill >= 50 ? kMends : a_skill >= 25 ? kCloses : kStops; }

	// given at once: the better of the two
	inline int Of(float a_points, int a_skill, const Steps& s) { return a_points >= kLeast ? (std::max)(ByPoints(a_points, s), BySkill(a_skill)) : kNothing; }
	// held on: what it gave so far, never better than its level, or than its strength in one second
	inline int Held(float a_each, float a_seconds, int a_skill, const Steps& s)
	{
		return (std::min)(ByPoints(a_each * (std::max)(a_seconds, 1.0f), s), (std::max)(ByPoints(a_each, s), BySkill(a_skill)));
	}

	struct Done  // how many wounds
	{
		int  stopped = 0, nearer = 0, shut = 0, closed = 0, mended = 0, gone = 0;  // no longer bleed; nearer to the scab; a scab now; a scar; a faint one; no more
		bool Any() const { return stopped || nearer || closed || mended || gone; }
	};

	// one wound. True: nothing left of it
	inline bool One(Skin::Mark& io, int a_rank, float a_points, bool a_stays, float a_today, float a_speed, bool a_real, Done& o)
	{
		if (a_rank <= kNothing || io.age >= 2.99f)  // an old scar
			return false;
		const bool bruise = Rules::IsBruise(io), kept = io.fate == Rules::kKeep;  // kept: by the player's choice, for life
		if (a_rank >= kMends) {
			if (!kept && (a_rank >= kWhole || bruise || (io.level == Rules::kLight && !a_stays))) {
				++o.gone;
				return true;
			}
			io.age = 3.0f;
			if (!kept) {
				io.care = (std::max)(io.care, kFaint);
				io.strength = (std::min)(io.strength, 1.0f - io.care);
			}
			++o.mended;
		} else if (a_rank == kCloses) {
			if (io.age >= 2.0f)
				return false;
			io.age = 2.0f;
			++o.closed;
		} else {
			if (io.age >= 1.0f)
				return false;
			const bool bleeds = !bruise && (io.age < kSet || !(io.cause & Skin::Mark::kWashed));
			Rules::Close(io, a_points, a_today, a_speed, a_real);
			if (a_rank == kStops && bleeds) {
				io.age = (std::max)(io.age, kSet);
				io.cause |= Skin::Mark::kWashed;
				++o.stopped;
			} else
				++o.nearer;
			o.shut += io.age >= 1.0f;
		}
		Rules::SetBorn(io, a_today, a_speed, a_real);
		return false;
	}
}

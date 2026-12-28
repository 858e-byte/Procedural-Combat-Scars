// Procedural Combat Scars - whose turn it is to speak of wounds (0.9.59). Nothing of the game: tried out of it
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// A player with four followers had set the wait between two remarks to ten minutes and still heard them all the time: that wait was only
// for a calm moment. A wounded follower, a follower's call in a fight, the word after it and the word when one comes up to someone had
// their own, or none. Now one wait is for whatever the followers say, all of them together, and the other for every word out of a fight.
#pragma once

#include <algorithm>
#include <chrono>

namespace PCS::Turns
{
	using Clock = std::chrono::steady_clock;

	inline constexpr float kShortest = 20.0f;  // seconds between two words out of a fight, whatever was asked for
	inline constexpr float kOver = 4.0f;       // not over one another in a fight

	// when the last word of each kind was said
	struct Last
	{
		Clock::time_point calm{};   // out of a fight, whoever said it
		Clock::time_point fight{};  // in a fight, of the player's wounds: a taunt, a follower's call
		Clock::time_point foe{};    // an enemy wounded, or who gives up
		Clock::time_point mate{};   // a follower, whichever and whatever they spoke of
	};

	inline bool Since(Clock::time_point a_last, Clock::time_point a_now, float a_seconds)
	{
		return a_now - a_last >= std::chrono::duration<float>(a_seconds);
	}

	// out of a fight: as people see the wounds, just after a fight, as one comes up to them
	inline bool Calm(const Last& a_last, Clock::time_point a_now, float a_gap) { return Since(a_last.calm, a_now, (std::max)(kShortest, a_gap)); }

	// a follower: any of them, about anything. Four do not speak more than one
	inline bool Mate(const Last& a_last, Clock::time_point a_now, bool a_speak, float a_gap) { return a_speak && Since(a_last.mate, a_now, a_gap); }

	// in a fight, the player was wounded: a taunt, or a follower's call (that one needs Mate too)
	inline bool Fight(const Last& a_last, Clock::time_point a_now, float a_gap)
	{
		return Since(a_last.fight, a_now, a_gap) && Since(a_last.foe, a_now, kOver) && Since(a_last.mate, a_now, kOver);
	}

	// an enemy the player wounded cries out
	inline bool Foe(const Last& a_last, Clock::time_point a_now, float a_gap)
	{
		return Since(a_last.foe, a_now, a_gap) && Since(a_last.fight, a_now, kOver) && Since(a_last.mate, a_now, kOver);
	}

	// a follower is wounded, whoever did it
	inline bool Wounded(const Last& a_last, Clock::time_point a_now, bool a_speak, float a_gap)
	{
		return Mate(a_last, a_now, a_speak, a_gap) && Since(a_last.fight, a_now, kOver) && Since(a_last.foe, a_now, kOver);
	}
}

// Combat Scars - shapes and marks of your own, for other SKSE plugins
//
// MIT License. This file only: the mod itself is GPL-3.0-or-later.
//
// Copyright (c) 2026 nozarashi001
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files
// (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge,
// publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do
// so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
// MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE
// FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
// CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
// ---------------------------------------------------------------------------------------------------------------------------------
// What it is for: your mod has a weapon, a trap, a creature that should leave a mark of its own. You give its shape and say when it is
// left; Combat Scars finds the place on the skin, paints it, heals it, saves it, and keeps to the player's settings.
//
//   #include "CombatScarsLooks.h"
//
//   // once the game's data is loaded (SKSE kDataLoaded): before any save is
//   auto* looks = CombatScarsLooks::Request();   // nullptr: Combat Scars is not installed, or older than 0.9.53
//   if (looks) {
//       const CombatScarsLooks::Line lines[]{ { 14, 50, 9, 86, 50, 9 } };
//       CombatScarsLooks::Shape      s;
//       s.key = "MyMod.Band";                    // yours for good: a save tells its marks by it
//       s.nameEn = "band";
//       s.matter = CombatScarsLooks::Matter::kRaised;
//       s.lines = lines;
//       s.lineCount = 1;
//       g_band = looks->GiveShape(s);
//       looks->AddJudge(OnBlow);                 // asked about each blow that may leave a mark
//   }
//
// A shape is drawn in a square from 0 to 100, with lines that have a thickness (a radius) at each end; the drawing fades out within 10 of
// the square's edges, so keep it between 12 and 88 and let its ends taper by themselves. The mark tells how large the square is.
// Call everything from the game's main thread. Judges are called on the main thread, once a blow: answer fast.
// ---------------------------------------------------------------------------------------------------------------------------------
#pragma once

#include <cstdint>
#ifndef _WINDOWS_  // already there in most SKSE plugins (spdlog brings it)
#	ifndef NOMINMAX
#		define NOMINMAX
#	endif
#	include <Windows.h>
#endif

namespace RE
{
	class Actor;
}

namespace CombatScarsLooks
{
	enum class Version : std::uint32_t
	{
		k1 = 1,
		kLatest = k1
	};

	// what the lines are made of: how they look at each age (fresh, scab, pink, healed)
	enum class Matter : std::uint32_t
	{
		kBruise = 0,   // blood under the skin
		kBlood = 1,    // an open wound, shallow
		kGraze = 2,    // skin scraped raw
		kFlesh = 4,    // an open wound, deep
		kBurn = 9,
		kChar = 12,    // burnt black
		kRaised = 21   // skin raised in a band, whole; open only along the shape's splits
	};

	struct Line  // from (x0, y0) to (x1, y1), and how thick at each end (a radius), 0 to 100
	{
		float x0, y0, r0, x1, y1, r1;
	};

	struct Shape
	{
		std::uint32_t size = sizeof(Shape);
		const char*   key = nullptr;     // "YourMod.Something", 63 letters at most
		const char*   nameEn = nullptr;  // for the menu
		const char*   nameFr = nullptr;  // may be null
		Matter        matter = Matter::kBlood;
		const Line*   lines = nullptr;   // 128 at most, the splits counted
		std::uint32_t lineCount = 0;
		const Line*   splits = nullptr;  // kRaised only: where the skin is open. May be null
		std::uint32_t splitCount = 0;
		bool          broken = true;     // the skin is open: it can be bandaged, get infected, weigh on the fight. False: like a bruise
	};

	enum class Level : std::uint32_t
	{
		kLight,    // fades away
		kSerious,  // as the player's settings say
		kLasting   // stays
	};

	enum class Place : std::uint32_t
	{
		kAnywhere,
		kHead,
		kArms,
		kHands,
		kTorso,  // the front
		kBack,
		kLegs,
		kFeet
	};

	struct Mark
	{
		std::uint32_t size = sizeof(Mark);
		std::uint32_t shape = 0;      // its number (GiveShape); 0: this blow leaves nothing
		float         half = 4.0f;    // half the square's length along the mark, in the game's units (a chest is about 28 wide)
		float         wide = 4.0f;    // half its height: 0.3 to 9.5
		bool          around = false; // it follows the body around, rather than being laid flat (not on a head, nor on a beast)
		Level         level = Level::kLight;
	};

	struct Blow
	{
		std::uint32_t size = sizeof(Blow);
		RE::Actor*    victim = nullptr;
		RE::Actor*    attacker = nullptr;  // may be null
		std::uint32_t weapon = 0;          // its form ID; 0: bare hands, or a beast
		bool          power = false, critical = false, left = false;
		float         hurt = 0;            // the share of the health it took
		float         healthLeft = 1;      // the share left
	};
	// true: it is yours, and o_mark is what it leaves (in the place of Combat Scars' own wound). False: not yours
	using Judge = bool (*)(const Blow& a_blow, Mark& o_mark);

	class IVLooks1
	{
	public:
		// Combat Scars' own version: major << 16 | minor << 8 | patch
		virtual std::uint32_t GetVersion() const = 0;

		// its number, to use in Mark. The same key again: its new drawing. 0: refused (no key, no line, too many, not sane, 64 shapes already)
		virtual std::uint32_t GiveShape(const Shape& a_shape) = 0;

		virtual void AddJudge(Judge a_judge) = 0;
		virtual void RemoveJudge(Judge a_judge) = 0;

		// a mark without a blow (a scene, a trap). a_from: who makes it, for its story and its side; may be null. a_angle: its slant in
		// degrees from the level (1000: any). a_age: 0 fresh, 1 scab, 2 pink, 3 healed. a_keep: it never fades.
		// False: nothing made (not loaded, no bare skin there, or turned off in the player's settings)
		virtual bool AddMark(RE::Actor* a_actor, const Mark& a_mark, Place a_place, RE::Actor* a_from, float a_angle, float a_age, bool a_keep) = 0;

		// how many marks of that shape are on them now, and still open or fresh (o_fresh may be null)
		virtual std::uint32_t Count(RE::Actor* a_actor, std::uint32_t a_shape, std::uint32_t* o_fresh) const = 0;

	protected:
		~IVLooks1() = default;
	};

	// nullptr: Combat Scars is not there, or too old. Its DLL exports: void* RequestCombatScarsLooks(Version)
	inline IVLooks1* Request(Version a_version = Version::kLatest)
	{
		using Get = void* (*)(Version);
		const HMODULE dll = ::GetModuleHandleW(L"ProceduralCombatScars.dll");
		if (!dll)
			return nullptr;
		auto* get = reinterpret_cast<Get>(::GetProcAddress(dll, "RequestCombatScarsLooks"));
		return get ? static_cast<IVLooks1*>(get(a_version)) : nullptr;
	}
}

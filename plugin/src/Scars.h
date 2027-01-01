// Procedural Combat Scars - the player's scars: made, followed, shown, saved
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Looks.h"
#include "Magic.h"
#include "Mend.h"
#include "Rules.h"

namespace PCS::Scars
{
	inline constexpr int kPlaces = 8;          // the test places: 0..4 small cuts, 5..7 big ones
	const char*          PlaceName(int a_place);  // in the game's language
	bool                 French();

	// main thread only
	struct Strike  // one blow on the player, in the world
	{
		Rules::Blow  blow;
		RE::NiPoint3 at, in, swing, toward, blade, hand;  // where, the way in, the way the weapon moved (zero: not known), the attacker's side
		RE::FormID   who = 0;                // who is struck; 0: the player
		bool         placed = false;         // `at` is known
		bool         test = false;           // the menu's: no luck, no wait
		bool         head = false;           // the menu's: on the head
		bool         left = false;           // struck with the left hand
		float        angle = 1000;           // the menu's: degrees from the level (1000: not told)
		int          part = 0;               // Rules::Part: only there (0: where it struck)
		int          face = -1;              // the menu's: that wound of the face (Rules::kFace)
		bool         measured = false;       // `swing` was seen, not guessed: the weapon's way can be followed to the skin
		bool         sure = false;           // no luck asked (a beast of fire always burns)
		bool         extra = false;          // the second wound of a blow
		int          gore = -1;              // the menu's: that one (TestGore)
		std::uint32_t hint = 0;              // 0.9.8: the kind of beast (Rules::HintOf)
		std::uint32_t more = 0;              // 0.9.8, the menu's: that wound of the catalogue (Rules::kSerrated...)
		RE::FormID   by = 0, with = 0;       // 0.9.41: who struck, the weapon (its story; silver)
		bool         given = false;          // 0.9.53: another plugin's blow (Given.h): `look` is all it leaves, in the place of our own wound
		Looks::Mark  look;
	};
	void Take(const Strike& a_s);
	bool BeastWithSkin(RE::Actor* a_actor);  // 0.9.10: an animal or a monster with a hide to mark (bCreatures)
	struct Spell
	{
		Magic::Cast  cast;
		RE::FormID   who = 0;
		RE::NiPoint3 at, toward;  // where it landed, the side it came from (world)
		bool         placed = false, test = false, head = false;
		std::uint32_t onto = 0;  // on that mark: the element of the beast that made it
		RE::FormID   by = 0, with = 0;  // 0.9.41: who cast it, its effect (its story)
	};
	// 0.9.53: another plugin's mark without a blow (CombatScarsLooks.h). a_part: Rules::Part. False: nothing made
	bool          AddGiven(RE::Actor* a_who, const Looks::Mark& a_look, int a_part, RE::Actor* a_from, float a_angle, float a_age, bool a_keep);
	std::uint32_t CountOf(RE::FormID a_who, std::uint32_t a_shape, std::uint32_t* o_fresh);  // a_who 0: the player
	std::uint32_t Newest();  // the id of the last mark made
	bool          Reached(RE::FormID a_who, std::uint32_t a_id);  // that mark of that one opened the skin (not a bruise under an armour)
	void Cast(const Spell& a_s);
	void TestSpell(int a_family, bool a_large, bool a_head);  // the menu's
	void TestGore(int a_what, bool a_head);  // the menu's: 0 torn skin, 1 open to the bone, 2 split face, 3 split ear, 4 gouged, 5 flap, 6 muscle bare
	void TestFace(int a_wound);  // the menu's: Rules::kFace
	void TestMore(std::uint32_t a_kind);  // the menu's: one of the catalogue's wounds (0.9.8)
	void TestBlow(int a_weapon, int a_part, float a_angle);  // the menu's: a strong blow of that weapon, from the front, somewhere on the bare skin, or on the head
	void SetFate(std::uint32_t a_id, std::uint32_t a_fate);  // Rules::Fate

	void Make(int a_place);
	void TryGear(int a_side);  // the menu's, 0.9.43: the sling and the splints shown without a wound: 0 off, 1 left, 2 right
	void TestSmall();  // the next small one
	void TestBig();    // the next big one
	void NextAge();    // all of them: fresh, scab, pink, healed, and fresh again
	void SetAge(std::uint32_t a_id, float a_age);  // 0 fresh .. 3 healed; id 0: all
	bool  OnShow(std::uint32_t a_id);                // 0.9.39: that mark of the player's is on a skin drawn now. Main thread
	float Pace();                                  // 0.9.39: the player's speed of healing, what they are counted. Main thread
	std::uint32_t PlayerKin();                     // Kin::Kin, as last seen (any thread)
	bool HasPersonsBody(const RE::TESRace* a_race);  // 0.9.39: a race the player has, or one made as it (a vampire's), not a beast's form
	void SetRealTime(bool a_real);                 // the pace of healing
	void Remove(std::uint32_t a_id);               // id 0: all
	void MeltNow();                                // the menu's: every small old mark that can (Melt.h)
	void Tick();                                   // about once a second
	void Step();                                   // 0.9.45: once a frame, while someone's marks are still to be placed or painted
	void Forget();                                 // a new game, a load: everyone's
	void ForgetOthers();
	bool Known(RE::FormID a_who);                  // has scars already, or there is room for one more
	void Clear();                                  // a new game, a load: forgotten, nothing said
	void Rebuild();                                // where each scar is now, on every skin shown

	// care (Care.cpp)
	std::uint32_t Worst(bool a_balm);                                   // the one that needs a bandage, or a balm, the most; 0: none
	int           Treat(std::uint32_t a_id, bool a_balm, float a_power, bool a_brown = false);  // 0 not possible, 1 done, 2 done and the mark is gone
	std::vector<std::uint32_t> ToBandage();                              // 0.9.55: all that need a bandage, the worst first
	struct Cloth  // 0.9.60: a bandage for that wound: how strong, and whether its cloth is brown
	{
		std::uint32_t id = 0;
		float         power = 1;
		bool          brown = false;
	};
	std::vector<std::uint32_t> Bandage(const std::vector<Cloth>& a_each);  // 0.9.55: several at once, each with its power: those done. One gesture, painted once
	int           Unbandage(std::uint32_t a_id);                        // 0.9.34: 0 none there, 1 off a scab, 2 off an open wound. id 0: all of them
	std::vector<RE::FormID> Wounded();                                  // 0.9.36: the others near with marks, people only
	std::uint32_t WorstOf(RE::FormID a_who, bool a_balm);               // theirs that needs it: an open, serious wound for a bandage; a scab or a mark for a balm
	int           TreatOther(RE::FormID a_who, std::uint32_t a_id, bool a_balm, float a_power, bool a_brown = false);  // as Treat
	bool          Marked(RE::FormID a_who);                             // 0.9.57: has marks now
	Mend::Done    Mended(RE::FormID a_who, int a_rank, float a_points);  // 0.9.57: a potion, a healing spell, on someone: Mend::Rank, the points it gives
	int           Antidote();                                           // 0.9.26: a cure for poison: its wounds' fever goes, their veins pale

	struct View  // for the menu (any thread)
	{
		std::uint32_t id = 0;
		int           place = 0, weapon = -1, family = -1;
		std::uint32_t level = 0, fate = 0, shape = 0;
		bool          stays = false, head = false;
		float         strength = 1;
		float         age = 0;
		int           part = 0;  // Rules::Part
		int           side = 0;  // 0.9.34: 1 left, 2 right
		bool          bandaged = false;
		bool          unwrap = false;  // 0.9.34: its bandage can be taken off
		std::string   by, with, where, when;  // 0.9.41: its story; empty: not known
		bool          bane = false;           // 0.9.41: heals as a human's (silver on a werewolf, fire on a vampire)
		float         soiled = 0;             // 0.9.41: its bandage, 0 clean to 3 foul (Rules::kFoul: to be changed)
		float         care = 0;
		float         infection = 0;  // 0.9.28: the risk a day
		Rules::No     bandage = Rules::No::kFine, balm = Rules::No::kFine;
		int           skins = 0;  // on how many skins it shows now
	};
	std::vector<View> List();
	std::string       ContextOf(RE::FormID a_who);  // 0.9.63, for SkyrimNet, any thread: {"summary":"..."}, empty for one without wounds
	struct Blow  // 0.9.41: one of the last blows and spells on the player, and what came of it (the menu's "Last blows")
	{
		std::uint64_t n = 0;
		std::string   at, by, with;   // the game's hour, who, with what
		std::string   why;            // what came of it, as the log says it (Menu.cpp tells it plainly)
		bool          made = false, spell = false;
		float         hurt = 0;       // the share of the health it took
		int           part = -1;      // Rules::Part of the mark made
		std::uint32_t level = 0;
	};
	std::vector<Blow> Blows();  // the newest first
	struct Team  // 0.9.41: a follower near, wounded, for the menu's care page (any thread)
	{
		RE::FormID        id = 0;
		std::string       name;
		std::vector<View> wounds;
	};
	std::vector<Team> Followers();

	void Save(SKSE::SerializationInterface* a_intfc);
	void Load(SKSE::SerializationInterface* a_intfc);
}

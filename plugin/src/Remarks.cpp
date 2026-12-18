// Procedural Combat Scars - people remark on the player's wounds (0.9.27)
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Remarks.h"

#include "Magic.h"
#include "Rules.h"
#include "Scars.h"
#include "Settings.h"

#include <chrono>
#include <random>
#include <unordered_map>

namespace PCS::Remarks
{
	namespace
	{
		using namespace std::chrono_literals;
		using Clock = std::chrono::steady_clock;

		enum What : int
		{
			kFresh,     // an open wound, a few hours old, serious or worse
			kBurn,      // an unhealed burn
			kPoison,    // poisoned veins not cured yet
			kBandage,   // a bandage on
			kFaceScar,  // a healed scar on the face, serious or worse
			kVeteran,   // many scars in sight
			kWhats,
			kNothing = kWhats
		};

		struct Line
		{
			const char* en;
			const char* fr;
		};
		// what is said; French without gender: the player may be anyone
		constexpr Line kFreshLines[]{ { "You're bleeding. You should see a healer.", "Tu saignes. Tu devrais voir un guérisseur." },
			{ "That wound looks fresh. Don't let it fester.", "Cette plaie a l'air fraîche. Ne la laisse pas s'infecter." },
			{ "By the gods, what happened to you?", "Par les dieux, que t'est-il arrivé ?" },
			{ "You'll want to bind that before it gets worse.", "Tu devrais bander ça avant que ça empire." } };
		constexpr Line kBurnLines[]{ { "Those burns... a dragon, or a mage?", "Ces brûlures... un dragon, ou un mage ?" },
			{ "Smells like scorched skin. Put some salve on that.", "Ça sent la peau brûlée. Mets un baume là-dessus." },
			{ "Got too close to the fire, did you?", "Trop près du feu, hein ?" } };
		constexpr Line kPoisonLines[]{ { "Your veins look black. Poison? Find an antidote.", "Tes veines sont noires. Du poison ? Trouve un antidote." },
			{ "That's venom in that wound. Don't wait.", "C'est du venin, dans cette plaie. N'attends pas." } };
		constexpr Line kBandageLines[]{ { "Keep that dressing clean.", "Garde ce pansement propre." }, { "Rough day?", "Dure journée ?" },
			{ "Someone patched you up. Good.", "Quelqu'un s'est occupé de ta blessure. Tant mieux." } };
		constexpr Line kFaceLines[]{ { "That's quite a scar. Bet there's a story behind it.", "Sacrée cicatrice. Il y a une histoire derrière, je parie." },
			{ "Whoever gave you that scar, I hope they look worse.", "J'espère que celui qui t'a fait cette cicatrice est en pire état." },
			{ "That face has seen a few fights.", "Ce visage a connu quelques combats." } };
		constexpr Line kVeteranLines[]{ { "You've got more scars than a sabre cat.", "Tu as plus de cicatrices qu'un tigre à dents de sabre." },
			{ "Someone who's seen a lot of battles, I see.", "Quelqu'un qui a vu bien des batailles, à ce que je vois." } };
		// another one near, now and then
		constexpr Line kReplies[]{ { "Hush, don't stare.", "Chut, ne fixe pas comme ça." }, { "Leave it be. Not our business.", "Laisse. Ce ne sont pas nos affaires." },
			{ "Mind your tongue.", "Tiens ta langue." } };

		struct Pending
		{
			RE::ActorHandle who;
			Line            line;
			Clock::time_point at;
		};

		std::mt19937& Rng()
		{
			static std::mt19937 r{ std::random_device{}() };
			return r;
		}
		float Roll() { return std::uniform_real_distribution<float>(0.0f, 1.0f)(Rng()); }
		template <std::size_t N>
		const Line& Pick(const Line (&a_lines)[N])
		{
			return a_lines[std::uniform_int_distribution<std::size_t>(0, N - 1)(Rng())];
		}

		// may that part be seen: no armour or clothes over it
		bool Shows(RE::Actor* a_player, int a_part)
		{
			using S = RE::BGSBipedObjectForm::BipedObjectSlot;
			const auto worn = [&](S a_slot) { return a_player->GetWornArmor(a_slot) != nullptr; };
			switch (a_part) {
			case Rules::kHead: {
				auto* helmet = a_player->GetWornArmor(S::kHead);
				return !helmet || helmet->IsClothing();  // a hood, a circlet: the face shows
			}
			case Rules::kHands:
				return !worn(S::kHands);
			case Rules::kFeet:
				return !worn(S::kFeet);
			default:
				return !worn(S::kBody);
			}
		}

		// what shows most, on the player now
		What Showing(RE::Actor* a_player, const std::vector<Skin::Mark>& a_marks)
		{
			bool has[kWhats]{};
			int  seen = 0;
			for (auto& m : a_marks) {
				if (m.strength <= 0.05f || Rules::IsBruise(m))
					continue;
				const int part = Rules::PartAt(m.at, m.face, m.head != 0);
				if (!Shows(a_player, part))
					continue;
				++seen;
				const bool burn = m.family == Magic::kFire || m.family == Magic::kColdfire || m.family == Magic::kLava || m.family == Magic::kSun || m.family == Magic::kScald;
				if (m.age < 0.5f && m.level >= Rules::kSerious && m.rate <= 1.01f)
					has[kFresh] = true;
				if (burn && m.age < 2.0f)
					has[kBurn] = true;
				if (m.family == Magic::kVenom && m.age < 2.0f && m.care < 0.59f)
					has[kPoison] = true;
				if (m.rate > 1.01f && m.age < 2.0f)
					has[kBandage] = true;
				if (part == Rules::kHead && m.age >= 2.0f && m.level >= Rules::kSerious)
					has[kFaceScar] = true;
			}
			has[kVeteran] = seen >= 8;
			for (int w = 0; w < kWhats; ++w)
				if (has[w])
					return static_cast<What>(w);
			return kNothing;
		}

		const Line& LineFor(What a_what)
		{
			switch (a_what) {
			case kFresh:    return Pick(kFreshLines);
			case kBurn:     return Pick(kBurnLines);
			case kPoison:   return Pick(kPoisonLines);
			case kBandage:  return Pick(kBandageLines);
			case kFaceScar: return Pick(kFaceLines);
			default:        return Pick(kVeteranLines);
			}
		}

		// someone who could say it: near, sees the player, not busy, not hostile, a person
		bool CanSpeak(RE::Actor* a, RE::Actor* a_player, float a_most)
		{
			if (!a || a == a_player || a->IsDead() || !a->Is3DLoaded() || a->IsInCombat() || a->IsChild() || !a->HasKeywordString("ActorTypeNPC") ||
				a->IsHostileToActor(a_player) || a->GetPosition().GetDistance(a_player->GetPosition()) > a_most)
				return false;
			bool unused = false;
			return a->HasLineOfSight(a_player, unused);
		}

		void Say(RE::Actor* a_who, const Line& a_line)
		{
			const char* name = a_who->GetDisplayFullName();
			const auto  text = std::format("{}: \"{}\"", name && *name ? name : "?", Scars::French() ? a_line.fr : a_line.en);
			RE::SendHUDMessage::ShowHUDMessage(text.c_str());
			logger::info("remark: {}", text);
		}

		Clock::time_point                       g_last{};
		std::unordered_map<RE::FormID, float>   g_spokeOn;  // who said a word, the day of the game: once a day each
		std::vector<Pending>                    g_pending;
	}

	void Tick(const std::vector<Skin::Mark>& a_player)
	{
		const auto& set = Settings::Get();
		auto*       player = RE::PlayerCharacter::GetSingleton();
		auto*       ui = RE::UI::GetSingleton();
		const auto  now = Clock::now();
		// an answer waiting
		for (auto it = g_pending.begin(); it != g_pending.end();) {
			if (now < it->at) {
				++it;
				continue;
			}
			if (auto who = it->who.get(); who && !who->IsDead() && set.remarks)
				Say(who.get(), it->line);
			it = g_pending.erase(it);
		}
		if (!set.remarks || !player || !player->Is3DLoaded() || a_player.empty() || player->IsInCombat() || !ui || ui->GameIsPaused() ||
			ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME) || now - g_last < std::chrono::duration<float>((std::max)(20.0f, set.remarkGap)))
			return;
		static Clock::time_point looked{};
		if (now - looked < 3s)
			return;
		looked = now;
		const What what = Showing(player, a_player);
		if (what == kNothing)
			return;
		auto* lists = RE::ProcessLists::GetSingleton();
		auto* cal = RE::Calendar::GetSingleton();
		const float today = cal ? cal->GetDaysPassed() : 0.0f;
		if (!lists)
			return;
		RE::Actor* speaker = nullptr;
		RE::Actor* other = nullptr;
		float      best = 1e9f;
		for (auto& h : lists->highActorHandles) {
			auto a = h.get();
			if (!a || !CanSpeak(a.get(), player, 400.0f))
				continue;
			const float d = a->GetPosition().GetDistance(player->GetPosition());
			if (auto it = g_spokeOn.find(a->GetFormID()); it != g_spokeOn.end() && today - it->second < 1.0f)
				continue;
			if (d < best) {
				other = speaker;
				speaker = a.get();
				best = d;
			} else if (!other)
				other = a.get();
		}
		if (!speaker || Roll() > 0.6f)  // not every time one could
			return;
		g_last = now;
		g_spokeOn[speaker->GetFormID()] = today;
		Say(speaker, LineFor(what));
		if (other && other->GetPosition().GetDistance(speaker->GetPosition()) < 300.0f && Roll() < 0.35f)
			g_pending.push_back({ other->CreateRefHandle(), Pick(kReplies), now + 3s });
	}
}

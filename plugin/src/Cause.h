// Procedural Combat Scars - where a spell's effect comes from: does it act on the one it reached, is it an aura, how strong is it (0.9.56)
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The game tells of an effect even when the effect's own conditions keep it from acting: Flame Cloak on a friend ("hostile to the caster"
// fails), Stendarr's Aura on the living ("undead" fails). No health is lost, and nothing must be marked. The conditions stand in two places:
// on the effect itself, and on its line in the spell. The event only names the effect: the spell is looked for on the caster.
#pragma once

namespace PCS::Cause
{
	// as the game asks: the one it reached is the subject, the caster the target
	inline bool Holds(const RE::TESCondition& a_if, RE::TESObjectREFR* a_on, RE::TESObjectREFR* a_by)
	{
		return !a_if.head || a_if.IsTrue(a_on, a_by);
	}

	struct Source
	{
		const RE::Effect* effect = nullptr;  // its line in the spell; null: not found
		bool              aura = false;      // a cloak's: it reaches whoever stands near
		bool              acts = true;       // that line's own conditions
	};

	inline const RE::Effect* In(const RE::MagicItem* a_item, const RE::EffectSetting* a_what)
	{
		if (a_item)
			for (const auto* e : a_item->effects)
				if (e && e->baseEffect == a_what)
					return e;
		return nullptr;
	}

	// 0.9.58: its line in that one, rather one that acts: a spell can have several, each with its own conditions
	inline Source Line(const RE::MagicItem* a_item, const RE::EffectSetting* a_what, RE::Actor* a_on, RE::Actor* a_by)
	{
		Source found;
		if (a_item && a_what)
			for (const auto* e : a_item->effects)
				if (e && e->baseEffect == a_what && (!found.effect || !found.acts))
					found = { e, false, Holds(e->conditions, a_on, a_by) };
		return found;
	}

	// the caster's cloaks first, then what they cast or hold ready
	inline Source Of(const RE::EffectSetting* a_what, RE::Actor* a_on, RE::Actor* a_by)
	{
		Source     found;
		const auto look = [&](const RE::MagicItem* a_item, bool a_aura) {
			if (a_item)
				for (const auto* e : a_item->effects)
					if (e && e->baseEffect == a_what && (!found.effect || !found.acts))
						found = { e, a_aura, Holds(e->conditions, a_on, a_by) };
			return found.effect && found.acts;
		};
		if (!a_what || !a_by)
			return found;
		if (auto* list = a_by->AsMagicTarget()->GetActiveEffectList())
			for (auto* e : *list) {
				const auto* base = e ? e->GetBaseObject() : nullptr;
				if (base && base->data.archetype == RE::EffectArchetypes::ArchetypeID::kCloak && base->data.associatedForm &&
					look(base->data.associatedForm->As<RE::SpellItem>(), true))
					return found;
			}
		auto& data = a_by->GetActorRuntimeData();
		for (auto* c : data.magicCasters)
			if (c && look(c->currentSpell, false))
				return found;
		for (auto* s : data.selectedSpells)
			if (look(s, false))
				return found;
		if (data.selectedPower)
			look(data.selectedPower->As<RE::SpellItem>(), false);
		return found;
	}

	// the player, those who follow, and what they command (a summoned one), while they are at peace with each other
	inline bool Friends(RE::Actor* a_on, RE::Actor* a_by)
	{
		const auto ours = [](RE::Actor* a) {
			if (a->IsPlayerRef() || a->IsPlayerTeammate())
				return true;
			const auto lord = a->GetCommandingActor();
			return lord && (lord->IsPlayerRef() || lord->IsPlayerTeammate());
		};
		return a_on && a_by && a_on != a_by && ours(a_on) && ours(a_by) && !a_on->IsHostileToActor(a_by);
	}

	// points of health given or taken in all, over that many seconds at most
	inline float Points(const RE::Effect* a_effect, float a_most = 10.0f)
	{
		const float m = a_effect ? std::fabs(a_effect->effectItem.magnitude) : 0.0f;
		return std::isfinite(m) ? m * std::clamp(static_cast<float>(a_effect ? a_effect->effectItem.duration : 0u), 1.0f, a_most) : 0.0f;
	}
}

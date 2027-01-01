// Procedural Combat Scars - wounds told in a few plain English words, for SkyrimNet's prompts (0.9.63). No game code: tools\context_test
// runs it.
// By mixi66 (2026), brought into the mod by nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Magic.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace PCS::WoundContext
{
	inline constexpr std::size_t kMost = 6;  // told one by one; the others are counted

	// the open ones first, then the worst, then the newest. Only our own tables' words (English, ASCII, no quote): safe inside a JSON string
	inline std::string Summary(const std::vector<Skin::Mark>& a_marks)
	{
		std::vector<const Skin::Mark*> told;
		for (const auto& m : a_marks)
			if (std::isfinite(m.age) && std::isfinite(m.strength) && m.strength > 0.05f && m.care < 0.99f)
				told.push_back(&m);
		std::ranges::stable_sort(told, [](const Skin::Mark* a, const Skin::Mark* b) {
			if ((a->age < 2.0f) != (b->age < 2.0f))
				return a->age < 2.0f;
			if (a->level != b->level)
				return a->level > b->level;
			return a->age < b->age;
		});
		std::string out;
		for (std::size_t i = 0; i < (std::min)(kMost, told.size()); ++i) {
			const auto& m = *told[i];
			const bool  bruise = Rules::IsBruise(m);
			if (i)
				out += "; ";
			if (m.age >= 3.0f)
				out += "healed mark";
			else if (m.age >= 2.0f)
				out += "closed, healing mark";
			else {
				out += m.level == Rules::kLight ? "light " : m.level == Rules::kSerious ? "serious " : "deep ";
				out += bruise ? "bruise" : m.age < 1.0f ? "fresh wound" : "scabbed wound";
				if (m.rate > 1.01f && !bruise)
					out += " (treated with bandage)";
			}
			out += " on ";
			out += Rules::kPartNames[Rules::PartAt(m.at, m.face, m.head != 0)].en;
			if (m.family >= 0 && m.family < Magic::kFamilies)
				out += std::string(" (") + Magic::kInfo[m.family].en + ")";
			else if (m.weapon >= 0 && m.weapon < Rules::kWeapons)
				out += std::string(" (") + Rules::kNames[m.weapon].en + ")";
		}
		if (told.size() > kMost)
			out += "; " + std::to_string(told.size() - kMost) + " additional tracked marks";
		return out;
	}

	inline std::string Json(const std::string& a_summary) { return "{\"summary\":\"" + a_summary + "\"}"; }
}

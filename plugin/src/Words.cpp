// Procedural Combat Scars - the language of the words shown: what asks the game (Words.h)
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Words.h"

namespace PCS::Words
{
	std::string GameLanguage()
	{
		const auto* s = RE::GetINISetting("sLanguage:General");
		const char* is = s && s->GetType() == RE::Setting::Type::kString ? s->GetString() : nullptr;
		return is && *is ? detail::Upper(is) : "ENGLISH";
	}

	void Choose(const std::string& a_language)
	{
		const auto r = Load(a_language.empty() ? GameLanguage() : a_language);
		logger::info("text: language {} ({}), {}", r.language, a_language.empty() ? "the game's" : "chosen in the menu or the INI",
			r.file ? std::format("{} line(s) of {}{}.ini", r.lines, kPrefix, r.language) : r.language == "ENGLISH" || r.language == "FRENCH" ? "the mod's own words" : "no file for it: English");
		if (r.refused)
			logger::warn("text: {} line(s) left in English: a % that the English has not", r.refused);
	}
}

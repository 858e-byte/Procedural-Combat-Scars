// Procedural Combat Scars - the language of the words shown (0.9.54): the game's, or the one chosen in the menu
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// English and French are in the code. Any other language is a file, Data\SKSE\Plugins\ProceduralCombatScars_<LANGUAGE>.ini, [Text] and
// [Lines] (what people say): "English = translation". What the file leaves out stays in English. The English is the key, so a text
// changed in the code is a new one for the translators. tools\words.py writes the empty file they fill.
#pragma once

#include "TextFile.h"

#include <atomic>
#include <cctype>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace PCS::Words
{
	inline constexpr auto kPrefix = "ProceduralCombatScars_";
	inline constexpr auto kFolder = "Data\\SKSE\\Plugins\\";

	namespace detail
	{
		struct Hash
		{
			using is_transparent = void;
			std::size_t operator()(std::string_view s) const { return std::hash<std::string_view>{}(s); }
		};
		struct Table
		{
			std::string                                                     language;
			bool                                                            french = false;
			std::unordered_map<std::string, std::string, Hash, std::equal_to<>> said;
			std::vector<std::uint16_t>                                      letters;  // 0.9.62: those beyond plain ones, each once
		};
		// 0.9.62: the letters of a text (UTF-8) from U+0080 up; what does not fit in 16 bits is left out, no font of the menu can have it
		inline void Letters(std::string_view a_text, std::vector<std::uint16_t>& io)
		{
			for (std::size_t i = 0; i < a_text.size();) {
				const auto        c = static_cast<unsigned char>(a_text[i]);
				const std::size_t n = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
				if (n > 1 && i + n <= a_text.size()) {
					std::uint32_t u = c & (0xFFu >> (n + 1));
					for (std::size_t k = 1; k < n; ++k)
						u = (u << 6) | (static_cast<unsigned char>(a_text[i + k]) & 0x3Fu);
					if (u >= 0x80 && u < 0x10000)
						io.push_back(static_cast<std::uint16_t>(u));
				}
				i += n;
			}
		}
		// the tables are never freed: the menu (another thread) may hold a word of the last one. A few hundred KB each time one is read
		inline std::atomic<const Table*> g_now = nullptr;
		inline std::string               Upper(std::string s)
		{
			std::ranges::transform(s, s.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
			return s;
		}
	}

	inline bool French()
	{
		const auto* t = detail::g_now.load(std::memory_order_acquire);
		return t && t->french;
	}

	// 0.9.62: the letters the words shown now need, beyond plain ones (none for the mod's own English and French). Good for as long as the game runs
	inline const std::vector<std::uint16_t>& Letters()
	{
		static const std::vector<std::uint16_t> none;
		const auto*                             t = detail::g_now.load(std::memory_order_acquire);
		return t ? t->letters : none;
	}

	// 0.9.55: a text with numbers in it: each {} in turn. Never std::format: a translation may have lost one
	inline std::string With(std::string a_text, std::initializer_list<int> a_numbers)
	{
		std::size_t from = 0;
		for (const int n : a_numbers) {
			const auto at = a_text.find("{}", from);
			if (at == std::string::npos)
				break;
			const auto s = std::to_string(n);
			a_text.replace(at, 2, s);
			from = at + s.size();
		}
		return a_text;
	}

	// good for as long as the game runs if both of its words are
	inline const char* T(const char* a_en, const char* a_fr)
	{
		const auto* t = detail::g_now.load(std::memory_order_acquire);
		if (!t || !a_en)
			return a_en;
		if (!t->said.empty())
			if (const auto it = t->said.find(std::string_view(a_en)); it != t->said.end())
				return it->second.c_str();
		return t->french ? a_fr : a_en;
	}

	// the languages there is a file for, in capitals; a file without [Text] (_Care, _User) is none
	inline std::vector<std::string> Languages(const std::filesystem::path& a_folder = kFolder)
	{
		std::vector<std::string> out;
		std::error_code          ec;
		for (std::filesystem::directory_iterator it(a_folder, ec), end; !ec && it != end; it.increment(ec)) {
			const auto wide = it->path().filename().wstring();  // a name in another alphabet is not ours, and cannot always be told in a string
			if (!std::ranges::all_of(wide, [](wchar_t c) { return c > 0 && c < 128; }))
				continue;
			std::string name;
			for (const wchar_t c : wide)
				name += static_cast<char>(c);
			name = detail::Upper(name);
			const auto pre = detail::Upper(kPrefix);
			if (name.size() <= pre.size() + 4 || !name.starts_with(pre) || !name.ends_with(".INI"))
				continue;
			bool found = false;
			TextFile::Section(it->path(), "Text", &found);
			if (found)
				out.push_back(name.substr(pre.size(), name.size() - pre.size() - 4));
		}
		std::ranges::sort(out);
		return out;
	}

	struct Read
	{
		std::string language;
		std::size_t lines = 0, refused = 0;
		bool        file = false;
	};
	inline Read Load(const std::string& a_language, const std::filesystem::path& a_folder = kFolder)
	{
		static std::mutex                                        lock;
		static std::vector<std::unique_ptr<const detail::Table>> all;
		auto                                                     t = std::make_unique<detail::Table>();
		Read                                                     r;
		r.language = t->language = detail::Upper(a_language);
		t->french = t->language == "FRENCH";
		const auto path = a_folder / (kPrefix + t->language + ".ini");
		for (const char* section : { "Text", "Lines" })
			for (auto& [en, said] : TextFile::Section(path, section, section[0] == 'T' ? &r.file : nullptr)) {
				if (said.empty())
					continue;
				if (said.contains('%') && !en.contains('%')) {  // a slider would read it as a format
					++r.refused;
					continue;
				}
				t->said.insert_or_assign(en, said);
			}
		r.lines = t->said.size();
		for (auto& [en, said] : t->said)
			detail::Letters(said, t->letters);
		std::ranges::sort(t->letters);
		t->letters.erase(std::ranges::unique(t->letters).begin(), t->letters.end());
		const std::scoped_lock l(lock);
		detail::g_now.store(t.get(), std::memory_order_release);
		all.push_back(std::move(t));
		return r;
	}

	// in the game: Words.cpp
	std::string GameLanguage();                          // sLanguage, in capitals
	void        Choose(const std::string& a_language);  // "" = the game's
}

// Procedural Combat Scars - reads one section of a translation file (0.9.54), without the game, so the tools can test it
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// As in Procedural Armor Destruction: UTF-8 with or without its mark, UTF-16 with its mark; "[Section]" in any case; lines "English = translation";
// lines starting with ; or # are comments. Spaces around both sides go, unless the side is in quotes; \n is a new line.
#pragma once

#include <Windows.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace PCS::TextFile
{
	namespace detail
	{
		inline std::string FromUtf16(std::string_view a_bytes, bool a_bigEndian)
		{
			std::wstring w;
			for (std::size_t i = 0; i + 1 < a_bytes.size(); i += 2)
				w.push_back(static_cast<wchar_t>(static_cast<unsigned char>(a_bytes[a_bigEndian ? i + 1 : i]) | (static_cast<unsigned char>(a_bytes[a_bigEndian ? i : i + 1]) << 8)));
			if (w.empty())
				return {};
			const int   n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
			std::string out(static_cast<std::size_t>(n > 0 ? n : 0), '\0');
			if (n > 0)
				WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), n, nullptr, nullptr);
			return out;
		}
		inline std::string_view Trim(std::string_view s)
		{
			const auto a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
			return a == s.npos ? std::string_view{} : s.substr(a, b - a + 1);
		}
		inline bool Same(std::string_view a, std::string_view b)
		{
			return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) { return (x >= 'a' && x <= 'z' ? x - 32 : x) == (y >= 'a' && y <= 'z' ? y - 32 : y); });
		}
		inline std::string Side(std::string_view s)  // one side of the =, as it is shown
		{
			s = Trim(s);
			if (s.size() >= 2 && s.front() == '"' && s.back() == '"')
				s = s.substr(1, s.size() - 2);
			std::string out;
			for (std::size_t i = 0; i < s.size(); ++i)
				if (s[i] == '\\' && i + 1 < s.size() && s[i + 1] == 'n') {
					out += '\n';
					++i;
				} else
					out += s[i];
			return out;
		}
	}

	inline std::string ReadUtf8(const std::filesystem::path& a_path)  // empty if it cannot be read
	{
		std::ifstream f(a_path, std::ios::binary);
		if (!f)
			return {};
		std::string b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
		if (b.starts_with("\xFF\xFE"))
			return detail::FromUtf16(std::string_view(b).substr(2), false);
		if (b.starts_with("\xFE\xFF"))
			return detail::FromUtf16(std::string_view(b).substr(2), true);
		if (b.starts_with("\xEF\xBB\xBF"))
			b.erase(0, 3);
		return b;
	}

	// the lines of [a_section], those left empty too; o_found: whether the section is there at all
	inline std::vector<std::pair<std::string, std::string>> Section(const std::filesystem::path& a_path, std::string_view a_section, bool* o_found = nullptr)
	{
		std::vector<std::pair<std::string, std::string>> out;
		const std::string                                text = ReadUtf8(a_path);
		bool                                             in = false, found = false;
		for (std::size_t pos = 0; pos < text.size();) {
			const std::size_t      end = (std::min)(text.find('\n', pos), text.size());
			const std::string_view line = detail::Trim(std::string_view(text).substr(pos, end - pos));
			pos = end + 1;
			if (line.empty() || line.front() == ';' || line.front() == '#')
				continue;
			if (line.front() == '[') {
				const auto close = line.find(']');
				in = close != line.npos && detail::Same(detail::Trim(line.substr(1, close - 1)), a_section);
				found = found || in;
				continue;
			}
			const auto eq = line.find('=');
			if (in && eq != line.npos && eq > 0)
				out.emplace_back(detail::Side(line.substr(0, eq)), detail::Side(line.substr(eq + 1)));
		}
		if (o_found)
			*o_found = found;
		return out;
	}
}

// Procedural Combat Scars - the mod's words in the corner of the screen (0.9.55)
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Care, infections, the healer, the sprint: with [General] bMessages=0 none is shown, the log keeps them. What people say has its own setting
// (Remarks.cpp); the answers of the test buttons and the warning about the shader cache are always shown.
#pragma once

#include "Settings.h"

#include <string>

namespace PCS
{
	inline void Note(const char* a_text)
	{
		if (Settings::Get().messages)
			RE::SendHUDMessage::ShowHUDMessage(a_text);
		else
			logger::info("not shown (messages are off): {}", a_text);
	}
	inline void Note(const std::string& a_text) { Note(a_text.c_str()); }
}

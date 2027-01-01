// Procedural Combat Scars - SkyrimNet (optional): its characters know the wounds of the player and of the followers (0.9.63)
// By mixi66 (2026), brought into the mod by nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// SkyrimNet's prompts ask `pcs_wound_context(actorUUID)`; the answer is a small JSON object, {"summary": "..."} (WoundContext.h). The
// prompts themselves are in data\SKSE\Plugins\SkyrimNet\external\pcs.woundcontext. Nothing of ours goes on the network: SkyrimNet
// does what its own settings say with its prompts.
#include "SkyrimNetWounds.h"

#include "Scars.h"

#include <functional>

namespace PCS::SkyrimNetWounds
{
	namespace
	{
		bool g_on = false;  // main thread
	}

	bool On() { return g_on; }

	void Register()
	{
		const auto dll = GetModuleHandleW(L"SkyrimNet.dll");  // never loaded by us
		if (!dll)
			return;
		using Version = int (*)();
		using Decorator = bool (*)(const char*, const char*, std::function<std::string(RE::Actor*)>);
		const auto version = reinterpret_cast<Version>(GetProcAddress(dll, "PublicGetVersion"));
		const auto add = reinterpret_cast<Decorator>(GetProcAddress(dll, "PublicRegisterDecorator"));
		const int  v = version ? version() : 0;
		if (!add || v < 5) {
			logger::warn("SkyrimNet: its API (version {}) takes no decorator: its characters will not know the wounds", v);
			return;
		}
		// called on SkyrimNet's own threads: only the summaries made on the main thread are read
		g_on = add("pcs_wound_context", "Procedural Combat Scars: the wounds and scars this character has now (read only)",
			[](RE::Actor* a_actor) { return Scars::ContextOf(a_actor ? a_actor->GetFormID() : 0); });
		logger::info("SkyrimNet: API version {}, pcs_wound_context {}", v, g_on ? "registered" : "refused");
	}
}

// Procedural Combat Scars - SkyrimNet (optional): its characters know the wounds of the player and of the followers (0.9.63)
// By mixi66 (2026), brought into the mod by nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace PCS::SkyrimNetWounds
{
	// kDataLoaded. Nothing happens without SkyrimNet, or with one too old to take a decorator
	void Register();
	bool On();  // it asks for them: without it the summaries are not even made
}

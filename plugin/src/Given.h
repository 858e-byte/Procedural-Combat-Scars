// Procedural Combat Scars - other plugins' marks (CombatScarsLooks.h)
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Scars.h"

namespace PCS::Given
{
	// a blow about to be judged by Combat Scars: is it another plugin's? True: its mark is told in the strike. Main thread
	bool Ask(Scars::Strike& io_s, RE::Actor* a_victim, RE::Actor* a_attacker);
}

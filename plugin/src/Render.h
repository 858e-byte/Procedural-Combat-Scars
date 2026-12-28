// Procedural Combat Scars - the painted scars, given to the Lighting shader draw by draw (texture slots t122 to t124)
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "BakeCore.h"

namespace PCS::Render
{
	inline constexpr std::uint32_t kSlot = 29;  // 0.9.25: one texture of three layers (BakeCore.h Target); was t122 to t124
	inline constexpr std::uint32_t kMaxMarks = Bake::kMost;

	struct Shown
	{
		std::shared_ptr<const Bake::Target> skin;
		bool                                overlay = false;  // a tattoo over it: only where the wounds are
	};
	// what the render thread reads: geometry -> its textures. Built on the main thread, swapped whole.
	struct Snapshot
	{
		std::unordered_map<const RE::BSGeometry*, Shown> map;
		std::vector<RE::NiPointer<RE::BSGeometry>>       keep;  // a listed geometry is never freed and its address reused
	};

	void Publish(std::shared_ptr<const Snapshot> a_snapshot);
	void InstallHooks();
	void LogStats();

	// 0.9.61: all that painting needs, made now: as a game loads or begins, behind its loading screen. Left to the first wound painted, it
	// held the game for two seconds in the middle of a fight, the first time after an update that changed the painting shaders. Made once:
	// the next calls do nothing. Not ready (no noise yet after four seconds): the first painting makes it, as before
	void Prepare();

	// main thread. Paints the scars of a skin, into io_to when it has the right size. False: not ready yet (the game starts), ask again
	bool Paint(const Skin::Mesh& a_mesh, std::shared_ptr<Bake::Geometry>& io_loaded, const Bake::Data& a_data, int a_most, float a_fine, std::shared_ptr<Bake::Target>& io_to, Bake::Area a_where = {}, float* o_share = nullptr);

	// 0.9.25, main thread: a tattoo is over the skin a_t was painted for: its copy of the first layer (BakeCore.h Target::ink), made now
	// and kept up to date at each Paint
	bool Ink(const std::shared_ptr<Bake::Target>& a_t);

	// 0.9.45: the main thread asks for its next step, one a frame (Scars::Step); and tells the time it took, for the log's hitches
	void SetStepTask(void (*a_task)());
	void WantStep();
	void Spent(double a_ms);

	// about once a second the render thread queues this on the main thread (snapshot rebuilt: 3D reloads, unloads)
	void SetRefreshTask(void (*a_task)());
}

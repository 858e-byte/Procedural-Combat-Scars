// Procedural Combat Scars - the API other SKSE plugins ask for (CombatScarsAPI.h, MIT): keep someone's scars, make a wound, count them,
// be told of each new one. 0.9.24, asked by Grudgeborn's author for his nemeses
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Api.h"

#include "CombatScarsAPI.h"
#include "Scars.h"

#include <mutex>
#include <thread>

namespace PCS::Api
{
	namespace
	{
		using namespace CombatScarsAPI;

		std::thread::id           g_main;  // the game's main thread
		std::mutex                g_lock;
		std::vector<MarkListener> g_listeners;

		bool OnMain() { return std::this_thread::get_id() == g_main; }

		std::uint32_t IdOf(RE::Actor* a_actor) { return a_actor ? (a_actor->IsPlayerRef() ? 0x14u : a_actor->GetFormID()) : 0u; }

		void Heard(RE::FormID a_who, std::uint32_t a_mark, std::uint32_t a_kind, bool a_onHead, bool a_fromApi)
		{
			std::vector<MarkListener> all;
			{
				std::scoped_lock l(g_lock);
				all = g_listeners;
			}
			const MarkEvent e{ a_who, a_mark, static_cast<Kind>(a_kind), a_onHead, a_fromApi };
			for (auto* f : all)
				f(e);
		}

		class Interface final : public IVCombatScars1
		{
		public:
			std::uint32_t GetVersion() const override { return 0x000934; }  // 0.9.52

			bool Keep(RE::Actor* a_actor, bool a_keep) override
			{
				const auto id = IdOf(a_actor);
				if (!id)
					return false;
				if (!OnMain()) {  // later, on the main thread
					SKSE::GetTaskInterface()->AddTask([id, a_keep]() { Scars::KeepFor(id, a_keep); });
					return true;
				}
				return Scars::KeepFor(id, a_keep);
			}

			bool IsKept(RE::Actor* a_actor) const override
			{
				const auto id = IdOf(a_actor);
				return id && OnMain() && Scars::IsKept(id);
			}

			bool AddWound(RE::Actor* a_actor, Kind a_kind, Place a_place, float a_age, bool a_permanent) override
			{
				const auto id = IdOf(a_actor);
				if (!id)
					return false;
				const auto kind = static_cast<std::uint32_t>(a_kind), place = static_cast<std::uint32_t>(a_place);
				if (!OnMain()) {
					SKSE::GetTaskInterface()->AddTask([=]() { Scars::AddWound(id, kind, place, a_age, a_permanent); });
					return true;
				}
				return Scars::AddWound(id, kind, place, a_age, a_permanent);
			}

			std::uint32_t CountMarks(RE::Actor* a_actor, std::uint32_t* o_onHead) const override
			{
				if (o_onHead)
					*o_onHead = 0;
				const auto id = IdOf(a_actor);
				return id && OnMain() ? Scars::CountMarks(id, o_onHead) : 0;
			}

			void AddListener(MarkListener a_listener) override
			{
				std::scoped_lock l(g_lock);
				if (a_listener && std::ranges::find(g_listeners, a_listener) == g_listeners.end())
					g_listeners.push_back(a_listener);
			}

			void RemoveListener(MarkListener a_listener) override
			{
				std::scoped_lock l(g_lock);
				std::erase(g_listeners, a_listener);
			}
		};
		Interface g_api;
	}

	void Start()
	{
		g_main = std::this_thread::get_id();
		Scars::SetHeard(Heard);
	}
}

// what other plugins find with GetProcAddress (CombatScarsAPI::Request)
extern "C" __declspec(dllexport) void* RequestPluginAPI(CombatScarsAPI::InterfaceVersion a_version)
{
	if (a_version != CombatScarsAPI::InterfaceVersion::kV1)
		return nullptr;
	logger::info("api: asked for by another plugin (version {})", static_cast<int>(a_version));
	return static_cast<CombatScarsAPI::IVCombatScars1*>(&PCS::Api::g_api);
}

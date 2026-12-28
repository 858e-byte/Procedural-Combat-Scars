// Procedural Combat Scars - other plugins' marks (0.9.53, CombatScarsLooks.h, MIT): they give shapes, and say which blows leave them
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Given.h"

#include "CombatScarsLooks.h"

namespace PCS::Given
{
	namespace
	{
		using namespace CombatScarsLooks;

		std::mutex         g_lock;
		std::vector<Judge> g_judges;

		// what the other plugin was built with may be older: only what it knows is read, or written
		template <class T>
		T Take(const T& a_from)
		{
			T t;
			std::memcpy(static_cast<void*>(&t), &a_from, (std::min)(static_cast<std::size_t>(a_from.size), sizeof(T)));
			t.size = sizeof(T);
			return t;
		}
		Looks::Mark Of(const Mark& a_m) { return { a_m.shape, a_m.half, a_m.wide, a_m.around, static_cast<std::uint32_t>(a_m.level) }; }

		class Interface final : public IVLooks1
		{
		public:
			std::uint32_t GetVersion() const override
			{
				const auto v = SKSE::PluginDeclaration::GetSingleton()->GetVersion();
				return static_cast<std::uint32_t>(v.major()) << 16 | static_cast<std::uint32_t>(v.minor()) << 8 | static_cast<std::uint32_t>(v.patch());
			}

			std::uint32_t GiveShape(const Shape& a_shape) override
			{
				const auto s = Take(a_shape);
				if (!s.key || !s.lines || !s.lineCount || s.lineCount > Looks::kLinesMost || s.splitCount > Looks::kLinesMost || (s.splitCount && !s.splits))
					return 0;
				Looks::Shape to;
				to.key = s.key;
				to.en = s.nameEn ? s.nameEn : "";
				to.fr = s.nameFr ? s.nameFr : "";
				to.matter = static_cast<std::uint32_t>(s.matter);
				to.broken = s.broken;
				const auto copy = [](const Line* a_from, std::uint32_t a_n, std::vector<Looks::Line>& o_to) {
					for (std::uint32_t i = 0; i < a_n; ++i)
						o_to.push_back({ a_from[i].x0, a_from[i].y0, a_from[i].r0, a_from[i].x1, a_from[i].y1, a_from[i].r1 });
				};
				copy(s.lines, s.lineCount, to.lines);
				copy(s.splits, s.splitCount, to.splits);
				const std::string key = to.key;
				const auto        n = Looks::All().Give(std::move(to));
				logger::info("looks: '{}' {}", key, n ? std::format("given, {} lines", s.lineCount + s.splitCount) : std::string("refused"));
				return n;
			}

			void AddJudge(Judge a_judge) override
			{
				std::scoped_lock l(g_lock);
				if (a_judge && std::ranges::find(g_judges, a_judge) == g_judges.end())
					g_judges.push_back(a_judge);
			}
			void RemoveJudge(Judge a_judge) override
			{
				std::scoped_lock l(g_lock);
				std::erase(g_judges, a_judge);
			}

			bool AddMark(RE::Actor* a_actor, const Mark& a_mark, Place a_place, RE::Actor* a_from, float a_angle, float a_age, bool a_keep) override
			{
				const auto m = Of(Take(a_mark));
				const auto place = static_cast<std::uint32_t>(a_place);
				if (!a_actor || !Looks::Sane(m) || place >= Rules::kParts || !std::isfinite(a_angle) || !std::isfinite(a_age))
					return false;
				return Scars::AddGiven(a_actor, m, static_cast<int>(place), a_from, a_angle, a_age, a_keep);
			}

			std::uint32_t Count(RE::Actor* a_actor, std::uint32_t a_shape, std::uint32_t* o_fresh) const override
			{
				return Scars::CountOf(a_actor ? (a_actor->IsPlayerRef() ? 0u : a_actor->GetFormID()) : 0xFFFFFFFFu, a_shape, o_fresh);
			}
		};
		Interface g_looks;
	}

	bool Ask(Scars::Strike& io_s, RE::Actor* a_victim, RE::Actor* a_attacker)
	{
		std::vector<Judge> all;
		{
			std::scoped_lock l(g_lock);
			all = g_judges;
		}
		if (all.empty())
			return false;
		Blow b;
		b.victim = a_victim;
		b.attacker = a_attacker;
		b.weapon = io_s.with;
		b.power = io_s.blow.power;
		b.critical = io_s.blow.crit;
		b.left = io_s.left;
		b.hurt = io_s.blow.hurt;
		b.healthLeft = io_s.blow.left;
		for (auto* f : all) {
			Mark m;
			if (!f(b, m))
				continue;
			io_s.given = true;
			io_s.look = Of(m);
			if (!m.shape || !Looks::Sane(io_s.look))
				io_s.look.shape = 0;  // it leaves nothing
			return true;
		}
		return false;
	}
}

// what other plugins find with GetProcAddress (CombatScarsLooks::Request)
extern "C" __declspec(dllexport) void* RequestCombatScarsLooks(CombatScarsLooks::Version a_version)
{
	if (a_version != CombatScarsLooks::Version::k1)
		return nullptr;
	logger::info("looks: asked for by another plugin");
	return static_cast<CombatScarsLooks::IVLooks1*>(&PCS::Given::g_looks);
}

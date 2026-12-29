// Procedural Combat Scars - care: potions, bandages, balms, with the objects the game already has
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// No plugin, nothing taken from another mod: the objects are only recognised, by the list of ProceduralCombatScars_Care.ini. Those of
// a mod that is not installed are passed over.
#include "Care.h"

#include "Cause.h"
#include "Note.h"
#include "Scars.h"
#include "Settings.h"
#include "Words.h"

#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <unordered_set>

namespace PCS::Care
{
	namespace
	{
		struct Known
		{
			RE::TESBoundObject* form = nullptr;
			bool                balm = false;
			float               power = 1;
			bool                own = false;  // 0.9.34, our add-on's: given back when there is nothing to treat
			bool                brown = false;  // 0.9.60: a brown cloth, on the skin and in the hand too
		};
		constexpr char            kOwnPlugin[] = "ProceduralCombatScars - Care.esp";  // 0.9.34: optional (care\gen)
		std::set<RE::FormID>      g_soothing;  // 0.9.36: [Alchemy]: mixed with one another only, they give a balm too
		std::set<RE::FormID>      g_tools;                                              // 0.9.34: scissors: chosen, they ask which bandage to take off
		std::vector<Known> g_known;  // in the order of the file: the first carried is the first used

		std::mutex          g_lock;
		std::vector<Object> g_carried;

		using Words::T;
		using Words::With;
		void        Tell(const std::string& a_text) { Note(a_text); }

		std::string Trim(std::string s)
		{
			const auto a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
			return a == s.npos ? "" : s.substr(a, b - a + 1);
		}

		// 0.9.11: "Plugin|0xID x3" -> the object and how many
		std::pair<RE::TESForm*, int> FormAndCount(const std::string& a_text)
		{
			const std::string t = Trim(a_text);
			const auto        bar = t.find('|');
			if (bar == t.npos)
				return { nullptr, 0 };
			const auto id = static_cast<RE::FormID>(std::strtoul(t.c_str() + bar + 1, nullptr, 0));
			int        n = 1;
			if (const auto x = t.find_last_of("xX"); x != t.npos && x > bar + 3 && t.find("0x", x - 1) != x - 1)
				n = (std::max)(1, static_cast<int>(std::strtol(t.c_str() + x + 1, nullptr, 10)));
			auto* data = RE::TESDataHandler::GetSingleton();
			return { data ? data->LookupForm(id, Trim(t.substr(0, bar))) : nullptr, n };
		}

		// 0.9.11: a recipe made while the game runs (no plugin): "made x2 @ bench keyword : needed x1, needed x2". It makes an object
		// the game has, so nothing of it needs to be in a save; made again at each start
		bool AddRecipe(const std::string& a_line)
		{
			const auto at = a_line.find('@'), colon = a_line.find(':', at == a_line.npos ? 0 : at);
			if (at == a_line.npos || colon == a_line.npos)
				return false;
			const auto [made, count] = FormAndCount(a_line.substr(0, at));
			const auto [bench, one] = FormAndCount(a_line.substr(at + 1, colon - at - 1));
			auto* object = made ? made->As<RE::TESBoundObject>() : nullptr;
			auto* keyword = bench ? bench->As<RE::BGSKeyword>() : nullptr;
			auto* factory = RE::IFormFactory::GetConcreteFormFactoryByType<RE::BGSConstructibleObject>();
			if (!object || !keyword || !factory)
				return false;
			std::vector<std::pair<RE::TESBoundObject*, int>> needs;
			for (std::size_t from = colon + 1; from <= a_line.size();) {
				const auto comma = (std::min)(a_line.find(',', from), a_line.size());
				const auto [what, n] = FormAndCount(a_line.substr(from, comma - from));
				auto* thing = what ? what->As<RE::TESBoundObject>() : nullptr;
				if (!thing)
					return false;
				needs.emplace_back(thing, n);
				from = comma + 1;
			}
			auto* recipe = factory->Create();
			if (!recipe || needs.empty())
				return false;
			recipe->createdItem = object;
			recipe->data.numConstructed = static_cast<std::uint16_t>(count);
			recipe->benchKeyword = keyword;
			for (auto& [thing, n] : needs)
				recipe->requiredItems.AddObjectToContainer(thing, n, nullptr);
			RE::TESDataHandler::GetSingleton()->GetFormArray<RE::BGSConstructibleObject>().push_back(recipe);
			return true;
		}

		// 0.9.11: what merchants sell, put in their chests (their base containers, in memory: filled again at each restock, kept in no save)
		int AddToMerchants(const std::vector<std::string>& a_lines)
		{
			auto* data = RE::TESDataHandler::GetSingleton();
			if (!data || a_lines.empty())
				return 0;
			const auto kw = [&](RE::FormID a_id) { return data->LookupForm(a_id, "Skyrim.esm"); };
			auto *ingredient = kw(0x8CDEB), *potion = kw(0x8CDEC), *food = kw(0x8CDEA), *weapon = kw(0x8F958), *armour = kw(0x8F959);
			std::set<RE::TESObjectCONT*> done[3];
			int                          added = 0;
			for (auto* faction : data->GetFormArray<RE::TESFaction>()) {
				if (!faction || !faction->IsVendor() || !faction->vendorData.merchantContainer)
					continue;
				auto* base = faction->vendorData.merchantContainer->GetBaseObject();
				auto* chest = base ? base->As<RE::TESObjectCONT>() : nullptr;
				if (!chest)
					continue;
				auto*      list = faction->vendorData.vendorSellBuyList;
				const auto has = [&](RE::TESForm* a_k) { return list && a_k && list->HasForm(a_k); };
				const bool all = !list || faction->vendorData.vendorValues.notBuySell;
				// 0 general goods, 1 apothecary, 2 innkeeper
				const int kind = all ? 0 : has(ingredient) && has(potion) ? 1 : has(food) && !has(weapon) && !has(armour) ? 2 : -1;
				if (kind < 0 || !done[kind].insert(chest).second)
					continue;
				for (auto& l : a_lines) {
					const auto at = l.find('@');
					if (at == l.npos)
						continue;
					const auto who = Trim(l.substr(at + 1));
					if (!(who == "all" || (who == "general" && kind == 0) || (who == "apothecary" && kind == 1) || (who == "inn" && kind == 2)))
						continue;
					const auto [what, n] = FormAndCount(l.substr(0, at));
					if (auto* thing = what ? what->As<RE::TESBoundObject>() : nullptr) {
						chest->AddObjectToContainer(thing, n, nullptr);
						++added;
					}
				}
			}
			return added;
		}

		void Read()
		{
			std::ifstream in("Data\\SKSE\\Plugins\\ProceduralCombatScars_Care.ini");
			auto*         data = RE::TESDataHandler::GetSingleton();
			std::string   line;
			int           section = -1, absent = 0, recipes = 0, bad = 0;
			std::vector<std::string> sold;
			while (data && std::getline(in, line)) {
				if (line.starts_with("\xEF\xBB\xBF"))
					line.erase(0, 3);
				line = Trim(line.substr(0, line.find(';')));
				if (line.empty())
					continue;
				if (line[0] == '[') {
					section = line == "[Bandages]" ? 0 : line == "[Balms]" ? 1 : line == "[Recipes]" ? 2 : line == "[Merchants]" ? 3 : line == "[Scissors]" ? 4 : line == "[Alchemy]" ? 5 : -1;
					continue;
				}
				if (section == 2) {
					(AddRecipe(line) ? recipes : bad)++;
					continue;
				}
				if (section == 3) {
					sold.push_back(line);
					continue;
				}
				const auto bar = line.find('|'), eq = line.find('=');
				if (section < 0 || bar == line.npos || (eq != line.npos && eq < bar))
					continue;
				const auto  file = Trim(line.substr(0, bar));
				const auto  id = static_cast<RE::FormID>(std::strtoul(line.c_str() + bar + 1, nullptr, 0));
				const auto  said = eq == line.npos ? Rules::Listed{} : Rules::ListedAs(line.substr(eq + 1));
				auto*       form = data->LookupForm(id, file);
				auto*       object = form ? form->As<RE::TESBoundObject>() : nullptr;
				if (!object) {
					++absent;
					continue;
				}
				if (section == 5) {
					g_soothing.insert(object->GetFormID());
					continue;
				}
				if (section == 4) {
					g_tools.insert(object->GetFormID());
					continue;
				}
				g_known.push_back({ object, section == 1, std::isfinite(said.power) && said.power > 0.0f ? std::clamp(said.power, 0.05f, 3.0f) : section ? 0.25f : 1.0f, file == kOwnPlugin, said.brown && !section });
			}
			logger::info("care: {} object(s) known ({} brown), {} not in this game", g_known.size(), std::ranges::count(g_known, true, &Known::brown), absent);
			logger::info("care: {} recipe(s) made ({} not understood or not in this game), {} object(s) put in merchants' chests", recipes, bad, AddToMerchants(sold));
		}

		void Count()  // main thread
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!player)
				return;
			const auto          all = player->GetInventoryCounts([](RE::TESBoundObject& o) { return std::ranges::any_of(g_known, [&](const Known& k) { return k.form == &o; }); });
			std::vector<Object> list;
			for (auto& k : g_known)
				if (const auto it = all.find(k.form); it != all.end() && it->second > 0)
					list.push_back({ k.form->GetName(), k.balm, k.power, it->second });
			std::scoped_lock l(g_lock);
			g_carried = std::move(list);
		}

		const Known* First(bool a_balm)  // the first carried
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!player)
				return nullptr;
			const auto all = player->GetInventoryCounts([](RE::TESBoundObject& o) { return std::ranges::any_of(g_known, [&](const Known& k) { return k.form == &o; }); });
			for (auto& k : g_known)
				if (k.balm == a_balm)
					if (const auto it = all.find(k.form); it != all.end() && it->second > 0)
						return &k;
			return nullptr;
		}

		void Say(int a_done, bool a_balm, const char* a_with)
		{
			Tell(std::format("{} ({})", a_done == 2 ? T("The mark is gone", "La marque a disparu") : a_balm ? T("The mark fades a little", "La marque s'atténue") : T("Wound bandaged", "Plaie bandée"), a_with));
		}

		// 0.9.34: our own objects, in the language of the words (an ESL has one). In English, or with no translation, they are as the plugin says
		// 0.9.62: again when another language is chosen in the menu: what the plugin said is kept, to come back to it
		void NameObjects()
		{
			static std::map<RE::FormID, std::string> said;
			auto* data = RE::TESDataHandler::GetSingleton();
			if (!data || !data->LookupModByName(kOwnPlugin))
				return;
			constexpr struct
			{
				RE::FormID  id;
				const char *en, *fr;
			} texts[]{
				{ 0x800, "Put on an open wound or a scab: it heals twice as fast, and an open wound hurts less.", "Se met sur une plaie ouverte ou une croûte : elle guérit deux fois plus vite, et une plaie ouverte fait moins mal." },
				{ 0x801, "Put on an open wound or a scab: it heals three times as fast, and an open wound hurts less.", "Se met sur une plaie ouverte ou une croûte : elle guérit trois fois plus vite, et une plaie ouverte fait moins mal." },
				{ 0x802, "Put on a scab or a scar, never on an open wound: the mark fades. Once every half day.", "Se met sur une croûte ou une cicatrice, jamais sur une plaie ouverte : la marque s'atténue. Une fois par demi-journée." },
				{ 0x803, "Put on a scab or a scar, never on an open wound: the mark fades a lot. Once every half day.", "Se met sur une croûte ou une cicatrice, jamais sur une plaie ouverte : la marque s'atténue beaucoup. Une fois par demi-journée." },
				{ 0x804, "Bandage", "Bandage" },
				{ 0x805, "Honey Bandage", "Bandage au miel" },
				{ 0x806, "Healing Balm", "Baume cicatrisant" },
				{ 0x807, "Strong Healing Balm", "Baume cicatrisant puissant" },
				{ 0x808, "Bandage Scissors", "Ciseaux à bandages" },
				{ 0x80F, "Brown Bandage", "Bandage brun" },  // 0.9.60
				{ 0x810, "Brown Honey Bandage", "Bandage brun au miel" }
			};
			for (auto& [id, en, fr] : texts) {
				auto*       form = data->LookupForm(id, kOwnPlugin);
				auto*       effect = form ? form->As<RE::EffectSetting>() : nullptr;
				auto*       name = form && !effect ? form->As<RE::TESFullName>() : nullptr;
				const char* now = effect ? effect->magicItemDescription.c_str() : name ? name->fullName.c_str() : nullptr;
				if (!now)
					continue;
				const auto& first = said.try_emplace(id, now).first->second;
				const char* text = T(en, fr);
				if (text == en)
					text = first.c_str();
				if (std::string_view(text) == now)
					continue;
				if (effect)
					effect->magicItemDescription = text;
				else
					name->fullName = text;
			}
		}

		void GiveBack(const Known& a_what)
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!player)
				return;
			player->AddObjectToContainer(a_what.form, nullptr, 1, nullptr);
			RE::SendUIMessage::SendInventoryUpdateMessage(player, a_what.form);
		}

		std::vector<Scars::View> Wrapped()  // the worst first
		{
			auto v = Scars::List();
			std::erase_if(v, [](const Scars::View& w) { return !w.unwrap; });
			std::ranges::stable_sort(v, [](const Scars::View& a, const Scars::View& b) { return a.age < 1.0f != b.age < 1.0f ? a.age < 1.0f : a.level > b.level; });
			return v;
		}

		std::string Named(const Scars::View& w)  // "Left arm: serious, open"
		{
			constexpr const char* whole[]{ "Body", "Head", "", "", "Torso", "Back", "", "" };
			constexpr const char* pairs[][2]{ {}, {}, { "Right arm", "Left arm" }, { "Right hand", "Left hand" }, {}, {}, { "Right leg", "Left leg" }, { "Right foot", "Left foot" } };
			constexpr const char* fr[]{ "Corps", "Tête", "Bras", "Main", "Torse", "Dos", "Jambe", "Pied" };
			constexpr const char* levelsEn[]{ "light", "serious", "deep" };
			constexpr const char* levelsFr[]{ "légère", "sérieuse", "profonde" };
			const int             p = std::clamp(w.part, 0, 7);
			const bool            sided = p == Rules::kArms || p == Rules::kHands || p == Rules::kLegs || p == Rules::kFeet, open = w.age < 1.0f;
			const auto            level = (std::min)(w.level, 2u);
			if (Scars::French())
				return std::format("{}{} : {}, {}", fr[p], !sided ? "" : w.side == 1 ? " gauche" : p == Rules::kHands || p == Rules::kLegs ? " droite" : " droit", levelsFr[level], open ? "ouverte" : "croûte");
			const auto say = [](const char* a_en) { return T(a_en, a_en); };  // 0.9.54: the whole place is one text, for the translations
			return std::format("{}: {}, {}", say(sided ? pairs[p][w.side == 1] : whole[p]), say(levelsEn[level]), say(open ? "open" : "scab"));
		}

		constexpr std::uint32_t kMore = 0xFFFFFFFF;
		void                    AskUnwrap(std::size_t a_from);

		class UnwrapBox : public RE::IMessageBoxCallback
		{
		public:
			UnwrapBox(std::vector<std::uint32_t> a_ids, std::size_t a_next) :
				ids(std::move(a_ids)), next(a_next) {}
			void Run(std::uint8_t a_button) override
			{
				if (a_button < ids.size() && ids[a_button] == kMore)
					SKSE::GetTaskInterface()->AddTask([from = next]() { AskUnwrap(from); });
				else if (a_button < ids.size())
					SKSE::GetTaskInterface()->AddTask([id = ids[a_button]]() { Unwrap(id); });
			}
			std::vector<std::uint32_t> ids;  // 0: all; kMore: the next page; the last button, to leave them, has none
			std::size_t                next;
		};

		bool Busy()
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!player || player->IsDead())
				return true;
			if (!player->IsInCombat())
				return false;
			Tell(T("Not in a fight", "Pas en plein combat"));
			return true;
		}

		bool Use(std::uint32_t a_mark, bool a_balm)
		{
			const auto* with = First(a_balm);
			if (!with || !a_mark)
				return false;
			const int done = Scars::Treat(a_mark, a_balm, with->power, with->brown);
			if (!done)
				return false;
			RE::PlayerCharacter::GetSingleton()->RemoveItem(with->form, 1, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
			RE::PlaySound(a_balm ? "ITMPotionUse" : "ITMClothingUpSD");
			Say(done, a_balm, with->form->GetName());
			Count();
			return true;
		}

		int CountOf(const Known& a_what)
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!player)
				return 0;
			const auto all = player->GetInventoryCounts([&](RE::TESBoundObject& o) { return &o == a_what.form; });
			const auto it = all.find(a_what.form);
			return it == all.end() ? 0 : it->second;
		}

		// 0.9.55: one bandage a wound, the worst first, for as many as there are. a_what: that object only (chosen in the bag); 0: all that is
		// carried, the best on the worst. a_all false: the worst wound only
		void BandageWith(RE::FormID a_what, bool a_all)
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!player || Busy())
				return;
			auto       wounds = Scars::ToBandage();
			const auto need = static_cast<int>(wounds.size());
			if (wounds.empty())
				return Tell(T("No wound to bandage", "Aucune plaie à bander"));
			if (!a_all)
				wounds.resize(1);
			struct Pile
			{
				const Known* what;
				int          left, used = 0;
			};
			std::vector<Pile> have;
			for (auto& k : g_known)
				if (!k.balm && (!a_what || k.form->GetFormID() == a_what) && std::ranges::none_of(have, [&](const Pile& p) { return p.what->form == k.form; }))
					if (const int n = CountOf(k); n > 0)
						have.push_back({ &k, n });
			std::ranges::stable_sort(have, [](const Pile& a, const Pile& b) { return a.what->power > b.what->power; });
			std::vector<Scars::Cloth> each;
			std::vector<std::size_t>  from;
			std::size_t               pile = 0;
			for (const auto id : wounds) {
				while (pile < have.size() && have[pile].left <= 0)
					++pile;
				if (pile >= have.size())
					break;
				--have[pile].left;
				each.push_back({ id, have[pile].what->power, have[pile].what->brown });
				from.push_back(pile);
			}
			if (each.empty())
				return Tell(T("No bandage on you", "Pas de bandage sur toi"));
			const auto done = Scars::Bandage(each);
			for (std::size_t i = 0; i < each.size(); ++i)
				if (std::ranges::find(done, each[i].id) != done.end())
					++have[from[i]].used;
			for (auto& p : have)
				if (p.used > 0) {
					player->RemoveItem(p.what->form, p.used, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
					RE::SendUIMessage::SendInventoryUpdateMessage(player, p.what->form);
				}
			Count();
			if (done.empty())
				return;
			RE::PlaySound("ITMClothingUpSD");
			// 0.9.61: a bandage wound round is also that of the wounds it lies on: fewer bandages than wounds
			const int left = static_cast<int>(Scars::ToBandage().size()), n = need - left;
			logger::info("care: {} bandage(s) put on, {} wound(s) bandaged at once, {} left", done.size(), n, left);
			if (n == 1)
				Say(1, false, have[from[0]].what->form->GetName());
			else
				Tell(left > 0 ? With(T("{} wounds bandaged, {} still need a bandage", "{} plaies bandées, {} attendent encore un bandage"), { n, left }) : With(T("{} wounds bandaged", "{} plaies bandées"), { n }));
		}

		// 0.9.55: several wounds and several of that bandage: the worst one only, or one on each for as many as there are?
		class ManyBox : public RE::IMessageBoxCallback
		{
		public:
			explicit ManyBox(RE::FormID a_what) :
				what(a_what) {}
			void Run(std::uint8_t a_button) override
			{
				if (a_button < 2)  // the third leaves them all
					SKSE::GetTaskInterface()->AddTask([with = what, all = a_button == 1]() { BandageWith(with, all); });
			}
			RE::FormID what;
		};
		// false: nothing to ask, one wound or one bandage
		bool AskMany(const Known& a_what, int a_have)
		{
			const int need = a_what.balm ? 0 : static_cast<int>(Scars::ToBandage().size());
			if (need < 2 || a_have < 2)
				return false;
			RE::BSTArray<RE::BSString> buttons;
			buttons.push_back(RE::BSString(T("Only the worst one", "La pire seulement")));
			buttons.push_back(RE::BSString((a_have >= need ? With(T("All {}", "Toutes ({})"), { need }) : With(T("The {} worst", "Les {} pires"), { a_have })).c_str()));
			buttons.push_back(RE::BSString(T("Cancel", "Annuler")));
			const auto text = std::format("{}\n{}\n\n{}", a_what.form->GetName(), With(T("Wounds to bandage: {}. Bandages like this one: {}.", "Plaies à bander : {}. Bandages comme celui-ci : {}."), { need, a_have }),
				T("One bandage for each wound, the worst ones first.", "Un bandage par plaie, les pires d'abord."));
			RE::BSString                                 body(text.c_str());
			RE::BSTSmartPointer<RE::IMessageBoxCallback> then(new ManyBox(a_what.form->GetFormID()));
			RE::MessageBoxMenu::Create(body, then, 0, 0, 10, buttons);
			return true;
		}

		// 0.9.58: it gives health back. Not when that is taken back after (kRecover): more health for a while, or for as long as it is worn (a Fortify
		// Health, an altar's blessing, ale), no healing. A peak that is kept (0.9.56): CACO's and Apothecary's potions, Close Greater Wounds. Two
		// values at once: Triumvirate's Goodberry
		bool Heals(const RE::EffectSetting* a_effect)
		{
			using E = RE::EffectArchetypes::ArchetypeID;
			if (!a_effect || a_effect->data.primaryAV != RE::ActorValue::kHealth || a_effect->IsHostile() || a_effect->IsDetrimental() ||
				a_effect->data.flags.any(RE::EffectSetting::EffectSettingData::Flag::kRecover))
				return false;
			const auto kind = a_effect->data.archetype;
			return kind == E::kValueModifier || kind == E::kPeakValueModifier || kind == E::kDualValueModifier;
		}

		// 0.9.57: what was drunk or eaten last, and by whom (0.9.56: the player's only). A potion's effect that heals at once is over before it can be
		// read among the active ones: its strength is read in the potion. 0.9.58: and the healing spells and scrolls cast last: a scroll, or what a
		// mod's key casts, is in nobody's hands
		struct Sip
		{
			RE::FormID                            who = 0, what = 0;
			std::chrono::steady_clock::time_point at{};
		};
		std::mutex          g_sipLock;
		std::array<Sip, 24> g_sips;
		std::size_t         g_sip = 0;
		void Sipped(RE::FormID a_who, RE::FormID a_what)
		{
			const std::scoped_lock lock(g_sipLock);
			g_sips[g_sip++ % g_sips.size()] = { a_who, a_what, std::chrono::steady_clock::now() };
		}
		std::array<Sip, 24> Sips()
		{
			const std::scoped_lock lock(g_sipLock);
			return g_sips;
		}
		bool Swallowed(const RE::MagicItem* a_item) { return a_item && (a_item->Is(RE::FormType::AlchemyItem) || a_item->Is(RE::FormType::Ingredient)); }
		bool Snack(const RE::MagicItem* a_item) { return a_item && (a_item->IsFood() || a_item->Is(RE::FormType::Ingredient)); }  // 0.9.58: a raw plant too
		// its line in what that one just drunk; null: nothing drunk that has it
		const RE::Effect* InSip(RE::FormID a_who, const RE::EffectSetting* a_effect, bool& o_food)
		{
			const RE::Effect* line = nullptr;
			auto              last = std::chrono::steady_clock::now() - 2s;
			for (auto& s : Sips())
				if (s.who == a_who && s.at > last)
					if (const auto* item = RE::TESForm::LookupByID<RE::MagicItem>(s.what); Swallowed(item))
						if (const auto* e = Cause::In(item, a_effect)) {
							line = e;
							last = s.at;
							o_food = Snack(item);
						}
			return line;
		}
		// 0.9.58: its line in the spell or the scroll that one just cast (it may still have to fly there)
		Cause::Source InCast(RE::Actor* a_on, RE::Actor* a_by, const RE::EffectSetting* a_effect)
		{
			Cause::Source found;
			auto          last = std::chrono::steady_clock::now() - 3s;
			if (a_by)
				for (auto& s : Sips())
					if (s.who == a_by->GetFormID() && s.at > last)
						if (const auto* item = RE::TESForm::LookupByID<RE::MagicItem>(s.what); item && !Swallowed(item))
							if (const auto one = Cause::Line(item, a_effect, a_on, a_by); one.effect) {
								found = one;
								last = s.at;
							}
			return found;
		}

		// 0.9.58: every potion, spell, scroll and enchantment that gives health back, by the effect that does. Read once, with the game's files
		std::unordered_map<RE::FormID, std::vector<const RE::MagicItem*>> g_healers;
		void LearnHealers()
		{
			auto* data = RE::TESDataHandler::GetSingleton();
			if (!data)
				return;
			std::size_t n = 0;
			const auto  learn = [&](const auto& a_forms) {
				for (const RE::MagicItem* item : a_forms) {
					bool any = false;
					if (item)
						for (const auto* e : item->effects)
							if (e && Heals(e->baseEffect)) {
								auto& list = g_healers[e->baseEffect->GetFormID()];
								if (list.empty() || list.back() != item)
									list.push_back(item);
								any = true;
							}
					n += any;
				}
			};
			learn(data->GetFormArray<RE::AlchemyItem>());
			learn(data->GetFormArray<RE::SpellItem>());
			learn(data->GetFormArray<RE::ScrollItem>());
			learn(data->GetFormArray<RE::EnchantmentItem>());
			logger::info("care: {} potions, spells, scrolls and enchantments give health back, by {} effects", n, g_healers.size());
		}
		// nothing tells which of them it came from: the weakest one that heals at all. None: a mod's marker
		std::pair<float, const RE::MagicItem*> Weakest(const std::vector<const RE::MagicItem*>& a_of, const RE::EffectSetting* a_effect, bool a_held)
		{
			std::pair<float, const RE::MagicItem*> least{ 0.0f, nullptr };
			for (const auto* item : a_of)
				for (const auto* e : item->effects)
					if (e && e->baseEffect == a_effect)
						if (const float p = Cause::Points(e, a_held ? 1.0f : Snack(item) ? 10.0f : 60.0f); p >= Mend::kLeast && (!least.second || p < least.first))
							least = { p, item };
			return least;
		}

		std::string NameOf(const RE::EffectSetting* a_effect)  // for the log
		{
			const auto* name = a_effect->GetFullName();
			const auto* file = a_effect->GetFile(0);
			return std::format("'{}' ({:08X}, {})", name ? name : "", a_effect->GetFormID(), file ? file->GetFilename() : "no file"sv);
		}

		// what it did, in the corner: the player's wounds, a follower's. The same thing once in a while only: a spell held on comes many times
		void SayMended(RE::Actor* a_who, int a_rank, const Mend::Done& a_done)
		{
			const bool  player = a_who->IsPlayerRef();
			const char* text = nullptr;
			int         what = 0;
			if (!player && !a_who->IsPlayerTeammate())
				return;
			if (a_done.gone && (a_rank >= Mend::kWhole || !a_done.mended))
				text = T("The wounds heal without a trace", "Les plaies guérissent sans laisser de trace"), what = 5;
			else if (a_done.mended)
				text = T("The wounds heal: faint scars are left", "Les plaies guérissent : il reste des cicatrices légères"), what = 4;
			else if (a_done.closed)
				text = T("The wounds close: scars are left", "Les plaies se referment : il reste des cicatrices"), what = 3;
			else if (a_done.stopped)
				text = T("The bleeding stops", "Le saignement s'arrête"), what = 2;
			else if (a_done.shut)
				text = T("Healing closed a wound: it is a scab now", "Le soin a refermé une plaie : c'est une croûte"), what = 1;
			if (!text)
				return;
			static std::unordered_map<RE::FormID, std::pair<int, std::chrono::steady_clock::time_point>> said;
			const auto                                                                                   now = std::chrono::steady_clock::now();
			if (said.size() > 64)
				said.clear();
			auto& [was, when] = said[a_who->GetFormID()];
			if (what <= was && now - when < 6s)
				return;
			was = what;
			when = now;
			const char* name = player ? nullptr : a_who->GetDisplayFullName();  // 0.9.58: some have none
			Tell(name && *name ? std::format("{}: {}", name, text) : std::string(text));
		}

		// 0.9.58: a healing spell held on, and on whom. The game may tell of it once only, when it begins (never seen twice within two seconds in the logs)
		struct Hold
		{
			RE::FormID                            on = 0, what = 0, by = 0;
			std::chrono::steady_clock::time_point seen{};  // at work, last
			bool                                  operator==(const Hold& o) const { return on == o.on && what == o.what && by == o.by; }
		};
		std::vector<Hold> g_holds;  // main thread
		bool              AtWork(RE::Actor* a_on, RE::FormID a_what)
		{
			using F = RE::ActiveEffect::Flag;
			if (auto* list = a_on->AsMagicTarget()->GetActiveEffectList())
				for (auto* e : *list)
					if (e && e->GetBaseObject() && e->GetBaseObject()->GetFormID() == a_what && !e->flags.any(F::kInactive, F::kDispelled))
						return true;
			return false;
		}

		// 0.9.57: someone was healed: how strong it is, then what it does to their wounds (Mend.h). Main thread
		void Healed(RE::FormID a_on, RE::FormID a_what, RE::FormID a_by)
		{
			auto* who = RE::TESForm::LookupByID<RE::Actor>(a_on);
			auto* effect = RE::TESForm::LookupByID<RE::EffectSetting>(a_what);
			if (!who || !effect || who->IsDead())
				return;
			const auto kind = effect->data.castingType;
			const bool held = kind != RE::MagicSystem::CastingType::kFireAndForget;
			if (const Hold h{ a_on, a_what, a_by, std::chrono::steady_clock::now() }; kind == RE::MagicSystem::CastingType::kConcentration && g_holds.size() < 32 && std::ranges::find(g_holds, h) == g_holds.end())
				g_holds.push_back(h);  // Each() looks at it again every second
			if (!Scars::Marked(a_on))
				return;
			using Clock = std::chrono::steady_clock;
			struct Tick
			{
				Clock::time_point began{}, last{}, did{};
			};
			static std::unordered_map<std::uint64_t, Tick> ticks;  // someone and an effect -> since when it is held on them
			const auto                                     now = Clock::now();
			if (ticks.size() > 256)
				ticks.clear();
			auto& tick = ticks[static_cast<std::uint64_t>(a_on) << 32 | a_what];
			if (now - tick.last > 3s)
				tick.began = now;
			tick.last = now;
			if (now - tick.did < (held ? 1500ms : 300ms))
				return;  // a spell held on comes many times a second
			// 0.9.56: what heals at once is over before it can be read among the active effects (all 156 heals of the logs had counted 25):
			// its strength is read in what was just drunk, or in the spell of the one who cast it
			auto*       by = RE::TESForm::LookupByID<RE::Actor>(a_by);
			bool        food = false;
			const auto* line = InSip(a_on, effect, food);
			bool        drunk = line != nullptr;
			const char* from = drunk ? "what was drunk" : "the spell cast";
			if (!line) {
				auto source = InCast(who, by, effect);
				if (!source.effect) {
					source = Cause::Of(effect, who, by);
					from = "the caster's spells";
				}
				if (source.effect && !source.acts)
					return;
				line = source.effect;
			}
			const float most = held ? 1.0f : food ? 10.0f : 60.0f;  // a potion that works slowly counts whole; a meal does not heal for the whole day
			float       points = Cause::Points(line, most);
			bool        read = line != nullptr;
			if (auto* list = who->AsMagicTarget()->GetActiveEffectList())
				for (auto* e : *list)
					if (e && e->GetBaseObject() && e->GetBaseObject()->GetFormID() == a_what && std::isfinite(e->magnitude)) {
						points = (std::max)(points, std::fabs(e->magnitude) * std::clamp(e->duration, 1.0f, most));
						if (!std::exchange(read, true))
							from = "the active effects";
					}
			if (!read) {  // 0.9.58: a script's, a perk's
				const auto it = g_healers.find(a_what);
				const auto [least, item] = it == g_healers.end() ? std::pair<float, const RE::MagicItem*>{ 25.0f, nullptr } : Weakest(it->second, effect, held);
				points = least;
				drunk = !item || Swallowed(item);
				food = Snack(item);
				from = "the weakest that has it";
			}
			const auto& set = Settings::Get();
			const float seconds = held ? (std::max)(1.0f, std::chrono::duration<float>(now - tick.began).count()) : 1.0f;
			if (food ? points <= 0.0f : points * seconds < Mend::kLeast) {  // a mod's marker. Held on, it may still add up
				static std::unordered_set<RE::FormID> told;
				if (set.debugLog && !held && told.size() < 64 && told.insert(a_what).second)
					logger::info("care: {}, {:.1f} point(s) by {}: no healing, left alone from now on", NameOf(effect), points, from);
				return;
			}
			const bool first = tick.did < tick.began;
			tick.did = now;
			int rank = Mend::kSlowly, skill = 0;
			if (set.healRanks && !food) {
				const Mend::Steps steps{ set.healCloses, set.healMends, set.healWhole };
				skill = drunk ? 0 : effect->data.minimumSkill;  // a spell's; two of CACO's elixirs have one too
				rank = held ? Mend::Held(points, seconds, skill, steps) : Mend::Of(points, skill, steps);
			}
			const auto done = Scars::Mended(a_on, rank, (std::max)(25.0f, points));
			if (set.debugLog && done.Any() && (first || !held))
				logger::info("care: that was {}, {:.0f} point(s){} by {}, level {}", NameOf(effect), points, held ? " a second" : food ? " (food)" : "", from, skill);
			SayMended(who, rank, done);
		}

		// a healing potion, a healing spell, a follower's: all come as an effect that gives health back
		class HealSink : public RE::BSTEventSink<RE::TESMagicEffectApplyEvent>
		{
		public:
			static HealSink* Get()
			{
				static HealSink s;
				return &s;
			}
			RE::BSEventNotifyControl ProcessEvent(const RE::TESMagicEffectApplyEvent* a_event, RE::BSTEventSource<RE::TESMagicEffectApplyEvent>*) override
			{
				if (!a_event || !a_event->target || !Settings::Get().potions)
					return RE::BSEventNotifyControl::kContinue;
				const bool player = a_event->target->IsPlayerRef();
				if (!player && (!Settings::Get().others || !a_event->target->As<RE::Actor>()))
					return RE::BSEventNotifyControl::kContinue;
				auto* effect = RE::TESForm::LookupByID<RE::EffectSetting>(a_event->magicEffect);
				using E = RE::EffectArchetypes::ArchetypeID;
				if (player && effect && effect->data.archetype == E::kCurePoison) {  // 0.9.26: an antidote: on the poison in the wounds
					SKSE::GetTaskInterface()->AddTask([]() {
						static std::chrono::steady_clock::time_point last{};
						const auto                                   now = std::chrono::steady_clock::now();
						if (now - last < 1500ms)
							return;
						last = now;
						if (Scars::Antidote() > 0)
							Tell(T("The poison leaves your wounds", "Le poison quitte tes plaies"));
					});
					return RE::BSEventNotifyControl::kContinue;
				}
				if (!Heals(effect) || !Cause::Holds(effect->conditions, a_event->target.get(), a_event->caster.get()))
					return RE::BSEventNotifyControl::kContinue;
				SKSE::GetTaskInterface()->AddTask([on = a_event->target->GetFormID(), what = a_event->magicEffect, by = a_event->caster ? a_event->caster->GetFormID() : RE::FormID{ 0 }]() { Healed(on, what, by); });
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		// 0.9.58: the healing spells and scrolls cast, whoever casts them
		class CastSink : public RE::BSTEventSink<RE::TESSpellCastEvent>
		{
		public:
			static CastSink* Get()
			{
				static CastSink s;
				return &s;
			}
			RE::BSEventNotifyControl ProcessEvent(const RE::TESSpellCastEvent* a_event, RE::BSTEventSource<RE::TESSpellCastEvent>*) override
			{
				if (a_event && a_event->object && Settings::Get().potions)
					if (const auto* item = RE::TESForm::LookupByID<RE::MagicItem>(a_event->spell); item && !Swallowed(item))
						for (const auto* e : item->effects)
							if (e && Heals(e->baseEffect)) {
								Sipped(a_event->object->GetFormID(), a_event->spell);
								break;
							}
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		// 0.9.35: why a balm does nothing now, and what to do instead
		std::string NoBalm(bool a_back)
		{
			bool open = false, today = false, kept = false;
			for (auto& w : Scars::List()) {
				open = open || w.balm == Rules::No::kOpen;
				today = today || w.balm == Rules::No::kToday;
				kept = kept || w.balm == Rules::No::kKept;
			}
			std::string s = today ? T("Balm already used today: wait half a day", "Baume déjà mis aujourd'hui : attends une demi-journée") :
			                open  ? T("The wound is still open: bandage it. Balm works once it is a scab", "La plaie est encore ouverte : bande-la. Le baume sert une fois la croûte formée") :
			                kept  ? T("These scars are kept for life: no balm", "Ces cicatrices sont gardées à vie : pas de baume") :
			                        T("No scab or scar to treat", "Aucune croûte ni cicatrice à soigner");
			return a_back ? s + T(" (balm kept)", " (baume gardé)") : s;
		}

		// what was just eaten or drunk, and is gone from the bag already: on the worst wound. Told twice (the menu, the game): once only
		void Taken(RE::FormID a_what)
		{
			static RE::FormID                            was = 0;
			static std::chrono::steady_clock::time_point when{};
			const auto                                   now = std::chrono::steady_clock::now();
			if (a_what == was && now - when < 400ms)
				return;
			was = a_what;
			when = now;
			const auto it = std::ranges::find_if(g_known, [&](const Known& k) { return k.form->GetFormID() == a_what; });
			if (it == g_known.end())
				return;
			if (it->own && Busy())
				return GiveBack(*it);
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (const int left = it->balm || !player || player->IsInCombat() ? 0 : CountOf(*it); left > 0 && AskMany(*it, left + 1))
				return GiveBack(*it);  // 0.9.55: spent once they have answered
			if (const int done = Scars::Treat(Scars::Worst(it->balm), it->balm, it->power, it->brown)) {
				Say(done, it->balm, it->form->GetName());
				return;
			}
			// 0.9.11: said, not silent (0.9.10's test: honey eaten on open wounds, nothing seen, nothing in the log)
			logger::info("care: {} eaten, nothing it can treat now", it->form->GetName());
			if (it->own)
				GiveBack(*it);
			if (!it->balm && !Wrapped().empty())
				return ChooseUnwrap();
			Tell(it->balm ? NoBalm(it->own) : T("No wound to bandage", "Aucune plaie à bander"));
		}

		// a bandage chosen in the inventory: the game does nothing with such an object, we put it on
		void Chosen(RE::FormID a_what)
		{
			if (g_tools.contains(a_what))
				return ChooseUnwrap();
			const auto it = std::ranges::find_if(g_known, [&](const Known& k) { return k.form->GetFormID() == a_what; });
			auto*      player = RE::PlayerCharacter::GetSingleton();
			if (it == g_known.end() || !player || Busy())
				return;
			if (!it->balm && AskMany(*it, CountOf(*it)))
				return;
			const auto mark = Scars::Worst(it->balm);
			const int  done = mark ? Scars::Treat(mark, it->balm, it->power, it->brown) : 0;
			if (!done && !it->balm && !Wrapped().empty())
				return ChooseUnwrap();  // 0.9.34: all bandaged already: one to take off?
			if (!done)
				return Tell(it->balm ? NoBalm(false) : T("No wound to bandage", "Aucune plaie à bander"));
			player->RemoveItem(it->form, 1, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
			RE::PlaySound("ITMClothingUpSD");
			Say(done, it->balm, it->form->GetName());
			RE::SendUIMessage::SendInventoryUpdateMessage(player, it->form);
		}

		// the inventory tells the game which line was chosen ("ItemSelect"): mouse, keyboard and gamepad alike, SkyUI or not
		using Told = RE::FxDelegateHandler::CallbackFn;
		Told* g_select = nullptr;
		void  OnSelect(const RE::FxDelegateArgs& a_args)
		{
			RE::FormID what = 0;
			bool       eaten = false;
			if (auto* menu = static_cast<RE::InventoryMenu*>(a_args.GetHandler()); menu && Settings::Get().fromBag) {
				auto* list = menu->GetRuntimeData().itemList;
				auto* item = list ? list->GetSelectedItem() : nullptr;
				auto* object = item && item->data.objDesc ? item->data.objDesc->object : nullptr;
				if (object && (g_tools.contains(object->GetFormID()) || std::ranges::any_of(g_known, [&](const Known& k) { return k.form == object; }))) {
					what = object->GetFormID();
					eaten = object->Is(RE::FormType::AlchemyItem) || object->Is(RE::FormType::Ingredient);
				}
			}
			if (what && eaten)
				Sipped(0x14, what);  // 0.9.58: before the game eats it
			if (g_select)
				g_select(a_args);
			if (what)
				SKSE::GetTaskInterface()->AddTask([what, eaten]() { eaten ? Taken(what) : Chosen(what); });
		}
		struct Between : RE::FxDelegateHandler::CallbackProcessor
		{
			RE::FxDelegateHandler::CallbackProcessor* to = nullptr;
			void                                      Process(const RE::GString& a_name, Told* a_fn) override
			{
				if (std::string_view(a_name.c_str()) == "ItemSelect" && a_fn != OnSelect) {
					g_select = a_fn;
					a_fn = OnSelect;
				}
				to->Process(a_name, a_fn);
			}
		};
		struct AcceptHook
		{
			static void thunk(RE::InventoryMenu* a_this, RE::FxDelegateHandler::CallbackProcessor* a_to)
			{
				Between b;
				b.to = a_to;
				func(a_this, &b);
			}
			static inline REL::Relocation<decltype(thunk)> func;
		};

		// a poultice drunk from elsewhere (favourites, a hotkey): a potion of the list, not a food
		class UseSink : public RE::BSTEventSink<RE::TESEquipEvent>
		{
		public:
			static UseSink* Get()
			{
				static UseSink s;
				return &s;
			}
			RE::BSEventNotifyControl ProcessEvent(const RE::TESEquipEvent* a_event, RE::BSTEventSource<RE::TESEquipEvent>*) override
			{
				if (!a_event || !a_event->equipped || !a_event->actor)
					return RE::BSEventNotifyControl::kContinue;
				if (Swallowed(RE::TESForm::LookupByID<RE::MagicItem>(a_event->baseObject)))
					Sipped(a_event->actor->GetFormID(), a_event->baseObject);
				if (!a_event->actor->IsPlayerRef())
					return RE::BSEventNotifyControl::kContinue;
				const auto it = std::ranges::find_if(g_known, [&](const Known& k) { return k.form->GetFormID() == a_event->baseObject; });
				auto*      drunk = it != g_known.end() ? it->form->As<RE::AlchemyItem>() : nullptr;
				if (!drunk || drunk->IsFood())
					return RE::BSEventNotifyControl::kContinue;
				SKSE::GetTaskInterface()->AddTask([what = a_event->baseObject]() { Taken(what); });
				return RE::BSEventNotifyControl::kContinue;
			}
		};
	}

	namespace
	{
		// 0.9.36: at an alchemy table, the soothing plants mixed with one another only: a Healing Balm besides the potion; three of them: the
		// strong one. Read from what leaves the bag and what comes in it while the table is open: no hook, no recipe list to fight over
		class BrewSink : public RE::BSTEventSink<RE::TESContainerChangedEvent>
		{
		public:
			static BrewSink* Get()
			{
				static BrewSink s;
				return &s;
			}
			RE::BSEventNotifyControl ProcessEvent(const RE::TESContainerChangedEvent* a_event, RE::BSTEventSource<RE::TESContainerChangedEvent>*) override
			{
				if (!a_event || (a_event->oldContainer != 0x14 && a_event->newContainer != 0x14) || (a_event->oldContainer && a_event->newContainer))
					return RE::BSEventNotifyControl::kContinue;
				auto* ui = RE::UI::GetSingleton();
				if (!ui || !ui->IsMenuOpen(RE::CraftingMenu::MENU_NAME))
					return RE::BSEventNotifyControl::kContinue;
				const auto* what = RE::TESForm::LookupByID(a_event->baseObj);
				const int   n = std::abs(a_event->itemCount);
				const bool  used = a_event->oldContainer == 0x14 && what && what->Is(RE::FormType::Ingredient);
				const bool  brewed = a_event->newContainer == 0x14 && what && what->Is(RE::FormType::AlchemyItem) && a_event->baseObj >= 0xFF000000;  // a potion of the player's own
				if (!used && !brewed)
					return RE::BSEventNotifyControl::kContinue;
				std::scoped_lock l(lock);
				if (used)
					mix[a_event->baseObj] += n;
				made = made || brewed;
				if (!std::exchange(asked, true))
					SKSE::GetTaskInterface()->AddTask([]() { Get()->Judge(); });
				return RE::BSEventNotifyControl::kContinue;
			}

		private:
			void Judge()  // main thread, after the whole mix was told
			{
				std::map<RE::FormID, int> m;
				bool                      ok = false;
				{
					std::scoped_lock l(lock);
					m.swap(mix);
					ok = std::exchange(made, false);
					asked = false;
				}
				if (!ok || m.size() < 2 || std::ranges::any_of(m, [](auto& x) { return !g_soothing.contains(x.first); }))
					return;
				auto* data = RE::TESDataHandler::GetSingleton();
				auto* player = RE::PlayerCharacter::GetSingleton();
				auto* form = data ? data->LookupForm(m.size() > 2 ? 0x807 : 0x806, kOwnPlugin) : nullptr;
				auto* balm = form ? form->As<RE::TESBoundObject>() : nullptr;
				if (!balm || !player)
					return;  // without the Care add-on there is no such object
				const int n = (std::max)(1, std::ranges::min_element(m, {}, [](auto& x) { return x.second; })->second);
				player->AddObjectToContainer(balm, nullptr, n, nullptr);
				logger::info("care: {} soothing ingredients mixed: {} x{}", m.size(), balm->GetName(), n);
				Tell(std::format("{}: {}{}", T("The mix also gives", "Le mélange donne aussi"), balm->GetName(), n > 1 ? std::format(" ({})", n) : ""));
			}
			std::mutex                lock;
			std::map<RE::FormID, int> mix;
			bool                      made = false, asked = false;
		};
	}

	void Each()
	{
		auto* ui = RE::UI::GetSingleton();
		if (g_holds.empty() || (ui && ui->GameIsPaused()))
			return;
		const auto        now = std::chrono::steady_clock::now();
		std::vector<Hold> works;  // Healed() may add to g_holds
		for (auto& h : g_holds)
			if (auto* who = RE::TESForm::LookupByID<RE::Actor>(h.on); who && AtWork(who, h.what)) {
				h.seen = now;
				works.push_back(h);
			}
		std::erase_if(g_holds, [&](const Hold& h) { return now - h.seen > 2500ms; });  // told of just now, the game may not have put it on yet
		for (const auto& h : works)
			Healed(h.on, h.what, h.by);
	}

	void Others()
	{
		using Clock = std::chrono::steady_clock;
		static std::unordered_map<RE::FormID, Clock::time_point> next;
		auto* ui = RE::UI::GetSingleton();
		if (!Settings::Get().othersTreat || g_known.empty() || (ui && ui->GameIsPaused()))
			return;
		const auto now = Clock::now();
		const auto near_ = Scars::Wounded();
		if (next.size() > 256)
			next.clear();
		for (const auto id : near_) {
			auto* who = RE::TESForm::LookupByID<RE::Actor>(id);
			if (!who || !who->Is3DLoaded() || who->IsDead() || who->IsChild())
				continue;
			const auto [it, first] = next.try_emplace(id, now + 10s + std::chrono::seconds(id % 10));  // not all at the same time
			if (who->IsInCombat()) {
				it->second = now + 10s + std::chrono::seconds(id % 10);  // a moment to breathe after a fight
				continue;
			}
			if (first || now < it->second)
				continue;
			const auto* state = who->AsActorState();
			// 0.9.55: nor while they are down, stagger or are held by the physics (Skyrim Delirium: it keeps "staggered" on while it holds them up)
			if (who->IsMoving() || state->IsWeaponDrawn() || state->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal || state->IsBleedingOut() ||
				state->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal || state->IsStaggered() || who->IsInRagdollState())
				continue;  // later, when they stand still
			it->second = now + 20s;
			const auto has = who->GetInventoryCounts([](RE::TESBoundObject& o) { return std::ranges::any_of(g_known, [&](const Known& k) { return k.form == &o; }); });
			for (const bool balm : { false, true }) {
				const auto mark = Scars::WorstOf(id, balm);
				const auto with = mark ? std::ranges::find_if(g_known, [&](const Known& k) {
					const auto f = has.find(k.form);
					return k.balm == balm && f != has.end() && f->second > 0;
				}) : g_known.end();
				if (with == g_known.end() || !Scars::TreatOther(id, mark, balm, with->power, with->brown))
					continue;
				who->RemoveItem(with->form, 1, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
				logger::info("care: {} ({:08X}) uses {} on scar {}", who->GetName(), id, with->form->GetName(), mark);
				if (who->IsPlayerTeammate())
					Tell(std::format("{} {}", who->GetName(), balm ? T("spreads a balm on a scar", "met du baume sur une marque") : T("bandages a wound", "bande une plaie")));
				return;  // one at a time
			}
		}
	}

	// 0.9.41: the player treats a follower's wound with what the player carries
	void TreatFollower(RE::FormID a_who, std::uint32_t a_mark, bool a_balm)
	{
		auto*       player = RE::PlayerCharacter::GetSingleton();
		auto*       who = RE::TESForm::LookupByID<RE::Actor>(a_who);
		const auto* with = First(a_balm);
		if (Busy() || !who || !player)
			return;
		if (!with) {
			Tell(a_balm ? T("No balm on you", "Pas de baume sur toi") : T("No bandage on you", "Pas de bandage sur toi"));
			return;
		}
		if (who->GetPosition().GetDistance(player->GetPosition()) > 400.0f) {
			Tell(std::format("{} {}", who->GetDisplayFullName(), T("is too far: come closer", "est trop loin : approche-toi")));
			return;
		}
		if (!Scars::TreatOther(a_who, a_mark, a_balm, with->power, with->brown)) {
			Tell(T("Nothing to do on that one now", "Rien à faire sur celle-là pour l'instant"));
			return;
		}
		player->RemoveItem(with->form, 1, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
		RE::PlaySound(a_balm ? "ITMPotionUse" : "ITMClothingUpSD");
		Tell(std::format("{} {} ({})", a_balm ? T("You spread a balm on", "Tu mets du baume sur") : T("You bandage", "Tu bandes"), who->GetDisplayFullName(), with->form->GetName()));
		logger::info("care: the player treats {:08X}'s scar {} with {}", a_who, a_mark, with->form->GetName());
		Count();
	}

	void Translate() { NameObjects(); }

	void Connect()
	{
		Read();
		Translate();
		LearnHealers();
		REL::Relocation<std::uintptr_t> vtbl{ RE::InventoryMenu::VTABLE[0] };
		AcceptHook::func = vtbl.write_vfunc(0x1, AcceptHook::thunk);
		if (auto* events = RE::ScriptEventSourceHolder::GetSingleton()) {
			events->AddEventSink<RE::TESMagicEffectApplyEvent>(HealSink::Get());
			events->AddEventSink<RE::TESEquipEvent>(UseSink::Get());
			events->AddEventSink<RE::TESSpellCastEvent>(CastSink::Get());
			if (!g_soothing.empty())
				events->AddEventSink<RE::TESContainerChangedEvent>(BrewSink::Get());
		}
	}

	void Worst()
	{
		if (Busy())
			return;
		const auto wound = Scars::Worst(false), mark = Scars::Worst(true);
		if (Use(wound, false) || Use(mark, true))
			return;
		Tell(!wound && !mark ? T("Nothing to treat now", "Rien à soigner pour l'instant") : T("No bandage or balm for it (linen wrap, honey, troll fat...)", "Ni bandage ni baume (toile de lin, miel, graisse de troll...)"));
	}

	bool AnyBrown() { return std::ranges::any_of(g_known, &Known::brown); }

	void BandageAll() { BandageWith(0, true); }

	void Treat(std::uint32_t a_mark, bool a_balm)
	{
		if (!Busy() && !Use(a_mark, a_balm))
			Tell(a_balm ? T("No balm, or not on this one now", "Pas de baume, ou pas sur celle-ci maintenant") : T("No bandage, or not on this one now", "Pas de bandage, ou pas sur celle-ci maintenant"));
	}

	void Unwrap(std::uint32_t a_mark)
	{
		if (Busy())
			return;
		const int done = Scars::Unbandage(a_mark);
		if (!done)
			return Tell(T("No bandage to take off", "Aucun bandage à retirer"));
		RE::PlaySound("ITMClothingDownSD");
		Tell(done == 2 ? T("Bandage off: the wound is still open", "Bandage retiré : la plaie est encore ouverte") : T("Bandage off: it has closed to a scab", "Bandage retiré : la plaie a formé une croûte"));
	}

	namespace
	{
		// 0.9.43: the wounds are listed in the text, the buttons are their numbers (seen in game: eight long buttons in one line went past
		// both sides of the screen). Five to a page, the worst first
		void AskUnwrap(std::size_t a_from)
		{
			if (Busy())
				return;
			const auto list = Wrapped();
			if (list.empty())
				return Tell(T("No bandage to take off", "Aucun bandage à retirer"));
			constexpr std::size_t kPage = 5;
			if (a_from >= list.size())
				a_from = 0;
			const std::size_t          to = (std::min)(a_from + kPage, list.size());
			std::vector<std::uint32_t> ids;
			RE::BSTArray<RE::BSString> buttons;
			const auto                 add = [&](std::uint32_t a_id, const std::string& a_text) { ids.push_back(a_id); buttons.push_back(RE::BSString(a_text.c_str())); };
			std::string                text = T("Which bandage do you take off?\nA wound still open will hurt again.\n", "Quel bandage retirer ?\nUne plaie encore ouverte refera mal.\n");
			for (std::size_t i = a_from; i < to; ++i) {
				text += std::format("\n{}. {}{}", i + 1, Named(list[i]), list[i].soiled >= Rules::kFoul ? T(" (foul: change it)", " (sale : à changer)") : "");
				add(list[i].id, std::to_string(i + 1));
			}
			if (list.size() > kPage)
				add(kMore, T("More", "Suite"));
			if (list.size() > 1)
				add(0, T("All", "Tous"));
			buttons.push_back(RE::BSString(T("None", "Aucun")));
			RE::BSString                                 body(text.c_str());
			RE::BSTSmartPointer<RE::IMessageBoxCallback> then(new UnwrapBox(std::move(ids), to));
			RE::MessageBoxMenu::Create(body, then, 0, 0, 10, buttons);
		}
	}

	void ChooseUnwrap() { AskUnwrap(0); }

	void GiveForTest()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player)
			return;
		const auto two = [&](auto a_which) {
			if (const auto it = std::ranges::find_if(g_known, a_which); it != g_known.end()) {
				player->AddObjectToContainer(it->form, nullptr, 2, nullptr);
				RE::SendUIMessage::SendInventoryUpdateMessage(player, it->form);
			}
		};
		two([](const Known& k) { return !k.balm && !k.brown; });
		two([](const Known& k) { return k.brown; });  // 0.9.60, with the add-on
		two([](const Known& k) { return k.balm; });
		if (!g_tools.empty())
			if (auto* tool = RE::TESForm::LookupByID<RE::TESBoundObject>(*g_tools.rbegin()))
				player->AddObjectToContainer(tool, nullptr, 1, nullptr);
		SKSE::GetTaskInterface()->AddTask(Count);
	}

	std::vector<Object> Carried()
	{
		static std::atomic<std::int64_t> last{ 0 };
		const auto                       now = std::chrono::steady_clock::now().time_since_epoch() / 1s;
		if (last.exchange(now) != now)
			SKSE::GetTaskInterface()->AddTask(Count);
		std::scoped_lock l(g_lock);
		return g_carried;
	}
}

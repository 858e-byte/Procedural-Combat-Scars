// Procedural Combat Scars - the in-game menu (SKSE Menu Framework, optional: without it, the keys and the INI do the same)
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The menu draws on the render thread: it only reads copies (Scars::List) and hands every action to the main thread.
#include "Menu.h"

#include "Care.h"
#include "Dirt.h"
#include "FormsRules.h"
#include "Healer.h"
#include "MalusApply.h"
#include "Render.h"
#include "Rules.h"
#include "Remarks.h"
#include "Scars.h"
#include "Settings.h"
#include "ShaderHook.h"
#include "Words.h"

#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#include <filesystem>
#include <optional>
#pragma warning(push, 0)
#include "SKSEMenuFramework/SKSEMenuFramework.h"
#pragma warning(pop)
#include "Fit.h"

namespace PCS::Menu
{
	namespace
	{
		namespace UI = Fit;  // ImGui, its items made to fit the window

		using Words::T;
		using Words::With;

		template <class F>
		void Do(F&& f)
		{
			SKSE::GetTaskInterface()->AddTask(std::forward<F>(f));
		}

		const char* AgeName(float a_age)
		{
			switch (std::clamp(static_cast<int>(a_age + 0.5f), 0, 3)) {
			case 0: return T("fresh", "fraîche");
			case 1: return T("scab", "croûte");
			case 2: return T("pink", "rose");
			default: return T("healed", "guérie");
			}
		}

		std::string Story(const Scars::View& v);  // 0.9.41, below

		void __stdcall RenderScars()
		{
			Settings::KeepChanges();
			if (ShaderHook::CacheKept())
				UI::TextColored(UI::ImVec4{ 0.95f, 0.55f, 0.25f, 1.0f }, "%s",
					T("No scar can show: clear Community Shaders' shader cache, then restart the game", "Aucune cicatrice visible : vide le cache de shaders de Community Shaders, puis relance le jeu"));
			else if (!ShaderHook::Installed())
				UI::TextColored(UI::ImVec4{ 0.95f, 0.35f, 0.3f, 1.0f }, "%s", T("Community Shaders is needed to show scars", "Community Shaders est nécessaire pour voir les cicatrices"));

			UI::SeparatorText(T("Make a test scar (bare skin)", "Poser une cicatrice d'essai (peau nue)"));
			const UI::Grid places(Scars::kPlaces, 2, 290.0f, [](int i) { return Scars::PlaceName(i); });
			for (int i = 0; i < Scars::kPlaces; ++i) {
				UI::PushID(i);
				if (places.Button(i, Scars::PlaceName(i)))
					Do([i]() { Scars::Make(i); });
				UI::PopID();
			}

			UI::SeparatorText(T("Take a test blow (strong, from the front)", "Recevoir un coup d'essai (fort, de face)"));
			static int where = Rules::kAnywhere;
			for (int i = 0; i < Rules::kParts; ++i) {
				if (i)
					UI::SameLine();
				if (UI::RadioButton(T(Rules::kPartNames[i].en, Rules::kPartNames[i].fr), where == i))
					where = i;
			}
			static bool  aimed = false;
			static float angle = 45.0f;
			UI::Checkbox(T("choose its angle", "choisir son angle"), &aimed);
			if (aimed)
				UI::SliderFloat(T("Angle (0 level, 90 upright)", "Angle (0 couché, 90 debout)"), &angle, -90.0f, 90.0f, "%.0f");
			const UI::Grid blows(Rules::kWeapons, 4, 140.0f, [](int i) { return T(Rules::kNames[i].en, Rules::kNames[i].fr); });
			for (int i = 0; i < Rules::kWeapons; ++i) {
				UI::PushID(100 + i);
				if (blows.Button(i, T(Rules::kNames[i].en, Rules::kNames[i].fr)))
					Do([i, part = where, a = aimed ? angle : 1000.0f]() { Scars::TestBlow(i, part, a); });
				UI::PopID();
			}

			UI::SeparatorText(T("Take a test spell (strong, from the front)", "Recevoir un sort d'essai (fort, de face)"));
			static bool large = false, onHead = false;
			UI::Checkbox(T("on the head (spells and gore)", "sur la tête (sorts et gore)"), &onHead);
			UI::Checkbox(T("large (a whole side, a cloud)", "grande zone (tout un côté, un nuage)"), &large);
			const UI::Grid spells(Magic::kFamilies, 4, 140.0f, [](int i) { return T(Magic::kInfo[i].en, Magic::kInfo[i].fr); });
			for (int i = 0; i < Magic::kFamilies; ++i) {
				UI::PushID(200 + i);
				if (spells.Button(i, T(Magic::kInfo[i].en, Magic::kInfo[i].fr)))
					Do([i, big = large, head = onHead]() { Scars::TestSpell(i, big, head); });
				UI::PopID();
			}

			UI::SeparatorText(T("Gore", "Gore"));
			const char* gore[]{ T("torn skin", "peau arrachée"), T("to the bone", "jusqu'à l'os"), T("split face", "visage fendu"), T("split ear", "oreille fendue"), T("flesh torn out", "chair arrachée"),
				T("flap of skin", "lambeau de peau"), T("muscle bare", "muscle à nu"), T("skin torn off (belly)", "écorché (ventre)"), T("face torn", "visage arraché") };
			const UI::Grid gores(9, 4, 140.0f, [&](int i) { return gore[i]; });
			for (int i = 0; i < 9; ++i) {
				UI::PushID(300 + i);
				if (gores.Button(i, gore[i]))
					Do([i, head = onHead]() { Scars::TestGore(i, head); });
				UI::PopID();
			}

			UI::SeparatorText(T("More wounds (0.9.8)", "Nouvelles plaies (0.9.8)"));
			const UI::Grid mores(static_cast<int>(Rules::kOldScars - Rules::kMoreFirst), 4, 175.0f, [](int i) { return T(Rules::kMoreNames[i].en, Rules::kMoreNames[i].fr); });
			for (std::uint32_t k = Rules::kMoreFirst; k < Rules::kOldScars; ++k) {  // old scars are not a blow
				UI::PushID(static_cast<int>(600 + k));
				if (mores.Button(static_cast<int>(k - Rules::kMoreFirst), T(Rules::kMoreNames[k - Rules::kMoreFirst].en, Rules::kMoreNames[k - Rules::kMoreFirst].fr)))
					Do([k]() { Scars::TestMore(k); });
				UI::PopID();
			}

			UI::SeparatorText(T("The 120 shapes of Plaies120 (0.9.9)", "Les 120 modèles de Plaies120 (0.9.9)"));
			static int form = 0;
			UI::SliderInt(T("Shape", "Modèle"), &form, 0, static_cast<int>(Forms::kModels) - 1);
			UI::SameLine();
			UI::TextDisabled("%s %s", Forms::kAll[form].key, T(Forms::kEnglish[form], Forms::kAll[form].name));
			if (UI::Button(T("Try this one", "Essayer celui-ci"), UI::ImVec2{ 175.0f, 0.0f }))
				Do([f = form]() { Scars::TestMore(Forms::kFirst + static_cast<std::uint32_t>(f)); });

			UI::SeparatorText(T("Face", "Visage"));
			const UI::Grid faces(Rules::kFaceWounds, 4, 175.0f, [](int i) { return T(Rules::kFace[i].name.en, Rules::kFace[i].name.fr); });
			for (int i = 0; i < Rules::kFaceWounds; ++i) {
				UI::PushID(400 + i);
				if (faces.Button(i, T(Rules::kFace[i].name.en, Rules::kFace[i].name.fr)))
					Do([i]() { Scars::TestFace(i); });
				UI::PopID();
			}

			const auto list = Scars::List();
			UI::SeparatorText(std::format("{} ({} / {})", T("The scars", "Les cicatrices"), list.size(), Settings::Get().most).c_str());
			if (list.empty()) {
				UI::TextDisabled("%s", T("None yet", "Aucune pour l'instant"));
				return;
			}
			static float all = 0.0f;
			if (UI::SliderFloat(T("Age of all", "Âge de toutes"), &all, 0.0f, 3.0f, AgeName(all)))
				Do([a = all]() { Scars::SetAge(0, a); });
			if (UI::Button(T("Remove all", "Tout effacer")))
				Do([]() { Scars::Remove(0); });
			UI::Separator();
			const char* levels[]{ T("light", "légère"), T("serious", "sérieuse"), T("deep", "profonde") };
			for (auto& v : list) {
				UI::PushID(static_cast<int>(v.id) + 1000);
				const std::string what = v.family >= 0 && v.family < Magic::kFamilies ? std::format("{} {}", T("Spell:", "Sort :"), T(Magic::kInfo[v.family].en, Magic::kInfo[v.family].fr)) :
				                         v.weapon >= 0 && v.weapon < Rules::kWeapons ? std::format("{} {}", T("Blow:", "Coup :"), T(Rules::kNames[v.weapon].en, Rules::kNames[v.weapon].fr)) :
				                                                                     std::string(Scars::PlaceName(v.place));
				const char* worse = v.shape == Rules::kTorn ? T(", torn", ", peau arrachée") : v.shape == Rules::kBone ? T(", to the bone", ", jusqu'à l'os") :
				                    v.shape == Rules::kGouge ? T(", flesh torn out", ", chair arrachée") : v.shape == Rules::kFlap ? T(", flap of skin", ", lambeau de peau") :
				                    v.shape == Rules::kMuscle ? T(", muscle bare", ", muscle à nu") : v.shape == Rules::kFlayed ? T(", skin torn off", ", écorché") :
				                    v.shape == Rules::kFaceTorn ? T(", face torn", ", visage arraché") :
				                    v.shape == Rules::kEar ? T(", split ear", ", oreille fendue") : v.shape == Rules::kSplit ? (v.head ? T(", split", ", fendu") : v.age < 1.5f ? T(", open wound", ", plaie ouverte") : "") : "";
				const std::string more = Rules::IsMore(v.shape) ? std::string(", ") + T(Rules::kMoreNames[v.shape - Rules::kMoreFirst].en, Rules::kMoreNames[v.shape - Rules::kMoreFirst].fr) :
				                         Forms::Is(v.shape)   ? std::string(", ") + T(Forms::English(v.shape), Forms::Name(v.shape)) : std::string();
				if (Looks::Is(v.shape))  // 0.9.53: another plugin's
					UI::Text("%s", (Looks::All().There(v.shape) ? Looks::All().Name(v.shape, Scars::French()) : std::string(T("a mark whose mod is not there", "une marque dont le mod n'est plus là"))).c_str());
				else
					UI::Text("%s%s%s", what.c_str(), worse, more.c_str());
				UI::SameLine();
				UI::TextDisabled("(%s%s, %s%s)", v.head ? T("head, ", "tête, ") : "", levels[(std::min)(v.level, 2u)], v.stays ? T("stays", "reste") : T("will fade", "s'effacera"),
					v.skins ? "" : T(", covered now", ", couverte en ce moment"));
				// 0.9.41: its story, when it is known (made by 0.9.41 or later)
				if (const auto story = Story(v); !story.empty())
					UI::TextDisabled("%s", story.c_str());
				float age = v.age;
				if (UI::SliderFloat("##age", &age, 0.0f, 3.0f, AgeName(age)))
					Do([id = v.id, age]() { Scars::SetAge(id, age); });
				if (UI::RadioButton(T("by the wound", "selon la blessure"), v.fate == Rules::kByRule))
					Do([id = v.id]() { Scars::SetFate(id, Rules::kByRule); });
				UI::SameLine();
				if (UI::RadioButton(T("keep for life", "garder à vie"), v.fate == Rules::kKeep))
					Do([id = v.id]() { Scars::SetFate(id, Rules::kKeep); });
				UI::SameLine();
				if (UI::RadioButton(T("let it fade", "laisser s'effacer"), v.fate == Rules::kLetGo))
					Do([id = v.id]() { Scars::SetFate(id, Rules::kLetGo); });
				UI::SameLine();
				if (UI::Button(T("Remove", "Effacer")))
					Do([id = v.id]() { Scars::Remove(id); });
				UI::Separator();
				UI::PopID();
			}
		}

		// 0.9.41: a mark's story in a line: "Bandit Chief, Steel Sword, Fort Neugrad, 12 Last Seed"
		std::string Story(const Scars::View& v)
		{
			std::string out;
			for (auto* part : { &v.by, &v.with, &v.where, &v.when })
				if (!part->empty())
					out += (out.empty() ? "" : ", ") + *part;
			if (v.bane)
				out += (out.empty() ? "" : " - ") + std::string(T("its bane: heals as a human's", "sa faiblesse : guérit comme chez un humain"));
			return out;
		}
		// 0.9.41: what came of a blow, told plainly (Scars.cpp says it for the log)
		std::string Plain(const Scars::Blow& b)
		{
			const auto& w = b.why;
			const auto  has = [&](const char* a) { return w.find(a) != std::string::npos; };
			const auto  quoted = [&]() {
				const auto a = w.find('\''), z = a == std::string::npos ? a : w.find('\'', a + 1);
				return z == std::string::npos ? std::string() : w.substr(a + 1, z - a - 1);
			};
			const char* levels[]{ T("light", "légère"), T("serious", "sérieuse"), T("deep", "profonde") };
			if (w.empty())
				return T("nothing said (not a body that takes scars?)", "rien de dit (pas un corps qui prend des cicatrices ?)");
			if (b.made && has("opened again"))
				return T("a scab opened again", "une croûte s'est rouverte");
			if (b.made && has("gets worse"))
				return w.starts_with("bruise") ? T("a bruise got worse", "un bleu s'est aggravé") : T("a wound got worse", "une plaie s'est aggravée");
			if (b.made)
				return std::format("{} {}{}{}", T("a mark:", "une marque :"), levels[(std::min)(b.level, 2u)], b.part > 0 ? ", " : "", b.part > 0 ? T(Rules::kPartNames[b.part].en, Rules::kPartNames[b.part].fr) : "");
			if (has("by luck"))
				return T("no mark, by luck (a weak blow leaves one less often)", "pas de marque, par chance (un coup faible en laisse moins souvent)");
			if (has("only bosses"))  // 0.9.47
				return T("only bosses and much stronger enemies wound you (page Who and where)", "seuls les boss et les ennemis bien plus forts te blessent (page Qui et où)");
			if (has("off in the settings") || has("are off"))
				return T("that kind of wound is off in the settings", "ce type de plaie est coupé dans les réglages");
			if (has("too soon"))
				return T("too soon after the last mark", "trop tôt après la dernière marque");
			if (has("too small"))
				return T("the skin there is too small", "la peau est trop petite à cet endroit");
			if (has("no room"))
				return T("no room left: the marks already there matter more", "plus de place : les marques déjà là comptent plus");
			if (has("stopped by"))
				return std::format("{} '{}'", T("stopped by what you wear:", "arrêté par ce que tu portes :"), quoted());
			if (has("helmet"))
				return T("a helmet covers the only skin shown", "un casque couvre la seule peau visible");
			if (has("armour covers") || has("armour took"))
				return T("the armour covers that side", "l'armure couvre ce côté");
			if (has("no bare skin") || has("no bare head") || has("no skin on that side") || has("not on the skin"))
				return T("no bare skin where it struck", "pas de peau nue là où le coup a porté");
			if (has("ear"))
				return T("that ear is split already", "cette oreille est déjà fendue");
			if (has("face"))
				return T("that wound of the face is there already", "cette plaie du visage est déjà là");
			return w;
		}
		void __stdcall RenderBlows()
		{
			Settings::KeepChanges();
			const auto list = Scars::Blows();
			UI::TextDisabled("%s", T("The last blows and spells on you, the newest first, and what came of each", "Les derniers coups et sorts reçus, le plus récent en haut, et ce qu'ils ont laissé"));
			if (list.empty()) {
				UI::TextDisabled("%s", T("None since the game was loaded", "Aucun depuis le chargement de la partie"));
				return;
			}
			for (auto& b : list) {
				UI::Separator();
				UI::Text("%s  %s%s%s", b.at.c_str(), b.by.empty() ? T("someone", "quelqu'un") : b.by.c_str(), b.with.empty() ? "" : ", ", b.with.c_str());
				UI::SameLine();
				UI::TextDisabled("(%s %.0f%%)", T("took", "a pris"), b.hurt * 100.0f);
				UI::Text("  -> %s", Plain(b).c_str());
			}
		}

		const char* Why(Rules::No a_no)
		{
			switch (a_no) {
			case Rules::No::kBruise: return T("a bruise", "un simple bleu");
			case Rules::No::kClosed: return T("closed already", "déjà refermée");
			case Rules::No::kAlready: return T("bandaged", "déjà bandée");
			case Rules::No::kOpen: return T("still open", "encore ouverte");
			case Rules::No::kKept: return T("kept for life", "gardée à vie");
			case Rules::No::kToday: return T("later today", "plus tard dans la journée");
			default: return "";
			}
		}

		void __stdcall RenderCare()
		{
			Settings::KeepChanges();
			const auto have = Care::Carried();
			UI::SeparatorText(T("What you carry", "Ce que tu as sur toi"));
			int bandages = 0, balms = 0;
			for (auto& o : have) {
				UI::Text("%s: %d (%s)", o.name.c_str(), o.count, o.balm ? T("balm", "baume") : T("bandage", "bandage"));
				(o.balm ? balms : bandages) += o.count;
			}
			if (have.empty())
				UI::TextDisabled("%s", T("Nothing. Look for linen wraps, honey, troll fat, blue mountain flowers, wheat", "Rien. Cherche de la toile de lin, du miel, de la graisse de troll, des fleurs de montagne bleues, du blé"));
			UI::TextDisabled("%s", T("No need to come here: in your inventory, choose a linen wrap to bandage the worst wound, or eat a balm. Here you can choose which wound.", "Pas besoin de venir ici : dans ton inventaire, choisis une toile de lin pour bander la pire plaie, ou mange un baume. Ici, tu peux choisir quelle plaie."));
			const auto list = Scars::List();
			if (const int need = static_cast<int>(std::ranges::count(list, Rules::No::kFine, &Scars::View::bandage)); need > 1 && bandages > 1)  // 0.9.55
				if (UI::Button(With(T("Bandage {} wounds of {}, the worst first", "Bander {} plaies sur {}, les pires d'abord"), { (std::min)(bandages, need), need }).c_str(), UI::ImVec2{ 0.0f, 0.0f }))
					Do([]() { Care::BandageAll(); });
			if (UI::Button(T("Treat the worst one", "Soigner la pire"), UI::ImVec2{ 290.0f, 0.0f }))
				Do([]() { Care::Worst(); });
			UI::SameLine();
			if (UI::Button(T("To try: bandages, balms, scissors", "Essai : bandages, baumes, ciseaux"), UI::ImVec2{ 0.0f, 0.0f }))
				Do([]() { Care::GiveForTest(); });
			UI::TextDisabled("%s", T("A balm goes on a scab or a mark (not an open wound), once every half day of the game.", "Un baume se met sur une croûte ou une marque (pas sur une plaie ouverte), une fois par demi-journée de jeu."));
			// 0.9.41: a healer near
			if (const auto offer = Healer::Now(); offer.who) {
				UI::SeparatorText(std::format("{} ({} {})", offer.name, offer.gold, T("gold on you", "or sur toi")).c_str());
				if (!offer.wounds && !offer.scars)
					UI::TextDisabled("%s", T("Nothing for a healer to do now", "Rien à faire pour un soigneur en ce moment"));
				if (offer.wounds && UI::Button(std::format("{} {} : {} {}", T("Clean and bandage my wounds", "Nettoyer et bander mes plaies"), offer.wounds, offer.woundsPrice, T("gold", "or")).c_str(), UI::ImVec2{ 0.0f, 0.0f }))
					Do([]() { Healer::Tend(false); });
				if (offer.scars && UI::Button(std::format("{} {} : {} {}", T("Treat my scars", "Soigner mes cicatrices"), offer.scars, offer.scarsPrice, T("gold", "or")).c_str(), UI::ImVec2{ 0.0f, 0.0f }))
					Do([]() { Healer::Tend(true); });
			}

			UI::SeparatorText(std::format("{} ({})", T("Your wounds", "Tes blessures"), list.size()).c_str());
			if (list.empty())
				UI::TextDisabled("%s", T("None", "Aucune"));
			if (const auto now = Dirt::Now(); now == Dirt::State::kFull)  // 0.9.52
				UI::TextDisabled("%s", T("A wound made you ill: no other infection until it is cured (how many at the same time: Settings, Infection)", "Une plaie t'a rendu malade : pas d'autre infection avant la guérison (combien en même temps : Réglages, Infection)"));
			else if (now == Dirt::State::kImmune)
				UI::TextDisabled("%s", T("You resist diseases fully: no wound can get infected", "Tu résistes totalement aux maladies : aucune plaie ne peut s'infecter"));
			const char* levels[]{ T("light", "légère"), T("serious", "sérieuse"), T("deep", "profonde") };
			for (auto& v : list) {
				UI::PushID(static_cast<int>(v.id) + 5000);
				const char* by = v.family >= 0 && v.family < Magic::kFamilies ? T(Magic::kInfo[v.family].en, Magic::kInfo[v.family].fr) : v.weapon >= 0 && v.weapon < Rules::kWeapons ? T(Rules::kNames[v.weapon].en, Rules::kNames[v.weapon].fr) : "-";
				const auto& at = Rules::kPartNames[std::clamp(v.part, 0, Rules::kParts - 1)];
				UI::Text("%s, %s: %s, %s", T(at.en, at.fr), by, levels[(std::min)(v.level, 2u)], AgeName(v.age));
				if (v.care > 0.0f) {
					UI::SameLine();
					UI::TextDisabled("(%s %.0f%%)", T("faded", "atténuée à"), v.care * 100.0f);
				}
				if (v.infection > 0.0f) {
					UI::SameLine();
					UI::TextDisabled("(%s %.1f%%)", T("infection, a day:", "infection, par jour :"), v.infection * 100.0f);
				}
				if (v.bandaged && v.age < 1.95f) {  // 0.9.41: a bandage gets dirty, a step a day
					const char* dirt[]{ T("bandage clean", "bandage propre"), T("bandage a day old", "bandage d'un jour"), T("bandage dirty", "bandage sale"), T("bandage foul: change it", "bandage souillé : à changer") };
					UI::SameLine();
					UI::TextDisabled("(%s)", dirt[std::clamp(static_cast<int>(v.soiled), 0, 3)]);
				}
				if (v.unwrap) {  // 0.9.34
					if (UI::Button(T("Take the bandage off", "Retirer le bandage"), UI::ImVec2{ 175.0f, 0.0f }))
						Do([id = v.id]() { Care::Unwrap(id); });
					if (v.soiled >= Rules::kFoul && bandages) {  // 0.9.41: a clean one in its place
						UI::SameLine();
						if (UI::Button(T("Change the bandage", "Changer le bandage"), UI::ImVec2{ 175.0f, 0.0f }))
							Do([id = v.id]() { Care::Treat(id, false); });
					}
				} else if (v.bandage != Rules::No::kFine)
					UI::TextDisabled("%s: %s", T("Bandage", "Bandage"), Why(v.bandage));
				else if (!bandages)
					UI::TextDisabled("%s", T("Bandage: you have none", "Bandage : tu n'en as pas"));
				else if (UI::Button(T("Put a bandage on", "Bander"), UI::ImVec2{ 175.0f, 0.0f }))  // 0.9.60: not the object's own word, for the translations
					Do([id = v.id]() { Care::Treat(id, false); });
				UI::SameLine();
				if (v.balm != Rules::No::kFine)
					UI::TextDisabled("%s: %s", T("Balm", "Baume"), Why(v.balm));
				else if (!balms)
					UI::TextDisabled("%s", T("Balm: you have none", "Baume : tu n'en as pas"));
				else if (UI::Button(T("Put a balm on", "Mettre un baume"), UI::ImVec2{ 175.0f, 0.0f }))
					Do([id = v.id]() { Care::Treat(id, true); });
				UI::Separator();
				UI::PopID();
			}
			// 0.9.41: the followers near: their wounds, treated with what you carry
			for (const auto& t : Scars::Followers()) {
				UI::SeparatorText(std::format("{} ({})", t.name, t.wounds.size()).c_str());
				for (auto& v : t.wounds) {
					if (v.age >= 2.0f && v.balm != Rules::No::kFine)
						continue;  // a healed scar with nothing to do
					UI::PushID(static_cast<int>(t.id ^ (v.id * 2654435761u)));
					const auto& at = Rules::kPartNames[std::clamp(v.part, 0, Rules::kParts - 1)];
					UI::Text("%s: %s, %s%s", T(at.en, at.fr), levels[(std::min)(v.level, 2u)], AgeName(v.age), v.bandaged ? T(", bandaged", ", bandée") : "");
					if (v.bandage == Rules::No::kFine && bandages && UI::Button(T("Put a bandage on", "Bander"), UI::ImVec2{ 175.0f, 0.0f }))
						Do([who = t.id, id = v.id]() { Care::TreatFollower(who, id, false); });
					if (v.bandage == Rules::No::kFine && bandages && v.balm == Rules::No::kFine && balms)
						UI::SameLine();
					if (v.balm == Rules::No::kFine && balms && UI::Button(T("Put a balm on", "Mettre un baume"), UI::ImVec2{ 175.0f, 0.0f }))
						Do([who = t.id, id = v.id]() { Care::TreatFollower(who, id, true); });
					UI::PopID();
				}
			}
		}

		// 0.9.11: who may be marked, where, how badly, how much gore
		void SaveRow()  // 0.9.46: changes are kept by themselves (Settings::AutoSave); the button writes everything at once
		{
			auto& s = Settings::Get();
			if (UI::Button(T("Save my settings", "Enregistrer mes réglages")))
				s.Save();
			UI::SameLine();
			const int told = Settings::Told();
			UI::TextDisabled("%s", told == 2 ? T("Could not write the INI: is it read-only?", "Impossible d'écrire l'INI : est-il en lecture seule ?") :
								   told == 1 ? T("Saved", "Enregistré") :
											   T("Changes are saved by themselves", "Les changements s'enregistrent tout seuls"));
		}

		void GoreNote(const Settings& s)  // 0.9.62
		{
			if (s.GoreHeld())
				UI::TextColored(UI::ImVec4{ 0.95f, 0.55f, 0.25f, 1.0f }, "%s", T("Ticked on the page Settings: \"The health left limits the wounds\". No gore while more than 40% of the health is left.",
					"Coché dans Réglages : « La vie restante limite les plaies ». Pas de gore tant qu'il reste plus de 40 % de la vie."));
		}

		void __stdcall RenderWho()
		{
			Settings::KeepChanges();
			auto&       s = Settings::Get();
			const char* names[]{ T("Me", "Moi"), T("My followers", "Mes suivants"), T("Other people", "Autres PNJ"), T("Animals and monsters", "Animaux et monstres") };
			const char* parts[]{ T("Head and face", "Tête et visage"), T("Arms", "Bras"), T("Hands", "Mains"), T("Torso", "Torse"), T("Back", "Dos"), T("Legs", "Jambes"), T("Feet", "Pieds") };
			const char* much[]{ T("No gore", "Pas de gore"), T("Moderate gore", "Gore modéré"), T("Strong gore", "Gore fort"), T("Extreme gore", "Gore extrême") };
			const char* worst[]{ T("Light at most", "Légères au plus"), T("Serious at most", "Sérieuses au plus"), T("Up to lasting scars", "Jusqu'aux cicatrices à vie") };
			UI::TextDisabled("%s", T("Untick what you do not want to see. The test buttons of the Scars page always work.", "Décoche ce que tu ne veux pas voir. Les boutons d'essai de la page Cicatrices marchent toujours."));
			GoreNote(s);
			UI::Checkbox(T("Blows and spells of my own side leave marks too (me, my followers, what we summon)", "Les coups et les sorts de mon propre camp marquent aussi (moi, mes suivants, nos invocations)"), &s.friendly);  // 0.9.62
			UI::Checkbox(T("Veterans: some bandits, guards, soldiers, Forsworn already bear old scars", "Vétérans : certains bandits, gardes, soldats, Parjures portent déjà de vieilles cicatrices"), &s.veterans);  // 0.9.41
			if (s.veterans)
				UI::SliderFloat(T("How many of them", "Combien d'entre eux"), &s.veteranShare, 0.0f, 1.0f, "%.2f");
			for (int g = 0; g < Settings::kGroups; ++g) {
				auto& x = s.groups[g];
				UI::PushID(9000 + g);
				UI::SeparatorText(names[g]);
				bool on = x.on != 0;
				if (UI::Checkbox(T("Wounds and scars", "Plaies et cicatrices"), &on))
					x.on = on;
				if (on) {
					if (g == 0) {  // 0.9.47
						UI::Checkbox(T("Only from bosses, dragons and much stronger enemies", "Seulement par les boss, les dragons et les ennemis bien plus forts"), &s.onlyStrong);
						if (s.onlyStrong)
							UI::SliderInt(T("Stronger: levels above mine", "Plus fort : niveaux au-dessus du mien"), &s.strongerBy, 1, 50);
					}
					if (g != 3) {  // a beast has no parts of a person
						for (int p = 0; p < 7; ++p) {
							bool b = (x.parts >> p) & 1;
							if (p % 4)
								UI::SameLine();
							if (UI::Checkbox(parts[p], &b))
								x.parts = b ? (x.parts | (1 << p)) : (x.parts & ~(1 << p));
						}
					}
					for (int i = 0; i < 4; ++i) {
						if (i)
							UI::SameLine();
						if (UI::RadioButton(much[i], x.gore == i))
							x.gore = i;
					}
					if (g != 3 && x.gore > 0) {
						bool f = x.goreFace != 0;
						if (UI::Checkbox(T("Gore on the face too", "Gore au visage aussi"), &f))
							x.goreFace = f;
					}
					for (int i = 0; i < 3; ++i) {
						if (i)
							UI::SameLine();
						if (UI::RadioButton(worst[i], x.worst == i))
							x.worst = i;
					}
				}
				UI::PopID();
			}
			UI::Separator();
			SaveRow();
		}

		void __stdcall RenderMalus()
		{
			Settings::KeepChanges();
			const auto& s = Settings::Get();
			if (!s.malus) {
				UI::TextDisabled("%s", T("Off: tick it in Settings, Maluses", "Désactivés : coche-les dans Réglages, Malus"));
				return;
			}
			const auto r = Malus::Current();
			const auto list = Scars::List();
			UI::SeparatorText(T("What your wounds take from you now", "Ce que tes plaies t'enlèvent maintenant"));
			bool any = false;
			for (int i = 0; i < Malus::kStats; ++i) {
				if (r.part[i] < 0.005f)
					continue;
				any = true;
				UI::Text("%s: -%.0f%%", T(Malus::kStatNames[i].en, Malus::kStatNames[i].fr), r.part[i] * 100.0f);
				if (const auto it = std::ranges::find(list, r.worst[i], &Scars::View::id); it != list.end()) {
					const auto& at = Rules::kPartNames[std::clamp(it->part, 0, Rules::kParts - 1)];
					const char* by = it->family >= 0 && it->family < Magic::kFamilies ? T(Magic::kInfo[it->family].en, Magic::kInfo[it->family].fr) :
					                 it->weapon >= 0 && it->weapon < Rules::kWeapons ? T(Rules::kNames[it->weapon].en, Rules::kNames[it->weapon].fr) : "-";
					UI::SameLine();
					UI::TextDisabled("(%s %s, %s)", T("most of it:", "surtout :"), T(at.en, at.fr), by);
				}
			}
			if (!any)
				UI::TextDisabled("%s", T("Nothing: no open wound and no scab", "Rien : aucune plaie ouverte ni croûte"));
			UI::TextDisabled("%s", T("A bandage halves what a wound takes; it goes as the wound heals (nothing once pink). At most 40% each, x the strength.",
			                         "Un bandage divise par deux ce qu'une plaie enlève ; cela passe en guérissant (rien une fois rose). 40 % au plus chacun, x la force."));
		}

		// 0.9.61 (a test in game, 28/12: Chinese, Japanese, Korean and Russian were all "?"): the menu framework draws the letters of another
		// alphabet only once it is told to, in its own settings ([Fonts] of SKSEMenuFramework.ini). Said here in plain letters, which it always
		// has. Which alphabet: read in the letters themselves, so a translation added later is told too. Null: nothing to say. The INI's way was
		// tried in game with Procedural Armor Destruction's test file (16/12): Cyrillic needs its line alone, Chinese its line and the (CN) font
		// 0.9.62 (28/12: simplified Chinese was still full of "?" with all that done): the font drawn with is asked for each letter. The game's
		// own Chinese font has the traditional ones: 168 of the 824 simplified ones are not in it, in 402 texts of 596
		const char* LettersMissing()
		{
			static const char*                           told = nullptr;
			static const void*                           was = nullptr;
			static std::chrono::steady_clock::time_point read{};
			const auto&                                  letters = Words::Letters();
			const auto                                   now = std::chrono::steady_clock::now();
			if (&letters == was && now - read < 2s)
				return told;  // neither the file nor the font is asked at every frame
			was = &letters;
			read = now;
			told = nullptr;
			using Find = const ImGuiMCP::ImFontGlyph* (*)(ImGuiMCP::ImFont*, ImGuiMCP::ImWchar);
			static const auto find = GetMenuFrameworkFunction<Find>("ImFont_FindGlyphNoFallback");
			if (auto* font = find ? ImGuiMCP::GetFont() : nullptr; font && std::ranges::all_of(letters, [&](std::uint16_t u) { return find(font, u) != nullptr; }))
				return told;
			bool cyrillic = false, kana = false, hangul = false, han = false;
			for (const std::uint32_t u : letters) {
				cyrillic = cyrillic || (u >= 0x400 && u <= 0x52F);
				kana = kana || (u >= 0x3040 && u <= 0x30FF);
				hangul = hangul || (u >= 0xAC00 && u <= 0xD7AF) || (u >= 0x1100 && u <= 0x11FF);
				han = han || (u >= 0x4E00 && u <= 0x9FFF);
			}
			const char* key = hangul ? "EnableKorean" : kana ? "EnableJapanese" : han ? "EnableChinese" : cyrillic ? "EnableCyrillic" : nullptr;
			if (!key)
				return told;
			char on[16]{};
			GetPrivateProfileStringA("Fonts", key, "", on, sizeof(on), ".\\Data\\SKSE\\Plugins\\SKSEMenuFramework.ini");
			if (on[0] != 'f' && on[0] != 'F' && on[0] != '0') {  // on, or a framework that does not say
				if (find)
					told = han && !kana && !hangul ? "This font lacks some letters of this language: they show as \"?\" or as a gap. The game's own Chinese font, \"Futura Condensed (CN)\", has the traditional letters only. For the simplified ones: put a font that has them (a .ttf) in SKSE\\Plugins\\Fonts, then, at the top of this panel, \"Options\", \"Open Settings\", and choose it under \"Font:\"."
					                               : "This font lacks some letters of this language: they show as \"?\" or as a gap. At the top of this panel: \"Options\", \"Open Settings\". Under \"Font:\", choose one that has them: \"Futura Condensed (JA)\" for Japanese, or a .ttf put in SKSE\\Plugins\\Fonts, which is offered there.";
				return told;
			}
			told = hangul ? "This panel cannot draw these letters yet. At its top: \"Options\", \"Open Settings\". Under \"Font:\", choose a Korean font (a .ttf put in SKSE\\Plugins\\Fonts), then \"Korean\" in the list just below it (\"Default / Latin\"). Or, the game closed, in SKSEMenuFramework.ini, [Fonts]: EnableKorean = true, and that font as PrimaryFont."
			     : kana   ? "This panel cannot draw these letters yet. At its top: \"Options\", \"Open Settings\". Under \"Font:\", choose \"Futura Condensed (JA)\", then \"Japanese\" in the list just below it (\"Default / Latin\"). Or, the game closed, in SKSEMenuFramework.ini, [Fonts]: EnableJapanese = true and PrimaryFont = Futura Condensed (JA)."
			     : han    ? "This panel cannot draw these letters yet. At its top: \"Options\", \"Open Settings\". Under \"Font:\", choose \"Futura Condensed (CN)\", then \"Chinese\" in the list just below it (\"Default / Latin\"). Or, the game closed, in SKSEMenuFramework.ini, [Fonts]: EnableChinese = true and PrimaryFont = Futura Condensed (CN)."
			              : "This panel cannot draw these letters yet. At its top: \"Options\", \"Open Settings\". Under \"Font:\", choose \"Cyrillic\" in the list just below it (\"Default / Latin\"). Or, the game closed, in SKSEMenuFramework.ini, [Fonts]: EnableCyrillic = true.";
			return told;
		}

		// 0.9.54: the game's, or one there is a file for: many keep the game in English and add translations. Chosen again, its file is read again
		// 0.9.62: the names of the pages and of our objects follow at once
		struct Page
		{
			const char *en, *fr;
			SKSEMenuFramework::Model::RenderFunction draw;
			std::string                              name;  // as the menu framework has it now
		};
		std::array<Page, 6>& Pages();
		constexpr char       kSection[] = "Procedural Combat Scars";
		std::string          PageName(const Page& p)
		{
			std::string s = T(p.en, p.fr);
			std::ranges::replace(s, '/', '-');  // a / would make a sub-menu
			return s;
		}
		bool NamePages()  // false: a menu framework that cannot: at the next start of the game
		{
			bool all = true;
			for (auto& p : Pages())
				if (auto name = PageName(p); name != p.name) {
					if (SKSEMenuFramework::RenameSection(std::string(kSection) + "/" + p.name, name))  // it does it after this frame
						p.name = std::move(name);
					else
						all = false;
				}
			return all;
		}

		void Language(Settings& s)
		{
			static std::vector<std::string> names;
			static bool                     open = false, changed = false;
			const std::string               game = std::format("{} ({})", T("The game's", "Celle du jeu"), Words::GameLanguage()), now = s.language.said;
			if (!UI::BeginCombo(T("Language", "Langue"), now.empty() ? game.c_str() : now.c_str())) {
				open = false;
			} else {
				if (!std::exchange(open, true)) {
					names = Words::Languages();
					for (const char* ours : { "FRENCH", "ENGLISH" })
						if (std::ranges::find(names, ours) == names.end())
							names.insert(names.begin(), ours);
				}
				const std::string* pick = nullptr;
				static const std::string none;
				if (UI::Selectable(game.c_str(), now.empty()))
					pick = &none;
				for (auto& name : names)
					if (UI::Selectable(name.c_str(), now == name))
						pick = &name;
				UI::EndCombo();
				if (pick) {
					s.language.Set(*pick);
					Words::Choose(*pick);
					changed = !NamePages();
					Do([]() { Care::Translate(); });
				}
			}
			if (const char* letters = LettersMissing())  // 0.9.61
				UI::TextColored(UI::ImVec4{ 0.95f, 0.55f, 0.25f, 1.0f }, "%s", letters);
			if (changed)
				UI::TextDisabled("%s", T("The names of the pages follow the next time the game starts", "Les noms des pages suivront au prochain lancement du jeu"));
			UI::TextDisabled("%s", T("Another language? Open ProceduralCombatScars_TRANSLATE_ME.txt, in SKSE\\Plugins: it says how", "Une autre langue ? Ouvre ProceduralCombatScars_TRANSLATE_ME.txt, dans SKSE\\Plugins : tout y est dit"));
		}

		// 0.9.55: a set of settings in one click; the player's own are kept aside until the game is closed
		void Profiles(Settings& s)
		{
			static std::optional<Settings::Profile> mine;
			const auto now = s.Chosen();
			const bool casual = now == Settings::Casual(), normal = now == Settings::Normal(), hard = now == Settings::Hard(), extreme = now == Settings::Extreme(), own = !casual && !normal && !hard && !extreme;
			const auto choose = [](const Settings::Profile& a_what) {
				Do([p = a_what]() {
					Settings::Get().Choose(p);
					Scars::SetRealTime(p.realTime);  // each wound there keeps the look it has now
				});
			};
			UI::Text("%s: %s", T("Profile", "Profil"), casual ? T("Casual", "Casual") : normal ? T("Normal", "Normal") : hard ? T("Hard", "Hard") : extreme ? T("Extreme", "Extreme") : T("your own settings", "tes propres réglages"));
			if (own)
				mine = now;
			if (UI::Button(T("Casual", "Casual"), UI::ImVec2{ 175.0f, 0.0f }))
				choose(Settings::Casual());
			UI::SameLine();
			if (UI::Button(T("Normal", "Normal"), UI::ImVec2{ 175.0f, 0.0f }))
				choose(Settings::Normal());
			UI::SameLine();
			if (UI::Button(T("Hard", "Hard"), UI::ImVec2{ 175.0f, 0.0f }))  // 0.9.62
				choose(Settings::Hard());
			UI::SameLine();
			if (UI::Button(T("Extreme", "Extreme"), UI::ImVec2{ 175.0f, 0.0f }))
				choose(Settings::Extreme());
			if (mine && !own) {
				UI::SameLine();
				if (UI::Button(T("Back to my own", "Revenir aux miens"), UI::ImVec2{ 175.0f, 0.0f }))
					choose(*mine);
			}
			UI::TextDisabled("%s", T("Casual: small light wounds, few of them, gone in about two days of the game. No gore, no large burn, no infection, no malus on you, none for life. Normal: the mod's own values for these. Nothing else changes, and each can still be set below.",
				"Casual : de petites plaies légères, peu nombreuses, parties en deux jours de jeu environ. Pas de gore, pas de grande brûlure, pas d'infection, pas de malus sur toi, aucune à vie. Normal : les valeurs du mod pour ces réglages. Rien d'autre ne change, et chacun se règle encore plus bas."));
			UI::TextDisabled("%s", T("Hard: more wounds, strong gore, a little slower to heal; infections and maluses on you, no sprint on a badly hurt leg. Extreme: still more, extreme gore, half as fast to heal, stronger maluses and infections, and every serious wound leaves a scar for life.",
				"Hard : plus de plaies, gore fort, guérison un peu plus lente ; infections et malus sur toi, pas de sprint avec une jambe bien blessée. Extreme : encore plus de plaies, gore extrême, guérison deux fois plus lente, malus et infections plus forts, et chaque plaie sérieuse laisse une cicatrice à vie."));
			GoreNote(s);
		}

		void __stdcall RenderSettings()
		{
			Settings::KeepChanges();
			auto& s = Settings::Get();
			bool  again = false;
			Language(s);
			Profiles(s);
			UI::Checkbox(T("The mod's messages in the corner of the screen (care, infection, healer, sprint)", "Les messages du mod au coin de l'écran (soins, infection, soigneur, sprint)"), &s.messages);  // 0.9.55
			UI::SeparatorText(T("Blows", "Coups"));
			UI::Checkbox(T("Blows leave scars", "Les coups laissent des cicatrices"), &s.hits);
			UI::Text("%s", T("Other people and beasts (followers: page Who and where)", "Autres PNJ et bêtes (suivants : page Qui et où)"));
			const char* who[]{ T("None", "Aucun"), T("Those I strike", "Ceux que je frappe"), T("Everyone near me (costs more)", "Tout le monde près de moi (coûte plus)") };
			for (int i = 0; i < 3; ++i)
				if (UI::RadioButton(who[i], s.others == i))
					s.others = i;
			if (UI::Button(T("Remove everyone else's", "Effacer celles des PNJ")))
				Do([]() { Scars::ForgetOthers(); });
			UI::SliderFloat(T("Chance", "Chance"), &s.often, 0.0f, 3.0f, "x %.2f");
			UI::SliderFloat(T("Size of new wounds", "Taille des nouvelles plaies"), &s.size, 0.3f, 1.0f, "x %.2f");  // 0.9.55
			UI::SliderFloat(T("Seconds between two scars, at least", "Secondes entre deux cicatrices, au moins"), &s.gap, 0.0f, 10.0f, "%.1f");
			UI::SliderFloat(T("Second wound elsewhere (arms, back, head, legs)", "Deuxième plaie ailleurs (bras, dos, tête, jambes)"), &s.spread, 0.0f, 1.0f, "%.2f");
			UI::Checkbox(T("The health left limits the wounds", "La vie restante limite les plaies"), &s.byHealth);  // 0.9.61
			UI::TextDisabled("%s", T("More than 80% left after the blow: a small light wound. 40 to 80%: serious at most, no gore. Less: as usual. For everyone, spells too.",
				"Plus de 80 % après le coup : une petite plaie légère. De 40 à 80 % : sérieuse au plus, sans gore. Moins : comme d'habitude. Pour tout le monde, sorts compris."));
			UI::Checkbox(T("Armour protects (a hole lets the blow through)", "L'armure protège (un trou laisse passer le coup)"), &s.armour);
			UI::SliderInt(T("Scars on me at most", "Cicatrices sur moi, au plus"), &s.most, 16, 256);
			UI::TextDisabled("%s", T("The more there are, the longer it takes to paint the whole body again (when an armour changes it, for example).", "Plus il y en a, plus il faut de temps pour repeindre tout le corps (quand une armure le change, par exemple)."));
			UI::SeparatorText(T("Kinds of wounds", "Types de plaies"));
			UI::TextDisabled("%s", T("Unticked: no new wound of that kind (those you have stay; Remove takes them off)", "Décoché : plus de nouvelle plaie de ce type (celles que tu as restent ; Effacer les retire)"));
			UI::Checkbox(T("Cuts: swords, daggers, axes, arrows", "Coupures : épées, dagues, haches, flèches"), &s.cuts);
			UI::Checkbox(T("Blunt: bruises, swelling, burst skin", "Contondants : bleus, enflures, peau éclatée"), &s.blunt);
			UI::Checkbox(T("Beasts: claws, bites, horns", "Bêtes : griffures, morsures, cornes"), &s.beasts);
			UI::Checkbox(T("Gaping wounds (else a plain cut)", "Plaies béantes (sinon une coupure simple)"), &s.gaping);
			UI::Checkbox(T("Burns: fire, lava, steam, sun, acid", "Brûlures : feu, lave, vapeur, soleil, acide"), &s.burns);
			UI::Checkbox(T("Cold: frost, frostbite", "Froid : givre, engelures"), &s.cold);
			UI::Checkbox(T("Lightning", "Foudre"), &s.lightning);
			UI::Checkbox(T("Rot: poison, venom, plague, blood magic, necrotic", "Pourriture : poison, venin, peste, magie du sang, nécrotique"), &s.rot);
			UI::Checkbox(T("Strange magic: shadow, arcane, astral, tentacles, time, wind, stone, water, gravity", "Magie étrange : ombre, arcane, astral, tentacules, temps, vent, pierre, eau, gravité"), &s.strange);
			UI::SeparatorText(T("Maluses", "Malus"));
			UI::Checkbox(T("Fresh wounds slow the body (open wounds and scabs)", "Les plaies fraîches gênent le corps (plaies ouvertes et croûtes)"), &s.malus);
			UI::SliderFloat(T("Strength of the maluses", "Force des malus"), &s.malusStrength, 0.0f, 2.0f, "x %.2f");
			UI::Checkbox(T("No sprint with an open, serious leg wound (a bandage helps, a deep one must close)", "Pas de sprint avec une plaie sérieuse ouverte à la jambe (un bandage aide, une profonde doit se refermer)"), &s.noSprint);
			UI::Checkbox(T("Enemies' wounds weigh on them too: slower, weaker (never your followers)", "Les plaies des ennemis les gênent aussi : plus lents, plus faibles (jamais tes suivants)"), &s.foes);  // 0.9.45
			if (s.foes) {
				UI::SliderFloat(T("How much", "À quel point"), &s.foeStrength, 0.0f, 4.0f, "x %.2f");
				UI::SliderFloat(T("Chance a badly hurt enemy yields or runs", "Chance qu'un ennemi mal en point se rende ou s'enfuie"), &s.foeYield, 0.0f, 1.0f, "%.2f");
			}
			UI::TextDisabled("%s", T("Before removing the mod: untick, wait a second, then save", "Avant de retirer le mod : décoche, attends une seconde, puis sauvegarde"));
			UI::SeparatorText(T("Spells", "Sorts"));
			UI::Checkbox(T("Spells leave scars", "Les sorts laissent des cicatrices"), &s.magic);
			UI::Checkbox(T("Large ones too (fireball, breath, storm)", "Grandes zones aussi (boule de feu, souffle, tempête)"), &s.zones);
			UI::TextDisabled("%s", T("Gore, the face, the parts of the body: page Who and where", "Gore, visage, parties du corps : page Qui et où"));
			UI::SeparatorText(T("Permanent scars", "Cicatrices permanentes"));
			const char* when[]{ T("Never: all fade in time", "Jamais : toutes finissent par s'effacer"), T("By the wound: the deepest stay", "Selon la blessure : les plus profondes restent"),
				T("Always: every serious one stays", "Toujours : toutes les sérieuses restent") };
			for (int i = 0; i < 3; ++i)
				if (UI::RadioButton(when[i], s.permanent == i)) {
					s.permanent = i;
					again = true;
				}
			UI::SeparatorText(T("Healing", "Guérison"));
			if (UI::RadioButton(T("As in life: open some days, a scab for weeks, pink for months", "Comme en vrai : ouverte quelques jours, croûte des semaines, rose des mois"), s.realTime))
				Do([]() { Scars::SetRealTime(true); });
			if (UI::RadioButton(T("Shortened: healed in about ten days", "Raccourcie : guérie en une dizaine de jours"), !s.realTime))
				Do([]() { Scars::SetRealTime(false); });
			again = UI::SliderFloat(T("Healing speed", "Vitesse de guérison"), &s.healing, 0.0f, 20.0f, "x %.1f") || again;
			UI::Checkbox(T("No room left: small old scars melt into one patch", "Plus de place : les petites vieilles marques fondent en une seule zone"), &s.melt);
			if (UI::Button(T("Melt the old ones now", "Fondre les vieilles maintenant"), UI::ImVec2{ 290.0f, 0.0f }))
				Do([]() { Scars::MeltNow(); });
			UI::Checkbox(T("Vampires and werewolves heal faster and keep fewer scars", "Vampires et loups-garous guérissent plus vite et gardent moins de cicatrices"), &s.kin);
			if (s.kin) {
				const auto kin = Scars::PlayerKin();
				UI::TextDisabled("%s %s", T("You are now:", "Tu es maintenant :"), kin == (Kin::kVampire | Kin::kWerewolf) ? T("a vampire and a werewolf (the best of each)", "vampire et loup-garou (le meilleur des deux)") : kin == Kin::kVampire ? T("a vampire", "vampire") : kin == Kin::kWerewolf ? T("a werewolf", "loup-garou") : T("neither", "ni l'un ni l'autre"));
				UI::SliderFloat(T("Vampire: speed", "Vampire : vitesse"), &s.vampire.speed, 0.1f, 50.0f, "x %.1f");
				UI::SliderFloat(T("Vampire: share of permanent scars kept", "Vampire : part des cicatrices permanentes gardées"), &s.vampire.keeps, 0.0f, 1.0f, "%.2f");
				UI::SliderFloat(T("Werewolf: speed", "Loup-garou : vitesse"), &s.werewolf.speed, 0.1f, 50.0f, "x %.1f");
				UI::SliderFloat(T("Werewolf: share of permanent scars kept", "Loup-garou : part des cicatrices permanentes gardées"), &s.werewolf.keeps, 0.0f, 1.0f, "%.2f");
				UI::Checkbox(T("Banes: silver on a werewolf, fire and sun on a vampire heal as a human's", "Faiblesses : l'argent sur un loup-garou, le feu et le soleil sur un vampire guérissent comme chez un humain"), &s.banes);
				UI::SliderFloat(T("Vampire in daylight: x a human's speed", "Vampire au soleil : x la vitesse d'un humain"), &s.vampireSun, 0.0f, 4.0f, "x %.2f");
				UI::Checkbox(T("The others too, not only me", "Les autres aussi, pas seulement moi"), &s.kinOthers);
			}
			UI::Checkbox(T("Healing potions and spells close open wounds", "Les potions et sorts de soin referment les plaies ouvertes"), &s.potions);
			if (s.potions) {  // 0.9.57
				UI::Checkbox(T("By strength: weak stops the blood, medium leaves a scar, strong a faint one, the best none", "Selon la force : faible arrête le sang, moyen laisse une cicatrice, fort une légère, le meilleur aucune"), &s.healRanks);
				if (s.healRanks) {
					UI::SliderFloat(T("Medium, from (points of health)", "Moyen, à partir de (points de vie)"), &s.healCloses, 5.0f, 500.0f, "%.0f");
					UI::SliderFloat(T("Strong, from", "Fort, à partir de"), &s.healMends, 5.0f, 500.0f, "%.0f");
					UI::SliderFloat(T("The best, from", "Le meilleur, à partir de"), &s.healWhole, 5.0f, 1000.0f, "%.0f");
					UI::TextDisabled("%s", T("A spell counts by its level too: a master's is always the best. Healed scars stay: balms are for those", "Le niveau d'un sort compte aussi : celui de maître est toujours le meilleur. Les cicatrices guéries restent : les baumes sont pour elles"));
				}
			}
			UI::Checkbox(T("Care from the inventory", "Se soigner depuis l'inventaire"), &s.fromBag);
			UI::Checkbox(T("Followers and people treat their own wounds (with the bandages and balms they carry)", "Suivants et PNJ soignent leurs plaies (avec les bandages et baumes qu'ils portent)"), &s.othersTreat);
			UI::Checkbox(T("The cloth or the balm pot in the hand while treating (with the Poses add-on)", "Le tissu ou le pot de baume dans la main pendant les soins (avec l'add-on des poses)"), &s.clothInHand);
			UI::Checkbox(T("A sling for a deep arm wound bandaged (with the Poses add-on), splints on a deep one of the forearm or the shin", "Une écharpe pour une plaie profonde du bras bandée (avec l'add-on des poses), une attelle si elle est à l'avant-bras ou au tibia"), &s.gear);
			if (s.gear) {  // 0.9.43
				UI::TextDisabled("%s", T("See them now, without a wound (standing still, weapon away):", "Les voir tout de suite, sans plaie (immobile, arme rangée) :"));
				if (UI::Button(T("Left side", "Côté gauche")))
					Do([]() { Scars::TryGear(1); });
				UI::SameLine();
				if (UI::Button(T("Right side", "Côté droit")))
					Do([]() { Scars::TryGear(2); });
				UI::SameLine();
				if (UI::Button(T("Take them off", "Les enlever")))
					Do([]() { Scars::TryGear(0); });
			}
			UI::Checkbox(T("Washed by water, rain, a bath: the blood that ran from fresh wounds", "L'eau, la pluie, un bain lavent le sang des plaies fraîches"), &s.waterWashes);
			UI::Checkbox(T("A priest or an apothecary near tends your wounds for gold (Care page)", "Un prêtre ou un apothicaire proche soigne tes plaies contre de l'or (page Soins)"), &s.healers);
			if (s.healers)
				UI::SliderFloat(T("Their prices", "Leurs prix"), &s.healerPrice, 0.0f, 5.0f, "x %.2f");
			UI::Checkbox(T("People remark on your wounds", "Les gens remarquent tes blessures"), &s.remarks);
			if (s.remarks) {
				UI::SliderFloat(T("Seconds between two remarks, out of a fight", "Secondes entre deux remarques, hors combat"), &s.remarkGap, 20.0f, 600.0f, "%.0f");
				UI::SliderFloat(T("Seconds before the same person speaks again", "Secondes avant que la même personne en reparle"), &s.remarkSame, 0.0f, 3600.0f, "%.0f");
				// 0.9.59: all they say, together (a player with four followers)
				UI::Checkbox(T("My followers speak of wounds", "Mes suivants parlent des plaies"), &s.mates);
				if (s.mates) {
					UI::SliderFloat(T("Seconds between two words of my followers, all together", "Secondes entre deux mots de mes suivants, tous ensemble"), &s.matesGap, 5.0f, 600.0f, "%.0f");
					UI::Checkbox(T("A follower who is wounded says so", "Un suivant blessé le dit"), &s.remarkMate);  // 0.9.45
				}
				UI::Checkbox(T("In a fight: who wounds you, or a follower, says a word", "En combat : qui te blesse, ou un suivant, dit un mot"), &s.remarkFight);
				if (s.remarkFight)
					UI::SliderFloat(T("Seconds between two in a fight", "Secondes entre deux en combat"), &s.remarkFightGap, 3.0f, 120.0f, "%.0f");
				UI::Checkbox(T("An enemy you wound reacts: cries out, swears, begs", "Un ennemi que tu blesses réagit : il crie, jure, supplie"), &s.remarkHurt);  // 0.9.44
				if (s.remarkHurt)
					UI::SliderFloat(T("Seconds between two of theirs", "Secondes entre deux réactions"), &s.remarkHurtGap, 3.0f, 120.0f, "%.0f");
				UI::SliderFloat(T("Chance that someone near speaks", "Chance qu'une personne proche parle"), &s.remarkChance, 0.0f, 1.0f, "%.2f");
				UI::SliderFloat(T("Chance when you come up to someone and look at them", "Chance quand tu t'approches de quelqu'un et le regardes"), &s.remarkGreet, 0.0f, 1.0f, "%.2f");
				UI::SliderFloat(T("Chance a remark names one wound", "Chance qu'une remarque nomme une plaie"), &s.remarkAbout, 0.0f, 1.0f, "%.2f");
				UI::Checkbox(T("Some mock you, rivals are glad of it", "Certains se moquent de toi, tes rivaux s'en réjouissent"), &s.mockery);
				// 0.9.55: voices and words
				UI::Text("%s", T("How they say it", "Comment ils le disent"));
				const char* how[]{ T("Voice only: nothing in the corner of the screen", "Voix seulement : rien au coin de l'écran"), T("Voice, or text when there is no voice", "Voix, ou texte quand il n'y a pas de voix"), T("Voice and text", "Voix et texte") };
				const int   said = s.remarkVoiceOnly ? 0 : s.remarkText ? 2 : 1;
				for (int i = 0; i < 3; ++i)
					if (UI::RadioButton(how[i], said == i)) {
						s.remarkVoiceOnly = i == 0;
						s.remarkText = i == 2;
					}
				if (const int voiced = Remarks::Voiced(); voiced == 0)
					UI::TextDisabled("%s", s.remarkVoiceOnly ? T("The Voices add-on is not installed: nobody will speak", "L'add-on des voix n'est pas installé : personne ne parlera") :
															   T("The Voices add-on is not installed: text only", "L'add-on des voix n'est pas installé : texte seulement"));
				else if (voiced > 0 && voiced < Remarks::Lines())
					UI::TextDisabled("%s", With(T("Your Voices add-on is an older one: {} lines of {} have a voice", "Ton add-on des voix est ancien : {} répliques sur {} ont une voix"), { voiced, Remarks::Lines() }).c_str());
				if (UI::Button(T("Test: the nearest person speaks now", "Essai : la personne la plus proche parle"), UI::ImVec2{ 340.0f, 0.0f }))
					Do([]() { Remarks::Now(); });
			}
			if (Dirt::Here()) {  // 0.9.28: Dirt and Blood, Bathing in Skyrim
				UI::SeparatorText(T("Dirt (Dirt and Blood, Bathing in Skyrim)", "Saleté (Dirt and Blood, Bathing in Skyrim)"));
				UI::Checkbox(T("Dirty wounds heal half as fast, unless bandaged", "Les plaies sales guérissent deux fois moins vite, sauf bandées"), &s.dirtSlows);
				UI::Checkbox(T("Serious wounds bloody the skin (Dirt and Blood)", "Les plaies sérieuses ensanglantent la peau (Dirt and Blood)"), &s.dirtBlood);
			}
			UI::SeparatorText(T("Infection", "Infection"));
			UI::Checkbox(T("Wounds may get infected (a disease)", "Les plaies peuvent s'infecter (une maladie)"), &s.infects);
			if (s.infects) {
				UI::SliderFloat(T("Risk of infection", "Risque d'infection"), &s.infectStrength, 0.0f, 10.0f, "x %.1f");
				UI::SliderFloat(T("Under a bandage", "Sous un bandage"), &s.infectBandaged, 0.0f, 1.0f, "x %.2f");
				if (Dirt::Here())
					UI::SliderFloat(T("On filthy skin", "Sur une peau très sale"), &s.infectFilthy, 1.0f, 10.0f, "x %.1f");
				UI::SliderInt(T("Diseases at the same time, at most", "Maladies en même temps, au plus"), &s.infectMost, 1, 6);
				UI::TextDisabled("%s", T("The risk a day of each kind of wound, serious and open. A light one: less; a deep or torn one: more; under a scab, after a balm: much less. Resistance to disease counts.",
					"Le risque par jour de chaque type de plaie, sérieuse et ouverte. Légère : moins ; profonde ou arrachée : plus ; sous une croûte, après un baume : bien moins. La résistance aux maladies compte."));
				for (int k = 0; k < Infection::kKinds; ++k)
					UI::SliderFloat(T(Infection::kInfo[k].en, Infection::kInfo[k].fr), &s.infectRisk[k], 0.0f, 50.0f, "%.1f%%");
			}
			UI::SeparatorText(T("Look", "Aspect"));
			again = UI::SliderFloat(T("Relief", "Relief"), &s.relief, 0.0f, 3.0f, "%.2f") || again;
			again = UI::SliderFloat(T("Bandages: from white to raw linen", "Bandages : du blanc au lin brut"), &s.linen, 0.0f, 1.0f, "%.2f") || again;
			const char* fine[]{ T("Coarse", "Grossier"), T("Fine", "Fin"), T("Finest (much video memory)", "Très fin (beaucoup de mémoire vidéo)") };
			UI::Text("%s", T("Detail", "Finesse"));
			for (int i = 0; i < 3; ++i) {
				UI::SameLine();
				if (UI::RadioButton(fine[i], s.detail == i + 1)) {
					s.detail = i + 1;
					again = true;
				}
			}
			again = UI::Checkbox(T("Cut through tattoos (RaceMenu, DCMF)", "Couper les tatouages (RaceMenu, DCMF)"), &s.overlays) || again;
			again = UI::Checkbox(T("First person's arms too", "Aussi sur les bras en première personne"), &s.firstPerson) || again;
			UI::Checkbox(T("Detailed log", "Journal détaillé"), &s.debugLog);
			if (again)
				Do([]() { Scars::Rebuild(); });
			SaveRow();
			UI::TextDisabled("%s", T("No key is used by default. The INI can give some: [Care] iCareKey, and [Test]", "Aucune touche par défaut. L'INI peut en donner : [Care] iCareKey, et [Test]"));
		}

		std::array<Page, 6>& Pages()
		{
			static std::array<Page, 6> all{ { { "Scars", "Cicatrices", RenderScars, "" }, { "Care", "Soins", RenderCare, "" }, { "Who and where", "Qui et où", RenderWho, "" },
				{ "Maluses", "Malus", RenderMalus, "" }, { "Last blows", "Derniers coups", RenderBlows, "" }, { "Settings", "Réglages", RenderSettings, "" } } };
			return all;
		}
	}

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			logger::info("menu: SKSE Menu Framework not installed - keys and INI only");
			return;
		}
		SKSEMenuFramework::SetSection(kSection);
		for (auto& p : Pages()) {
			p.name = PageName(p);
			SKSEMenuFramework::AddSectionItem(p.name, p.draw);
		}
		logger::info("menu: added to SKSE Menu Framework");
	}
}

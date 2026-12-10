/*
 * Last Seed 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#include "PCH.h"
#include "Ids.h"
#include "Menu.h"
#include "Game.h"
#include "Freshness.h"
#include "Hud.h"
#include "OldMeters.h"
#include "NativeMcm.h"
#include "Compat.h"
#include "NativeFoodLists.h"
#include "Settings.h"
#include "Spoilage.h"
#include "Water.h"

#include "SKSEMenuFramework.h"
#include "LangUi.h"
#include "BarKit.h"
#include "Skins.h"

namespace Menu
{
	namespace
	{
		using namespace ImGuiMCP;

		bool Changed(bool a_changed)
		{
			if (a_changed) {
				Hud::MarkSettingsDirty();
			}
			return a_changed;
		}

		constexpr const char* kLogoPath = "Data\\Interface\\lastseed\\lastseed_logo.png";

		void Logo()
		{
			static ImTextureID tex = SKSEMenuFramework::LoadTexture(kLogoPath);
			if (!tex) {
				return;
			}
			const float avail = GetContentRegionAvail().x;
			const float w = std::min(avail, 460.0f);
			SetCursorPosX(GetCursorPosX() + (avail - w) * 0.5f);
			Image(tex, ImVec2(w, w * 417.0f / 1499.0f));
			Spacing();
		}

		// Menu language: follows the game by default; any file in Data/SKSE/Plugins/LastSeed/lang can be picked.
		void DrawLanguage()
		{
			auto&                           s = Settings::Get();
			static std::vector<std::string> langs = Lang::Available();
			const bool                      automatic = s.language.empty() || s.language == "auto";
			auto                            shown = [](std::string a_name) {
                if (!a_name.empty()) {
                    a_name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(a_name[0])));
                }
                return a_name;
			};
			const std::string preview = automatic ? std::string(Lang::T("Automatic (follow the game)")) + " - " + shown(Lang::Name()) : shown(s.language);
			if (BeginCombo(Lang::T("Language"), preview.c_str())) {
				if (Selectable(Lang::T("Automatic (follow the game)"), automatic)) {
					s.language.clear();
					Lang::Reload();
					Hud::MarkSettingsDirty();
				}
				for (const auto& l : langs) {
					if (Selectable(shown(l).c_str(), !automatic && s.language == l)) {
						s.language = l;
						Lang::Reload();
						Hud::MarkSettingsDirty();
					}
				}
				EndCombo();
			} else {
				langs = Lang::Available();
			}
			if (IsItemHovered()) {
				SetTooltip("%s", Lang::T("Translations are files in Data/SKSE/Plugins/LastSeed/lang. A language with its own letters (Russian, Japanese, Chinese, ...) also needs its font switched on in SKSEMenuFramework.ini, under [Fonts]."));
			}
			Separator();
		}

		void __stdcall RenderOverview()
		{
			Logo();
			DrawLanguage();
			if (!Game::Ready()) {
				TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), Lang::T("LastSeed.esp is not loaded."));
				return;
			}

			if (Game::IsRunning()) {
				TextColored(ImVec4(0.65f, 0.9f, 0.5f, 1.0f), Lang::T("Last Seed is running."));
			} else {
				TextColored(ImVec4(0.75f, 0.75f, 0.75f, 1.0f), Lang::T("Last Seed is not running."));
			}

			Spacing();
			if (Game::IsRunning()) {
				if (Button(Lang::T("Stop Last Seed"))) {
					Game::StopLastSeed();
				}
			} else if (Button(Lang::T("Start Last Seed"))) {
				Game::StartLastSeed();
			}
			auto& settings = Settings::Get();
			if (Checkbox(Lang::T("Start Last Seed automatically on a new game"), &settings.autoStart)) {
				settings.Save();
			}
			if (Game::FrostfallInstalled()) {
				if (Checkbox(Lang::T("Wait for Frostfall to start first"), &settings.waitForFrostfall)) {
					settings.Save();
				}
			}
			TextWrapped(Lang::T("Auto-start waits for Frostfall to start (when it is installed), otherwise until you are outside, in control and out of any menu or fight."));
			if (Checkbox(Lang::T("Ask whether to clean an empty wine bottle when I pick it up"), &settings.askWineBottle)) {
				settings.Save();
			}
			if (Checkbox(Lang::T("Prison penalty: leave jail with every need at level 4 (Last Seed's original)"), &settings.jailPenalty)) {
				settings.Save();
			}
			TextDisabled(Lang::T("Off: the days served in jail do not raise hunger, thirst, fatigue or vitality loss."));
			if (Checkbox(Lang::T("Eat and drink after a carriage ride, from your own food, to make up for the trip"), &settings.carriageMeal)) {
				settings.Save();
			}
			TextDisabled(Lang::T("You eat and drink until hunger and thirst are back where they were before the ride, or until your food runs out (then the rest of the jump stays)."));

			Spacing();
			Separator();
			Text(Lang::T("Right now (0 = fully satisfied, higher = needier; vitality: higher = healthier)"));
			const auto& g = Game::G();
			Text(Lang::T("Hunger    %.0f / %.0f"), Game::Value(g.hunger), Game::Value(g.hungerMax, 120.0f));
			Text(Lang::T("Thirst    %.0f / %.0f"), Game::Value(g.thirst), Game::Value(g.thirstMax, 120.0f));
			Text(Lang::T("Fatigue   %.0f / %.0f"), Game::Value(g.fatigue), Game::Value(g.fatigueMax, 120.0f));
			Text(Lang::T("Vitality  %.0f / %.0f"), Game::Value(g.vitality), Game::Value(g.vitalityMax, 160.0f));
			if (auto* dh = RE::TESDataHandler::GetSingleton()) {
				if (auto* drunk = dh->LookupForm<RE::TESGlobal>(ids::Ls(0x010830), "LastSeed.esp")) {  // _Seed_AttributeDrunk
					Text(Lang::T("Alcohol   %.0f%%"), drunk->value);
				}
				if (auto* skooma = dh->LookupForm<RE::TESGlobal>(ids::Ls(0x2A6C33), "LastSeed.esp")) {  // _Seed_AttributeSkooma
					Text(Lang::T("Skooma    %.0f%%"), skooma->value);
				}
			}
			NativeMcm::DrawOverviewExtras();

			Spacing();
			Separator();
			Text(Lang::T("Compatibility (no patch plugins needed)"));
			if (Checkbox(Lang::T("Spoiled food works as fishing bait (any fishing mod)"), &settings.baitCompat)) {
				settings.Save();
			}
			if (Checkbox(Lang::T("Classify foods of other mods automatically (no \"unfamiliar foodstuff\" questions)"), &settings.autoClassifyFoods)) {
				settings.Save();
			}
			TextDisabled(Lang::T("Takes effect the next time the game starts."));
			for (const auto& e : Compat::Status()) {
				if (e.present || e.applied) {
					TextColored(e.applied ? ImVec4(0.65f, 0.9f, 0.5f, 1.0f) : ImVec4(0.95f, 0.8f, 0.4f, 1.0f), "%s: %s%s%s", e.name.c_str(), e.applied ? Lang::T("applied") : Lang::T("present, not applied"),
						e.detail.empty() ? "" : " - ", e.detail.c_str());
				}
			}

			Spacing();
			Separator();
			TextWrapped(Lang::T("Last Seed's settings are on the pages in this section: Gameplay, Primary Needs, Vitality, Alcohol / Skooma / Disease, Food Spoilage and Other. Profiles and the food lists are still in the SkyUI Mod Configuration Menu."));
		}

		// After an anchor change the number in "Horizontal"/"Vertical" means another edge of the meter, which makes it jump. These put it back where it
		// was: the DLL measures the real widget, and the position is corrected until it is on the old spot again.
		struct Realign
		{
			bool                       active = false;
			OldMeters::Rect            target;
			int                        tries = 0;
			double                     next = 0.0;
		};
		Realign realign[OldMeters::kCount];

		void StartRealign(int a_m, const OldMeters::Rect& a_before)
		{
			if (!a_before.ok) {
				return;
			}
			realign[a_m] = { true, a_before, 0, GetTime() + 1.0 };
		}

		void DrawOldMeters()
		{
			auto& s = Settings::Get();
			Separator();
			Text(Lang::T("Original SkyUI meters"));
			if (!OldMeters::Ready()) {
				TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), Lang::T("LastSeed.esp is not loaded, so the meters cannot be changed."));
				return;
			}
			static bool primed = false;
			if (!primed) {  // tell the DLL where each widget is (the first apply reports it)
				primed = true;
				for (int m = 0; m < OldMeters::kCount; ++m) {
					OldMeters::Pull(m);
					OldMeters::Push(m);
				}
			}
			TextWrapped(Lang::T("Unlock one meter, then click it on the screen and drag it where you want it. The sliders do the same, to the pixel. "
			            "Positions are in SkyUI's 1280 x 720 screen space (it can go past the edges, because the visible meter sits beside its anchor point); the anchor says which point the position is (changing it keeps the meter where it is)."));
			static const char* displayModes[] = { "Never", "Always", "Contextual (shown when something changes)" };
			auto               modeCombo = [&](const char* a_label, int a_group) {
				int mode = std::clamp(OldMeters::DisplayMode(a_group), 0, 2);
				if (Lang::ComboT(Lang::T(a_label), &mode, displayModes, 3)) {
					OldMeters::SetDisplayMode(a_group, mode);
					s.oldMeterDisplay[a_group] = mode;
					Hud::MarkSettingsDirty();
					Hud::MarkOldMetersDirty();
				}
			};
			modeCombo("Hunger, thirst and fatigue meters", 0);  // (translated inside)
			modeCombo("Vitality meter", 1);
			TextWrapped(Lang::T("Contextual meters only appear for a few seconds after something changes. Choose Always to see them while you place them."));
			static const char*  fills[] = { "Left", "Right", "Both" };
			static const char*  hAnchors[] = { "Left", "Right", "Center" };
			static const char*  vAnchors[] = { "Top", "Bottom", "Center" };
			static bool         pending[OldMeters::kCount] = {};
			static double       lastPush[OldMeters::kCount] = {};
			for (int m = 0; m < OldMeters::kCount; ++m) {
				auto& o = s.oldMeter[m];
				OldMeters::Pull(m);
				PushID(100 + m);
				Separator();
				Text("%s", OldMeters::Name(m));
				if (Hud::EditTarget() == 10 + m) {
					if (Button(Lang::T("Lock"))) {
						Hud::EditTarget() = -1;
					}
					SameLine();
					TextDisabled(Lang::T("Unlocked: drag it on the screen."));
				} else if (Button(Lang::T("Unlock to move with the mouse"))) {
					Hud::EditTarget() = 10 + m;
				}
				bool changed = false;
				changed |= SliderFloat(Lang::T("Horizontal"), &o.x, -500.0f, 1800.0f, "%.0f");
				changed |= SliderFloat(Lang::T("Vertical"), &o.y, -500.0f, 1220.0f, "%.0f");
				changed |= SliderFloat(Lang::T("Width"), &o.width, 20.0f, 800.0f, "%.0f");
				changed |= SliderFloat(Lang::T("Height"), &o.height, -120.0f, 120.0f, "%.0f");
				changed |= SliderFloat(Lang::T("Opacity (%)"), &o.opacity, 0.0f, 100.0f, "%.0f");
				float rgb[3] = { static_cast<float>((o.color >> 16) & 0xFF) / 255.0f, static_cast<float>((o.color >> 8) & 0xFF) / 255.0f, static_cast<float>(o.color & 0xFF) / 255.0f };
				if (ColorEdit3(Lang::T("Colour"), rgb)) {
					o.color = (static_cast<int>(std::clamp(rgb[0], 0.0f, 1.0f) * 255.0f + 0.5f) << 16) | (static_cast<int>(std::clamp(rgb[1], 0.0f, 1.0f) * 255.0f + 0.5f) << 8) |
					          static_cast<int>(std::clamp(rgb[2], 0.0f, 1.0f) * 255.0f + 0.5f);
					changed = true;
				}
				changed |= Lang::ComboT(Lang::T("Fills from"), &o.fill, fills, 3);
				if (changed) {
					realign[m].active = false;  // the player is editing: do not fight their values
				}
				const auto before = OldMeters::Measured(m);
				static OldMeters::Rect sliderBefore[OldMeters::kCount];
				if (SliderFloat(Lang::T("Rotation (degrees)"), &o.rotation, -180.0f, 180.0f, "%.0f")) {
					changed = true;
				}
				if (IsItemActivated()) {
					sliderBefore[m] = before;
				}
				if (IsItemDeactivatedAfterEdit()) {
					StartRealign(m, sliderBefore[m]);
					realign[m].next = GetTime() + 1.5;
				}
				if (IsItemHovered()) {
					SetTooltip(Lang::T("-90 or 90 stands the meter upright. It turns around its anchor, and stays where it is on the screen."));
				}
				if (Button(Lang::T("Horizontal"))) {
					o.rotation = 0.0f;
					changed = true;
					StartRealign(m, before);
					realign[m].next = GetTime() + 1.5;
				}
				SameLine();
				if (Button(Lang::T("Upright (fills upwards)"))) {
					o.rotation = -90.0f;
					changed = true;
					StartRealign(m, before);
					realign[m].next = GetTime() + 1.5;
				}
				SameLine();
				if (Button(Lang::T("Upright (fills downwards)"))) {
					o.rotation = 90.0f;
					changed = true;
					StartRealign(m, before);
					realign[m].next = GetTime() + 1.5;
				}
				const bool anchorChanged = Lang::ComboT(Lang::T("Position is its"), &o.hAnchor, hAnchors, 3) | Lang::ComboT(Lang::T("Position is its (vertical)"), &o.vAnchor, vAnchors, 3);
				if (anchorChanged) {
					changed = true;
					StartRealign(m, before);
					realign[m].next = GetTime() + 1.0;
				}
				// keep the visible meter on its old spot after an anchor change
				if (auto& r = realign[m]; r.active && GetTime() >= r.next) {
					const auto real = OldMeters::Measured(m);
					const float dx = r.target.x0 - real.x0, dy = r.target.y0 - real.y0;
					if (!real.ok || r.tries >= 5 || (std::abs(dx) < 1.0f && std::abs(dy) < 1.0f) || std::abs(dx) > 600.0f || std::abs(dy) > 400.0f) {
						r.active = false;
					} else {
						o.x = std::clamp(o.x + dx, -500.0f, 1800.0f);
						o.y = std::clamp(o.y + dy, -500.0f, 1220.0f);
						++r.tries;
						r.next = GetTime() + 1.0;
						pending[m] = true;
						changed = true;
					}
				}
				if (changed) {
					o.custom = true;
					pending[m] = true;
					Hud::MarkSettingsDirty();
				}
				// move the real widget while a slider is dragged, but not every frame; the last value always goes through
				if (pending[m] && (GetTime() - lastPush[m] > 0.25 || !IsMouseDown(0))) {
					pending[m] = false;
					lastPush[m] = GetTime();
					OldMeters::Push(m);
				}
				PopID();
			}
		}

		// Named presets of the whole HUD setup: save it under a name, load it again on any character, delete it (it moves to Presets/Deleted).
		void ApplyLoadedPreset()
		{
			Hud::EditTarget() = -1;
			Hud::ApplyPreset();
			Hud::MarkSettingsDirty();
		}

		void DrawPresets()
		{
			auto&                           s = Settings::Get();
			static char                     nameBuf[64] = "";
			static std::vector<std::string> list = Settings::ListPresets();
			static int                      sel = -1;
			static std::string              status;
			static bool                     confirmDelete = false;
			if (sel >= static_cast<int>(list.size())) {
				sel = -1;
			}
			Separator();
			Text(Lang::T("Presets"));
			TextWrapped(Lang::T("A preset keeps the whole HUD setup: bar or meter style, layout, positions, colours, rotation and skin. Save it under a name, load it on any "
			            "character, or copy its file to share it."));
			InputText(Lang::T("Preset name"), nameBuf, sizeof(nameBuf));
			if (Button(Lang::T("Save the current setup"))) {
				const std::string name = nameBuf;
				if (!Settings::PresetNameOk(name)) {
					status = Lang::T("That name cannot be used (no / \\ : * ? \" < > |, up to 48 characters).");
				} else {
					const bool existed = std::find(list.begin(), list.end(), name) != list.end();
					if (s.SavePreset(name)) {
						list = Settings::ListPresets();
						sel = static_cast<int>(std::find(list.begin(), list.end(), name) - list.begin());
						status = existed ? Lang::T("Saved (replaced the preset with that name).") : Lang::T("Saved.");
					} else {
						status = Lang::T("Could not write the preset file; see the log.");
					}
				}
				confirmDelete = false;
			}
			if (BeginCombo(Lang::T("Saved presets"), sel >= 0 ? list[sel].c_str() : (list.empty() ? Lang::T("(none saved yet)") : Lang::T("(choose one)")))) {
				for (int i = 0; i < static_cast<int>(list.size()); ++i) {
					if (Selectable(list[i].c_str(), i == sel)) {
						sel = i;
						confirmDelete = false;
					}
				}
				EndCombo();
			}
			BeginDisabled(sel < 0);
			if (Button(Lang::T("Load"))) {
				if (s.LoadPreset(list[sel])) {
					ApplyLoadedPreset();
					status = std::string(Lang::T("Loaded the preset:")) + " " + list[sel];
				} else {
					status = Lang::T("Could not read that preset.");
				}
				confirmDelete = false;
			}
			SameLine();
			if (Button(confirmDelete ? Lang::T("Click again to delete") : Lang::T("Delete"))) {
				if (!confirmDelete) {
					confirmDelete = true;
				} else {
					if (s.autoPreset == list[sel]) {
						s.autoPreset.clear();
					}
					status = Settings::DeletePreset(list[sel]) ? Lang::T("Deleted (moved to the Presets/Deleted folder).") : Lang::T("Could not delete it; see the log.");
					list = Settings::ListPresets();
					sel = -1;
					confirmDelete = false;
				}
			}
			EndDisabled();
			BeginDisabled(sel < 0);
			bool isAuto = sel >= 0 && s.autoPreset == list[sel];
			if (Checkbox(Lang::T("Load this preset automatically whenever a game is loaded"), &isAuto)) {
				s.autoPreset = isAuto ? list[sel] : std::string();
				Hud::MarkSettingsDirty();
			}
			EndDisabled();
			if (!s.autoPreset.empty()) {
				TextDisabled(Lang::T("Automatic preset: %s"), s.autoPreset.c_str());
			}
			SameLine();
			if (Button(Lang::T("Refresh the list"))) {
				list = Settings::ListPresets();
				sel = -1;
				confirmDelete = false;
			}
			if (!status.empty()) {
				TextDisabled("%s", status.c_str());
			}
			Separator();
		}

		void DrawSkins()
		{
			auto&              s = Settings::Get();
			static std::vector<std::string> names = Skins::List();
			static std::string              shown;  // name of the skin the info below was read for
			static Skins::Skin              info;
			if (shown != s.skin) {
				shown = s.skin;
				info = Skins::Resolve(s.skin);
			}
			int current = 0;
			for (int i = 0; i < static_cast<int>(names.size()); ++i) {
				if (names[i] == s.skin) {
					current = i;
				}
			}
			Separator();
			Text(Lang::T("Skin"));
			const bool originals = !s.hudEnabled;
			if (BeginCombo(Lang::T("Bar skin"), info.name.c_str())) {
				for (int i = 0; i < static_cast<int>(names.size()); ++i) {
					const auto label = Skins::Resolve(names[i]).name;
					if (Selectable(label.c_str(), i == current)) {
						s.skin = names[i];
						Hud::MarkSettingsDirty();
					}
				}
				EndCombo();
			}
			if (!info.author.empty()) {
				TextDisabled(Lang::T("by %s"), info.author.c_str());
			}
			if (originals) {
				BeginDisabled(info.folder.empty());
				if (Button(Lang::T("Apply the skin to the original meters"))) {
					for (int m = 0; m < OldMeters::kCount; ++m) {
						auto&       o = s.oldMeter[m];
						const auto& k = info.original[m];
						const auto  before = OldMeters::Measured(m);
						OldMeters::Pull(m);
						const int oldH = o.hAnchor, oldV = o.vAnchor;
						if (k.hasColour) {
							o.color = k.rgb;
						}
						if (k.opacity >= 0.0f) {
							o.opacity = k.opacity;
						}
						if (k.hasSize) {
							o.width = k.width;
							o.height = k.height;
						}
						if (k.hasPos) {
							o.x = k.x;
							o.y = k.y;
						}
						if (k.fill >= 0) {
							o.fill = std::clamp(k.fill, 0, 2);
						}
						if (k.hAnchor >= 0) {
							o.hAnchor = std::clamp(k.hAnchor, 0, 2);
						}
						if (k.vAnchor >= 0) {
							o.vAnchor = std::clamp(k.vAnchor, 0, 2);
						}
						o.custom = true;
						OldMeters::Push(m);
						if (!k.hasPos && (o.hAnchor != oldH || o.vAnchor != oldV)) {
							StartRealign(m, before);
						}
					}
					Hud::MarkSettingsDirty();
				}
				EndDisabled();
				if (IsItemHovered()) {
					SetTooltip(Lang::T("Sets the colour, size, opacity and (if the skin says so) position of the four original meters. You can still change everything after."));
				}
				SameLine();
				if (Button(Lang::T("Refresh the skin list"))) {
					names = Skins::List();
					info = Skins::Resolve(s.skin);
					++Hud::SkinGeneration();
				}
				TextWrapped(Lang::T("The original meters keep their own artwork; a skin changes their colour, size, opacity and position."));
				Separator();
				return;
			}
			Changed(Checkbox(Lang::T("Use the skin's colours"), &s.skinColours));
			if (IsItemHovered()) {
				SetTooltip(Lang::T("Off: the built-in colours, with the skin's frame, shape and icons."));
			}
			BeginDisabled(!info.hasLayout);
			if (Button(Lang::T("Use the skin's layout"))) {
				s.layout = info.layout;
				s.orientation = info.orientation;
				s.flipFill = info.flip;
				s.barLength = info.length;
				s.barThickness = info.thickness;
				s.spacing = info.spacing;
				s.scale = info.scale;
				Hud::MarkSettingsDirty();
			}
			EndDisabled();
			SameLine();
			if (Button(Lang::T("Refresh the skin list"))) {
				names = Skins::List();
				info = Skins::Resolve(s.skin);
				++Hud::SkinGeneration();
			}
			TextWrapped(Lang::T("Make your own: copy a folder in Data/Interface/lastseed/Skins, rename it and edit its skin.ini (colours, frame, segments, layout). "
			            "Put icons in an icons folder next to it."));
			Separator();
		}

		void __stdcall RenderHud()
		{
			auto& s = Settings::Get();
			Hud::MarkPreviewFrame();  // keep the bars visible while this page is open
			DrawPresets();

			Changed(Checkbox(Lang::T("Show Last Seed bars"), &s.hudEnabled));
			Spacing();
			DrawSkins();

			BeginDisabled(!s.hudEnabled);
			static const char* displayModes[] = { "Always", "Contextual (fade out while comfortable)" };
			Changed(Lang::ComboT(Lang::T("Display"), &s.displayMode, displayModes, 2));
			if (s.displayMode == 1) {
				Changed(SliderFloat(Lang::T("Stay visible after a change (s)"), &s.contextualSeconds, 1.0f, 30.0f, "%.0f"));
			}
			static const char* fillModes[] = { "How well off you are (bars drain as a need grows)", "The need itself (bars fill as a need grows)" };
			Changed(Lang::ComboT(Lang::T("Hunger / thirst / fatigue bars show"), &s.fillMode, fillModes, 2));

			Spacing();
			Separator();
			Text(Lang::T("Where the bars go"));
			if (s.layout > 1 && s.stackUnderFrostfall) {
				s.layout = 0;  // the free layout and stacking exclude each other
			}
			int mode = s.stackUnderFrostfall ? (s.matchFrostfall ? 0 : 1) : (s.layout == 2 ? 3 : 2);
			static const char* modes[] = { "Below Frostfall's bars, same size and layout", "Below Frostfall's bars, own size and layout", "Its own group, placed anywhere",
				"Every bar placed on its own" };
			if (Lang::ComboT(Lang::T("Placement"), &mode, modes, 4)) {
				s.stackUnderFrostfall = mode <= 1;
				s.matchFrostfall = mode == 0;
				if (mode == 3) {
					s.layout = 2;
				} else if (s.layout == 2) {
					s.layout = 0;
				}
				Hud::EditTarget() = -1;
				Hud::MarkSettingsDirty();
			}
			if ((mode != 3 && Hud::EditTarget() >= 0 && Hud::EditTarget() < 4) || (mode != 2 && Hud::EditTarget() == 4)) {
				Hud::EditTarget() = -1;  // the placement changed under an unlocked bar
			}
			static const char* layouts[] = { "2 x 2 grid", "Single row" };
			static const char* orientations[] = { "Standing bars", "Bars lying flat" };
			if (mode <= 1) {
				Changed(SliderFloat(Lang::T("Gap below Frostfall"), &s.stackGap, 0.0f, 100.0f, "%.0f"));
				TextWrapped(Lang::T("Needs Frostfall's HUD bars to be on and in a grid or row layout; otherwise this group uses the position below."));
			}
			if (mode == 0) {
				TextWrapped(Lang::T("Bar size, direction and layout follow Frostfall's settings. Pick \"own size and layout\" above to set them here."));
			}
			if (mode == 2) {
				Changed(SliderFloat(Lang::T("Horizontal (right edge)"), &s.posX, 0.0f, 1.0f, "%.3f"));
				Changed(SliderFloat(Lang::T("Vertical (centre)"), &s.posY, 0.0f, 1.0f, "%.3f"));
				if (Hud::EditTarget() == 4) {
					if (Button(Lang::T("Lock the group"))) {
						Hud::EditTarget() = -1;
					}
					SameLine();
					TextDisabled(Lang::T("Unlocked: click the bars on the screen and drag the whole group."));
				} else if (Button(Lang::T("Unlock to move the group with the mouse"))) {
					Hud::EditTarget() = 4;
				}
			}
			if (mode == 1 || mode == 2) {
				Changed(Lang::ComboT(Lang::T("Layout"), &s.layout, layouts, 2));
				Changed(Lang::ComboT(Lang::T("Direction"), &s.orientation, orientations, 2));
				Changed(Checkbox(Lang::T("Flip: fill from the other end"), &s.flipFill));
				if (IsItemHovered()) {
					SetTooltip(Lang::T("Standing bars fill from the top instead of the bottom, flat bars from the right instead of the left. The icons move to that end."));
				}
			}
			if (mode != 0) {
				Changed(SliderFloat(Lang::T("Scale"), &s.scale, 0.5f, 3.0f, "%.2f"));
				Changed(SliderFloat(Lang::T("Bar length"), &s.barLength, 30.0f, 400.0f, "%.0f"));
				Changed(SliderFloat(Lang::T("Bar thickness"), &s.barThickness, 3.0f, 30.0f, "%.0f"));
				if (mode != 3) {
					Changed(SliderFloat(Lang::T("Spacing"), &s.spacing, 2.0f, 40.0f, "%.0f"));
				}
			}
			Changed(SliderFloat(Lang::T("Opacity"), &s.opacity, 0.1f, 1.0f, "%.2f"));

			if (mode == 3) {
				Spacing();
				Separator();
				Text(Lang::T("Each bar"));
				TextWrapped(Lang::T("Unlock one bar at a time, then click it on the screen and drag it where you want it. The sliders do the same, to the pixel. Length and thickness "
							"left at the shared values above follow them."));
				static const char* names[Settings::kBars] = { "Hunger", "Thirst", "Fatigue", "Vitality" };
				static const char* orients[] = { "Standing", "Lying flat" };
				for (int n = 0; n < Settings::kBars; ++n) {
					auto& fb = s.freeBar[n];
					PushID(n);
					Separator();
					Text("%s", Lang::T(names[n]));
					if (Hud::EditTarget() == n) {
						if (Button(Lang::T("Lock"))) {
							Hud::EditTarget() = -1;
						}
						SameLine();
						TextDisabled(Lang::T("Unlocked: drag it on the screen."));
					} else if (Button(Lang::T("Unlock to move with the mouse"))) {
						Hud::EditTarget() = n;
					}
					Changed(SliderFloat(Lang::T("Horizontal"), &fb.x, 0.0f, 1.0f, "%.3f"));
					Changed(SliderFloat(Lang::T("Vertical"), &fb.y, 0.0f, 1.0f, "%.3f"));
					Changed(Lang::ComboT(Lang::T("Direction"), &fb.orient, orients, 2));
					Changed(Checkbox(Lang::T("Flip: fill from the other end"), &fb.flip));
					float length = fb.length > 0.0f ? fb.length : s.barLength;
					if (Changed(SliderFloat(Lang::T("Length"), &length, 30.0f, 400.0f, "%.0f"))) {
						fb.length = length;
					}
					float thickness = fb.thickness > 0.0f ? fb.thickness : s.barThickness;
					if (Changed(SliderFloat(Lang::T("Thickness"), &thickness, 3.0f, 30.0f, "%.0f"))) {
						fb.thickness = thickness;
					}
					PopID();
				}
			}

			Spacing();
			Separator();
			Text(Lang::T("Bars"));
			Changed(Checkbox(Lang::T("Hunger"), &s.showHunger));
			Changed(Checkbox(Lang::T("Thirst"), &s.showThirst));
			Changed(Checkbox(Lang::T("Fatigue"), &s.showFatigue));
			Changed(Checkbox(Lang::T("Vitality"), &s.showVitality));
			if (mode != 0) {
				Changed(Checkbox(Lang::T("Icons next to the bars"), &s.showIcons));
			}
			EndDisabled();

			// Last Seed's original SkyUI meters: they come back when the bars above are switched off, and can then be placed, sized, coloured and turned here.
			Spacing();
			if (s.hudEnabled) {
				Separator();
				Text(Lang::T("Original Last Seed meters"));
				TextWrapped(Lang::T("These SkyUI meters stay hidden while the bars above are on. Switch the bars off to place and change them here."));
			} else {
				DrawOldMeters();
			}

			Spacing();
			if (Button(Lang::T("Reset position and size"))) {
				s.ResetHudLayout();
				Hud::MarkSettingsDirty();
			}
		}

		void __stdcall RenderSpoilage()
		{
			auto& s = Settings::Get();
			if (Checkbox(Lang::T("Track food spoilage in LastSeed.dll"), &s.nativeSpoilage)) {
				s.Save();
			}
			TextWrapped(Lang::T("Replaces Last Seed's Papyrus spoilage (an invisible tracker object per food stack, each waking up every game hour) with "
				"records kept by this plugin. The food categories, rot times and spoiled items are still Last Seed's own, and they are still "
				"set in its Mod Configuration Menu. Takes effect on the next game start, or when you start a new game."));
			if (Checkbox(Lang::T("Freshness bar over the item card when hovering food"), &s.freshnessBar)) {
				s.Save();
			}
			Hud::MarkFreshnessPreview();  // a sample bar shows while this page is open
			BeginDisabled(!s.freshnessBar);
			TextWrapped(Lang::T("The defaults fit the vanilla / SkyUI inventory. Other inventory skins put the item card elsewhere: unlock the bar, then click it on the screen and drag it, "
						"or use the sliders. (The sample sits where the real bar was the last time you hovered a food.)"));
			if (Button(Freshness::Unlocked() ? Lang::T("Lock the bar") : Lang::T("Unlock to move with the mouse"))) {
				Freshness::Unlocked() = !Freshness::Unlocked();
			}
			if (SliderFloat(Lang::T("Bar left edge"), &s.freshLeft, 0.0f, 1.0f, "%.3f")) {
				s.Save();
			}
			if (SliderFloat(Lang::T("Bar width"), &s.freshWidth, 0.02f, 1.0f, "%.3f")) {
				s.Save();
			}
			if (SliderFloat(Lang::T("Bar height offset"), &s.freshOffsetY, -720.0f, 720.0f, "%.0f")) {
				s.Save();
			}
			if (Button(Lang::T("Reset bar position"))) {
				const Settings d;
				s.freshLeft = d.freshLeft;
				s.freshWidth = d.freshWidth;
				s.freshOffsetY = d.freshOffsetY;
				s.Save();
			}
			EndDisabled();
			Spacing();
			BeginDisabled(!s.nativeSpoilage);
			if (Checkbox(Lang::T("Foods Last Seed does not list spoil too (by Vendor Item Food keywords)"), &s.keywordFoods)) {
				s.Save();
			}
			TextWrapped(Lang::T("Food added by other mods that Last Seed knows nothing about: anything eaten (not drunk) that carries Skyrim's VendorItemFood "
				"or VendorItemFoodRaw keyword rots into Perished Food after the hours below. No patches needed for new foods."));
			BeginDisabled(!s.keywordFoods);
			if (SliderFloat(Lang::T("Raw food rots after (game hours)"), &s.rawFoodHours, 1.0f, 500.0f, "%.0f")) {
				s.Save();
			}
			if (SliderFloat(Lang::T("Other food rots after (game hours)"), &s.otherFoodHours, 1.0f, 500.0f, "%.0f")) {
				s.Save();
			}
			EndDisabled();
			Spacing();
			if (Checkbox(Lang::T("Food in world containers spoils (barrels, chests, sacks)"), &s.worldSpoilage)) {
				s.Save();
			}
			TextWrapped(Lang::T("When you come near a container for the first time, each food in it may have spoiled, using the chance below (this replaces "
				"Last Seed's Container Spoilage Rate), but a share of its food is always left fresh. After the reset period, spoiled food "
				"you left in it turns fresh again and is rolled again, so containers do not stay rotten forever. Chests you have put food "
				"into, and containers you own, are never touched."));
			BeginDisabled(!s.worldSpoilage);
			if (SliderFloat(Lang::T("Chance each food has spoiled (%)"), &s.worldSpoilChance, 0.0f, 100.0f, "%.0f")) {
				s.Save();
			}
			if (SliderFloat(Lang::T("Always left fresh in each container (%)"), &s.worldFreshShare, 0.0f, 100.0f, "%.0f")) {
				s.Save();
			}
			if (SliderFloat(Lang::T("Reset period (game days)"), &s.containerResetDays, 1.0f, 120.0f, "%.0f")) {
				s.Save();
			}
			EndDisabled();
			EndDisabled();
			Spacing();
			Separator();

			const auto stats = Spoilage::Snapshot(40);
			if (!Game::IsRunning()) {
				TextDisabled(Lang::T("Last Seed is not running."));
				return;
			}
			if (!s.nativeSpoilage) {
				TextDisabled(Lang::T("Native tracking is off: Last Seed's own scripts handle spoilage."));
				return;
			}
			if (!stats.active) {
				TextDisabled(Lang::T("Spoilage is switched off in Last Seed's settings (Gameplay > Spoilage), so nothing is being tracked."));
				return;
			}
			Text(Lang::T("%d stacks of food, %d items in total. Rot speed now: x%.2f"), stats.batches, stats.items, stats.speed);
				if (s.worldSpoilage) {
					Text(Lang::T("%d world containers currently hold food that spoiled before you got to them."), stats.worldContainers);
				}
			Spacing();
			if (stats.rows.empty()) {
				TextDisabled(Lang::T("You are not carrying anything that spoils."));
				return;
			}
			Text(Lang::T("Closest to spoiling first (you, your Provisions container, and your followers):"));
			for (const auto& r : stats.rows) {
				ImVec4 col(0.65f, 0.9f, 0.5f, 1.0f);  // fresh
				if (r.rottedFraction >= 0.75f) {
					col = ImVec4(0.95f, 0.45f, 0.35f, 1.0f);
				} else if (r.rottedFraction >= 0.4f) {
					col = ImVec4(0.95f, 0.8f, 0.4f, 1.0f);
				}
				TextColored(col, "%s x%d", r.food.c_str(), r.count);
				SameLine();
				TextDisabled("(%s)", r.container.c_str());
				if (r.hoursLeft >= 48.0f) {
					ProgressBar(r.rottedFraction, ImVec2(-1.0f, 0.0f), std::format("about {:.0f} days left", r.hoursLeft / 24.0f).c_str());
				} else {
					ProgressBar(r.rottedFraction, ImVec2(-1.0f, 0.0f), std::format("about {:.0f} hours left", r.hoursLeft).c_str());
				}
			}
		}

		void __stdcall RenderWater()
		{
			auto& s = Settings::Get();
			if (Checkbox(Lang::T("Enhanced waterskins"), &s.enhancedWater)) {
				s.Save();
			}
			TextWrapped(Lang::T("On: the water you fill from decides its quality (lakes, rivers and creeks are clean, swamp and marsh water is murky and must be boiled, "
				"the sea is salt, lava and blood cannot be used), you kneel down to fill or drink, and innkeepers charge by what you carry. "
				"Off: Last Seed's original rules apply unchanged (turn it off when another mod handles water)."));
			BeginDisabled(!s.enhancedWater);
			if (Checkbox(Lang::T("Kneel down to fill a waterskin or drink, then stand up"), &s.kneelToFill)) {
				s.Save();
			}
			if (Checkbox(Lang::T("Turn Animated Eating Redux's waterskins into Last Seed's when I get them"), &s.convertAerSkins)) {
				s.Save();
			}
			if (Checkbox(Lang::T("Show a waterskin in the left hand while filling"), &s.handSkin)) {
				s.Save();
			}
			if (Checkbox(Lang::T("Boiling: only a full skin, one skin for one result (applies at the next launch)"), &s.boilFullOnly)) {
				s.Save();
			}
			TextDisabled(Lang::T("Their empty skin becomes Last Seed's empty skin (equip it at the water); the others become clean skins. Takes effect for skins you get from now on."));
			if (SliderFloat(Lang::T("Seconds spent kneeling"), &s.kneelSeconds, 0.5f, 6.0f, "%.1f")) {
				s.Save();
			}
			Spacing();
			Text(Lang::T("Waterskin in the hand: position and angle"));
			bool handChanged = false;
			handChanged |= SliderFloat(Lang::T("Position X"), &s.handSkinX, -30.0f, 30.0f, "%.1f");
			handChanged |= SliderFloat(Lang::T("Position Y"), &s.handSkinY, -30.0f, 30.0f, "%.1f");
			handChanged |= SliderFloat(Lang::T("Position Z"), &s.handSkinZ, -30.0f, 30.0f, "%.1f");
			handChanged |= SliderFloat(Lang::T("Rotate X (degrees)"), &s.handSkinRX, -180.0f, 180.0f, "%.0f");
			handChanged |= SliderFloat(Lang::T("Rotate Y (degrees)"), &s.handSkinRY, -180.0f, 180.0f, "%.0f");
			handChanged |= SliderFloat(Lang::T("Rotate Z (degrees)"), &s.handSkinRZ, -180.0f, 180.0f, "%.0f");
			handChanged |= SliderFloat(Lang::T("Size"), &s.handSkinScale, 0.3f, 2.0f, "%.2f");
			if (handChanged) {
				s.Save();
			}
			if (Button(Lang::T("Show it in my hand for 10 seconds (close this menu to look)"))) {
				Water::PreviewHandSkin();
			}
			Spacing();
			Text(Lang::T("Innkeepers"));
			if (SliderInt(Lang::T("Refill what I carry (gold)"), &s.innRefillFee, 0, 100)) {
				s.Save();
			}
			if (SliderInt(Lang::T("New full waterskin when I carry nothing to refill (gold)"), &s.innWaterskinPrice, 0, 300)) {
				s.Save();
			}
			TextDisabled(Lang::T("Refilling covers every empty or part-full waterskin and empty bottle in your inventory and Provisions container."));
			EndDisabled();
			Spacing();
			TextDisabled(Lang::T("Water that is not recognised counts as clean. LastSeed.log names the water record each time you fill. Extra water types go in Data/SKSE/Plugins/LastSeedWater.ini."));
		}

		void __stdcall RenderGameplaySettings() { NativeMcm::DrawPage(0); }
		void __stdcall RenderNeedsSettings() { NativeMcm::DrawPage(1); }
		void __stdcall RenderVitalitySettings() { NativeMcm::DrawPage(2); }
		void __stdcall RenderAlcoholDiseaseSettings() { NativeMcm::DrawPage(3); }
		void __stdcall RenderFoodSpoilageSettings() { NativeMcm::DrawPage(4); }
		void __stdcall RenderOtherSettings() { NativeMcm::DrawPage(5); }
		void __stdcall RenderInterfaceSettings() { NativeMcm::DrawPage(6); }
		void __stdcall RenderProfiles() { NativeMcm::DrawProfiles(); }
		void __stdcall RenderFoodLists() { NativeFoodLists::Draw(); }

		std::atomic<bool> registered{ false };
	}

	bool Registered() { return registered; }

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			SKSE::log::warn("SKSE Menu Framework not found: no HUD bars or settings page (Last Seed keeps its SkyUI meters)");
			return;
		}
		SKSEMenuFramework::SetSection("Last Seed");
		SKSEMenuFramework::AddSectionItem("Overview", RenderOverview);
		SKSEMenuFramework::AddSectionItem("HUD", RenderHud);
		SKSEMenuFramework::AddSectionItem("Spoilage", RenderSpoilage);
		SKSEMenuFramework::AddSectionItem("Water", RenderWater);
		SKSEMenuFramework::AddSectionItem("Gameplay Settings", RenderGameplaySettings);
		SKSEMenuFramework::AddSectionItem("Primary Needs", RenderNeedsSettings);
		SKSEMenuFramework::AddSectionItem("Vitality", RenderVitalitySettings);
		SKSEMenuFramework::AddSectionItem("Alcohol, Skooma & Disease", RenderAlcoholDiseaseSettings);
		SKSEMenuFramework::AddSectionItem("Food Spoilage Settings", RenderFoodSpoilageSettings);
		SKSEMenuFramework::AddSectionItem("Interface Settings", RenderInterfaceSettings);
		SKSEMenuFramework::AddSectionItem("Other Settings", RenderOtherSettings);
		SKSEMenuFramework::AddSectionItem("Profiles", RenderProfiles);
		SKSEMenuFramework::AddSectionItem("Food & Drink Lists", RenderFoodLists);
		SKSEMenuFramework::AddHudElement(Hud::Render);
		registered = true;
		SKSE::log::info("Registered with SKSE Menu Framework {}", SKSEMenuFramework::GetMenuFrameworkVersion());
	}
}

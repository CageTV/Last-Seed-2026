/*
 * Last Seed 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#include "PCH.h"
#include "Water.h"
#include "Ids.h"
#include "Settings.h"

namespace Water
{
	namespace
	{
		struct Rule
		{
			const char*  plugin;
			std::uint32_t local;  // record number inside that plugin (what the file-local FormID is)
			int          kind;
		};

		// Water records by their identity in the plugin that defines them; a water record that another mod overrides (CS Water Mod overrides
		// nearly all of them) keeps its number, so these keep working.
		constexpr Rule kBuiltIn[] = {
			{ "Skyrim.esm", 0x105CC3, 2 },    // DefaultMarshWater
			{ "Skyrim.esm", 0x105CC4, 2 },    // DefaultMarshWaterTransition
			{ "Skyrim.esm", 0x062A72, 2 },    // MurkyWater
			{ "Skyrim.esm", 0x051353, 3 },    // LavaWater
			{ "Dawnguard.esm", 0x00C7C2, 2 }, // DLC01DarkFallCaveDarkStillWater
			{ "Dawnguard.esm", 0x0042B7, 3 }, // DLC1BloodWater
			{ "Dawnguard.esm", 0x014B86, 3 }, // LavaSettings
			{ "Dawnguard.esm", 0x014B88, 3 }, // LavaSettingsDUPLICATE001
			{ "Dragonborn.esm", 0x01DB5F, 3 },// DLC2dunKolbjornBlood
			{ "Dragonborn.esm", 0x01DFF1, 3 },// DLC2ApocryphaWater
			{ "Dragonborn.esm", 0x02ADEC, 3 },// DLC2ApocryphaWaterTamriel
			{ "Dragonborn.esm", 0x03731A, 3 },// DLC2ApocryphaWaterSmall
			{ "ccbgssse025-advdsgs.esm", 0x000AC8, 2 },  // ccBGSSSE025_MurkyWaterFlow
			{ "ccbgssse025-advdsgs.esm", 0x000BBB, 2 },  // ccBGSSSE025_MurkyWaterFlow2
			{ "CS Water Mod.esp", 0x00001C, 2 },  // CSWMorthalWaterFlowBlend
			{ "CS Water Mod.esp", 0x00001D, 2 },  // CSWMorthalWater
			{ "CS Water Mod.esp", 0x000820, 2 },  // CSWIntWaterWaistHeightStillDirty
			{ "CS Water Mod.esp", 0x000821, 2 },  // CSWIntWaterAnkleHeightStillDirty
			{ "OblivionRealmsSerie.esp", 0x0036A6, 3 },  // murder_BloodWater01
			{ "Gray Fox Cowl.esm", 0x002707, 3 },        // manny_GF_Water_Lava
		};

		std::once_flag                                    built;
		std::unordered_map<RE::FormID, int>               byForm;  // runtime FormID -> kind (1 clean, 2 murky, 3 unfit)

		std::string Lower(std::string a_s)
		{
			std::transform(a_s.begin(), a_s.end(), a_s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return a_s;
		}

		void Add(const std::string& a_plugin, std::uint32_t a_local, int a_kind)
		{
			auto* dh = RE::TESDataHandler::GetSingleton();
			if (!dh || !dh->LookupModByName(a_plugin)) {
				return;
			}
			if (auto* form = dh->LookupForm(a_local, a_plugin)) {
				byForm[form->GetFormID()] = a_kind;
			}
		}

		// Data/SKSE/Plugins/LastSeedWater.ini (optional), one water record per line:
		//   murky=Some Mod.esp|0x00123456      (fills a skin with dirty water)
		//   unfit=Some Mod.esp|0x00123456      (nothing can be filled there)
		//   clean=Some Mod.esp|0x00123456      (clean, overrides the built-in list)
		void ReadExtra()
		{
			std::ifstream in("Data/SKSE/Plugins/LastSeedWater.ini");
			if (!in) {
				return;
			}
			std::string line;
			while (std::getline(in, line)) {
				const auto eq = line.find('=');
				const auto bar = line.find('|');
				if (line.empty() || line[0] == ';' || eq == std::string::npos || bar == std::string::npos || bar < eq) {
					continue;
				}
				const auto key = Lower(line.substr(0, eq));
				int kind = key == "murky" ? 2 : key == "unfit" ? 3 : key == "clean" ? 1 : 0;
				if (!kind) {
					continue;
				}
				std::string plugin = line.substr(eq + 1, bar - eq - 1);
				std::string id = line.substr(bar + 1);
				while (!plugin.empty() && plugin.back() == ' ') plugin.pop_back();
				while (!plugin.empty() && plugin.front() == ' ') plugin.erase(plugin.begin());
				while (!id.empty() && (id.back() == ' ' || id.back() == '\r')) id.pop_back();
				try {
					Add(plugin, static_cast<std::uint32_t>(std::stoul(id, nullptr, 16)), kind);
				} catch (...) {
				}
			}
		}

		void Build()
		{
			for (const auto& r : kBuiltIn) {
				Add(r.plugin, r.local, r.kind);
			}
			ReadExtra();
			SKSE::log::info("[Water] {} water records are classified (built in + LastSeedWater.ini)", byForm.size());
		}

		// Skyrim.esm's marsh regions (WeatherTundraMarsh, WeatherTundraMarshNoPrecip, AlexTundraMarsh01-12, TundraMarshMegan01-03)
		bool IsMarshRegion(RE::FormID a_id)
		{
			static constexpr RE::FormID kMarsh[] = { 0x0C5855, 0x1046C8, 0x0530D3, 0x051C8F, 0x051C88, 0x04B66F, 0x04B66E, 0x02E8C8, 0x02E89F, 0x0BF1DD, 0x0BEDE2, 0x0BEDE1,
				0x0B9BC0, 0x0B9B5D, 0x0AE781, 0x09E494, 0x092DA8 };
			for (auto id : kMarsh) {
				if (id == a_id) {
					return true;
				}
			}
			return false;
		}

		int KindOf(RE::TESWaterForm* a_water, std::string& a_how)
		{
			int kind = 1;
			a_how = "default";
			if (auto it = byForm.find(a_water->GetFormID()); it != byForm.end()) {
				kind = it->second;
				a_how = "list";
			} else if (const char* edid = a_water->GetFormEditorID(); edid && *edid) {
				const auto n = Lower(edid);
				auto has = [&](std::initializer_list<const char*> a_words) {
					for (auto* w : a_words) {
						if (n.find(w) != std::string::npos) {
							return true;
						}
					}
					return false;
				};
				if (has({ "blood", "lava", "apocrypha", "acid", "poison" })) {
					kind = 3;
					a_how = "name";
				} else if (has({ "marsh", "murky", "swamp", "dirty", "sewer", "bog", "stagnant", "morthal" })) {
					kind = 2;
					a_how = "name";
				}
			}
			return kind;
		}
	}

	int Kind()
	{
		std::call_once(built, Build);

		auto* pc = RE::PlayerCharacter::GetSingleton();
		if (!pc) {
			return 1;
		}
		// Three places know the water: the engine's record for the water the player is in (loadedData), the cell's water and the worldspace's. The first can lag
		// behind (it was a river record while standing at Morthal's marsh), so the worse of the first two decides; the worldspace's is only logged.
		RE::TESWaterForm* player = pc->loadedData ? pc->loadedData->currentWaterType : nullptr;
		RE::TESWaterForm* cellWater = nullptr;
		if (auto* cell = pc->GetParentCell()) {
			if (auto* x = cell->extraList.GetByType<RE::ExtraCellWaterType>(); x && x->water) {
				cellWater = x->water;
			}
		}
		RE::TESWaterForm* world = nullptr;
		if (auto* ws = pc->GetWorldspace(); ws && ws->worldWater) {
			world = ws->worldWater;
		}
		if (!player && !cellWater && !world) {
			SKSE::log::info("[Water] no water record under the player: treated as clean");
			return 1;
		}

		std::string how;
		int         kind = 1;
		auto        describe = [&](const char* a_name, RE::TESWaterForm* a_water) {
            if (!a_water) {
                return std::string(a_name) + " none";
            }
            const int k = KindOf(a_water, how);
            const char* e = a_water->GetFormEditorID();
            return std::format("{} {:08X} '{}' ({}) {}", a_name, a_water->GetFormID(), e ? e : "", how, k == 1 ? "clean" : k == 2 ? "murky" : "unfit");
		};
		std::string line = describe("player", player) + " | " + describe("cell", cellWater) + " | " + describe("worldspace", world);
		if (player) {
			kind = std::max(kind, KindOf(player, how));
		}
		if (cellWater) {
			kind = std::max(kind, KindOf(cellWater, how));
		}
		// Hjaalmarch's swamps carry the same river water record as a mountain stream (POITundra25: RiverWaterFlow), so the water record cannot tell them
		// apart. The cell's regions can: the marsh regions of Skyrim.esm.
		if (kind == 1) {
			if (auto* cell = pc->GetParentCell()) {
				if (auto* regions = cell->GetRegionList(false)) {
					for (auto* r : *regions) {
						if (r && IsMarshRegion(r->GetFormID())) {
							kind = 2;
							line += std::format(" | marsh region {:08X}", r->GetFormID());
							break;
						}
					}
				}
			}
		}
		SKSE::log::info("[Water] {} -> {}", line, kind == 1 ? "clean" : kind == 2 ? "murky" : "unfit");
		return kind;
	}

	void ApplyBoilRule()
	{
		const auto& cfg = Settings::Get();
		auto*       dh = RE::TESDataHandler::GetSingleton();
		if (!dh || !cfg.enhancedWater || !cfg.boilFullOnly) {
			return;
		}
		// _Seed_RecipeFoodCleanWaterskin1 / 2 and _Seed_RecipeFoodCookingWater1 / 2
		constexpr RE::FormID recipes[] = { 0x0009B3, 0x0009B4, 0x000AB5, 0x000AB4 };
		int                  off = 0;
		for (auto local : recipes) {
			auto* r = dh->LookupForm<RE::BGSConstructibleObject>(ids::Ls(local), "LastSeed.esp");
			if (r && r->benchKeyword) {
				r->benchKeyword = nullptr;  // no workbench: no menu lists it
				++off;
			}
		}
		SKSE::log::info("[Water] boiling is one skin for one result: {} partly-drunk-skin recipe(s) taken off the cooking pot", off);
	}

	namespace
	{
		RE::NiPointer<RE::NiNode> handModel;
	}

	void HandSkin(bool a_show)
	{
		auto* pc = RE::PlayerCharacter::GetSingleton();
		if (!pc) {
			return;
		}
		if (handModel) {  // always take the previous one off first (a second fill, or a rise that never came)
			if (auto* parent = handModel->parent) {
				parent->DetachChild(handModel.get());
			}
			handModel.reset();
		}
		const auto& cfg = Settings::Get();
		if (!a_show || !cfg.handSkin || !cfg.enhancedWater) {
			return;
		}
		auto* root = pc->Get3D(false);
		auto* hand = root ? root->GetObjectByName("NPC L Hand [LHnd]") : nullptr;
		auto* handNode = hand ? hand->AsNode() : nullptr;
		if (!handNode) {
			SKSE::log::warn("[Hand] no left hand bone: no skin shown");
			return;
		}
		// the model of Last Seed's own full clean skin
		auto*       skin = RE::TESDataHandler::GetSingleton()->LookupForm<RE::TESObjectMISC>(ids::Ls(0x0009AF), "LastSeed.esp");
		std::string path;
		if (auto* alch = RE::TESDataHandler::GetSingleton()->LookupForm<RE::AlchemyItem>(ids::Ls(0x0009AF), "LastSeed.esp")) {
			path = alch->GetModel() ? alch->GetModel() : "";
		} else if (skin) {
			path = skin->GetModel() ? skin->GetModel() : "";
		}
		if (path.empty()) {
			SKSE::log::warn("[Hand] the skin has no model path");
			return;
		}
		if (path.size() < 7 || _strnicmp(path.c_str(), "meshes", 6) != 0) {
			path = "meshes\\" + path;
		}
		RE::BSModelDB::DBTraits::ArgsType args{};
		args.unk8 = false;
		args.unkA = false;
		args.postProcess = false;
		RE::NiPointer<RE::NiNode> model;
		if (RE::BSModelDB::Demand(path.c_str(), model, args) != RE::BSResource::ErrorCode::kNone || !model) {
			SKSE::log::warn("[Hand] could not load {}", path);
			return;
		}
		// The model's own root is a fade node, which fades with its owner reference and can stay invisible when hung on a bone: its parts go into a plain
		// holder node instead, and that is what is attached to the hand.
		auto* holder = RE::NiNode::Create(0);
		if (!holder) {
			return;
		}
		std::vector<RE::NiPointer<RE::NiAVObject>> parts;
		for (auto& child : model->GetChildren()) {
			if (child) {
				parts.push_back(child);
			}
		}
		for (auto& part : parts) {
			RE::NiPointer<RE::NiAVObject> out;
			model->DetachChild(part.get(), out);
			holder->AttachChild(part.get(), true);
		}
		constexpr float kDeg = 3.14159265f / 180.0f;
		holder->local.translate = { cfg.handSkinX, cfg.handSkinY, cfg.handSkinZ };
		holder->local.rotate.SetEulerAnglesXYZ(cfg.handSkinRX * kDeg, cfg.handSkinRY * kDeg, cfg.handSkinRZ * kDeg);
		holder->local.scale = cfg.handSkinScale;
		handNode->AttachChild(holder, true);
		RE::NiUpdateData updateData{};
		holder->Update(updateData);
		handModel.reset(holder);
		SKSE::log::info("[Hand] skin model {} on the left hand (bound radius {:.1f}, world scale {:.2f}, {} parts)", path, holder->worldBound.radius, holder->world.scale, parts.size());
	}

	void PreviewHandSkin()
	{
		SKSE::GetTaskInterface()->AddTask([]() { HandSkin(true); });
		std::thread([]() {
			std::this_thread::sleep_for(std::chrono::seconds(10));
			SKSE::GetTaskInterface()->AddTask([]() { HandSkin(false); });
		}).detach();
	}
}

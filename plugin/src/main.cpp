/*
 * Last Seed 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#include "PCH.h"
#include "AutoStart.h"
#include "Game.h"
#include "GridInv.h"
#include "Hud.h"
#include "Compat.h"
#include "DiseaseWidget.h"
#include "FoodAuto.h"
#include "Hotkeys.h"
#include "HunterbornIds.h"
#include "Menu.h"
#include "OldMeters.h"
#include "Settings.h"
#include "Water.h"
#include "AerSkins.h"
#include "Spoilage.h"

namespace
{
	void SetupLog()
	{
		const auto dir = SKSE::log::log_directory();
		if (!dir) {
			return;
		}
		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>((*dir / "LastSeed.log").string(), true);
		auto log = std::make_shared<spdlog::logger>("LastSeed", std::move(sink));
		log->set_level(spdlog::level::info);
		log->flush_on(spdlog::level::info);
		log->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
		spdlog::set_default_logger(std::move(log));
	}

	// ---------- Papyrus: LastSeedNative ----------
	// True while the HUD bars are drawn, so Last Seed's own SkyUI meters can step aside (hooked up in a later phase).
	void SetOldMeterWidgetRoot(RE::StaticFunctionTag*, std::int32_t a_meter, RE::BSFixedString a_root) { OldMeters::SetRoot(a_meter, a_root.c_str()); }

	bool HudBarsActive(RE::StaticFunctionTag*)
	{
		return Menu::Registered() && Settings::Get().hudEnabled;
	}

	bool AutoStartEnabled(RE::StaticFunctionTag*)
	{
		return Settings::Get().autoStart;
	}

	bool JailPenalty(RE::StaticFunctionTag*)
	{
		return Settings::Get().jailPenalty;
	}

	bool CarriageMeal(RE::StaticFunctionTag*)
	{
		return Settings::Get().carriageMeal;
	}

	bool AskWineBottle(RE::StaticFunctionTag*)
	{
		return Settings::Get().askWineBottle;
	}

	// ---- waterskins (Water.cpp) ----
	bool EnhancedWater(RE::StaticFunctionTag*) { return Settings::Get().enhancedWater; }
	bool KneelToFill(RE::StaticFunctionTag*) { return Settings::Get().enhancedWater && Settings::Get().kneelToFill; }
	float KneelSeconds(RE::StaticFunctionTag*) { return Settings::Get().kneelSeconds; }
	void  HandSkin(RE::StaticFunctionTag*, bool a_show) { SKSE::GetTaskInterface()->AddTask([a_show]() { Water::HandSkin(a_show); }); }

	// Plays an idle on the player. Papyrus' PlayIdle and Debug.SendAnimationEvent do nothing visible for the player here (tested in game), so this
	// asks the player's AI process directly (what the console's playidle does); the console command itself is the fallback.
	void PlayIdleConsole(RE::StaticFunctionTag*, RE::BSFixedString a_idle)
	{
		std::string name = a_idle.c_str() ? a_idle.c_str() : "";
		if (name.empty() || name.find_first_of(" ;\"") != std::string::npos) {
			return;
		}
		SKSE::GetTaskInterface()->AddTask([name]() {
			auto* pc = RE::PlayerCharacter::GetSingleton();
			if (!pc) {
				return;
			}
			RE::FormID id = name == "IdleBlessingKneelEnter" ? 0xF11EE : name == "IdleBlessingKneelExit" ? 0xF11EF : 0;
			if (id) {
				auto* idle = RE::TESForm::LookupByID<RE::TESIdleForm>(id);
				auto* proc = pc->GetActorRuntimeData().currentProcess;
				if (idle && proc) {
					const bool ok = proc->PlayIdle(pc, idle, nullptr);
					SKSE::log::info("[Kneel] {} -> process PlayIdle {}", name, ok);
					if (ok) {
						return;
					}
					// refused: send the idle's own animation event (the graph plays it whatever the AI process thinks), then the console command as well
					const bool sent = pc->NotifyAnimationGraph(idle->animEventName);
					SKSE::log::info("[Kneel] {} -> animation event '{}' {}", name, idle->animEventName.c_str(), sent);
					if (sent) {
						return;
					}
				}
				SKSE::log::warn("[Kneel] {}: idle {} process {}", name, idle != nullptr, proc != nullptr);
			}
			if (name == "ResetRoot") {
				pc->NotifyAnimationGraph("IdleForceDefaultState");
				SKSE::log::info("[Kneel] reset");
				return;
			}
			const auto factory = RE::IFormFactory::GetConcreteFormFactoryByType<RE::Script>();
			if (!factory) {
				return;
			}
			if (auto* script = static_cast<RE::Script*>(factory->Create())) {
				script->SetCommand("player.playidle " + name);
				script->CompileAndRun(pc);
				delete script;
				SKSE::log::info("[Kneel] {} -> console command", name);
			}
		});
	}
	std::int32_t InnRefillFee(RE::StaticFunctionTag*) { return Settings::Get().innRefillFee; }
	std::int32_t InnWaterskinPrice(RE::StaticFunctionTag*) { return Settings::Get().innWaterskinPrice; }
	std::int32_t WaterKind(RE::StaticFunctionTag*) { return Water::Kind(); }

	bool NativeSpoilage(RE::StaticFunctionTag*)
	{
		return Spoilage::Active();
	}

	bool NativeWorldSpoilage(RE::StaticFunctionTag*)
	{
		return Spoilage::WorldActive();
	}

	// The record number a script should pass to Game.GetFormFromFile for a record of another mod (a_id as in that mod's regular plugin): Hunterborn's ESL edition
	// renumbers its records, so its food ids are translated; every other plugin's ids come back unchanged.
	std::int32_t ModFormId(RE::StaticFunctionTag*, std::int32_t a_id, RE::BSFixedString a_plugin)
	{
		return static_cast<std::int32_t>(HunterbornIds::Fix(a_plugin.c_str(), static_cast<unsigned>(a_id)));
	}

	bool RegisterPapyrus(RE::BSScript::IVirtualMachine* a_vm)
	{
		a_vm->RegisterFunction("ModFormId", "LastSeedNative", ModFormId);
		a_vm->RegisterFunction("HudBarsActive", "LastSeedNative", HudBarsActive);
		a_vm->RegisterFunction("SetOldMeterWidgetRoot", "LastSeedNative", SetOldMeterWidgetRoot);
		a_vm->RegisterFunction("AutoStartEnabled", "LastSeedNative", AutoStartEnabled);
		a_vm->RegisterFunction("AskWineBottle", "LastSeedNative", AskWineBottle);
		a_vm->RegisterFunction("JailPenalty", "LastSeedNative", JailPenalty);
		a_vm->RegisterFunction("CarriageMeal", "LastSeedNative", CarriageMeal);
		a_vm->RegisterFunction("NativeSpoilage", "LastSeedNative", NativeSpoilage);
		a_vm->RegisterFunction("EnhancedWater", "LastSeedNative", EnhancedWater);
		a_vm->RegisterFunction("KneelToFill", "LastSeedNative", KneelToFill);
		a_vm->RegisterFunction("KneelSeconds", "LastSeedNative", KneelSeconds);
		a_vm->RegisterFunction("HandSkin", "LastSeedNative", HandSkin);
		a_vm->RegisterFunction("PlayIdleConsole", "LastSeedNative", PlayIdleConsole);
		a_vm->RegisterFunction("InnRefillFee", "LastSeedNative", InnRefillFee);
		a_vm->RegisterFunction("InnWaterskinPrice", "LastSeedNative", InnWaterskinPrice);
		a_vm->RegisterFunction("WaterKind", "LastSeedNative", WaterKind);
		a_vm->RegisterFunction("NativeWorldSpoilage", "LastSeedNative", NativeWorldSpoilage);
		return true;
	}

	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		switch (a_msg->type) {
		case SKSE::MessagingInterface::kPostLoad:
			Menu::Register();  // SKSE Menu Framework loads after us alphabetically, so register once everything is loaded
			DiseaseWidget::MergeDefinitions();  // before Disease Widget reads its definitions at kDataLoaded
			break;
		case SKSE::MessagingInterface::kDataLoaded:
			Game::Init();
			OldMeters::Init();
			Spoilage::Init();
			Spoilage::Begin();
			Compat::Apply();
			AerSkins::Init();
			Water::ApplyBoilRule();
			Hotkeys::Init();
			AutoStart::Begin();
			break;
		case SKSE::MessagingInterface::kPostLoadGame:
		case SKSE::MessagingInterface::kNewGame:
			Hotkeys::OnGameLoaded();
			Hud::OnGameLoaded();
			FoodAuto::OnGameLoaded();
			AerSkins::OnGameLoaded();
			std::thread([]() {
				std::this_thread::sleep_for(std::chrono::seconds(20));
				DiseaseWidget::LogActiveDiseases();
			}).detach();
			break;
		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	SetupLog();
	SKSE::log::info("LastSeed.dll 1.4.21, game {}", REL::Module::get().version().string());
	Settings::Get().Load();
	Spoilage::Register();
	SKSE::GetPapyrusInterface()->Register(RegisterPapyrus);
	SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
	GridInv::Register();
	return true;
}

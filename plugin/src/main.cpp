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

	bool AskWineBottle(RE::StaticFunctionTag*)
	{
		return Settings::Get().askWineBottle;
	}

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
		a_vm->RegisterFunction("NativeSpoilage", "LastSeedNative", NativeSpoilage);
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
			Hotkeys::Init();
			AutoStart::Begin();
			break;
		case SKSE::MessagingInterface::kPostLoadGame:
		case SKSE::MessagingInterface::kNewGame:
			Hotkeys::OnGameLoaded();
			Hud::OnGameLoaded();
			FoodAuto::OnGameLoaded();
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
	SKSE::log::info("LastSeed.dll 1.4.5, game {}", REL::Module::get().version().string());
	Settings::Get().Load();
	Spoilage::Register();
	SKSE::GetPapyrusInterface()->Register(RegisterPapyrus);
	SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
	GridInv::Register();
	return true;
}

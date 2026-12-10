/*
 * Last Seed 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#include "PCH.h"
#include "AerSkins.h"
#include "FoodAuto.h"
#include "Ids.h"
#include "Settings.h"
#include "Water.h"

namespace AerSkins
{
	namespace
	{
		struct Pair
		{
			RE::TESBoundObject* aer{};  // Animated Eating Redux's item
			RE::TESBoundObject* ls{};   // the Last Seed item it becomes
			const char*         name;
		};

		Pair                       pairs[4]{};  // 0 = empty, 1 = 1/3, 2 = 2/3, 3 = 3/3
		RE::TESBoundObject*        dirtyFull{};  // _Seed_Waterskin3 (dirty, full)
		RE::TESBoundObject*        lsSkins[9]{};  // every Last Seed waterskin (to tell whether the player carries one)
		bool                       ready = false;
		std::atomic<bool>          converting{ false };
		std::atomic<std::int64_t>  loadedAt{ 0 };  // steady-clock seconds of the last load / new game

		std::int64_t Now() { return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

		bool Active() { return ready && Settings::Get().enhancedWater && Settings::Get().convertAerSkins; }

		RE::TESBoundObject* Find(const char* a_plugin, RE::FormID a_local)
		{
			auto* dh = RE::TESDataHandler::GetSingleton();
			auto* f = dh ? dh->LookupForm(a_local, a_plugin) : nullptr;
			return f ? f->As<RE::TESBoundObject>() : nullptr;
		}

		int IndexOf(const RE::TESForm* a_form)
		{
			for (int i = 1; i < 4; ++i) {  // not 0: the empty skin stays Animated Eating Redux's (a misc item you refill with its own kneel)
				if (pairs[i].aer && pairs[i].aer == a_form) {
					return i;
				}
			}
			return -1;
		}

		bool PlayerHasLastSeedSkin()
		{
			auto* pc = RE::PlayerCharacter::GetSingleton();
			if (!pc) {
				return false;
			}
			for (auto* s : lsSkins) {
				if (s && pc->GetItemCount(s) > 0) {
					return true;
				}
			}
			return false;
		}

		// Runs on the game thread (queued from the listener, so the inventory is not changed inside its own event).
		void Convert(int a_index, int a_count, bool a_swallow, bool a_fromWater = false)
		{
			auto* pc = RE::PlayerCharacter::GetSingleton();
			if (!pc || a_index < 0 || !pairs[a_index].aer || !pairs[a_index].ls) {
				return;
			}
			const int have = pc->GetItemCount(pairs[a_index].aer);
			const int n = std::min(have, a_count);
			if (n <= 0) {
				return;
			}
			RE::TESBoundObject* result = pairs[a_index].ls;
			if (a_fromWater && a_index == 3 && Water::Kind() == 2) {
				result = dirtyFull ? dirtyFull : result;  // Animated Eating Redux's own refill in swamp water: Last Seed's dirty full skin
			}
			converting = true;
			pc->RemoveItem(pairs[a_index].aer, n, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
			if (!a_swallow) {
				pc->AddObjectToContainer(result, nullptr, n, nullptr);
			}
			converting = false;
			SKSE::log::info("[Skins] {} x {} -> {}", n, pairs[a_index].name, a_swallow ? "removed (Animated Eating Redux's automatic skin; you already carry Last Seed's)" : "Last Seed's skin");
		}

		class Sink : public RE::BSTEventSink<RE::TESContainerChangedEvent>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const RE::TESContainerChangedEvent* a_event, RE::BSTEventSource<RE::TESContainerChangedEvent>*) override
			{
				if (!a_event || converting || !Active() || a_event->newContainer != 0x14 || a_event->itemCount <= 0) {
					return RE::BSEventNotifyControl::kContinue;
				}
				const int idx = IndexOf(RE::TESForm::LookupByID(a_event->baseObj));
				if (idx < 0) {
					return RE::BSEventNotifyControl::kContinue;
				}
				// Animated Eating Redux's own maintenance adds one 3/3 (from nowhere) shortly after every load when the player has none of its skins
				const bool automatic = idx == 3 && a_event->oldContainer == 0 && a_event->itemCount == 1 && Now() - loadedAt.load() < 120;
				const int  count = a_event->itemCount;
				const bool fromWater = idx == 3 && !automatic && a_event->oldContainer == 0;  // its refill makes the full skin from nothing
				SKSE::GetTaskInterface()->AddTask([idx, count, automatic, fromWater]() {
					Convert(idx, count, automatic && PlayerHasLastSeedSkin(), fromWater);
				});
				return RE::BSEventNotifyControl::kContinue;
			}
		};
		Sink sink;
	}

	void Init()
	{
		auto* dh = RE::TESDataHandler::GetSingleton();
		if (!dh || !dh->LookupModByName("AnimatedEatingRedux.esp")) {
			SKSE::log::info("[Skins] Animated Eating Redux is not loaded: nothing to convert");
			return;
		}
		constexpr RE::FormID aerIds[4] = { 0xBC6F2D, 0xBC6F2A, 0xBC6F2B, 0xBC6F2C };
		constexpr RE::FormID lsIds[4] = { 0x0009B1, 0x0009AB, 0x0009AD, 0x0009AF };  // _Seed_WaterskinEmpty, _Seed_Waterskin1Clean, _Seed_WaterSkin2Clean, _Seed_Waterskin3Clean
		constexpr const char* names[4] = { "Waterskin, empty", "Waterskin, 1/3", "Waterskin, 2/3", "Waterskin, 3/3" };
		for (int i = 0; i < 4; ++i) {
			pairs[i] = { Find("AnimatedEatingRedux.esp", aerIds[i]), Find("LastSeed.esp", ids::Ls(lsIds[i])), names[i] };
			if (!pairs[i].aer || !pairs[i].ls) {
				SKSE::log::warn("[Skins] {}: form not found (Animated Eating Redux {}, Last Seed {}): conversion off", names[i], pairs[i].aer != nullptr, pairs[i].ls != nullptr);
				return;
			}
		}
		constexpr RE::FormID allLs[9] = { 0x0009AA, 0x0009AB, 0x0009AC, 0x0009AD, 0x0009AE, 0x0009AF, 0x0009B1, 0x0009B0, 0x000BEE };
		for (int i = 0; i < 9; ++i) {
			lsSkins[i] = Find("LastSeed.esp", ids::Ls(allLs[i]));
		}
		dirtyFull = lsSkins[4];  // 0009AE
		// Until they are converted, Last Seed must not ask what these items are
		for (int i = 1; i < 4; ++i) {
			if (auto* potion = pairs[i].aer->As<RE::AlchemyItem>()) {
				FoodAuto::MarkNotFood(potion);
			}
		}
		RE::ScriptEventSourceHolder::GetSingleton()->AddEventSink(&sink);
		ready = true;
		SKSE::log::info("[Skins] Animated Eating Redux's waterskins are converted into Last Seed's");
	}

	void OnGameLoaded()
	{
		if (!ready) {
			return;
		}
		loadedAt = Now();
		std::thread([]() {
			std::this_thread::sleep_for(std::chrono::seconds(6));  // the save has finished loading
			SKSE::GetTaskInterface()->AddTask([]() {
				if (!Active()) {
					return;
				}
				auto* pc = RE::PlayerCharacter::GetSingleton();
				if (!pc) {
					return;
				}
				for (int i = 1; i < 4; ++i) {
					if (const int n = pc->GetItemCount(pairs[i].aer); n > 0) {
						Convert(i, n, false);
					}
				}
			});
		}).detach();
	}
}

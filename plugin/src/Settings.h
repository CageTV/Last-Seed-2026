/*
 * Last Seed 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#pragma once

// LastSeed.dll settings, stored in Data/SKSE/Plugins/LastSeed.ini (edited from the SKSE Menu Framework page).
struct Settings
{
	// [General]
	bool  waitForFrostfall = true;   // with Frostfall installed, start Last Seed only after Frostfall has started (like Frostfall's own pattern)
	float freshLeft = 0.532f;         // freshness bar: left edge, fraction of the screen width
	float freshWidth = 0.390f;        // freshness bar: width, fraction of the screen width
	float freshOffsetY = 0.0f;        // freshness bar: moves it down (+) or up (-), in 720p stage units
	bool  keywordFoods = true;        // foods Last Seed does not list spoil too, found by Skyrim's Vendor Item Food keywords
	float rawFoodHours = 48.0f;       // ... raw ones (VendorItemFoodRaw)
	float otherFoodHours = 120.0f;    // ... everything else (VendorItemFood)
	bool  baitCompat = true;          // spoiled food goes on the bait list of any fishing mod
	bool  autoClassifyFoods = true;   // foods Last Seed does not know get its food keywords at game start instead of a question (FoodAuto)
	bool  freshnessBar = true;        // thin freshness bar over the item card while hovering a food that spoils
	bool  worldSpoilage = true;       // food in world containers spoils (LastSeed.dll), and is restocked fresh after the reset period
	float worldSpoilChance = 40.0f;   // % chance each food in a world container has spoiled when first seen (replaces Last Seed's Container Spoilage Rate)
	float worldFreshShare = 25.0f;    // % of the food in each world container that is always left fresh
	float containerResetDays = 30.0f; // game days before a world container's spoiled food is made fresh again and re-rolled
	bool  nativeSpoilage = true;     // food spoilage runs in LastSeed.dll instead of Last Seed's Papyrus trackers
	bool  autoStart = true;          // start Last Seed on its own the first time the player is outside and in control
	bool  jailPenalty = true;        // Chesko's original: after serving jail time every need jumps to level 4 (off: the time served costs nothing)
	bool  carriageMeal = true;      // after a carriage ride you eat and drink from your food to make up for the ride (up to the level you had before)
	bool  askWineBottle = true;     // picking up an empty wine bottle asks whether to clean it for water (Last Seed's original question)
	bool  enhancedWater = true;     // waterskins: quality follows the source (lake and river clean, swamp murky, sea salt) and the inn prices below; off = Last Seed's original water rules (for other water mods)
	bool  boilFullOnly = true;      // cooking pot: only a full skin can be boiled (one skin, one result)
	bool  convertAerSkins = true;   // Animated Eating Redux's waterskins become Last Seed's the moment you get them (needs enhancedWater)
	bool  kneelToFill = true;       // kneel down to fill or drink at the water, then stand up (needs enhancedWater)
	bool  handSkin = true;          // a waterskin in the left hand while kneeling to fill
	float handSkinX = 6.1f, handSkinY = -1.9f, handSkinZ = 11.3f;     // offset from the hand bone (game units), tuned in game
	float handSkinRX = 99.0f, handSkinRY = -180.0f, handSkinRZ = -41.0f;  // rotation (degrees), tuned in game
	float handSkinScale = 1.0f;
	float kneelSeconds = 2.0f;      // how long the player stays down
	int   innRefillFee = 5;         // gold for an innkeeper to refill the empty skins and bottles you carry
	int   innWaterskinPrice = 25;   // gold for a new full waterskin of clean water when you carry nothing to refill

	// [HUD]
	bool  hudEnabled = true;
	int   displayMode = 1;           // 0 = always, 1 = contextual (fade out while comfortable and unchanged)
	int   fillMode = 0;              // 0 = bars show how well off you are (drain as a need grows), 1 = bars show the need itself
	int   layout = 0;                // 0 = 2 x 2 grid, 1 = single row, 2 = free: every bar placed on its own (ignored while matching Frostfall's layout)
	int   orientation = 0;           // grouped layouts: 0 = standing bars, 1 = bars lying flat (ignored while matching Frostfall's layout)
	bool  flipFill = false;          // grouped layouts: fill from the other end (top / right) (ignored while matching Frostfall's layout)
	bool  stackUnderFrostfall = true;  // put the group directly below Frostfall's bars (needs Frostfall.dll's HUD on)
	bool  matchFrostfall = true;     // while stacked: use Frostfall's bar size, spacing, layout and icon setting
	float stackGap = 18.0f;          // pixels at 1080p between Frostfall's group and this one
	float posX = 0.975f;             // right edge of the bar group, fraction of screen width (when not stacked)
	float posY = 0.78f;              // vertical centre of the bar group, fraction of screen height (when not stacked)
	float scale = 1.0f;
	float opacity = 0.90f;
	float barLength = 96.0f;         // pixels at 1080p, before scale (when not matching Frostfall)
	float barThickness = 8.0f;
	float spacing = 10.0f;
	float contextualSeconds = 6.0f;
	bool  showHunger = true;
	bool  showThirst = true;
	bool  showFatigue = true;
	bool  showVitality = true;
	bool  showIcons = true;

	// Free layout (layout 2): where each bar sits (its centre, fractions of the screen), whether it lies flat, and which end it fills from.
	// Order: hunger, thirst, fatigue, vitality.
	static constexpr int kBars = 4;
	struct FreeBar
	{
		float x = 0.975f;
		float y = 0.8f;
		int   orient = 0;  // 0 = standing, 1 = lying flat
		bool  flip = false;
		float length = 0.0f;     // 0 = the shared bar length
		float thickness = 0.0f;  // 0 = the shared bar thickness
	};
	FreeBar freeBar[kBars] = { { 0.975f, 0.72f, 0, false }, { 0.945f, 0.72f, 0, false }, { 0.975f, 0.88f, 0, false }, { 0.945f, 0.88f, 0, false } };

	// The original SkyUI meters (hunger, thirst, fatigue, vitality), edited from the HUD page when the bars are off. Position and size are in the 1280x720
	// space of the SkyUI widgets; anchors: h 0 left / 1 right / 2 center, v 0 top / 1 bottom / 2 center; fill: 0 left / 1 right / 2 both. custom = the
	// player has changed this meter, so these values (not the save's) are applied at start.
	static constexpr int kOldMeters = 4;
	struct OldMeter
	{
		bool  custom = false;
		float x = 0.0f, y = 0.0f, width = 0.0f, height = 0.0f;
		float opacity = 100.0f;  // percent, like the game global
		int   color = 0xFFFFFF;
		int   fill = 0, hAnchor = 0, vAnchor = 0;
		float rotation = 0.0f;  // degrees; -90 / 90 stand the meter upright
	};
	OldMeter oldMeter[kOldMeters];
	int      oldMeterDisplay[2] = { -1, -1 };  // display mode applied at start for hunger/thirst/fatigue and for vitality (0 never, 1 always, 2 contextual); -1 = leave the save's own

	std::string skin{ "Default" };  // bar skin: a folder in Data/Interface/lastseed/Skins, or "Default" (the built-in look)
	bool        skinColours = true;  // use the skin's colours (off: built-in colours with the skin's frame, shape and icons)
	std::string language;    // "" or "auto" = follow the game; otherwise the name of a file in lang/ ("german"); kept in the main INI
	std::string autoPreset;  // name of the HUD preset loaded automatically whenever a game is loaded (empty = none); kept in the main INI, never in a preset

	static constexpr int kVersion = 1;

	// Named presets: the whole HUD setup (everything the HUD page changes) kept as a small INI under Data/SKSE/Plugins/LastSeed/Presets, to load again
	// later, on another character or after a new game, or to hand to someone else. Deleting a preset moves it to Presets/Deleted.
	static std::filesystem::path     PresetDir();
	static bool                      PresetNameOk(const std::string& a_name);
	static std::vector<std::string>  ListPresets();
	bool                             SavePreset(const std::string& a_name) const;
	bool                             LoadPreset(const std::string& a_name);
	static bool                      DeletePreset(const std::string& a_name);
	void                             LoadFrom(const std::filesystem::path& a_path, bool a_isPreset = false);
	void                             WriteHud(std::ostream& a_out) const;

	static Settings& Get();
	void Load();
	void Save() const;
	void ResetHudLayout();
};

// Frostfall.dll's HUD layout, read (never written) from its own INI so Last Seed's group can sit directly below it.
struct FrostfallLayout
{
	bool  loaded = false;        // Frostfall.dll is loaded in this game
	bool  hudEnabled = true;
	int   layout = 0;
	int   orientation = 0;
	bool  flipFill = false;
	float posX = 0.975f;
	float posY = 0.50f;
	float scale = 1.0f;
	float barLength = 96.0f;
	float barThickness = 8.0f;
	float spacing = 10.0f;
	bool  showIcons = true;

	static FrostfallLayout Read();
};

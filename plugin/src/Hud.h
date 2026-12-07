/*
 * Last Seed 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#pragma once

// Last Seed's HUD, drawn through SKSE Menu Framework's HUD API: four flat vertical bars (hunger, thirst, fatigue,
// vitality) in the same style as Frostfall's, stacked directly below Frostfall's group when Frostfall.dll's HUD is on.
namespace Hud
{
	// Bumped when a skin changes (picked again or refreshed), so the HUD reads it and its icons again.
	unsigned& SkinGeneration();

	// Applies the HUD preset that was just loaded (meters, display mode, skin).
	void ApplyPreset();

	// The game was loaded (or a new one started): the automatic preset, if any, is loaded again and the original meters re-applied.
	void OnGameLoaded();

	void __stdcall Render();

	// Fade the Last Seed logo in and out (when Last Seed finishes starting).
	void ShowStartupLogo();

	// The settings page calls this every frame it is visible, so the bars stay drawn (as a live preview) while
	// SKSE Menu Framework's window is open.
	void MarkPreviewFrame();

	// What the mouse can move while the settings page is open (not saved): -1 = nothing is unlocked, 0..3 = that one bar (free layout),
	// 4 = the whole group (own group, not stacked).
	int& EditTarget();

	// Mark settings as changed; they are written to the INI shortly after the last change.
	void MarkSettingsDirty();

	// The original SkyUI meters' settings (display mode, opacity) were changed: apply them to the meters shortly after the last change.
	void MarkOldMetersDirty();

	// The settings page of the freshness bar calls this every frame it is visible: a sample bar is drawn so it can be placed.
	void MarkFreshnessPreview();
}

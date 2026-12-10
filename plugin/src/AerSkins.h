/*
 * Last Seed 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#pragma once

// Animated Eating Redux's waterskins (its Survival Mode / The Frozen North water patch: "Waterskin, empty / 1/3 / 2/3 / 3/3") become Last Seed's own
// the moment they reach the player, so every waterskin follows Last Seed's rules: three drinks, clean or dirty water by source, boiling, the innkeeper's
// refill. An empty one becomes Last Seed's empty skin (equip it at the water to fill it), the others the matching clean skin: vendors and the start-of-game
// skin sell and give clean water. Animated Eating Redux adds a full skin on every load when you carry none of its skins; while you carry Last Seed's, that
// one is removed again instead of being converted. Switch: "Enhanced waterskins" + "Convert Animated Eating Redux waterskins" on the Water page.
namespace AerSkins
{
	void Init();          // after data is loaded: finds the forms, registers the inventory listener
	void OnGameLoaded();  // after a save is loaded or a new game starts: converts what the player already carries
}

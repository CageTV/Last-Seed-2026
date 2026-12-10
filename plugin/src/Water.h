/*
 * Last Seed 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#pragma once

// Water source quality for the waterskins: which kind of water is the player standing in?
//   1 = clean   (lakes, rivers, creeks, ponds: the default for any water that is not listed below)
//   2 = murky   (swamp / marsh / dirty water: fills a skin with Last Seed's dirty water, boil it to make it clean)
//   3 = unfit   (lava, blood, Apocrypha: nothing can be filled or drunk)
// The sea stays with Last Seed's own position check (the same water form serves oceans and lakes), so it is not decided here.
// The list is built in; a file Data/SKSE/Plugins/LastSeedWater.ini can add more (see Water.cpp).
namespace Water
{
	// Boiling is one skin for one result: the cooking-pot recipes that boil a PARTLY drunk skin (dirty to clean at 1/3 and 2/3, skin to Boiled Water at 1/3 and
	// 2/3) are taken off the pot for this session, so only a full skin can be boiled. Without this a skin that is drunk down can be boiled at every level.
	void ApplyBoilRule();  // after data is loaded; switch: Settings bBoilFullOnly (needs Enhanced waterskins)

	// A waterskin in the player's left hand while kneeling to fill: the model is hung on the hand bone for the kneel and taken off again.
	// Position and rotation can be tuned in LastSeed.ini (fHandSkinX/Y/Z, fHandSkinRX/RY/RZ in degrees, fHandSkinScale); bHandSkin turns it off.
	void HandSkin(bool a_show);
	void PreviewHandSkin();      // from the menu: shows the skin in the hand for 10 seconds with the current position, to tune it  // game thread only (the Papyrus native queues it)

	int Kind();  // 1, 2 or 3; also logs the water form it found, so a wrong answer can be traced from LastSeed.log
}

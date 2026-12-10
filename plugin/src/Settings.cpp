/*
 * Last Seed 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#include "PCH.h"
#include "Settings.h"

namespace
{
	const std::filesystem::path kPath = "Data/SKSE/Plugins/LastSeed.ini";
	const std::filesystem::path kFrostfallPath = "Data/SKSE/Plugins/Frostfall.ini";

	std::string Trim(std::string_view a_s)
	{
		const auto b = a_s.find_first_not_of(" \t\r\n");
		if (b == std::string_view::npos) {
			return {};
		}
		const auto e = a_s.find_last_not_of(" \t\r\n");
		return std::string(a_s.substr(b, e - b + 1));
	}

	std::string Lower(std::string a_s)
	{
		std::transform(a_s.begin(), a_s.end(), a_s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		return a_s;
	}

	using KeyValues = std::unordered_map<std::string, std::string>;

	// Reads an INI into lower-cased key -> value (section headers are ignored; every key here is unique).
	bool ReadIni(const std::filesystem::path& a_path, KeyValues& a_kv)
	{
		std::ifstream in(a_path);
		if (!in) {
			return false;
		}
		std::string line;
		while (std::getline(in, line)) {
			const auto t = Trim(line);
			if (t.empty() || t[0] == ';' || t[0] == '#' || t[0] == '[') {
				continue;
			}
			const auto eq = t.find('=');
			if (eq != std::string::npos) {
				a_kv[Lower(Trim(std::string_view(t).substr(0, eq)))] = Trim(std::string_view(t).substr(eq + 1));
			}
		}
		return true;
	}

	void GetBool(const KeyValues& a_kv, const char* a_key, bool& a_v)
	{
		if (auto it = a_kv.find(a_key); it != a_kv.end()) {
			a_v = it->second == "1" || Lower(it->second) == "true";
		}
	}

	void GetInt(const KeyValues& a_kv, const char* a_key, int& a_v)
	{
		if (auto it = a_kv.find(a_key); it != a_kv.end()) {
			try { a_v = std::stoi(it->second); } catch (...) {}
		}
	}

	void GetFloat(const KeyValues& a_kv, const char* a_key, float& a_v)
	{
		if (auto it = a_kv.find(a_key); it != a_kv.end()) {
			try { a_v = std::stof(it->second); } catch (...) {}
		}
	}
}

Settings& Settings::Get()
{
	static Settings instance;
	return instance;
}

void Settings::LoadFrom(const std::filesystem::path& a_path, bool a_isPreset)
{
	KeyValues kv;
	if (!ReadIni(a_path, kv)) {
		SKSE::log::info("{} not found; using defaults", a_path.string());
		return;
	}

	GetBool(kv, "bautostart", autoStart);
	GetBool(kv, "baskwinebottle", askWineBottle);
	GetBool(kv, "benhancedwater", enhancedWater);
	GetBool(kv, "bkneeltofill", kneelToFill);
	GetBool(kv, "bconvertaerskins", convertAerSkins);
	GetBool(kv, "bboilfullonly", boilFullOnly);
	GetFloat(kv, "fkneelseconds", kneelSeconds);
	GetBool(kv, "bhandskin", handSkin);
	GetFloat(kv, "fhandskinx", handSkinX);
	GetFloat(kv, "fhandskiny", handSkinY);
	GetFloat(kv, "fhandskinz", handSkinZ);
	GetFloat(kv, "fhandskinrx", handSkinRX);
	GetFloat(kv, "fhandskinry", handSkinRY);
	GetFloat(kv, "fhandskinrz", handSkinRZ);
	GetFloat(kv, "fhandskinscale", handSkinScale);
	GetInt(kv, "iinnrefillfee", innRefillFee);
	GetInt(kv, "iinnwaterskinprice", innWaterskinPrice);
	GetBool(kv, "bjailpenalty", jailPenalty);
	GetBool(kv, "bcarriagemeal", carriageMeal);
	GetBool(kv, "bnativespoilage", nativeSpoilage);
	GetBool(kv, "bworldspoilage", worldSpoilage);
	GetBool(kv, "bfreshnessbar", freshnessBar);
	GetBool(kv, "bbaitcompat", baitCompat);
	GetBool(kv, "bautoclassifyfoods", autoClassifyFoods);
	GetBool(kv, "bkeywordfoods", keywordFoods);
	GetFloat(kv, "frawfoodhours", rawFoodHours);
	GetFloat(kv, "fotherfoodhours", otherFoodHours);
	GetFloat(kv, "ffreshleft", freshLeft);
	GetFloat(kv, "ffreshwidth", freshWidth);
	GetFloat(kv, "ffreshoffsety", freshOffsetY);
	GetFloat(kv, "fcontainerresetdays", containerResetDays);
	GetFloat(kv, "fworldspoilchance", worldSpoilChance);
	GetFloat(kv, "fworldfreshshare", worldFreshShare);
	GetBool(kv, "bwaitforfrostfall", waitForFrostfall);
	GetBool(kv, "bhudenabled", hudEnabled);
	GetInt(kv, "idisplaymode", displayMode);
	GetInt(kv, "ifillmode", fillMode);
	GetInt(kv, "ilayout", layout);
	GetInt(kv, "iorientation", orientation);
	GetBool(kv, "bflipfill", flipFill);
	for (int n = 0; n < kBars; ++n) {
		const std::string n0 = std::to_string(n);
		const std::string pf = "ffree" + n0, pi = "ifree" + n0, pb = "bfree" + n0;
		GetFloat(kv, (pf + "x").c_str(), freeBar[n].x);
		GetFloat(kv, (pf + "y").c_str(), freeBar[n].y);
		GetInt(kv, (pi + "orient").c_str(), freeBar[n].orient);
		GetBool(kv, (pb + "flip").c_str(), freeBar[n].flip);
		GetFloat(kv, (pf + "length").c_str(), freeBar[n].length);
		GetFloat(kv, (pf + "thickness").c_str(), freeBar[n].thickness);
	}
	GetBool(kv, "bstackunderfrostfall", stackUnderFrostfall);
	GetBool(kv, "bmatchfrostfall", matchFrostfall);
	GetFloat(kv, "fstackgap", stackGap);
	GetFloat(kv, "fposx", posX);
	GetFloat(kv, "fposy", posY);
	GetFloat(kv, "fscale", scale);
	GetFloat(kv, "fopacity", opacity);
	GetFloat(kv, "fbarlength", barLength);
	GetFloat(kv, "fbarthickness", barThickness);
	GetFloat(kv, "fspacing", spacing);
	GetFloat(kv, "fcontextualseconds", contextualSeconds);
	GetBool(kv, "bshowhunger", showHunger);
	GetBool(kv, "bshowthirst", showThirst);
	GetBool(kv, "bshowfatigue", showFatigue);
	GetBool(kv, "bshowvitality", showVitality);
	GetBool(kv, "bshowicons", showIcons);
	if (auto it = kv.find("slanguage"); it != kv.end() && !a_isPreset) {
		language = it->second;
	}
	if (auto it = kv.find("sautopreset"); it != kv.end() && !a_isPreset) {
		autoPreset = it->second;
	}
	if (auto it = kv.find("sskin"); it != kv.end() && !it->second.empty()) {
		skin = it->second;
	}
	GetBool(kv, "bskincolours", skinColours);
	GetInt(kv, "ioldmeterdisplayneeds", oldMeterDisplay[0]);
	GetInt(kv, "ioldmeterdisplayvitality", oldMeterDisplay[1]);
	for (int g = 0; g < 2; ++g) {
		oldMeterDisplay[g] = std::clamp(oldMeterDisplay[g], -1, 2);
	}
	for (int n = 0; n < kOldMeters; ++n) {
		const std::string n0 = std::to_string(n);
		const std::string pb = "boldmeter" + n0, pf = "foldmeter" + n0, pi = "ioldmeter" + n0;
		auto&             o = oldMeter[n];
		GetBool(kv, (pb + "custom").c_str(), o.custom);
		GetFloat(kv, (pf + "x").c_str(), o.x);
		GetFloat(kv, (pf + "y").c_str(), o.y);
		GetFloat(kv, (pf + "width").c_str(), o.width);
		GetFloat(kv, (pf + "height").c_str(), o.height);
		GetFloat(kv, (pf + "opacity").c_str(), o.opacity);
		GetInt(kv, (pi + "color").c_str(), o.color);
		GetInt(kv, (pi + "fill").c_str(), o.fill);
		GetInt(kv, (pi + "hanchor").c_str(), o.hAnchor);
		GetInt(kv, (pi + "vanchor").c_str(), o.vAnchor);
		GetFloat(kv, (pf + "rotation").c_str(), o.rotation);
		o.opacity = std::clamp(o.opacity, 0.0f, 100.0f);
		o.fill = std::clamp(o.fill, 0, 2);
		o.hAnchor = std::clamp(o.hAnchor, 0, 2);
		o.vAnchor = std::clamp(o.vAnchor, 0, 2);
		o.color = std::clamp(o.color, 0, 0xFFFFFF);
		o.rotation = std::clamp(o.rotation, -180.0f, 180.0f);
	}

	containerResetDays = std::clamp(containerResetDays, 1.0f, 365.0f);
	rawFoodHours = std::clamp(rawFoodHours, 1.0f, 2000.0f);
	otherFoodHours = std::clamp(otherFoodHours, 1.0f, 2000.0f);
	freshLeft = std::clamp(freshLeft, 0.0f, 1.0f);
	freshWidth = std::clamp(freshWidth, 0.02f, 1.0f);
	freshOffsetY = std::clamp(freshOffsetY, -720.0f, 720.0f);
	worldSpoilChance = std::clamp(worldSpoilChance, 0.0f, 100.0f);
	worldFreshShare = std::clamp(worldFreshShare, 0.0f, 100.0f);
	displayMode = std::clamp(displayMode, 0, 1);
	fillMode = std::clamp(fillMode, 0, 1);
	layout = std::clamp(layout, 0, 2);
	orientation = std::clamp(orientation, 0, 1);
	for (auto& fb : freeBar) {
		fb.x = std::clamp(fb.x, 0.0f, 1.0f);
		fb.y = std::clamp(fb.y, 0.0f, 1.0f);
		fb.orient = std::clamp(fb.orient, 0, 1);
		fb.length = fb.length <= 0.0f ? 0.0f : std::clamp(fb.length, 30.0f, 400.0f);
		fb.thickness = fb.thickness <= 0.0f ? 0.0f : std::clamp(fb.thickness, 3.0f, 30.0f);
	}
	stackGap = std::clamp(stackGap, 0.0f, 200.0f);
	posX = std::clamp(posX, 0.0f, 1.0f);
	posY = std::clamp(posY, 0.0f, 1.0f);
	scale = std::clamp(scale, 0.5f, 3.0f);
	opacity = std::clamp(opacity, 0.1f, 1.0f);
	barLength = std::clamp(barLength, 30.0f, 400.0f);
	barThickness = std::clamp(barThickness, 3.0f, 30.0f);
	spacing = std::clamp(spacing, 2.0f, 40.0f);
	contextualSeconds = std::clamp(contextualSeconds, 1.0f, 60.0f);
	SKSE::log::info("Loaded {}", a_path.string());
}

void Settings::Load()
{
	LoadFrom(kPath);
	if (!autoPreset.empty() && LoadPreset(autoPreset)) {
		SKSE::log::info("Automatic preset {} applied", autoPreset);
	}
}

void Settings::Save() const
{
	std::ostringstream out;  // built in memory and written in one go, so a crash in the middle of the write never leaves a half-written INI behind
	out << "; LastSeed.dll settings. Edit them in game from the SKSE Menu Framework page (Last Seed).\n\n";
	out << "[General]\n";
	out << "iVersion=" << kVersion << "\n";
	out << "bAutoStart=" << (autoStart ? 1 : 0) << "\n";
	out << "sLanguage=" << language << "\n";
	out << "sAutoPreset=" << autoPreset << "\n";
	out << "bAskWineBottle=" << (askWineBottle ? 1 : 0) << "\n";
	out << "bEnhancedWater=" << (enhancedWater ? 1 : 0) << "\n";
	out << "bKneelToFill=" << (kneelToFill ? 1 : 0) << "\n";
	out << "bConvertAerSkins=" << (convertAerSkins ? 1 : 0) << "\n";
	out << "bBoilFullOnly=" << (boilFullOnly ? 1 : 0) << "\n";
	out << std::format("fKneelSeconds={:.1f}\n", kneelSeconds);
	out << "bHandSkin=" << (handSkin ? 1 : 0) << "\n";
	out << std::format("fHandSkinX={:.2f}\nfHandSkinY={:.2f}\nfHandSkinZ={:.2f}\n", handSkinX, handSkinY, handSkinZ);
	out << std::format("fHandSkinRX={:.1f}\nfHandSkinRY={:.1f}\nfHandSkinRZ={:.1f}\n", handSkinRX, handSkinRY, handSkinRZ);
	out << std::format("fHandSkinScale={:.2f}\n", handSkinScale);
	out << "iInnRefillFee=" << innRefillFee << "\n";
	out << "iInnWaterskinPrice=" << innWaterskinPrice << "\n";
	out << "bJailPenalty=" << (jailPenalty ? 1 : 0) << "\n";
	out << "bCarriageMeal=" << (carriageMeal ? 1 : 0) << "\n";
	out << "bWaitForFrostfall=" << (waitForFrostfall ? 1 : 0) << "\n";
	out << "bNativeSpoilage=" << (nativeSpoilage ? 1 : 0) << "\n";
	out << "bWorldSpoilage=" << (worldSpoilage ? 1 : 0) << "\n";
	out << "bFreshnessBar=" << (freshnessBar ? 1 : 0) << "\n";
	out << "bBaitCompat=" << (baitCompat ? 1 : 0) << "\n";
	out << "bAutoClassifyFoods=" << (autoClassifyFoods ? 1 : 0) << "\n";
	out << "bKeywordFoods=" << (keywordFoods ? 1 : 0) << "\n";
	out << std::format("fRawFoodHours={:.1f}\nfOtherFoodHours={:.1f}\n", rawFoodHours, otherFoodHours);
	out << std::format("fFreshLeft={:.4f}\nfFreshWidth={:.4f}\nfFreshOffsetY={:.1f}\n", freshLeft, freshWidth, freshOffsetY);
	out << std::format("fContainerResetDays={:.1f}\n", containerResetDays);
	out << std::format("fWorldSpoilChance={:.1f}\nfWorldFreshShare={:.1f}\n\n", worldSpoilChance, worldFreshShare);
	out << "[HUD]\n";
	WriteHud(out);

	const std::string text = out.str();
	std::error_code   ec;
	auto              tmp = kPath;
	tmp += ".tmp";
	{
		std::ofstream file(tmp, std::ios::trunc | std::ios::binary);
		file << text;
		file.flush();
		if (!file) {
			SKSE::log::error("Could not write {} (is the folder read-only?); the settings are NOT saved", tmp.string());
			return;
		}
	}
	std::filesystem::rename(tmp, kPath, ec);
	if (ec) {
		std::ofstream direct(kPath, std::ios::trunc | std::ios::binary);
		direct << text;
		direct.flush();
		std::filesystem::remove(tmp, ec);
		if (!direct) {
			SKSE::log::error("Could not write {}; the settings are NOT saved", kPath.string());
			return;
		}
	}
}

void Settings::WriteHud(std::ostream& out) const
{
	out << "bHudEnabled=" << (hudEnabled ? 1 : 0) << "\n";
	out << "iDisplayMode=" << displayMode << "\n";
	out << "iFillMode=" << fillMode << "\n";
	out << "iLayout=" << layout << "\n";
	out << "iOrientation=" << orientation << "\n";
	out << "bFlipFill=" << (flipFill ? 1 : 0) << "\n";
	for (int n = 0; n < kBars; ++n) {
		out << std::format("fFree{0}X={1:.4f}\nfFree{0}Y={2:.4f}\niFree{0}Orient={3}\nbFree{0}Flip={4}\nfFree{0}Length={5:.1f}\nfFree{0}Thickness={6:.1f}\n", n, freeBar[n].x,
			freeBar[n].y, freeBar[n].orient, freeBar[n].flip ? 1 : 0, freeBar[n].length, freeBar[n].thickness);
	}
	out << "bStackUnderFrostfall=" << (stackUnderFrostfall ? 1 : 0) << "\n";
	out << "bMatchFrostfall=" << (matchFrostfall ? 1 : 0) << "\n";
	out << std::format("fStackGap={:.1f}\n", stackGap);
	out << std::format("fPosX={:.4f}\nfPosY={:.4f}\nfScale={:.3f}\nfOpacity={:.3f}\n", posX, posY, scale, opacity);
	out << std::format("fBarLength={:.1f}\nfBarThickness={:.1f}\nfSpacing={:.1f}\nfContextualSeconds={:.1f}\n", barLength, barThickness, spacing, contextualSeconds);
	out << "bShowHunger=" << (showHunger ? 1 : 0) << "\n";
	out << "bShowThirst=" << (showThirst ? 1 : 0) << "\n";
	out << "bShowFatigue=" << (showFatigue ? 1 : 0) << "\n";
	out << "bShowVitality=" << (showVitality ? 1 : 0) << "\n";
	out << "bShowIcons=" << (showIcons ? 1 : 0) << "\n";
	out << "sSkin=" << skin << "\n";
	out << "bSkinColours=" << (skinColours ? 1 : 0) << "\n";
	out << "iOldMeterDisplayNeeds=" << oldMeterDisplay[0] << "\n";
	out << "iOldMeterDisplayVitality=" << oldMeterDisplay[1] << "\n";
	for (int n = 0; n < kOldMeters; ++n) {
		const auto& o = oldMeter[n];
		out << std::format("bOldMeter{0}Custom={1}\nfOldMeter{0}X={2:.1f}\nfOldMeter{0}Y={3:.1f}\nfOldMeter{0}Width={4:.1f}\nfOldMeter{0}Height={5:.1f}\n", n, o.custom ? 1 : 0, o.x, o.y,
			o.width, o.height);
		out << std::format("fOldMeter{0}Opacity={1:.0f}\niOldMeter{0}Color={2}\niOldMeter{0}Fill={3}\niOldMeter{0}HAnchor={4}\niOldMeter{0}VAnchor={5}\nfOldMeter{0}Rotation={6:.0f}\n", n,
			o.opacity, o.color, o.fill, o.hAnchor, o.vAnchor, o.rotation);
	}
}

void Settings::ResetHudLayout()
{
	const Settings d;
	displayMode = d.displayMode;
	fillMode = d.fillMode;
	layout = d.layout;
	orientation = d.orientation;
	flipFill = d.flipFill;
	for (int n = 0; n < kBars; ++n) {
		freeBar[n] = d.freeBar[n];
	}
	stackUnderFrostfall = d.stackUnderFrostfall;
	matchFrostfall = d.matchFrostfall;
	stackGap = d.stackGap;
	posX = d.posX;
	posY = d.posY;
	scale = d.scale;
	opacity = d.opacity;
	barLength = d.barLength;
	barThickness = d.barThickness;
	spacing = d.spacing;
	contextualSeconds = d.contextualSeconds;
	showHunger = showThirst = showFatigue = showVitality = showIcons = true;
}

FrostfallLayout FrostfallLayout::Read()
{
	FrostfallLayout f;
	// Frostfall's HUD only exists while Frostfall.dll is loaded; its INI may not exist yet (defaults apply until it is first saved).
	f.loaded = GetModuleHandleW(L"Frostfall.dll") != nullptr;
	if (!f.loaded) {
		return f;
	}
	KeyValues kv;
	if (!ReadIni(kFrostfallPath, kv)) {
		return f;
	}
	GetBool(kv, "bhudenabled", f.hudEnabled);
	GetInt(kv, "ilayout", f.layout);
	GetInt(kv, "iorientation", f.orientation);
	GetBool(kv, "bflipfill", f.flipFill);
	GetFloat(kv, "fposx", f.posX);
	GetFloat(kv, "fposy", f.posY);
	GetFloat(kv, "fscale", f.scale);
	GetFloat(kv, "fbarlength", f.barLength);
	GetFloat(kv, "fbarthickness", f.barThickness);
	GetFloat(kv, "fspacing", f.spacing);
	GetBool(kv, "bshowicons", f.showIcons);
	f.layout = std::clamp(f.layout, 0, 2);
	f.orientation = std::clamp(f.orientation, 0, 1);
	f.posX = std::clamp(f.posX, 0.0f, 1.0f);
	f.posY = std::clamp(f.posY, 0.0f, 1.0f);
	f.scale = std::clamp(f.scale, 0.5f, 3.0f);
	f.barLength = std::clamp(f.barLength, 30.0f, 400.0f);
	f.barThickness = std::clamp(f.barThickness, 3.0f, 30.0f);
	f.spacing = std::clamp(f.spacing, 2.0f, 40.0f);
	return f;
}

std::filesystem::path Settings::PresetDir() { return std::filesystem::path("Data/SKSE/Plugins/LastSeed/Presets"); }

bool Settings::PresetNameOk(const std::string& a_name)
{
	if (a_name.empty() || a_name.size() > 48 || a_name.front() == ' ' || a_name.back() == ' ' || a_name.back() == '.') {
		return false;
	}
	if (a_name.find_first_of("/\\:*?\"<>|") != std::string::npos || a_name.find("..") != std::string::npos) {
		return false;
	}
	for (unsigned char c : a_name) {
		if (c < 32) {
			return false;
		}
	}
	return true;
}

std::vector<std::string> Settings::ListPresets()
{
	std::vector<std::string> names;
	std::error_code          ec;
	for (const auto& entry : std::filesystem::directory_iterator(PresetDir(), ec)) {
		if (entry.is_regular_file(ec) && entry.path().extension() == ".ini") {
			names.push_back(entry.path().stem().string());
		}
	}
	std::sort(names.begin(), names.end());
	return names;
}

bool Settings::SavePreset(const std::string& a_name) const
{
	if (!PresetNameOk(a_name)) {
		return false;
	}
	std::ostringstream out;
	out << "; Last Seed 2026 HUD preset. Load it from the HUD page (SKSE Menu Framework), or copy this file into another install's Presets folder.\n\n[HUD]\n";
	WriteHud(out);
	std::error_code ec;
	std::filesystem::create_directories(PresetDir(), ec);
	const auto path = PresetDir() / (a_name + ".ini");
	auto       tmp = path;
	tmp += ".tmp";
	{
		std::ofstream file(tmp, std::ios::trunc | std::ios::binary);
		file << out.str();
		file.flush();
		if (!file) {
			SKSE::log::error("Could not write the preset {}", tmp.string());
			return false;
		}
	}
	std::filesystem::rename(tmp, path, ec);
	if (ec) {  // renaming over an existing file can fail on some setups: write it directly then
		std::ofstream direct(path, std::ios::trunc | std::ios::binary);
		direct << out.str();
		direct.flush();
		std::filesystem::remove(tmp, ec);
		if (!direct) {
			SKSE::log::error("Could not write the preset {}", path.string());
			return false;
		}
	}
	SKSE::log::info("Saved preset {}", path.string());
	return true;
}

bool Settings::LoadPreset(const std::string& a_name)
{
	if (!PresetNameOk(a_name)) {
		return false;
	}
	const auto      path = PresetDir() / (a_name + ".ini");
	std::error_code ec;
	if (!std::filesystem::exists(path, ec)) {
		return false;
	}
	const Settings keep = *this;
	LoadFrom(path, true);
	autoStart = keep.autoStart;
	SKSE::log::info("Loaded preset {}", path.string());
	return true;
}

bool Settings::DeletePreset(const std::string& a_name)
{
	if (!PresetNameOk(a_name)) {
		return false;
	}
	const auto      path = PresetDir() / (a_name + ".ini");
	std::error_code ec;
	if (!std::filesystem::exists(path, ec)) {
		return false;
	}
	const auto bin = PresetDir() / "Deleted";
	std::filesystem::create_directories(bin, ec);
	auto target = bin / (a_name + ".ini");
	for (int n = 2; std::filesystem::exists(target, ec); ++n) {
		target = bin / (a_name + " (" + std::to_string(n) + ").ini");
	}
	std::filesystem::rename(path, target, ec);
	if (ec) {
		SKSE::log::error("Could not move the preset {} to {} ({})", path.string(), target.string(), ec.message());
		return false;
	}
	SKSE::log::info("Moved preset {} to {}", path.string(), target.string());
	return true;
}

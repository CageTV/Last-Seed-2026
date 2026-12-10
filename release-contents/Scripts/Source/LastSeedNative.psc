scriptname LastSeedNative hidden
{Last Seed 2026: bridge to LastSeed.dll, the SKSE plugin behind the HUD bars, the start-up logo and the SKSE Menu Framework settings
page. Every native call is guarded by IsInstalled(), so Last Seed runs exactly as before (SkyUI meters, MCM) when the plugin is not installed.}

bool function IsInstalled() global
	return SKSE.GetPluginVersion("LastSeed") > 0
endFunction

; Implemented by LastSeed.dll
bool function HudBarsActive() global native
bool function AutoStartEnabled() global native
bool function AskWineBottle() global native
bool function JailPenalty() global native
bool function CarriageMeal() global native
bool function NativeSpoilage() global native
bool function NativeWorldSpoilage() global native
; Enhanced waterskins (Water page): quality by source, kneeling, inn prices. WaterKind: 1 clean, 2 murky, 3 not usable.
bool function EnhancedWater() global native
bool function KneelToFill() global native
float function KneelSeconds() global native
function HandSkin(bool abShow) global native
function PlayIdleConsole(string asIdleEditorId) global native
int function InnRefillFee() global native
int function InnWaterskinPrice() global native
int function WaterKind() global native
; The record number to pass to Game.GetFormFromFile for a record of another mod (Hunterborn's ESL edition renumbers its records; every other id passes through).
int function ModFormId(int aiFormID, string asPlugin) global native

; True when LastSeed.dll starts Last Seed on its own: the start-up objective (journal prompt) and its "COMPLETED" banner are skipped.
bool function QuietStart() global
	return IsInstalled() && AutoStartEnabled()
endFunction

; True while LastSeed.dll's HUD bars replace Last Seed's SkyUI meters (the meters then stay hidden).
bool function OldMetersHidden() global
	return IsInstalled() && HudBarsActive()
endFunction

; Called by LastSeed.dll when its HUD bars are switched on or off: hide the SkyUI meters, or bring them back.
function RefreshOldMeters() global
	if OldMetersHidden()
		SendMeterEvent("LastSeed_RemoveHungerMeter")
		SendMeterEvent("LastSeed_RemoveThirstMeter")
		SendMeterEvent("LastSeed_RemoveFatigueMeter")
		SendMeterEvent("LastSeed_RemoveVitalityMeter")
	else
		SendMeterEvent("LastSeed_ForceHungerMeterDisplay", true)
		SendMeterEvent("LastSeed_ForceThirstMeterDisplay", true)
		SendMeterEvent("LastSeed_ForceFatigueMeterDisplay", true)
		SendMeterEvent("LastSeed_ForceVitalityMeterDisplay", true)
	endif
endFunction

function SendMeterEvent(string asEvent, bool abWithFlag = false) global
	int handle = ModEvent.Create(asEvent)
	if handle
		if abWithFlag
			ModEvent.PushBool(handle, false)
		endif
		ModEvent.Send(handle)
	endif
endFunction

; Reports the SkyUI widget path of an original meter (0 hunger, 1 thirst, 2 fatigue, 3 vitality), so the HUD page can measure where it really is.
function SetOldMeterWidgetRoot(int aiMeter, string asRoot) global native

; Applies a meter's layout from LastSeed.dll's HUD page to the SkyUI widget (the DLL has already written the numbers into the meter's globals).
function ApplyOldMeter(int aiMeter, int aiFillDirection, int aiHAnchor, int aiVAnchor, float afX, float afY, float afHeight, float afWidth, int aiColor) global
	CommonMeterInterfaceHandler handler = None
	if aiMeter == 0
		handler = SeedUtil.GetHungerMeterHandler() as CommonMeterInterfaceHandler
	elseif aiMeter == 1
		handler = SeedUtil.GetThirstMeterHandler() as CommonMeterInterfaceHandler
	elseif aiMeter == 2
		handler = SeedUtil.GetFatigueMeterHandler() as CommonMeterInterfaceHandler
	elseif aiMeter == 3
		handler = SeedUtil.GetVitalityMeterHandler() as CommonMeterInterfaceHandler
	endif
	if !handler || !handler.Meter
		debug.trace("[Last Seed] ApplyOldMeter " + aiMeter + ": no meter handler or widget")
		return
	endif
	string[] fills = new string[3]
	fills[0] = "Left"
	fills[1] = "Right"
	fills[2] = "Both"
	string[] hAnchors = new string[3]
	hAnchors[0] = "Left"
	hAnchors[1] = "Right"
	hAnchors[2] = "Center"
	string[] vAnchors = new string[3]
	vAnchors[0] = "Top"
	vAnchors[1] = "Bottom"
	vAnchors[2] = "Center"
	Common_SKI_MeterWidget meter = handler.Meter
	meter.FillDirection = fills[aiFillDirection]
	meter.HAnchor = hAnchors[aiHAnchor]
	meter.VAnchor = vAnchors[aiVAnchor]
	meter.X = afX
	meter.Y = afY
	meter.Height = afHeight
	meter.Width = afWidth
	SetOldMeterWidgetRoot(aiMeter, meter.WidgetRoot)
	handler.SetMeterColors(aiColor, -1)
	handler.ForceMeterDisplay()
endFunction

ScriptName _Seed_ActivatorHandler Extends Quest

;-- Variables ---------------------------------------

;-- Properties --------------------------------------
GlobalVariable Property _Seed_CarriageRode Auto
Message Property _Seed_ConvertWineBottleMsg Auto
Potion Property _Seed_WaterBottleEmpty Auto
prkf_da11cannibalism_000ee5c3 Property cannibalismPerk Auto
Actor Property playerRef Auto

;-- Functions ---------------------------------------

; Skipped compiler generated GetState

; Skipped compiler generated GotoState

; Last Seed 2026: the carriage ride used to leave hunger and thirst as high as the hours of the trip made them. With "Eat and drink after a carriage ride"
; on (LastSeed.dll's settings), the player now eats and drinks from the food Last Seed keeps for auto-eating until each need is back at the value it had
; before the ride, or the food runs out (then the rest of the jump stays). The ride's hours are applied at once instead of waiting for the next timed update.
Function rideCarriage()
  _Seed_CarriageRode.setValue(2 as Float)
  Bool meal = False
  Float hunger0 = 0.0
  Float thirst0 = 0.0
  Float time0 = Utility.GetCurrentGameTime() * 24.0
  If LastSeedNative.IsInstalled() && LastSeedNative.CarriageMeal() && seedutil.LastSeedIsRunning()
    _Seed_HungerSystem hs = seedutil.getHungerSystem()
    _Seed_ThirstSystem ts = seedutil.getThirstSystem()
    If hs && ts && hs.isRunning() && ts.isRunning()
      meal = True
      hunger0 = hs.attributeValueGlobal.GetValue()
      thirst0 = ts.attributeValueGlobal.GetValue()
    EndIf
  EndIf
  Utility.Wait(13 as Float)
  _Seed_CarriageRode.setValue(1 as Float)
  If meal
    Self.CarriageMeal(hunger0, thirst0, time0)
  EndIf
EndFunction

Function CarriageMeal(Float hunger0, Float thirst0, Float time0)
  _Seed_ConsumeManager cm = seedutil.GetConsumeManager()
  _Seed_HungerSystem hs = seedutil.getHungerSystem()
  _Seed_ThirstSystem ts = seedutil.getThirstSystem()
  If !cm || !hs || !ts
    Return
  EndIf
  If cm._Seed_SettingPlayerIsLich.getValue() == 2 as Float || camputil.IsPlayerUndead() || seedutil.getMonsterHandler().isVampireRace(playerRef)
    Return
  EndIf
  ; The hours of the ride must have passed before the needs can be made up. Wait for the time jump (up to 30 s), then apply the hours now.
  Int waited = 0
  While waited < 15 && (Utility.GetCurrentGameTime() * 24.0 - time0) < 0.25
    Utility.Wait(2.0)
    waited += 1
  EndWhile
  Float now = Utility.GetCurrentGameTime() * 24.0
  Debug.Trace("[LastSeed] carriage meal: ride time " + (now - time0) as String + " h after " + (waited * 2) as String + " s; hunger " + hunger0 as String + " -> " + hs.attributeValueGlobal.GetValue() as String + ", thirst " + thirst0 as String + " -> " + ts.attributeValueGlobal.GetValue() as String)
  If now - time0 < 0.25
    Return
  EndIf
  If now - hs.lastUpdateTime >= 0.5
    hs.ChangeAttributeOverTime(False, True)
  EndIf
  If now - ts.lastUpdateTime >= 0.5
    ts.ChangeAttributeOverTime(False, True)
  EndIf
  Debug.Trace("[LastSeed] carriage meal: after applying the ride hunger " + hs.attributeValueGlobal.GetValue() as String + ", thirst " + ts.attributeValueGlobal.GetValue() as String)
  Int ate = 0
  Int drank = 0
  Bool outOfFood = False
  Bool outOfDrink = False
  Int tries = 0
  While tries < 20 && ((hs.attributeValueGlobal.GetValue() > hunger0 && !outOfFood) || (ts.attributeValueGlobal.GetValue() > thirst0 && !outOfDrink))
    tries += 1
    If hs.attributeValueGlobal.GetValue() > hunger0 && !outOfFood
      Form food = cm.fetchFood_SKSE(playerRef, hs.recentlyEatenFood)
      If food == cm._Seed_ProvisionsLockedToken as Form
        Utility.Wait(0.5)
      ElseIf food
        If seedutil.GetFoodDatastoreHandler().GetMultiPartFoodResult_Array(food as Potion, True)
          cm._Seed_PortionsToProvisionsList.AddForm(food)
        EndIf
        playerRef.EquipItem(food, False, True)
        ate += 1
        Utility.Wait(1.0)
      Else
        outOfFood = True
      EndIf
    EndIf
    If ts.attributeValueGlobal.GetValue() > thirst0 && !outOfDrink
      Form drink = cm.fetchDrink_SKSE(playerRef, False)
      If drink == cm._Seed_ProvisionsLockedToken as Form
        Utility.Wait(0.5)
      ElseIf drink
        If seedutil.GetFoodDatastoreHandler().GetMultiPartFoodResult_Array(drink as Potion, True)
          cm._Seed_PortionsToProvisionsList.AddForm(drink)
        EndIf
        playerRef.EquipItem(drink, False, True)
        drank += 1
        Utility.Wait(1.0)
      Else
        outOfDrink = True
      EndIf
    EndIf
  EndWhile
  If tries >= 20 && !outOfFood && !outOfDrink
    Debug.Trace("[LastSeed] carriage meal: stopped after " + tries as String + " rounds with a need still above its pre-ride value")
  EndIf
  Debug.Trace("[LastSeed] carriage meal: ate " + ate as String + ", drank " + drank as String + ", hunger now " + hs.attributeValueGlobal.GetValue() as String + " (was " + hunger0 as String + "), thirst now " + ts.attributeValueGlobal.GetValue() as String + " (was " + thirst0 as String + ")")
  If ate > 0 || drank > 0
    Debug.Notification("During the ride you ate " + ate as String + " and drank " + drank as String + " from your supplies.")
  EndIf
  If outOfFood || outOfDrink
    Debug.Notification("You ran out of supplies on the road.")
  EndIf
EndFunction

Function feedOnCorpse(ObjectReference akTargetRef, Actor akActor)
  cannibalismPerk.Fragment_0(akTargetRef, akActor) ; #DEBUG_LINE_NO:21
EndFunction

Function convertWineBottle(ObjectReference akNewContainer, Form bottle)
  If (akNewContainer == playerRef as ObjectReference) && seedutil.LastSeedIsRunning() && _Seed_ConvertWineBottleMsg.show(0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0) == 1 ; #DEBUG_LINE_NO:25
    playerRef.removeItem(bottle, 1, True, None) ; #DEBUG_LINE_NO:26
    playerRef.addItem(_Seed_WaterBottleEmpty as Form, 1, False) ; #DEBUG_LINE_NO:27
  EndIf
EndFunction

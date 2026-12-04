ScriptName _Seed_VendorStock Extends Quest
{Last Seed 2026 1.4.4: Last Seed 5.3's vendor stock manager with the Arnleif & Sons chest bound and every chest/alias/list guarded against None.
The original shipped with the ArnleifChest property unbound (None), so each update logged three errors: "Cannot force the alias's reference to a None
reference" (ArnleifChestAlias) and two "Cannot call GetItemCount() on a None object". Saves made before the plugin fix still hold None, so
EnsureArnleifChest() fills it in at run time from the vanilla chest reference (094377, MerchantMarkarthArnleifandSonsChest) and it stays in the save.}

;-- Variables ---------------------------------------

;-- Properties --------------------------------------
ObjectReference Property ArnleifChest Auto
ReferenceAlias Property ArnleifChestAlias Auto
ObjectReference Property AvalAtheronChest Auto
ReferenceAlias Property AvalAtheronChestAlias Auto
ReferenceAlias Property BethethorsChestAlias Auto
ObjectReference Property BethethorsMerchantChestRef Auto
ObjectReference Property BirnaChest Auto
ReferenceAlias Property BirnaChestAlias Auto
ObjectReference Property BrandChest Auto
ReferenceAlias Property BrandChestAlias Auto
ReferenceAlias Property CaravanAChestAlias Auto
ObjectReference Property CaravanAChestREF Auto
ReferenceAlias Property CaravanBChestAlias Auto
ObjectReference Property CaravanBChestREF Auto
ReferenceAlias Property CaravanCChestAlias Auto
ObjectReference Property CaravanCChestREF Auto
ObjectReference Property GrayPineGoodsChest Auto
ReferenceAlias Property GrayPineGoodsChestAlias Auto
LeveledItem Property LItemApothecaryPotionCureHMS75 Auto
LeveledItem Property LItemPotionCureHMS Auto
ObjectReference Property MerchantSolitudeBitsAndPiecesChestRef Auto
ObjectReference Property NiranyeChest Auto
ReferenceAlias Property NiranyeChestAlias Auto
ObjectReference Property PawnedPrawnChest Auto
ReferenceAlias Property PawnedPrawnChestAlias Auto
ReferenceAlias Property RiverwoodTraderChestAlias Auto
ObjectReference Property RiverwoodTraderMerchantContainer Auto
ReferenceAlias Property SolitudeBitsAndPiecesChestAlias Auto
ObjectReference Property WhiterunArcadiasCauldronChestRef Auto
Potion Property _Seed_CureVampirism Auto
FormList Property _Seed_Potion_CureList Auto
FormList Property _Seed_Potion_CureListExtended Auto
MiscObject Property _Seed_RainBarrel_MiscItem Auto
GlobalVariable Property _Seed_SettingAdditionalDiseases Auto
GlobalVariable Property _Seed_Setting_DiseasePotionsCure Auto
Potion Property _Seed_WaterskinEmpty Auto

;-- Functions ---------------------------------------

; Skipped compiler generated GetState

; Skipped compiler generated GotoState

Function StartSystem()
  Self.FillAllAliases()
  Utility.wait(3.0)
  Self.runUpdate()
  Self.RegisterForSingleUpdateGameTime(24 as Float)
EndFunction

Function StopSystem()
  Self.ClearAllAliases()
  Self.RemoveAllModItems()
  Self.SetPotionLeveledLists(True)
  Self.UnRegisterForUpdateGameTime()
EndFunction

Event OnUpdateGameTime()
  Self.runUpdate()
  Self.RegisterForSingleUpdateGameTime(24 as Float)
EndEvent

Function runUpdate()
  Self.ClearAllAliases()
  Self.RemoveAllModItems()
  Self.FillAllAliases()
  Self.SetPotionLeveledLists(False)
  If _Seed_Setting_DiseasePotionsCure != None
    If _Seed_Setting_DiseasePotionsCure.getValue() == 2 as Float
      Self.SetPotionLeveledLists(True)
    ElseIf _Seed_Setting_DiseasePotionsCure.getValue() == 3 as Float
      Self.SetPotionLeveledListsVampirism()
    EndIf
  EndIf
EndFunction

; The Arnleif & Sons chest was never bound in Last Seed 5.3's plugin. Saves keep the None, so bind it here (it is stored in the save once set).
Function EnsureArnleifChest()
  If ArnleifChest == None
    ArnleifChest = Game.GetForm(0x00094377) as ObjectReference
    If ArnleifChest == None
      _seedinternal.SeedDebug(1, "[VendorStock Manager]: The Arnleif & Sons chest (094377 in Skyrim.esm) could not be found; that vendor is skipped.")
    EndIf
  EndIf
EndFunction

Function ClearAlias(ReferenceAlias akAlias)
  If akAlias != None
    akAlias.Clear()
  EndIf
EndFunction

; A vendor chest that another mod removed or moved reads as None here: skip it instead of logging an error.
Function FillAlias(ReferenceAlias akAlias, ObjectReference akChest)
  If akAlias == None || akChest == None
    Return
  EndIf
  akAlias.ForceRefIfEmpty(akChest)
EndFunction

Function ClearAllAliases()
  Self.ClearAlias(RiverwoodTraderChestAlias)
  Self.ClearAlias(CaravanAChestAlias)
  Self.ClearAlias(CaravanBChestAlias)
  Self.ClearAlias(CaravanCChestAlias)
  Self.ClearAlias(AvalAtheronChestAlias)
  Self.ClearAlias(BethethorsChestAlias)
  Self.ClearAlias(BirnaChestAlias)
  Self.ClearAlias(BrandChestAlias)
  Self.ClearAlias(PawnedPrawnChestAlias)
  Self.ClearAlias(SolitudeBitsAndPiecesChestAlias)
  Self.ClearAlias(ArnleifChestAlias)
  Self.ClearAlias(GrayPineGoodsChestAlias)
  Self.ClearAlias(NiranyeChestAlias)
EndFunction

Function FillAllAliases()
  Self.EnsureArnleifChest()
  Self.FillAlias(RiverwoodTraderChestAlias, RiverwoodTraderMerchantContainer)
  Self.FillAlias(CaravanAChestAlias, CaravanAChestREF)
  Self.FillAlias(CaravanBChestAlias, CaravanBChestREF)
  Self.FillAlias(CaravanCChestAlias, CaravanCChestREF)
  Self.FillAlias(AvalAtheronChestAlias, AvalAtheronChest)
  Self.FillAlias(BethethorsChestAlias, BethethorsMerchantChestRef)
  Self.FillAlias(BirnaChestAlias, BirnaChest)
  Self.FillAlias(BrandChestAlias, BrandChest)
  Self.FillAlias(PawnedPrawnChestAlias, PawnedPrawnChest)
  Self.FillAlias(SolitudeBitsAndPiecesChestAlias, MerchantSolitudeBitsAndPiecesChestRef)
  Self.FillAlias(ArnleifChestAlias, ArnleifChest)
  Self.FillAlias(GrayPineGoodsChestAlias, GrayPineGoodsChest)
  Self.FillAlias(NiranyeChestAlias, NiranyeChest)
EndFunction

Function RemoveAllModItems()
  Self.EnsureArnleifChest()
  Self.RemoveItemFromVendor(_Seed_WaterskinEmpty as Form, RiverwoodTraderMerchantContainer)
  Self.RemoveItemFromVendor(_Seed_RainBarrel_MiscItem as Form, RiverwoodTraderMerchantContainer)

  Self.RemoveItemFromVendor(_Seed_WaterskinEmpty as Form, CaravanAChestREF)

  Self.RemoveItemFromVendor(_Seed_WaterskinEmpty as Form, CaravanBChestREF)

  Self.RemoveItemFromVendor(_Seed_WaterskinEmpty as Form, CaravanCChestREF)

  Self.RemoveItemFromVendor(_Seed_WaterskinEmpty as Form, AvalAtheronChest)
  Self.RemoveItemFromVendor(_Seed_RainBarrel_MiscItem as Form, AvalAtheronChest)

  Self.RemoveItemFromVendor(_Seed_WaterskinEmpty as Form, BethethorsMerchantChestRef)
  Self.RemoveItemFromVendor(_Seed_RainBarrel_MiscItem as Form, BethethorsMerchantChestRef)

  Self.RemoveItemFromVendor(_Seed_WaterskinEmpty as Form, BirnaChest)
  Self.RemoveItemFromVendor(_Seed_RainBarrel_MiscItem as Form, BirnaChest)

  Self.RemoveItemFromVendor(_Seed_WaterskinEmpty as Form, PawnedPrawnChest)
  Self.RemoveItemFromVendor(_Seed_RainBarrel_MiscItem as Form, PawnedPrawnChest)

  Self.RemoveItemFromVendor(_Seed_WaterskinEmpty as Form, MerchantSolitudeBitsAndPiecesChestRef)
  Self.RemoveItemFromVendor(_Seed_RainBarrel_MiscItem as Form, MerchantSolitudeBitsAndPiecesChestRef)

  Self.RemoveItemFromVendor(_Seed_WaterskinEmpty as Form, ArnleifChest)
  Self.RemoveItemFromVendor(_Seed_RainBarrel_MiscItem as Form, ArnleifChest)

  Self.RemoveItemFromVendor(_Seed_WaterskinEmpty as Form, GrayPineGoodsChest)
  Self.RemoveItemFromVendor(_Seed_RainBarrel_MiscItem as Form, GrayPineGoodsChest)

  Self.RemoveItemFromVendor(_Seed_WaterskinEmpty as Form, NiranyeChest)
  Self.RemoveItemFromVendor(_Seed_RainBarrel_MiscItem as Form, NiranyeChest)

  Self.RemoveItemFromVendor(_Seed_WaterskinEmpty as Form, BrandChest)
  Self.RemoveItemFromVendor(_Seed_RainBarrel_MiscItem as Form, BrandChest)
EndFunction

Function RemoveItemFromVendor(Form akItem, ObjectReference akContainer)
  If akContainer == None || akItem == None
    Return
  EndIf
  Int count = akContainer.GetItemCount(akItem)
  If count > 0
    akContainer.RemoveItem(akItem, count, False, None)
  EndIf
EndFunction

Function SetPotionLeveledLists(Bool addPotions = True)
  If LItemApothecaryPotionCureHMS75 == None || LItemPotionCureHMS == None
    Return
  EndIf
  LItemApothecaryPotionCureHMS75.Revert()
  LItemPotionCureHMS.Revert()
  LItemApothecaryPotionCureHMS75.SetChanceNone(85)
  LItemPotionCureHMS.SetChanceNone(85)
  If addPotions
    FormList list
    If _Seed_SettingAdditionalDiseases != None && _Seed_SettingAdditionalDiseases.getValue() == 2 as Float
      list = _Seed_Potion_CureListExtended
    Else
      list = _Seed_Potion_CureList
    EndIf
    If list == None
      Return
    EndIf

    Int iIndex = list.GetSize()
    While iIndex > 0
      iIndex -= 1
      Form CurePotion = list.GetAt(iIndex)
      If CurePotion != None
        LItemApothecaryPotionCureHMS75.AddForm(CurePotion, 1, 1)
        LItemPotionCureHMS.AddForm(CurePotion, 1, 1)
      EndIf
    EndWhile
  EndIf
EndFunction

Function SetPotionLeveledListsVampirism()
  Self.SetPotionLeveledLists(False)
  If _Seed_CureVampirism == None || LItemApothecaryPotionCureHMS75 == None || LItemPotionCureHMS == None
    Return
  EndIf
  LItemApothecaryPotionCureHMS75.AddForm(_Seed_CureVampirism as Form, 1, 1)
  LItemPotionCureHMS.AddForm(_Seed_CureVampirism as Form, 1, 1)
EndFunction

Function setPotionLeveledListsFromSetting()
  If _Seed_Setting_DiseasePotionsCure != None && _Seed_Setting_DiseasePotionsCure.getValue() == 2 as Float
    Self.SetPotionLeveledLists(True)
  ElseIf _Seed_Setting_DiseasePotionsCure != None && _Seed_Setting_DiseasePotionsCure.getValue() == 3 as Float
    Self.SetPotionLeveledListsVampirism()
  Else
    Self.SetPotionLeveledLists(False)
  EndIf
EndFunction

Function RefreshSystem()
  _seedinternal.SeedDebug(1, "[VendorStock Manager]: Refreshing.")
  Self.RegisterForSingleUpdateGameTime(24 as Float)
EndFunction

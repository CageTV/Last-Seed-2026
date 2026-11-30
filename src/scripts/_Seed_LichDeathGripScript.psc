ScriptName _Seed_LichDeathGripScript Extends activemagiceffect
{Lich "Consume Life": drains the target every second and feeds the lich.
Original Last Seed 5.3 showed "TOTAL RESTORED: n" every second and restored hunger and thirst only when the spell ended.
Last Seed 2026: the hunger and thirst bars rise with every tick (the HUD bars show it live), and there is no per-second message.}

;-- Variables ---------------------------------------
Float DamageValue
Actor target

;-- Properties --------------------------------------
Actor Property PlayerRef Auto hidden

;-- Constants ---------------------------------------
; Same amount per second as before (the old total was 4 per tick, restored for hunger and thirst alike when the effect ended).
Float Property RestorePerTick = 4.0 AutoReadOnly hidden

;-- Functions ---------------------------------------

Event OnEffectStart(Actor akTarget, Actor akCaster)
  target = akTarget
  DamageValue = PlayerRef.GetBaseActorValue("Health") / 15.0
  Self.ConsumeLife()
  Self.RegisterForSingleUpdate(1.0)
EndEvent

Event OnUpdate()
  Self.ConsumeLife()
  Self.RegisterForSingleUpdate(1.0)
EndEvent

Function ConsumeLife()
  target.DamageActorValue("Health", DamageValue)
  seedutil.RestorePlayerHunger(RestorePerTick, -1.0)
  seedutil.RestorePlayerThirst(RestorePerTick, -1.0)
EndFunction

Event OnEffectFinish(Actor akTarget, Actor akCaster)
  Self.UnRegisterForUpdate()
EndEvent

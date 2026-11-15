// Copyright 2019-Present tarnishablec. All Rights Reserved.

#include "Gengar/GameplayCues/GengarGameplayEffectComponent_ExecuteAuthorityCueOnExpiry.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayCueManager.h"
#include "GameplayEffect.h"
#include "HAL/IConsoleManager.h"

#if WITH_EDITOR
#include "GameplayCueSet.h"
#include "Misc/DataValidation.h"
#endif

bool UGengarGameplayEffectComponent_ExecuteAuthorityCueOnExpiry::OnActiveGameplayEffectAdded(
    FActiveGameplayEffectsContainer& ActiveGEContainer, FActiveGameplayEffect& ActiveGE) const
{
    auto* ASC = ActiveGEContainer.Owner;
    if (!ActiveGEContainer.IsNetAuthority() || !IsValid(ASC) || !CueTag.IsValid() || ActiveGE.GetDuration() <= 0.f)
    {
        return true;
    }

    // The delegate belongs to this active effect. Refreshing its stack keeps the same subscription.
    const TWeakObjectPtr<AActor> TargetAvatar(ASC->GetAvatarActor());
    ActiveGE.EventSet.OnEffectRemoved.AddWeakLambda(ASC,
        [TargetAvatar, Tag = CueTag](const FGameplayEffectRemovalInfo& Removal)
        {
            if (Removal.bPrematureRemoval || Removal.bPredictionRejected || !Removal.ActiveEffect)
            {
                return;
            }

            const auto* TargetASC = Removal.OwningASC.Get();
            auto* Avatar = TargetAvatar.Get();
            // An ASC can outlive its avatar. An old effect must never start an action on its replacement.
            if (!IsValid(TargetASC) || !Avatar || TargetASC->GetAvatarActor() != Avatar || !Avatar->HasAuthority()
                || Avatar->IsActorBeingDestroyed() || TargetASC->bSuppressGameplayCues)
            {
                return;
            }

            const auto* World = Avatar->GetWorld();
            if (!World || !World->IsGameWorld() || World->bIsTearingDown)
            {
                return;
            }

            auto Options = EGameplayCueExecutionOptions::Default;
            if (World->GetNetMode() == NM_DedicatedServer)
            {
                // IgnoreSuppression also skips the global Cue-disable switch. Keep that explicit opt-out.
                static const auto* DisableCues =
                    IConsoleManager::Get().FindConsoleVariable(TEXT("AbilitySystem.DisableGameplayCues"));
                if (DisableCues && DisableCues->GetInt() != 0)
                {
                    return;
                }
                Options = EGameplayCueExecutionOptions::IgnoreSuppression;
            }

            auto& Globals = UAbilitySystemGlobals::Get();
            FGameplayCueParameters Parameters;
            Globals.InitGameplayCueParameters_GESpec(Parameters, Removal.ActiveEffect->Spec);
            Globals.GetGameplayCueManager()->HandleGameplayCue(
                Avatar, Tag, EGameplayCueEvent::Executed, Parameters, Options);
        });
    return true;
}

#if WITH_EDITOR
EDataValidationResult UGengarGameplayEffectComponent_ExecuteAuthorityCueOnExpiry::IsDataValid(
    FDataValidationContext& Context) const
{
    auto Result = Super::IsDataValid(Context);
    if (const auto* Effect = GetOwner(); Effect && Effect->DurationPolicy != EGameplayEffectDurationType::HasDuration)
    {
        Context.AddError(NSLOCTEXT("Gengar", "AuthorityCueRequiresDuration",
            "An expiry Cue requires a Gameplay Effect with a duration."));
        Result = EDataValidationResult::Invalid;
    }
    const auto Root = UGameplayCueSet::BaseGameplayCueTag();
    if (!CueTag.MatchesTag(Root) || CueTag == Root)
    {
        Context.AddError(NSLOCTEXT("Gengar", "AuthorityCueRequiresTag", "Select a Cue tag under GameplayCue."));
        Result = EDataValidationResult::Invalid;
    }
    return Result;
}
#endif

// Copyright 2019-Present tarnishablec. All Rights Reserved.

#include "Gengar/StateTree/GengarStateTreeCondition_GameplayEffectCooldown.h"

#include "AbilitySystemComponent.h"
#include "GameFramework/Actor.h"
#include "GameplayEffect.h"
#include "StateTreeExecutionContext.h"

namespace
{
    const UGameplayEffect* ResolveCooldownEffect(const FGengarStateTreeCondition_GameplayEffectCooldown_InstanceData& Data)
    {
        const auto* Asc = Data.AbilitySystemComponent.Get();
        if (!IsValid(Asc) || !Asc->IsRegistered() || !Asc->AbilityActorInfo.IsValid()
            || !FMath::IsFinite(Data.Level) || Data.Level < 0.f)
        {
            return nullptr;
        }

        const auto* EffectClass = Data.CooldownEffect.Get();
        if (!IsValid(EffectClass)
            || EffectClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists))
        {
            return nullptr;
        }

        const auto* Effect = Data.CooldownEffect.GetDefaultObject();
        if (!IsValid(Effect) || Effect->DurationPolicy != EGameplayEffectDurationType::HasDuration
            || Effect->GetGrantedTags().IsEmpty())
        {
            return nullptr;
        }
        return Effect;
    }
}

FGengarStateTreeCondition_GameplayEffectCooldown::FGengarStateTreeCondition_GameplayEffectCooldown()
{
    bHasShouldCallStateChangeEvents = true;
    // Reselecting a sustained state must not restart its cooldown.
    bShouldStateChangeOnReselect = false;
}

bool FGengarStateTreeCondition_GameplayEffectCooldown::TestCondition(FStateTreeExecutionContext& Context) const
{
    const auto& Data = Context.GetInstanceData(*this);
    const auto* Effect = ResolveCooldownEffect(Data);
    return Effect && !Data.AbilitySystemComponent->HasAnyMatchingGameplayTags(Effect->GetGrantedTags());
}

void FGengarStateTreeCondition_GameplayEffectCooldown::EnterState(FStateTreeExecutionContext& Context,
                                                                const FStateTreeTransitionResult& Transition) const
{
    const auto& Data = Context.GetInstanceData(*this);
    const auto* Effect = ResolveCooldownEffect(Data);
    if (!Effect)
    {
        return;
    }

    auto* Asc = Data.AbilitySystemComponent.Get();
    auto* Owner = Asc->GetOwner();
    if (!IsValid(Owner) || Owner->GetNetMode() == NM_Client || !Owner->HasAuthority())
    {
        return;
    }

    const auto Handle = Asc->ApplyGameplayEffectToSelf(Effect, Data.Level, Asc->MakeEffectContext());
    if (Handle.WasSuccessfullyApplied() && IsValid(Owner))
    {
        Owner->ForceNetUpdate();
    }
}

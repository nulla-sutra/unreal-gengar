// Copyright 2019-Present tarnishablec. All Rights Reserved.

#include "Gengar/StateTree/GengarStateTreeCondition_GameplayEffectCost.h"

#include "AbilitySystemComponent.h"
#include "GameFramework/Actor.h"
#include "GameplayEffect.h"
#include "Gengar/Helpers/GengarAbilityLibrary.h"
#include "StateTreeExecutionContext.h"

FGengarStateTreeCondition_GameplayEffectCost::FGengarStateTreeCondition_GameplayEffectCost()
{
    bHasShouldCallStateChangeEvents = true;
    // Reselecting a sustained state does not start another use of the skill.
    bShouldStateChangeOnReselect = false;
}

bool FGengarStateTreeCondition_GameplayEffectCost::TestCondition(FStateTreeExecutionContext& Context) const
{
    const auto& Data = Context.GetInstanceData(*this);
    return UGengarAbilityLibrary::CanAffordGameplayEffectCost(Data.AbilitySystemComponent.Get(), Data.CostEffect, Data.Level);
}

void FGengarStateTreeCondition_GameplayEffectCost::EnterState(FStateTreeExecutionContext& Context,
                                                            const FStateTreeTransitionResult& Transition) const
{
    const auto& Data = Context.GetInstanceData(*this);
    auto* Asc = Data.AbilitySystemComponent.Get();
    if (!IsValid(Asc) || !Asc->IsRegistered() || !Asc->AbilityActorInfo.IsValid())
    {
        return;
    }

    auto* Owner = Asc->GetOwner();
    if (!IsValid(Owner) || Owner->GetNetMode() == NM_Client || !Owner->HasAuthority())
    {
        return;
    }

    const auto* EffectClass = Data.CostEffect.Get();
    if (!IsValid(EffectClass)
        || EffectClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists)
        || !FMath::IsFinite(Data.Level) || Data.Level < 0.f)
    {
        return;
    }

    // Selection already checked affordability. Entry commits the cost once, before any task can start the montage.
    const auto Handle = Asc->ApplyGameplayEffectToSelf(Data.CostEffect.GetDefaultObject(), Data.Level, Asc->MakeEffectContext());
    if (Handle.WasSuccessfullyApplied() && IsValid(Owner))
    {
        Owner->ForceNetUpdate();
    }
}

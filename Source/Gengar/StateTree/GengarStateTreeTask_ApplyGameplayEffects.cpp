// Copyright 2019-Present tarnishablec. All Rights Reserved.

#include "Gengar/StateTree/GengarStateTreeTask_ApplyGameplayEffects.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Actor.h"
#include "GameplayCue_Types.h"
#include "GameplayEffect.h"
#include "UObject/Class.h"

UGengarStateTreeTask_ApplyGameplayEffects::UGengarStateTreeTask_ApplyGameplayEffects(
    const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    bShouldCallTick = false;
    bShouldCopyBoundPropertiesOnTick = false;
    bShouldCopyBoundPropertiesOnExitState = false;
    bShouldStateChangeOnReselect = false;
#if WITH_EDITORONLY_DATA
    // Applying a side effect must neither finish the state nor block its action task's completion.
    bConsideredForCompletion = false;
    bCanEditConsideredForCompletion = false;
#endif
}

EStateTreeRunStatus UGengarStateTreeTask_ApplyGameplayEffects::EnterState(FStateTreeExecutionContext& Context,
    const FStateTreeTransitionResult& Transition)
{
    const auto EntrySerial = ++ActivationSerial;
    bActive = true;
    Super::EnterState(Context, Transition);
    if (!bActive || ActivationSerial != EntrySerial)
    {
        return EStateTreeRunStatus::Running;
    }

    // GE callbacks can stop or reenter the tree and replace this task's bound inputs.
    const TArray<FGengarGameplayEffectApplication, TInlineAllocator<4>> Applications(EffectApplications);
    const auto EffectLevel = Level;
    const TWeakObjectPtr<UGameplayAbility> RunningAbility(Ability.Get());
    auto* OwnerAbility = RunningAbility.Get();
    const bool bUseAbility = Ability != nullptr;
    if (!FMath::IsFinite(EffectLevel) || EffectLevel < 0.f
        || (bUseAbility && (!OwnerAbility || !OwnerAbility->IsInstantiated() || !OwnerAbility->IsActive()))
        || (!bUseAbility && !IsValid(AbilitySystemComponent)))
    {
        return EStateTreeRunStatus::Failed;
    }
    const auto* ActorInfo = bUseAbility ? OwnerAbility->GetCurrentActorInfo() : AbilitySystemComponent->AbilityActorInfo.Get();
    if (!ActorInfo || !ActorInfo->AbilitySystemComponent.IsValid() || !ActorInfo->OwnerActor.IsValid()
        || (!bUseAbility && ActorInfo->AbilitySystemComponent.Get() != AbilitySystemComponent.Get()))
    {
        return EStateTreeRunStatus::Failed;
    }

    const auto ExpectedAsc = ActorInfo->AbilitySystemComponent;
    const auto ExpectedOwner = ActorInfo->OwnerActor;
    const auto ExpectedAvatar = ActorInfo->AvatarActor;
    const auto ExpectedHandle = bUseAbility ? OwnerAbility->GetCurrentAbilitySpecHandle() : FGameplayAbilitySpecHandle();
    const auto ExpectedPredictionKey = bUseAbility
        ? OwnerAbility->GetCurrentActivationInfo().GetActivationPredictionKey() : FPredictionKey();
    if (bUseAbility && !ExpectedHandle.IsValid())
    {
        return EStateTreeRunStatus::Failed;
    }
    for (const auto& Application : Applications)
    {
        const auto* Class = Application.EffectClass.Get();
        if (!IsValid(Class) || Class->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists))
        {
            return EStateTreeRunStatus::Failed;
        }
        for (const auto& Value : Application.SetByCaller)
        {
            const auto bHasTag = Value.Tag.IsValid();
            const auto bHasDataName = !Value.DataName.IsNone();
            if (bHasTag == bHasDataName || !FMath::IsFinite(Value.Magnitude))
            {
#if UE_BUILD_DEBUG || UE_BUILD_DEVELOPMENT
                UE_LOG(LogTemp, Warning,
                    TEXT("Gengar Apply Gameplay Effects requires exactly one SetByCaller key and a finite magnitude for %s."),
                    *GetNameSafe(Class));
#endif
                return EStateTreeRunStatus::Failed;
            }
        }
    }

    const auto bAuthority = ExpectedOwner->GetNetMode() != NM_Client && ExpectedOwner->HasAuthority();
    // Borrow the action's scoped key, never the activation key that may already have been acknowledged.
    const auto ActionPredictionKey = ExpectedAsc->GetPredictionKeyForNewAction();
    if (!bAuthority
        && (bAuthorityOnly || !ActorInfo->IsLocallyControlled() || !ActionPredictionKey.IsValidForMorePrediction()))
    {
        return EStateTreeRunStatus::Running;
    }

    const auto IsCurrentContext = [&]()
    {
        const auto* CurrentAbility = RunningAbility.Get();
        if (!ExpectedAsc.IsValid() || !ExpectedOwner.IsValid()
            || (bUseAbility && (!CurrentAbility || !CurrentAbility->IsActive())))
        {
            return false;
        }
        const auto* CurrentInfo = bUseAbility ? CurrentAbility->GetCurrentActorInfo() : ExpectedAsc->AbilityActorInfo.Get();
        return CurrentInfo && CurrentInfo->AbilitySystemComponent == ExpectedAsc
            && CurrentInfo->OwnerActor == ExpectedOwner && CurrentInfo->AvatarActor == ExpectedAvatar
            && (bAuthority ? ExpectedOwner->HasAuthority() : CurrentInfo->IsLocallyControlled())
            && (!bUseAbility || (CurrentAbility->GetCurrentAbilitySpecHandle() == ExpectedHandle
                && CurrentAbility->GetCurrentActivationInfo().GetActivationPredictionKey() == ExpectedPredictionKey));
    };

    for (const auto& Application : Applications)
    {
        if (!IsCurrentContext())
        {
            return EStateTreeRunStatus::Failed;
        }

        const auto Spec = bUseAbility
            ? RunningAbility->MakeOutgoingGameplayEffectSpec(Application.EffectClass, EffectLevel)
            : ExpectedAsc->MakeOutgoingSpec(Application.EffectClass, EffectLevel, ExpectedAsc->MakeEffectContext());
        if (!bActive || ActivationSerial != EntrySerial)
        {
            return EStateTreeRunStatus::Running;
        }
        if (!Spec.IsValid() || !IsCurrentContext())
        {
            return EStateTreeRunStatus::Failed;
        }
        auto* Asc = ExpectedAsc.Get();
        const auto ActivationInfo = bUseAbility ? RunningAbility->GetCurrentActivationInfo() : FGameplayAbilityActivationInfo();
        if ((bUseAbility && !Asc->HasAuthorityOrPredictionKey(&ActivationInfo))
            || (!bAuthority && (!Asc->GetPredictionKeyForNewAction().IsValidForMorePrediction()
                || Asc->GetPredictionKeyForNewAction() != ActionPredictionKey)))
        {
            return EStateTreeRunStatus::Failed;
        }
        if (!bAuthority && Spec.Data->GetPeriod() > 0.f)
        {
            // GAS does not predict periodic effects; their authority application must not fail the local state.
            continue;
        }
        for (const auto& Value : Application.SetByCaller)
        {
            if (Value.Tag.IsValid())
            {
                Spec.Data->SetSetByCallerMagnitude(Value.Tag, Value.Magnitude);
            }
            else
            {
                Spec.Data->SetSetByCallerMagnitude(Value.DataName, Value.Magnitude);
            }
        }

        // The ability's apply wrapper is protected; preserve its cue batching and prediction key via public ASC APIs.
        FActiveGameplayEffectHandle Handle;
        {
            FScopedGameplayCueSendContext GameplayCueSendContext;
            Handle = Asc->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get(), ActionPredictionKey);
            if (Handle.WasSuccessfullyApplied() && ExpectedAsc.IsValid() && ExpectedOwner.IsValid() && bAuthority)
            {
                if (auto* ReplicationOwner = ExpectedAsc->GetOwner(); IsValid(ReplicationOwner))
                {
                    ReplicationOwner->ForceNetUpdate();
                }
            }
        }
        if (!bActive || ActivationSerial != EntrySerial)
        {
            return EStateTreeRunStatus::Running;
        }
        // Instant effects succeed without retaining a valid active-effect handle.
        if (!Handle.WasSuccessfullyApplied())
        {
            return EStateTreeRunStatus::Failed;
        }
    }

    return EStateTreeRunStatus::Running;
}

void UGengarStateTreeTask_ApplyGameplayEffects::ExitState(FStateTreeExecutionContext& Context,
    const FStateTreeTransitionResult& Transition)
{
    bActive = false;
    ++ActivationSerial;
    Super::ExitState(Context, Transition);
}

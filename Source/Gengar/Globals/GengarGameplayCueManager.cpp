// Copyright 2019-Present tarnishablec. All Rights Reserved.


#include "Gengar/Globals/GengarGameplayCueManager.h"

#include "Gengar/GameplayCues/GengarGameplayCueComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayCueInterface.h"
#include "GameplayCueSet.h"
#include "Templates/UnrealTemplate.h"

namespace
{
    UGameplayCueSet* FindLocalCueSet(AActor& TargetActor, const FGameplayTag GameplayCueTag)
    {
        TInlineComponentArray<UGengarGameplayCueComponent*> Components(&TargetActor);
        UGengarGameplayCueComponent* CueComponent = nullptr;
        for (auto* Component : Components)
        {
            if (!IsValid(Component) || !Component->IsRegistered())
            {
                continue;
            }

            if (CueComponent)
            {
                return nullptr;
            }
            CueComponent = Component;
        }

        auto* CueSet = CueComponent ? CueComponent->GameplayCueSet.Get() : nullptr;
        if (!IsValid(CueSet))
        {
            return nullptr;
        }

        const auto* ResultIndex = CueSet->GameplayCueDataMap.Find(GameplayCueTag);
        return ResultIndex && CueSet->GameplayCueData.IsValidIndex(*ResultIndex) ? CueSet : nullptr;
    }
}

void UGengarGameplayCueManager::RouteGameplayCue(AActor* TargetActor, FGameplayTag GameplayCueTag,
                                                EGameplayCueEvent::Type EventType,
                                                const FGameplayCueParameters& Parameters,
                                                EGameplayCueExecutionOptions Options)
{
    // Super clears this static context; preserve the caller's world across nested Cue dispatch.
    TGuardValue<UWorld*> RestoreWorld(CurrentWorld, CurrentWorld);
    if (!IsValid(TargetActor))
    {
        return;
    }

    if (EnumHasAnyFlags(Options, EGameplayCueExecutionOptions::IgnoreInterfaces)
        || Cast<IGameplayCueInterface>(TargetActor))
    {
        Super::RouteGameplayCue(TargetActor, GameplayCueTag, EventType, Parameters, Options);
        return;
    }

    auto* CueSet = FindLocalCueSet(*TargetActor, GameplayCueTag);
    if (!CueSet)
    {
        Super::RouteGameplayCue(TargetActor, GameplayCueTag, EventType, Parameters, Options);
        return;
    }

    auto* World = TargetActor->GetWorld();
    if (!IsValid(World) || World->bIsTearingDown)
    {
        return;
    }

    // Keep native routing notifications, diagnostics and replay updates, but skip global notifies.
    Super::RouteGameplayCue(TargetActor, GameplayCueTag, EventType, Parameters,
                           Options | EGameplayCueExecutionOptions::IgnoreNotifies);
    if (!IsValid(TargetActor) || !IsValid(World) || World->bIsTearingDown
        || TargetActor->GetWorld() != World || !IsValid(CueSet))
    {
        return;
    }

    CurrentWorld = World;
    // The mapping owns this event even when native async loading queues it and returns false.
    CueSet->HandleGameplayCue(TargetActor, GameplayCueTag, EventType, Parameters);
}

// Copyright 2019-Present tarnishablec. All Rights Reserved.

#include "Gengar/GameplayCues/GengarGameplayCueComponent.h"

#include "Engine/World.h"
#include "GameplayCueSet.h"

UGengarGameplayCueComponent::UGengarGameplayCueComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(false);
}

void UGengarGameplayCueComponent::OnRegister()
{
    Super::OnRegister();

    const auto* World = GetWorld();
    auto* CueSet = GameplayCueSet.Get();
    if (!World || !World->IsGameWorld() || !IsValid(CueSet)
        || !CueSet->GameplayCueDataMap.IsEmpty() || CueSet->GameplayCueData.IsEmpty())
    {
        return;
    }

    // Native CueSet data assets do not rebuild their non-serialized lookup map on load.
    // Initialize the shared object once through AddCues, rather than cloning it per Actor.
    TArray<FGameplayCueReferencePair> CuesToAdd;
    CuesToAdd.Reserve(CueSet->GameplayCueData.Num());
    for (const auto& CueData : CueSet->GameplayCueData)
    {
        CuesToAdd.Emplace(CueData.GameplayCueTag, CueData.GameplayCueNotifyObj);
    }

    CueSet->Empty();
    CueSet->AddCues(CuesToAdd);
}

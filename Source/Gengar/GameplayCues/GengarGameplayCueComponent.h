// Copyright 2019-Present tarnishablec. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GengarGameplayCueComponent.generated.h"

class UGameplayCueSet;

/** Supplies a shared native CueSet without requiring a particular Actor base class. */
UCLASS(ClassGroup=(Gengar), meta=(BlueprintSpawnableComponent))
class GENGAR_API UGengarGameplayCueComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UGengarGameplayCueComponent();

    /** Shared local presentation mappings; configure on the owning Blueprint's component template. */
    UPROPERTY(EditDefaultsOnly, Category="Gameplay Cues")
    TObjectPtr<UGameplayCueSet> GameplayCueSet;

protected:
    virtual void OnRegister() override;
};

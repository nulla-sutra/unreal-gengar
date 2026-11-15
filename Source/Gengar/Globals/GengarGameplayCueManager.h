// Copyright 2019-Present tarnishablec. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayCueManager.h"
#include "GengarGameplayCueManager.generated.h"

/** Routes component-owned CueSet mappings before falling back to the native global route. */
UCLASS()
class GENGAR_API UGengarGameplayCueManager : public UGameplayCueManager
{
    GENERATED_BODY()

public:
    virtual void RouteGameplayCue(AActor* TargetActor, FGameplayTag GameplayCueTag,
                                  EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters,
                                  EGameplayCueExecutionOptions Options = EGameplayCueExecutionOptions::Default) override;
};

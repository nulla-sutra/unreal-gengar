// Copyright 2019-Present tarnishablec. All Rights Reserved.

#pragma once

#include "GameplayEffectComponent.h"
#include "GameplayTagContainer.h"
#include "GengarGameplayEffectComponent_ExecuteAuthorityCueOnExpiry.generated.h"

/** Executes one local GameplayCue on the authoritative avatar when a duration effect expires naturally. */
UCLASS(meta=(DisplayName="Execute Authority Cue on Natural Expiry (Gengar)"))
class GENGAR_API UGengarGameplayEffectComponent_ExecuteAuthorityCueOnExpiry : public UGameplayEffectComponent
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, Category="Gameplay Cue", meta=(Categories="GameplayCue"))
    FGameplayTag CueTag;

    virtual bool OnActiveGameplayEffectAdded(FActiveGameplayEffectsContainer& ActiveGEContainer,
                                             FActiveGameplayEffect& ActiveGE) const override;

#if WITH_EDITOR
    virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};

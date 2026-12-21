// Copyright 2019-Present tarnishablec. All Rights Reserved.

#pragma once

#include "StateTreeConditionBase.h"
#include "Templates/SubclassOf.h"
#include "GengarStateTreeCondition_GameplayEffectCooldown.generated.h"

class UAbilitySystemComponent;
class UGameplayEffect;

USTRUCT()
struct GENGAR_API FGengarStateTreeCondition_GameplayEffectCooldown_InstanceData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = Input)
    TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

    /** A duration effect that grants at least one tag. Any matching tag blocks entry. */
    UPROPERTY(EditAnywhere, Category = Parameter, meta = (AllowAbstract = "false"))
    TSubclassOf<UGameplayEffect> CooldownEffect;

    /** Effect level used when applying the cooldown. */
    UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "0.0"))
    float Level = 1.f;
};

/** Use as a required AND enter condition. The server starts the cooldown before the state's tasks run. */
USTRUCT(meta = (DisplayName = "Gameplay Effect Cooldown (Gengar)", Category = "Gengar"))
struct GENGAR_API FGengarStateTreeCondition_GameplayEffectCooldown : public FStateTreeConditionCommonBase
{
    GENERATED_BODY()

    using FInstanceDataType = FGengarStateTreeCondition_GameplayEffectCooldown_InstanceData;

    FGengarStateTreeCondition_GameplayEffectCooldown();

    virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
    virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
    virtual void EnterState(FStateTreeExecutionContext& Context,
                            const FStateTreeTransitionResult& Transition) const override;
};

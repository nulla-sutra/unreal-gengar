// Copyright 2019-Present tarnishablec. All Rights Reserved.

#pragma once

#include "StateTreeConditionBase.h"
#include "Templates/SubclassOf.h"
#include "GengarStateTreeCondition_GameplayEffectCost.generated.h"

class UAbilitySystemComponent;
class UGameplayEffect;

USTRUCT()
struct GENGAR_API FGengarStateTreeCondition_GameplayEffectCost_InstanceData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = Input)
    TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

    /** Use an instant cost with one additive modifier per resource. */
    UPROPERTY(EditAnywhere, Category = Parameter, meta = (AllowAbstract = "false"))
    TSubclassOf<UGameplayEffect> CostEffect;

    /** Effect level used for both selection and payment. */
    UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "0.0"))
    float Level = 1.f;
};

/** Use as a required AND enter condition. The server pays on state entry, before the state's tasks run. */
USTRUCT(meta = (DisplayName = "Gameplay Effect Cost (Gengar)", Category = "Gengar"))
struct GENGAR_API FGengarStateTreeCondition_GameplayEffectCost : public FStateTreeConditionCommonBase
{
    GENERATED_BODY()

    using FInstanceDataType = FGengarStateTreeCondition_GameplayEffectCost_InstanceData;

    FGengarStateTreeCondition_GameplayEffectCost();

    virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
    virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
    virtual void EnterState(FStateTreeExecutionContext& Context,
                            const FStateTreeTransitionResult& Transition) const override;
};

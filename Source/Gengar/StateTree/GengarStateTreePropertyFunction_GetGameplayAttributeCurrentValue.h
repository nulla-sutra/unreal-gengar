// Copyright 2019-Present tarnishablec. All Rights Reserved.

#pragma once

#include "AttributeSet.h"
#include "StateTreePropertyFunctionBase.h"
#include "GengarStateTreePropertyFunction_GetGameplayAttributeCurrentValue.generated.h"

class UAbilitySystemComponent;

USTRUCT()
struct GENGAR_API FGengarStateTreePropertyFunction_GetGameplayAttributeCurrentValue_InstanceData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = Input)
    TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

    UPROPERTY(EditAnywhere, Category = Parameter)
    FGameplayAttribute Attribute;

    UPROPERTY(VisibleAnywhere, Category = Output)
    float CurrentValue = 0.f;
};

/** Reads the current AttributeSet value when the owning node evaluates its bindings. Missing values resolve to zero. */
USTRUCT(meta = (DisplayName = "Get Gameplay Attribute Current Value (Gengar)", Category = "Gengar"))
struct GENGAR_API FGengarStateTreePropertyFunction_GetGameplayAttributeCurrentValue : public FStateTreePropertyFunctionCommonBase
{
    GENERATED_BODY()

    using FInstanceDataType = FGengarStateTreePropertyFunction_GetGameplayAttributeCurrentValue_InstanceData;

    virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
    virtual void Execute(FStateTreeExecutionContext& Context) const override;
};

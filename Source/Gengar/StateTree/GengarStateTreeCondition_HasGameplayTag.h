// Copyright 2019-Present tarnishablec. All Rights Reserved.

#pragma once

#include "GameplayTagContainer.h"
#include "StateTreeConditionBase.h"
#include "GengarStateTreeCondition_HasGameplayTag.generated.h"

class UAbilitySystemComponent;

USTRUCT()
struct GENGAR_API FGengarStateTreeCondition_HasGameplayTag_InstanceData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = Input)
    TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

    UPROPERTY(EditAnywhere, Category = Parameter)
    FGameplayTag Tag;
};

/** Checks the bound ASC's current tag count when StateTree evaluates this condition. */
USTRUCT(meta = (DisplayName = "Has Gameplay Tag (Gengar)", Category = "Gengar"))
struct GENGAR_API FGengarStateTreeCondition_HasGameplayTag : public FStateTreeConditionCommonBase
{
    GENERATED_BODY()

    using FInstanceDataType = FGengarStateTreeCondition_HasGameplayTag_InstanceData;

    virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
    virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

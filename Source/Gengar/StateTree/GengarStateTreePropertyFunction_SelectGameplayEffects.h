// Copyright 2019-Present tarnishablec. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "StateTreePropertyFunctionBase.h"
#include "Templates/SubclassOf.h"
#include "GengarStateTreePropertyFunction_SelectGameplayEffects.generated.h"

class UGameplayEffect;

USTRUCT()
struct GENGAR_API FGengarStateTreePropertyFunction_SelectGameplayEffects_InstanceData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = Input)
    bool bCondition = false;

    UPROPERTY(EditAnywhere, Category = Parameter, meta = (AllowAbstract = "false"))
    TArray<TSubclassOf<UGameplayEffect>> TrueEffects;

    UPROPERTY(EditAnywhere, Category = Parameter, meta = (AllowAbstract = "false"))
    TArray<TSubclassOf<UGameplayEffect>> FalseEffects;

    UPROPERTY(VisibleAnywhere, Category = Output)
    TArray<TSubclassOf<UGameplayEffect>> Effects;
};

/** Selects the effect list to bind to an application task. An empty list selects no effects. */
USTRUCT(meta = (DisplayName = "Select Gameplay Effects (Gengar)", Category = "Gengar"))
struct GENGAR_API FGengarStateTreePropertyFunction_SelectGameplayEffects
    : public FStateTreePropertyFunctionCommonBase
{
    GENERATED_BODY()

    using FInstanceDataType = FGengarStateTreePropertyFunction_SelectGameplayEffects_InstanceData;

    virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
    virtual void Execute(FStateTreeExecutionContext& Context) const override;
};

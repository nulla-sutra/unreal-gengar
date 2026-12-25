// Copyright 2019-Present tarnishablec. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/StateTreeTaskBlueprintBase.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "GengarStateTreeTask_ApplyGameplayEffects.generated.h"

class UAbilitySystemComponent;
class UGameplayAbility;
class UGameplayEffect;

USTRUCT(BlueprintType)
struct GENGAR_API FGengarGameplayEffectSetByCallerValue
{
    GENERATED_BODY()

    /** Set either Tag or DataName for this value. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Parameter)
    FGameplayTag Tag;

    /** Name used by Gameplay Effects configured with a SetByCaller DataName. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Parameter)
    FName DataName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Parameter)
    float Magnitude = 0.f;
};

USTRUCT(BlueprintType)
struct GENGAR_API FGengarGameplayEffectApplication
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Parameter, meta=(AllowAbstract="false"))
    TSubclassOf<UGameplayEffect> EffectClass;

    /** Optional magnitude overrides for this application only. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Parameter)
    TArray<FGengarGameplayEffectSetByCallerValue> SetByCaller;
};

/**
 * Applies effects to the bound ASC once per state entry, on authority or in an existing owner prediction window.
 * No prediction window means clients skip the batch; periodic effects are skipped only on clients.
 * GAS owns stacking, duration, prediction reconciliation and replication; state exit does not remove effects.
 * Application failures stop the batch without undoing effects already applied.
 */
UCLASS(meta=(DisplayName="Apply Gameplay Effects (Gengar)", Category="Gengar"))
class GENGAR_API UGengarStateTreeTask_ApplyGameplayEffects : public UStateTreeTaskBlueprintBase
{
    GENERATED_BODY()

public:
    explicit UGengarStateTreeTask_ApplyGameplayEffects(const FObjectInitializer& ObjectInitializer);

    /** Bind the target ASC directly for trees that run outside an ability. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Input, meta=(Optional))
    TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

    /** An explicit ability binding takes precedence to preserve ability-specific spec hooks. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Input, meta=(Optional))
    TObjectPtr<UGameplayAbility> Ability;

    /** Applied in order. Repeated classes create distinct specs with their own magnitudes. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Parameter)
    TArray<FGengarGameplayEffectApplication> EffectApplications;

    /** Gameplay Effect level, independent of the ability level recorded in its effect context. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Parameter, meta=(ClampMin="0.0"))
    float Level = 1.f;

    /** Skip applying effects on clients even when a local prediction window is open. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Parameter)
    bool bAuthorityOnly = false;

protected:
    virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context,
                                           const FStateTreeTransitionResult& Transition) override;
    virtual void ExitState(FStateTreeExecutionContext& Context,
                           const FStateTreeTransitionResult& Transition) override;

private:
    uint32 ActivationSerial = 0;
    bool bActive = false;
};

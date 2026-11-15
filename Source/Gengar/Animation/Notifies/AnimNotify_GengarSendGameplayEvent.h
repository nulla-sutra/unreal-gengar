// Copyright 2019-Present tarnishablec. All Rights Reserved.

#pragma once

#include "Abilities/GameplayAbilityTypes.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_GengarSendGameplayEvent.generated.h"

/** Sends the authored GAS payload to the mesh owner's ASC on authority. */
UCLASS(meta=(DisplayName="Send Gameplay Event (Gengar)"))
class GENGAR_API UAnimNotify_GengarSendGameplayEvent : public UAnimNotify
{
    GENERATED_BODY()

public:
    UAnimNotify_GengarSendGameplayEvent();

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Gameplay Event")
    FGameplayEventData EventData;

    virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                        const FAnimNotifyEventReference& EventReference) override;
    virtual FString GetNotifyName_Implementation() const override;
};

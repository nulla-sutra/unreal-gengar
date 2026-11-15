// Copyright 2019-Present tarnishablec. All Rights Reserved.

#include "Gengar/Animation/Notifies/AnimNotify_GengarSendGameplayEvent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UAnimNotify_GengarSendGameplayEvent::UAnimNotify_GengarSendGameplayEvent()
{
#if WITH_EDITORONLY_DATA
    bShouldFireInEditor = false;
#endif
}

void UAnimNotify_GengarSendGameplayEvent::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                                 const FAnimNotifyEventReference& EventReference)
{
    const auto* World = IsValid(MeshComp) ? MeshComp->GetWorld() : nullptr;
    auto* Owner = World ? MeshComp->GetOwner() : nullptr;
    if (!World || !World->IsGameWorld() || World->GetNetMode() == NM_Client || !IsValid(Owner)
        || !Owner->HasAuthority() || !IsValid(Animation) || !EventData.EventTag.IsValid()
        || !IsValid(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Owner)))
    {
        return;
    }

    Super::Notify(MeshComp, Animation, EventReference);

    UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Owner, EventData.EventTag, EventData);
}

FString UAnimNotify_GengarSendGameplayEvent::GetNotifyName_Implementation() const
{
    return EventData.EventTag.IsValid() ? EventData.EventTag.ToString() : TEXT("Send Gameplay Event");
}

// Copyright 2019-Present tarnishablec. All Rights Reserved.

#include "Gengar/StateTree/GengarStateTreeCondition_HasGameplayTag.h"

#include "AbilitySystemComponent.h"
#include "StateTreeExecutionContext.h"

bool FGengarStateTreeCondition_HasGameplayTag::TestCondition(FStateTreeExecutionContext& Context) const
{
    const auto& Data = Context.GetInstanceData(*this);
    const auto* Asc = Data.AbilitySystemComponent.Get();
    return IsValid(Asc) && Data.Tag.IsValid() && Asc->GetGameplayTagCount(Data.Tag) > 0;
}

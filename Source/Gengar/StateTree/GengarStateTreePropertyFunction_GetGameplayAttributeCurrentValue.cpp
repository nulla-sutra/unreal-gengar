// Copyright 2019-Present tarnishablec. All Rights Reserved.

#include "Gengar/StateTree/GengarStateTreePropertyFunction_GetGameplayAttributeCurrentValue.h"

#include "AbilitySystemComponent.h"
#include "StateTreeExecutionContext.h"

void FGengarStateTreePropertyFunction_GetGameplayAttributeCurrentValue::Execute(FStateTreeExecutionContext& Context) const
{
    auto& Data = Context.GetInstanceData(*this);
    const auto* Asc = Data.AbilitySystemComponent.Get();
    Data.CurrentValue = IsValid(Asc) && Data.Attribute.IsValid() ? Asc->GetNumericAttribute(Data.Attribute) : 0.f;
}

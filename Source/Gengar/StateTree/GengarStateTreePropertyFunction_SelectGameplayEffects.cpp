// Copyright 2019-Present tarnishablec. All Rights Reserved.

#include "Gengar/StateTree/GengarStateTreePropertyFunction_SelectGameplayEffects.h"

#include "StateTreeExecutionContext.h"

void FGengarStateTreePropertyFunction_SelectGameplayEffects::Execute(FStateTreeExecutionContext& Context) const
{
    auto& Data = Context.GetInstanceData(*this);
    Data.Effects = Data.bCondition ? Data.TrueEffects : Data.FalseEffects;
}

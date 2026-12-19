#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleTypes.h"

// Pure combat rules: no actors, no world positions.
namespace BattleRules
{
    // Stats of a class. Returns false if the class has none yet.
    bool GetClassStats(EUnitClass UnitClass, FUnitStats& OutStats);

    // Attack minus defense, always at least 1.
    int32 CalculateDamage(const FUnitStats& Attacker, const FUnitStats& Defender);
}

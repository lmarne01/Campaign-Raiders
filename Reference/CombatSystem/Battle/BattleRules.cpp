#include "Battle/BattleRules.h"

bool BattleRules::GetClassStats(EUnitClass UnitClass, FUnitStats& OutStats)
{
    OutStats = FUnitStats();

    switch (UnitClass)
    {
    case EUnitClass::Warrior:
        OutStats.MaxHealth = 30;
        OutStats.Attack = 8;
        OutStats.Defense = 3;
        OutStats.MoveRange = 3;
        OutStats.AttackRange = 1;
        return true;

    default:
        return false; // not designed yet
    }
}

int32 BattleRules::CalculateDamage(const FUnitStats& Attacker, const FUnitStats& Defender)
{
    return FMath::Max(1, Attacker.Attack - Defender.Defense);
}

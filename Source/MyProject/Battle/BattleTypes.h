#pragma once

#include "CoreMinimal.h"
#include "BattleTypes.generated.h"

class UWeapon;
class USkill;

UENUM(BlueprintType)
enum class EBattleTeam : uint8
{
    Ally,
    Enemy
};

UENUM(BlueprintType)
enum class EBattleResult : uint8
{
    Ongoing,
    Victory,
    Defeat
};

UENUM(BlueprintType)
enum class EUnitClass : uint8
{
    Wizard,
    Ranger,
    Warrior,
    Paladin,
    Cleric,
    // Enemies only
    GoblinWarrior,
    GoblinAxeThrower,
    VoodooGoblin
};

// A number that buffs and debuffs can change.
UENUM(BlueprintType)
enum class EUnitStat : uint8
{
    Attack,
    Defense,
    MoveRange,
    Reach
};

// Short name of a stat, e.g. "DEF", for messages and the status chips.
inline const TCHAR* GetStatLabel(EUnitStat Stat)
{
    switch (Stat)
    {
    case EUnitStat::Attack:    return TEXT("ATK");
    case EUnitStat::Defense:   return TEXT("DEF");
    case EUnitStat::MoveRange: return TEXT("MOVE");
    case EUnitStat::Reach:     return TEXT("REACH");
    }
    return TEXT("?");
}

// Combat numbers of a unit's class. Attack and reach come from its weapon instead.
USTRUCT(BlueprintType)
struct FUnitStats
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
    int32 MaxHealth = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
    int32 Defense = 0;

    // In hexes.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
    int32 MoveRange = 0;

    // Decides when the unit's turn comes. The highest acts first.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
    int32 Initiative = 0;
};

// One unit to place at the start of a battle.
USTRUCT(BlueprintType)
struct FBattleUnitSpawn
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
    EBattleTeam Team = EBattleTeam::Ally;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
    EUnitClass UnitClass = EUnitClass::Warrior;

    // Starting hex. Column 0 is the left edge, row 0 the top. Allies must start
    // in the left half of the grid, enemies in the right half.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle", meta = (ClampMin = "0"))
    int32 Column = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle", meta = (ClampMin = "0"))
    int32 Row = 0;

    // Leave empty for an unarmed unit.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
    TObjectPtr<UWeapon> Weapon;

    // Skills the unit can use. Skills its class cannot use are left out.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
    TArray<TObjectPtr<USkill>> Skills;

    // Only for enemies. On: it plays smarter: it looks for a kill, heals, or
    // hits from a distance and backs off. Off: it is a monster, which only gets close and attacks.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle",
              meta = (EditCondition = "Team == EBattleTeam::Enemy"))
    bool bSmart = false;

    // Health left from the campaign's earlier battles. -1: full health. With 0
    // the unit has fallen, and is not placed until it gets health back.
    UPROPERTY(VisibleInstanceOnly, Transient, Category = "Battle")
    int32 Health = -1;
};

// A skill a unit has, and what is left of it in this battle.
USTRUCT(BlueprintType)
struct FUnitSkill
{
    GENERATED_BODY()

    UPROPERTY(VisibleInstanceOnly, Category = "Skill")
    TObjectPtr<USkill> Skill;

    // Turns until it can be used again, counting the current one. 0: ready.
    UPROPERTY(VisibleInstanceOnly, Category = "Skill")
    int32 CooldownLeft = 0;

    // Uses left in this battle. -1: no limit.
    UPROPERTY(VisibleInstanceOnly, Category = "Skill")
    int32 UsesLeft = -1;
};

// A buff on a unit, or a debuff if Amount is negative. Buffs stack.
USTRUCT(BlueprintType)
struct FUnitBuff
{
    GENERATED_BODY()

    // The skill that gave it.
    UPROPERTY(VisibleInstanceOnly, Category = "Buff")
    TObjectPtr<USkill> Source;

    UPROPERTY(VisibleInstanceOnly, Category = "Buff")
    EUnitStat Stat = EUnitStat::Defense;

    UPROPERTY(VisibleInstanceOnly, Category = "Buff")
    int32 Amount = 0;

    // The unit's own turns left. Counted down at the start of each of its
    // turns, and the buff ends when it reaches 0.
    UPROPERTY(VisibleInstanceOnly, Category = "Buff")
    int32 TurnsLeft = 0;
};

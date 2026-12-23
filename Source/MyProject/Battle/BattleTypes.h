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
    Cleric
};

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

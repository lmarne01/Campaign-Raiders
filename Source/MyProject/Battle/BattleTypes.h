#pragma once

#include "CoreMinimal.h"
#include "BattleTypes.generated.h"

class UWeapon;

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

    // Row in the team's starting column (0 = top row).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle", meta = (ClampMin = "0"))
    int32 Slot = 0;

    // Leave empty for an unarmed unit.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle")
    TObjectPtr<UWeapon> Weapon;
};

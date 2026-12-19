#pragma once

#include "CoreMinimal.h"
#include "BattleTypes.generated.h"

UENUM(BlueprintType)
enum class EBattleTeam : uint8
{
    Ally,
    Enemy
};

UENUM(BlueprintType)
enum class EUnitClass : uint8
{
    Mage,
    Ranger,
    Warrior,
    Paladin,
    Cleric
};

UENUM(BlueprintType)
enum class EBattlePhase : uint8
{
    Setup,
    PartyTurn,
    EnemyTurn,
    Victory,
    Defeat
};

// Combat numbers of a unit. Distances are in hexes.
USTRUCT(BlueprintType)
struct FUnitStats
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "1"))
    int32 MaxHealth = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "0"))
    int32 Attack = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "0"))
    int32 Defense = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "0"))
    int32 MoveRange = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "1"))
    int32 AttackRange = 1;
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
};

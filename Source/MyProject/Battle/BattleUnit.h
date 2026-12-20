#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Battle/BattleTypes.h"
#include "Grid/HexCoord.h"
#include "BattleUnit.generated.h"

class UStaticMeshComponent;

// A unit on the battlefield. Placeholder visuals for now.
UCLASS()
class MYPROJECT_API ABattleUnit : public AActor
{
    GENERATED_BODY()

public:
    ABattleUnit();

    void InitUnit(EBattleTeam InTeam, EUnitClass InClass, const FHexCoord& InCoord);

    EBattleTeam GetTeam() const { return Team; }
    EUnitClass GetUnitClass() const { return UnitClass; }
    const FUnitStats& GetStats() const { return Stats; }
    const FHexCoord& GetCoord() const { return Coord; }
    bool IsAlive() const { return bAlive; }
    int32 GetStepsLeft() const { return StepsLeft; }

    // Puts the unit on another hex and uses up the given steps.
    // Does not check if the move is allowed: ABattleManager does that.
    void MoveTo(const FHexCoord& NewCoord, int32 Steps);

protected:
    UPROPERTY(VisibleAnywhere, Category = "Unit")
    TObjectPtr<UStaticMeshComponent> Body;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    EBattleTeam Team = EBattleTeam::Ally;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    EUnitClass UnitClass = EUnitClass::Warrior;

    // Filled in from the unit's class when it is spawned.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    FUnitStats Stats;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    FHexCoord Coord;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    bool bAlive = true;

    // How many hexes the unit can still move this turn.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    int32 StepsLeft = 0;

private:
    // Starting stats of each class.
    static FUnitStats GetClassStats(EUnitClass InClass);

    void ApplyTeamColor();
};

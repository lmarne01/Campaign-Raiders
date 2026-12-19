#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Battle/BattleTypes.h"
#include "Grid/HexCoord.h"
#include "BattleUnit.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

// A unit on the battlefield. Placeholder visuals for now.
// ABattleManager decides what a unit may do; the unit keeps its own state.
UCLASS()
class MYPROJECT_API ABattleUnit : public AActor
{
    GENERATED_BODY()

public:
    ABattleUnit();

    void InitUnit(EBattleTeam InTeam, EUnitClass InClass, const FUnitStats& InStats, const FHexCoord& InCoord);

    // Gives the unit its move and action back.
    void StartTurn();

    // Uses the unit's move.
    void MoveTo(const FHexCoord& NewCoord, const FVector& WorldLocation);

    // Uses the unit's action. Returns the damage dealt.
    int32 AttackTarget(ABattleUnit& Target);

    // Turns the health label towards the camera.
    void FaceLabel(const FVector& Direction);

    EBattleTeam GetTeam() const { return Team; }
    EUnitClass GetUnitClass() const { return UnitClass; }
    const FUnitStats& GetStats() const { return Stats; }
    const FHexCoord& GetCoord() const { return Coord; }
    int32 GetHealth() const { return Health; }
    bool IsAlive() const { return Health > 0; }
    bool CanMove() const { return IsAlive() && !bHasMoved; }
    bool CanAct() const { return IsAlive() && !bHasActed; }

protected:
    UPROPERTY(VisibleAnywhere, Category = "Unit")
    TObjectPtr<UStaticMeshComponent> Body;

    UPROPERTY(VisibleAnywhere, Category = "Unit")
    TObjectPtr<UTextRenderComponent> HealthLabel;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    EBattleTeam Team = EBattleTeam::Ally;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    EUnitClass UnitClass = EUnitClass::Warrior;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    FUnitStats Stats;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    FHexCoord Coord;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    int32 Health = 0;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    bool bHasMoved = false;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    bool bHasActed = false;

private:
    void TakeHit(int32 Damage);
    void ApplyTeamColor();      // presentation
    void UpdateHealthLabel();   // presentation
};

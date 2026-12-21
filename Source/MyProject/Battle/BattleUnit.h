#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Battle/BattleTypes.h"
#include "Grid/HexCoord.h"
#include "BattleUnit.generated.h"

class UStaticMeshComponent;
class UWidgetComponent;
class UStaticMesh;
class UWeapon;

// A unit on the battlefield. Placeholder visuals for now.
UCLASS()
class MYPROJECT_API ABattleUnit : public AActor
{
    GENERATED_BODY()

public:
    ABattleUnit();

    void InitUnit(EBattleTeam InTeam, EUnitClass InClass, const FHexCoord& InCoord,
                  UWeapon* InWeapon = nullptr);

    EBattleTeam GetTeam() const { return Team; }
    EUnitClass GetUnitClass() const { return UnitClass; }
    const FUnitStats& GetStats() const { return Stats; }
    const FHexCoord& GetCoord() const { return Coord; }
    bool IsAlive() const { return bAlive; }
    int32 GetStepsLeft() const { return StepsLeft; }

    // Puts the unit on another hex and uses up the given steps.
    // Does not check if the move is allowed: ABattleManager does that.
    void MoveTo(const FHexCoord& NewCoord, int32 Steps);

    // Gives the unit its steps and its action back.
    void StartTurn();

    // From the class. Equipment and effects will be added here.
    int32 GetInitiative() const { return Stats.Initiative; }

    int32 GetHealth() const { return Health; }
    bool IsActionUsed() const { return bActionUsed; }

    // Attack value and reach, from the weapon or unarmed.
    int32 GetAttack() const;
    int32 GetReach() const;

    // Attack minus the target's defense, at least 1.
    static int32 GetDamage(int32 Attack, int32 Defense);

    // Hits the target and uses up this unit's action. Returns the damage dealt.
    // Does not check if the attack is allowed: ABattleManager does that.
    int32 AttackUnit(ABattleUnit& Target);

    // At 0 health the unit is defeated and disappears from the battlefield.
    void LoseHealth(int32 Amount);

    // Shows a model in place of the cylinder. Does nothing if Mesh is null.
    void SetModel(UStaticMesh* Mesh);

protected:
    UPROPERTY(VisibleAnywhere, Category = "Unit")
    TObjectPtr<UStaticMeshComponent> Body;

    // The class's model. Empty until SetModel is called.
    UPROPERTY(VisibleAnywhere, Category = "Unit")
    TObjectPtr<UStaticMeshComponent> Model;

    // A flat disc under the unit, in its team's colour.
    UPROPERTY(VisibleAnywhere, Category = "Unit")
    TObjectPtr<UStaticMeshComponent> TeamMarker;

    // Shows how much health is left, above the body.
    UPROPERTY(VisibleAnywhere, Category = "Unit")
    TObjectPtr<UWidgetComponent> HealthBar;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    EBattleTeam Team = EBattleTeam::Ally;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    EUnitClass UnitClass = EUnitClass::Warrior;

    // Filled in from the unit's class when it is spawned.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    FUnitStats Stats;

    // Null if the unit is unarmed.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    TObjectPtr<UWeapon> Weapon;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    FHexCoord Coord;

    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    bool bAlive = true;

    // How many hexes the unit can still move this turn.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    int32 StepsLeft = 0;

    // Current health. Starts at the class's maximum.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    int32 Health = 0;

    // True once the unit has done its one action this turn.
    UPROPERTY(VisibleInstanceOnly, Category = "Unit")
    bool bActionUsed = false;

private:
    // Starting stats of each class.
    static FUnitStats GetClassStats(EUnitClass InClass);

    void ApplyTeamColor();
    void UpdateHealthBar();
};

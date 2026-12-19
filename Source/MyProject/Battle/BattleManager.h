#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Battle/BattleTypes.h"
#include "Grid/HexCoord.h"
#include "BattleManager.generated.h"

class AHexGridActor;
class ABattleUnit;

// Sets up a battle from a lineup and keeps track of the units in it.
UCLASS()
class MYPROJECT_API ABattleManager : public AActor
{
    GENERATED_BODY()

public:
    ABattleManager();

    // Units of a team, optionally only the living ones.
    TArray<ABattleUnit*> GetUnits(EBattleTeam Team, bool bAliveOnly = true) const;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, Category = "Battle")
    TObjectPtr<AHexGridActor> Grid;

    // Who takes part in the battle and where they start.
    UPROPERTY(EditAnywhere, Category = "Battle")
    TArray<FBattleUnitSpawn> Lineup;

    // Units spawned for this battle (filled at runtime).
    UPROPERTY(VisibleInstanceOnly, Category = "Battle")
    TArray<TObjectPtr<ABattleUnit>> Units;

private:
    void SpawnLineup();

    // Shows the mouse cursor and listens for left clicks.
    void SetupMouseInput();
    void HandleClick();

    // Finds the grid hex under the mouse. Returns false if there is none.
    bool GetHexUnderMouse(FHexCoord& OutCoord) const;

    ABattleUnit* FindUnitAt(const FHexCoord& Coord) const;
};

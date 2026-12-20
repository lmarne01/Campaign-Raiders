#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Battle/BattleTypes.h"
#include "Grid/HexCoord.h"
#include "BattleManager.generated.h"

class AHexGridActor;
class ABattleUnit;
class UUserWidget;

// Sets up a battle from a lineup and keeps track of the units in it.
UCLASS()
class MYPROJECT_API ABattleManager : public AActor
{
    GENERATED_BODY()

public:
    ABattleManager();

    // Units of a team, optionally only the living ones.
    TArray<ABattleUnit*> GetUnits(EBattleTeam Team, bool bAliveOnly = true) const;

    // Selects one of the player's units. Anything else clears the selection.
    void SelectUnit(ABattleUnit* Unit);
    ABattleUnit* GetSelectedUnit() const { return SelectedUnit; }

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

    // Widget with the action buttons, shown while a unit is selected.
    UPROPERTY(EditAnywhere, Category = "Battle|UI")
    TSubclassOf<UUserWidget> ActionMenuClass;

    // The unit the player has selected, or null.
    UPROPERTY(VisibleInstanceOnly, Transient, Category = "Battle")
    TObjectPtr<ABattleUnit> SelectedUnit;

private:
    void SpawnLineup();

    // Shows the mouse cursor and listens for left clicks.
    void SetupMouseInput();
    void HandleClick();

    // Finds the grid hex under the mouse. Returns false if there is none.
    bool GetHexUnderMouse(FHexCoord& OutCoord) const;

    // Finds the unit under the mouse, by its body or its hex. Null if there is none.
    ABattleUnit* GetUnitUnderMouse() const;

    // Shows the action menu if a unit is selected, and hides it if not.
    void UpdateActionMenu();

    ABattleUnit* FindUnitAt(const FHexCoord& Coord) const;

    // Created the first time a unit is selected, then reused.
    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> ActionMenu;
};

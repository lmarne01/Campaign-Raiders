#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Battle/BattleTypes.h"
#include "Grid/HexCoord.h"
#include "BattleManager.generated.h"

class AHexGridActor;
class ABattleUnit;
class UUserWidget;
class UWidget;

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

    // Called by the Move button: the next click chooses where to move.
    UFUNCTION(BlueprintCallable, Category = "Battle")
    void StartMove();

    // Every hex the selected unit can move to, with the steps needed to get there.
    // Units block the way, so the path goes around them. Empty if it cannot move.
    TMap<FHexCoord, int32> GetReachableHexes() const;

    // Moves the selected unit. Returns false, and changes nothing, if it cannot.
    bool MoveSelectedUnit(const FHexCoord& Coord);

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
    // Lets the movement test set up a battle without a level.
    friend class FBattleMoveUnitTest;

    void SpawnLineup();

    // Shows the mouse cursor and listens for left clicks.
    void SetupMouseInput();
    void HandleClick();

    // Finds the grid hex under the mouse. Returns false if there is none.
    bool GetHexUnderMouse(FHexCoord& OutCoord) const;

    // Finds the unit under the mouse, by its body or its hex. Null if there is none.
    ABattleUnit* GetUnitUnderMouse() const;

    // Shows the action menu if a unit is selected, and hides it if not.
    // Also updates the steps on the Move button, and disables the button when
    // the unit has nowhere to move.
    void UpdateActionMenu();

    ABattleUnit* FindUnitAt(const FHexCoord& Coord) const;

    // The button named "Move_Button" in the action menu, or null.
    UWidget* GetMoveButton() const;

    // True if the mouse is on the Move button, even while it is disabled.
    bool IsMouseOnMoveButton() const;

    // Leaves move mode and removes the highlights.
    void StopMove();

    // Writes a message on screen and in the log.
    void ShowMessage(const FString& Message) const;

    // True after the Move button is pressed, until the next click.
    bool bChoosingMove = false;

    // Created the first time a unit is selected, then reused.
    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> ActionMenu;
};

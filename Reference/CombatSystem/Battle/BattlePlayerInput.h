#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Grid/HexCoord.h"
#include "BattlePlayerInput.generated.h"

class ABattleManager;
class ABattleUnit;
class APlayerController;

// Lets the player control the party with the mouse, and shows what is possible.
// Holds no rules: every move and attack is requested from ABattleManager.
UCLASS()
class MYPROJECT_API UBattlePlayerInput : public UActorComponent
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    void HandleClick();
    void HandleEndTurn();

    // Updates highlights and the status text.
    void Refresh();

    // Finds the unit or ground hex under the mouse. False if there is none.
    bool GetHexUnderCursor(FHexCoord& OutCoord) const;

    UPROPERTY()
    TObjectPtr<ABattleManager> Manager;

    UPROPERTY()
    TObjectPtr<APlayerController> Controller;

    UPROPERTY()
    TObjectPtr<ABattleUnit> SelectedUnit;
};

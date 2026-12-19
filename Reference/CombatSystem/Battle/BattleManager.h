#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Battle/BattleTypes.h"
#include "Grid/HexCoord.h"
#include "BattleManager.generated.h"

class AHexGridActor;
class ABattleUnit;
class UBattlePlayerInput;

DECLARE_MULTICAST_DELEGATE(FOnBattleChanged);

// Runs a battle: places the lineup, controls turns and checks every move and attack.
UCLASS()
class MYPROJECT_API ABattleManager : public AActor
{
    GENERATED_BODY()

public:
    ABattleManager();

    // Called after anything in the battle changes.
    FOnBattleChanged OnBattleChanged;

    // Both return false, and do nothing, if the rules do not allow it.
    bool MoveUnit(ABattleUnit* Unit, const FHexCoord& Destination);
    bool AttackUnit(ABattleUnit* Attacker, ABattleUnit* Target);

    // Ends the party's turn early.
    void EndPartyTurn();

    // Hexes the unit can move to now, with the steps needed.
    TMap<FHexCoord, int32> GetMoveOptions(const ABattleUnit* Unit) const;

    // Opponents the unit can attack now from where it stands.
    TArray<ABattleUnit*> GetAttackTargets(const ABattleUnit* Unit) const;

    // Units of a team, optionally only the living ones.
    TArray<ABattleUnit*> GetUnits(EBattleTeam Team, bool bAliveOnly = true) const;

    // Living unit on a hex, or null.
    ABattleUnit* FindUnitAt(const FHexCoord& Coord) const;

    EBattlePhase GetPhase() const { return Phase; }
    AHexGridActor* GetGrid() const { return Grid; }

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, Category = "Battle")
    TObjectPtr<AHexGridActor> Grid;

    // Who takes part in the battle and where they start.
    UPROPERTY(EditAnywhere, Category = "Battle")
    TArray<FBattleUnitSpawn> Lineup;

    // Pause before each enemy acts, in seconds.
    UPROPERTY(EditAnywhere, Category = "Battle", meta = (ClampMin = "0.1"))
    float EnemyActionDelay = 0.7f;

    UPROPERTY(VisibleAnywhere, Category = "Battle")
    TObjectPtr<UBattlePlayerInput> PlayerInput;

    UPROPERTY(VisibleInstanceOnly, Category = "Battle")
    EBattlePhase Phase = EBattlePhase::Setup;

    // Units spawned for this battle (filled at runtime).
    UPROPERTY(VisibleInstanceOnly, Category = "Battle")
    TArray<TObjectPtr<ABattleUnit>> Units;

private:
    void SpawnLineup();
    void StartBattle();
    void StartPartyTurn();
    void StartEnemyTurn();
    void ActNextEnemy();
    void ActEnemy(ABattleUnit* Enemy);

    // After a move or attack: checks for the end of the battle or party turn.
    void FinishAction();
    bool CheckBattleEnd();

    bool IsUnitsTurn(const ABattleUnit* Unit) const;

    // Next entry in Units to act during the enemy turn.
    int32 NextEnemyIndex = 0;
    FTimerHandle EnemyTimer;
};

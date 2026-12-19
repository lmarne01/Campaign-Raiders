#include "Battle/BattleManager.h"
#include "Battle/BattlePlayerInput.h"
#include "Battle/BattleRules.h"
#include "Battle/BattleUnit.h"
#include "Engine/World.h"
#include "Grid/HexGridActor.h"
#include "TimerManager.h"

ABattleManager::ABattleManager()
{
    PrimaryActorTick.bCanEverTick = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    PlayerInput = CreateDefaultSubobject<UBattlePlayerInput>(TEXT("PlayerInput"));
}

void ABattleManager::BeginPlay()
{
    Super::BeginPlay();
    SpawnLineup();
    StartBattle();
}

void ABattleManager::SpawnLineup()
{
    if (!Grid)
    {
        UE_LOG(LogTemp, Warning, TEXT("BattleManager: no Grid assigned."));
        return;
    }

    // Make sure the grid's cells and positions are ready, whatever
    // order BeginPlay runs in.
    Grid->BuildGrid();

    for (const FBattleUnitSpawn& Entry : Lineup)
    {
        // Allies start in the leftmost column, enemies in the rightmost.
        const int32 Column = (Entry.Team == EBattleTeam::Ally) ? 0 : Grid->GetGridWidth() - 1;
        const TArray<FHexCoord> Slots = Grid->GetColumn(Column);

        if (!Slots.IsValidIndex(Entry.Slot))
        {
            UE_LOG(LogTemp, Warning, TEXT("BattleManager: slot %d does not exist (column has %d)."),
                   Entry.Slot, Slots.Num());
            continue;
        }

        const FHexCoord Coord = Slots[Entry.Slot];
        if (FindUnitAt(Coord))
        {
            UE_LOG(LogTemp, Warning, TEXT("BattleManager: hex (%d, %d) is already occupied."),
                   Coord.Q, Coord.R);
            continue;
        }

        FUnitStats Stats;
        if (!BattleRules::GetClassStats(Entry.UnitClass, Stats))
        {
            UE_LOG(LogTemp, Warning, TEXT("BattleManager: class %s has no stats yet, unit skipped."),
                   *UEnum::GetValueAsString(Entry.UnitClass));
            continue;
        }

        FActorSpawnParameters Params;
        Params.Owner = this;

        ABattleUnit* Unit = GetWorld()->SpawnActor<ABattleUnit>(
            ABattleUnit::StaticClass(), Grid->HexToWorld(Coord), FRotator::ZeroRotator, Params);

        if (Unit)
        {
            Unit->InitUnit(Entry.Team, Entry.UnitClass, Stats, Coord);
            Unit->FaceLabel(Grid->GetDirectionToCamera());
            Units.Add(Unit);
        }
    }
}

ABattleUnit* ABattleManager::FindUnitAt(const FHexCoord& Coord) const
{
    for (ABattleUnit* Unit : Units)
    {
        if (Unit && Unit->IsAlive() && Unit->GetCoord() == Coord)
        {
            return Unit;
        }
    }
    return nullptr;
}

TArray<ABattleUnit*> ABattleManager::GetUnits(EBattleTeam Team, bool bAliveOnly) const
{
    TArray<ABattleUnit*> Result;
    for (ABattleUnit* Unit : Units)
    {
        if (Unit && Unit->GetTeam() == Team && (!bAliveOnly || Unit->IsAlive()))
        {
            Result.Add(Unit);
        }
    }
    return Result;
}

void ABattleManager::StartBattle()
{
    if (GetUnits(EBattleTeam::Ally).IsEmpty() || GetUnits(EBattleTeam::Enemy).IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("BattleManager: the lineup needs at least one ally and one enemy."));
        OnBattleChanged.Broadcast();
        return;
    }
    StartPartyTurn();
}

void ABattleManager::StartPartyTurn()
{
    Phase = EBattlePhase::PartyTurn;
    for (ABattleUnit* Unit : GetUnits(EBattleTeam::Ally))
    {
        Unit->StartTurn();
    }
    OnBattleChanged.Broadcast();
}

void ABattleManager::EndPartyTurn()
{
    if (Phase == EBattlePhase::PartyTurn)
    {
        StartEnemyTurn();
    }
}

void ABattleManager::StartEnemyTurn()
{
    Phase = EBattlePhase::EnemyTurn;
    for (ABattleUnit* Unit : GetUnits(EBattleTeam::Enemy))
    {
        Unit->StartTurn();
    }

    NextEnemyIndex = 0;
    GetWorldTimerManager().SetTimer(EnemyTimer, this, &ABattleManager::ActNextEnemy,
                                    FMath::Max(EnemyActionDelay, 0.1f), /*bLoop*/ true);
    OnBattleChanged.Broadcast();
}

void ABattleManager::ActNextEnemy()
{
    while (Units.IsValidIndex(NextEnemyIndex))
    {
        ABattleUnit* Unit = Units[NextEnemyIndex++];
        if (IsUnitsTurn(Unit))
        {
            ActEnemy(Unit);
            return; // the next enemy acts on the next timer tick
        }
    }

    GetWorldTimerManager().ClearTimer(EnemyTimer);
    StartPartyTurn();
}

void ABattleManager::ActEnemy(ABattleUnit* Enemy)
{
    const TArray<ABattleUnit*> Allies = GetUnits(EBattleTeam::Ally);

    auto DistanceToNearestAlly = [&Allies](const FHexCoord& From)
    {
        int32 Nearest = MAX_int32;
        for (const ABattleUnit* Ally : Allies)
        {
            Nearest = FMath::Min(Nearest, FHexCoord::Distance(From, Ally->GetCoord()));
        }
        return Nearest;
    };

    // Nobody in range: move as close as possible to an ally, in the fewest steps.
    if (GetAttackTargets(Enemy).IsEmpty())
    {
        FHexCoord Best = Enemy->GetCoord();
        int32 BestDistance = DistanceToNearestAlly(Best);
        int32 BestSteps = 0;

        for (const TPair<FHexCoord, int32>& Option : GetMoveOptions(Enemy))
        {
            const int32 Distance = DistanceToNearestAlly(Option.Key);
            if (Distance < BestDistance || (Distance == BestDistance && Option.Value < BestSteps))
            {
                Best = Option.Key;
                BestDistance = Distance;
                BestSteps = Option.Value;
            }
        }

        if (!(Best == Enemy->GetCoord()))
        {
            MoveUnit(Enemy, Best);
        }
    }

    // Attack the nearest ally in range.
    ABattleUnit* Target = nullptr;
    int32 TargetDistance = MAX_int32;
    for (ABattleUnit* Candidate : GetAttackTargets(Enemy))
    {
        const int32 Distance = FHexCoord::Distance(Enemy->GetCoord(), Candidate->GetCoord());
        if (Distance < TargetDistance)
        {
            Target = Candidate;
            TargetDistance = Distance;
        }
    }
    if (Target)
    {
        AttackUnit(Enemy, Target);
    }
}

bool ABattleManager::MoveUnit(ABattleUnit* Unit, const FHexCoord& Destination)
{
    if (!GetMoveOptions(Unit).Contains(Destination))
    {
        return false;
    }

    Unit->MoveTo(Destination, Grid->HexToWorld(Destination));
    FinishAction();
    return true;
}

bool ABattleManager::AttackUnit(ABattleUnit* Attacker, ABattleUnit* Target)
{
    if (!GetAttackTargets(Attacker).Contains(Target))
    {
        return false;
    }

    const int32 Damage = Attacker->AttackTarget(*Target);
    UE_LOG(LogTemp, Log, TEXT("Battle: %s hit %s for %d (%d health left)."),
           *Attacker->GetName(), *Target->GetName(), Damage, Target->GetHealth());
    FinishAction();
    return true;
}

TMap<FHexCoord, int32> ABattleManager::GetMoveOptions(const ABattleUnit* Unit) const
{
    if (!Grid || !IsUnitsTurn(Unit) || !Unit->CanMove())
    {
        return {};
    }

    TSet<FHexCoord> Occupied;
    for (const ABattleUnit* Other : Units)
    {
        if (Other && Other->IsAlive())
        {
            Occupied.Add(Other->GetCoord());
        }
    }
    return Grid->GetReachable(Unit->GetCoord(), Unit->GetStats().MoveRange, Occupied);
}

TArray<ABattleUnit*> ABattleManager::GetAttackTargets(const ABattleUnit* Unit) const
{
    TArray<ABattleUnit*> Result;
    if (!IsUnitsTurn(Unit) || !Unit->CanAct())
    {
        return Result;
    }

    const EBattleTeam Opponents = (Unit->GetTeam() == EBattleTeam::Ally) ? EBattleTeam::Enemy : EBattleTeam::Ally;
    for (ABattleUnit* Other : GetUnits(Opponents))
    {
        if (FHexCoord::Distance(Unit->GetCoord(), Other->GetCoord()) <= Unit->GetStats().AttackRange)
        {
            Result.Add(Other);
        }
    }
    return Result;
}

bool ABattleManager::IsUnitsTurn(const ABattleUnit* Unit) const
{
    if (!Unit || !Unit->IsAlive())
    {
        return false;
    }
    return (Unit->GetTeam() == EBattleTeam::Ally) ? Phase == EBattlePhase::PartyTurn
                                                  : Phase == EBattlePhase::EnemyTurn;
}

void ABattleManager::FinishAction()
{
    if (!CheckBattleEnd() && Phase == EBattlePhase::PartyTurn)
    {
        // The turn ends by itself once every ally has moved and acted.
        bool bAllDone = true;
        for (const ABattleUnit* Ally : GetUnits(EBattleTeam::Ally))
        {
            bAllDone &= !Ally->CanMove() && !Ally->CanAct();
        }
        if (bAllDone)
        {
            StartEnemyTurn(); // broadcasts the change
            return;
        }
    }
    OnBattleChanged.Broadcast();
}

bool ABattleManager::CheckBattleEnd()
{
    if (GetUnits(EBattleTeam::Enemy).IsEmpty())
    {
        Phase = EBattlePhase::Victory;
    }
    else if (GetUnits(EBattleTeam::Ally).IsEmpty())
    {
        Phase = EBattlePhase::Defeat;
    }
    else
    {
        return false;
    }

    GetWorldTimerManager().ClearTimer(EnemyTimer);
    return true;
}

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleLineupTest, "MyProject.Battle.Lineup",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleLineupTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();

    if (TestTrue(TEXT("Everything was created"), Grid && Manager))
    {
        // The default grid is 5 x 5: allies in columns 0-1, enemies in 3-4.
        auto Entry = [](EBattleTeam Team, int32 Column, int32 Row)
        {
            FBattleUnitSpawn Spawn;
            Spawn.Team = Team;
            Spawn.Column = Column;
            Spawn.Row = Row;
            return Spawn;
        };
        Manager->Grid = Grid;
        Manager->Lineup = {
            Entry(EBattleTeam::Ally, 1, 3),    // placed
            Entry(EBattleTeam::Enemy, 4, 4),   // placed
            Entry(EBattleTeam::Ally, 2, 0),    // middle column: skipped
            Entry(EBattleTeam::Enemy, 1, 0),   // allies' side: skipped
            Entry(EBattleTeam::Ally, 0, 9),    // outside the grid: skipped
            Entry(EBattleTeam::Enemy, 4, 4),   // hex taken: skipped
        };
        Manager->SpawnLineup();

        const TArray<ABattleUnit*> Allies = Manager->GetUnits(EBattleTeam::Ally);
        const TArray<ABattleUnit*> Enemies = Manager->GetUnits(EBattleTeam::Enemy);
        if (TestEqual(TEXT("Only the valid entries are placed"), Allies.Num() + Enemies.Num(), 2)
            && TestEqual(TEXT("One ally"), Allies.Num(), 1)
            && TestEqual(TEXT("One enemy"), Enemies.Num(), 1))
        {
            TestTrue(TEXT("The ally is on column 1, row 3"), Allies[0]->GetCoord() == AHexGridActor::ColRowToHex(1, 3));
            TestTrue(TEXT("The enemy is on column 4, row 4"), Enemies[0]->GetCoord() == AHexGridActor::ColRowToHex(4, 4));
            TestTrue(TEXT("Its body stands on that hex"),
                     Allies[0]->GetActorLocation().Equals(Grid->HexToWorld(Allies[0]->GetCoord()), 0.1));
        }
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

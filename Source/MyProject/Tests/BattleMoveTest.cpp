#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveUnitTest, "MyProject.Battle.MoveUnit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleMoveUnitTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Warrior = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Other = World->SpawnActor<ABattleUnit>();

    if (TestNotNull(TEXT("Grid was created"), Grid)
        && TestNotNull(TEXT("Manager was created"), Manager)
        && TestNotNull(TEXT("Warrior was created"), Warrior)
        && TestNotNull(TEXT("Other unit was created"), Other))
    {
        // The Warrior has 3 steps. The other unit stands 1 step to its right.
        Grid->BuildGrid();
        Warrior->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0));
        Other->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(1, 0));
        Manager->Grid = Grid;
        Manager->Units.Add(Warrior);
        Manager->Units.Add(Other);
        Manager->ActiveUnit = Warrior;

        TestFalse(TEXT("Cannot move when nothing is selected"), Manager->MoveSelectedUnit(FHexCoord(0, 1)));

        Manager->SelectUnit(Warrior);
        TestEqual(TEXT("Starts with 3 steps"), Warrior->GetStepsLeft(), 3);
        TestFalse(TEXT("Has somewhere to move"), Manager->GetReachableHexes().IsEmpty());
        TestFalse(TEXT("4 steps is too far"), Manager->MoveSelectedUnit(FHexCoord(4, 0)));
        TestFalse(TEXT("Cannot move onto another unit"), Manager->MoveSelectedUnit(FHexCoord(1, 0)));
        TestFalse(TEXT("Cannot leave the grid"), Manager->MoveSelectedUnit(FHexCoord(-1, 0)));
        TestEqual(TEXT("Refused moves cost nothing"), Warrior->GetStepsLeft(), 3);

        // (2, 0) is behind the other unit: 2 steps straight, 3 steps around it.
        // (3, 0) is 3 steps straight, but 4 steps around it.
        TestEqual(TEXT("Walks around the other unit"), Manager->GetReachableHexes().FindRef(FHexCoord(2, 0)), 3);
        TestFalse(TEXT("Cannot pass through the other unit"), Manager->MoveSelectedUnit(FHexCoord(3, 0)));

        TestTrue(TEXT("Moves 2 steps"), Manager->MoveSelectedUnit(FHexCoord(0, 2)));
        TestTrue(TEXT("Is on the new hex"), Warrior->GetCoord() == FHexCoord(0, 2));
        TestTrue(TEXT("Its body is on the new hex"),
                 Warrior->GetActorLocation().Equals(Grid->HexToWorld(FHexCoord(0, 2)), 0.1));
        TestEqual(TEXT("1 step left"), Warrior->GetStepsLeft(), 1);

        TestFalse(TEXT("2 steps is now too far"), Manager->MoveSelectedUnit(FHexCoord(2, 2)));
        TestTrue(TEXT("Moves the last step"), Manager->MoveSelectedUnit(FHexCoord(1, 2)));
        TestEqual(TEXT("No steps left"), Warrior->GetStepsLeft(), 0);
        TestFalse(TEXT("Cannot move without steps"), Manager->MoveSelectedUnit(FHexCoord(2, 2)));
        TestTrue(TEXT("Has nowhere to move"), Manager->GetReachableHexes().IsEmpty());
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

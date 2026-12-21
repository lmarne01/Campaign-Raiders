#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"

#if WITH_DEV_AUTOMATION_TESTS

// Defeat is checked in MyProject.Battle.MonsterTurn.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleResultTest, "MyProject.Battle.Victory",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleResultTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Warrior = World->SpawnActor<ABattleUnit>();
    ABattleUnit* First = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Second = World->SpawnActor<ABattleUnit>();

    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Warrior && First && Second))
    {
        Grid->BuildGrid();
        Warrior->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0));
        First->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(1, 0));
        Second->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(0, 1));
        Manager->Grid = Grid;
        Manager->Units = { Warrior, First, Second };
        Manager->StartNextTurn();

        // Leave each enemy 1 health, which an unarmed attack takes away.
        First->LoseHealth(29);
        Second->LoseHealth(29);

        TestTrue(TEXT("Defeats the first enemy"), Manager->AttackWithSelectedUnit(First));
        TestTrue(TEXT("The battle goes on"), Manager->GetResult() == EBattleResult::Ongoing);

        Manager->EndTurn();
        TestTrue(TEXT("Defeats the last enemy"), Manager->AttackWithSelectedUnit(Second));
        TestTrue(TEXT("The battle is won"), Manager->GetResult() == EBattleResult::Victory);
        TestTrue(TEXT("Nobody has a turn"), Manager->GetActiveUnit() == nullptr);
        TestTrue(TEXT("Nobody is selected"), Manager->GetSelectedUnit() == nullptr);
        FHexCoord Filled;
        TestFalse(TEXT("No hex is filled"), Grid->GetFilledHex(Filled));

        Manager->EndTurn();
        TestTrue(TEXT("The turns do not start again"), Manager->GetActiveUnit() == nullptr);

        // A unit can also be defeated without an attack. Start two new battles.
        auto Restart = [&]()
        {
            Manager->BattleResult = EBattleResult::Ongoing;
            Warrior->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0));
            First->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(4, 0));
            Manager->Units = { Warrior, First };
            Manager->StartNextTurn();
            First->LoseHealth(100);
        };

        Restart();
        TestTrue(TEXT("Moves"), Manager->MoveSelectedUnit(FHexCoord(0, 1)));
        TestTrue(TEXT("Checked after moving"), Manager->GetResult() == EBattleResult::Victory);

        Restart();
        Manager->EndTurn();
        TestTrue(TEXT("Checked after ending the turn"), Manager->GetResult() == EBattleResult::Victory);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

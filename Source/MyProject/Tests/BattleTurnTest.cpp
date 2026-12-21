#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleTurnOrderTest, "MyProject.Battle.TurnOrder",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleTurnOrderTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Enemy = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Wizard = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Warrior = World->SpawnActor<ABattleUnit>();

    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Enemy && Wizard && Warrior))
    {
        // Both Warriors have 10 initiative. The Wizard has 8.
        Grid->BuildGrid();
        Enemy->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(1, 0));
        Wizard->InitUnit(EBattleTeam::Ally, EUnitClass::Wizard, FHexCoord(0, 3));
        Warrior->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0));
        Manager->Grid = Grid;
        Manager->Units = { Enemy, Wizard, Warrior };

        TestEqual(TEXT("The Warrior has 10 initiative"), Warrior->GetInitiative(), 10);

        const TArray<ABattleUnit*> Order = Manager->GetTurnOrder();
        if (TestEqual(TEXT("Everyone gets a turn"), Order.Num(), 3))
        {
            TestTrue(TEXT("An ally wins a tie"), Order[0] == Warrior);
            TestTrue(TEXT("A faster enemy goes before a slower ally"), Order[1] == Enemy);
            TestTrue(TEXT("The slowest goes last"), Order[2] == Wizard);
        }

        Manager->StartNextTurn();
        TestTrue(TEXT("The Warrior starts"), Manager->GetActiveUnit() == Warrior);
        TestTrue(TEXT("It is selected automatically"), Manager->GetSelectedUnit() == Warrior);
        FHexCoord Filled;
        TestTrue(TEXT("Its hex is filled"), Grid->GetFilledHex(Filled) && Filled == Warrior->GetCoord());

        TestTrue(TEXT("Attacks"), Manager->AttackWithSelectedUnit(Enemy));
        TestTrue(TEXT("Moves"), Manager->MoveSelectedUnit(FHexCoord(0, 2)));
        TestTrue(TEXT("The filled hex moves with it"), Grid->GetFilledHex(Filled) && Filled == FHexCoord(0, 2));

        Manager->EndTurn();
        TestTrue(TEXT("The enemy acts, then it is the Wizard's turn"), Manager->GetActiveUnit() == Wizard);
        TestTrue(TEXT("The Wizard's hex is filled"), Grid->GetFilledHex(Filled) && Filled == Wizard->GetCoord());
        TestEqual(TEXT("The Warrior's steps are not back yet"), Warrior->GetStepsLeft(), 1);

        Manager->EndTurn();
        TestTrue(TEXT("A new round starts with the Warrior"), Manager->GetActiveUnit() == Warrior);
        TestEqual(TEXT("It is round 2"), Manager->Round, 2);
        TestEqual(TEXT("Its steps are back"), Warrior->GetStepsLeft(), 3);
        TestFalse(TEXT("Its action is back"), Warrior->IsActionUsed());

        // Defeated while waiting for its turn.
        Wizard->LoseHealth(100);
        Manager->EndTurn();
        TestTrue(TEXT("A defeated unit gets no turn"), Manager->GetActiveUnit() == Warrior);

        Warrior->LoseHealth(100);
        Manager->EndTurn();
        TestTrue(TEXT("Nobody is left to act"), Manager->GetActiveUnit() == nullptr);
        TestTrue(TEXT("Nobody is selected"), Manager->GetSelectedUnit() == nullptr);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

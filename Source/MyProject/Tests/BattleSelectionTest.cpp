#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleSelectUnitTest, "MyProject.Battle.SelectUnit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleSelectUnitTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Ally = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Enemy = World->SpawnActor<ABattleUnit>();

    if (TestNotNull(TEXT("Manager was created"), Manager)
        && TestNotNull(TEXT("Ally was created"), Ally)
        && TestNotNull(TEXT("Enemy was created"), Enemy))
    {
        Ally->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0));
        Enemy->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(1, 0));

        TestTrue(TEXT("Nothing is selected at first"), Manager->GetSelectedUnit() == nullptr);

        Manager->SelectUnit(Ally);
        TestTrue(TEXT("An ally can be selected"), Manager->GetSelectedUnit() == Ally);

        Manager->SelectUnit(nullptr);
        TestTrue(TEXT("Clicking nothing clears the selection"), Manager->GetSelectedUnit() == nullptr);

        Manager->SelectUnit(Ally);
        Manager->SelectUnit(Enemy);
        TestTrue(TEXT("Clicking an enemy clears the selection"), Manager->GetSelectedUnit() == nullptr);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

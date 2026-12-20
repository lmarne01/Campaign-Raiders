#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"
#include "Items/Weapon.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMonsterTurnTest, "MyProject.Battle.MonsterTurn",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleMonsterTurnTest::RunTest(const FString& Parameters)
{
    UWeapon* Sword = NewObject<UWeapon>();
    Sword->Attack = 8;
    Sword->Reach = 1;
    UWeapon* Spear = NewObject<UWeapon>();
    Spear->Attack = 6;
    Spear->Reach = 3;

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    ABattleUnit* Warrior = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Monster = World->SpawnActor<ABattleUnit>();
    ABattleUnit* Blocker = World->SpawnActor<ABattleUnit>();

    if (TestTrue(TEXT("Everything was created"), Grid && Manager && Warrior && Monster && Blocker))
    {
        Grid->BuildGrid();
        Warrior->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0));
        Manager->Grid = Grid;
        Manager->Units = { Warrior, Monster };

        // Too far away: 5 steps needed, but it only has 3.
        Monster->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(2, 4), Sword);
        Manager->TakeMonsterTurn(*Monster);
        TestEqual(TEXT("Gets 3 hexes closer"), FHexCoord::Distance(Monster->GetCoord(), FHexCoord(0, 0)), 3);
        TestEqual(TEXT("Uses all its steps"), Monster->GetStepsLeft(), 0);
        TestEqual(TEXT("Cannot attack yet"), Warrior->GetHealth(), 30);

        // Next turn it arrives. 8 attack - 3 defense = 5 damage.
        Monster->StartTurn();
        Manager->TakeMonsterTurn(*Monster);
        TestEqual(TEXT("Stands next to the Warrior"), FHexCoord::Distance(Monster->GetCoord(), FHexCoord(0, 0)), 1);
        TestTrue(TEXT("Its body moved too"),
                 Monster->GetActorLocation().Equals(Grid->HexToWorld(Monster->GetCoord()), 0.1));
        TestEqual(TEXT("Attacks"), Warrior->GetHealth(), 25);

        const FHexCoord Before = Monster->GetCoord();
        Monster->StartTurn();
        Manager->TakeMonsterTurn(*Monster);
        TestTrue(TEXT("Stays when already close enough"), Monster->GetCoord() == Before);
        TestEqual(TEXT("Attacks again"), Warrior->GetHealth(), 20);

        // 4 hexes away with reach 3, so 1 step is enough. 6 - 3 = 3 damage.
        Monster->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(4, 0), Spear);
        Manager->TakeMonsterTurn(*Monster);
        TestEqual(TEXT("Stops as soon as its weapon reaches"), Monster->GetStepsLeft(), 2);
        TestEqual(TEXT("Attacks from a distance"), Warrior->GetHealth(), 17);

        // Another monster stands in the way, so it walks around.
        Blocker->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(1, 0));
        Monster->InitUnit(EBattleTeam::Enemy, EUnitClass::Warrior, FHexCoord(2, 0), Sword);
        Manager->Units.Add(Blocker);
        Manager->TakeMonsterTurn(*Monster);
        TestTrue(TEXT("Walks around other units"), Monster->GetCoord() == FHexCoord(0, 1));
        TestEqual(TEXT("Attacks from there"), Warrior->GetHealth(), 12);

        // The last ally is defeated during the enemies' turns.
        Manager->StartNextTurn();
        TestTrue(TEXT("The Warrior wins the tie"), Manager->GetActiveUnit() == Warrior);
        Warrior->LoseHealth(11);
        Manager->EndTurn();
        TestFalse(TEXT("A monster can defeat the last ally"), Warrior->IsAlive());
        TestTrue(TEXT("The turns stop"), Manager->GetActiveUnit() == nullptr);
        TestTrue(TEXT("The battle is lost"), Manager->GetResult() == EBattleResult::Defeat);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

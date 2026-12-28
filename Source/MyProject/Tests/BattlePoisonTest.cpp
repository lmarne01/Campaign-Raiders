#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Battle/StatusChipsWidget.h"
#include "Grid/HexGridActor.h"
#include "Items/Weapon.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattlePoisonTest, "MyProject.Battle.Poison",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePoisonTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    UWeapon* Flasks = NewObject<UWeapon>();
    Flasks->Attack = 1;
    Flasks->Reach = 3;
    Flasks->PoisonDamage = 2;
    Flasks->PoisonTurns = 2;

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager))
    {
        // The Warrior acts first, then the goblin, which starts 3 hexes away.
        FBattleUnitSpawn Ally;
        Ally.Column = 1;
        FBattleUnitSpawn Goblin;
        Goblin.Team = EBattleTeam::Enemy;
        Goblin.UnitClass = EUnitClass::VoodooGoblin;
        Goblin.Column = 4;
        Goblin.Weapon = Flasks;
        Manager->Grid = Grid;
        Grid->SetLayout(6, 1, {});
        Manager->Lineup = { Ally, Goblin };
        Manager->SpawnLineup();
        if (TestEqual(TEXT("Both were placed"), Manager->Units.Num(), 2))
        {
            ABattleUnit* Hero = Manager->Units[0];
            const int32 Full = Hero->GetStats().MaxHealth;
            Manager->StartNextTurn();
            TestEqual(TEXT("Nobody is poisoned at first"), Hero->GetHealth(), Full);

            // The goblin throws from where it is, and the next turn starts with the poison.
            Manager->EndTurn();
            TestTrue(TEXT("It throws from a distance"), Manager->Units[1]->GetCoord() == AHexGridActor::ColRowToHex(4, 0));
            TestEqual(TEXT("1 for the throw, 2 for the poison"), Hero->GetHealth(), Full - 1 - 2);
            TestEqual(TEXT("One turn of poison is left"), Hero->GetPoisonTurns(), 1);
            TestTrue(TEXT("It is still the Warrior's turn"), Manager->GetActiveUnit() == Hero);

            Manager->EndTurn();
            TestEqual(TEXT("Again: the same damage"), Hero->GetHealth(), Full - 2 * 3);
            TestEqual(TEXT("but the turns add up: 1 + 2 - 1"), Hero->GetPoisonTurns(), 2);

            // It wears off.
            TestEqual(TEXT("Poison ignores defense"), Hero->SufferPoison(), 2);
            Hero->SufferPoison();
            TestEqual(TEXT("Then it is over"), Hero->GetPoisonTurns(), 0);
            TestEqual(TEXT("and does nothing"), Hero->SufferPoison(), 0);

            // It can defeat a unit at the start of its turn.
            Hero->LoseHealth(Hero->GetHealth() - 2);
            Manager->EndTurn();
            TestFalse(TEXT("Poison can defeat"), Hero->IsAlive());
            TestTrue(TEXT("which ends the battle"), Manager->GetResult() == EBattleResult::Defeat);
            TestNull(TEXT("Nobody has a turn"), Manager->GetActiveUnit());
        }
    }

    // The chip.
    UStatusChipsWidget* Chips = NewObject<UStatusChipsWidget>();
    Chips->SetBuffs({}, 2, 4);
    TestTrue(TEXT("A chip shows the damage and turns"), Chips->GetLabels() == TArray<FString>{ TEXT("POISON -2 (4)") });
    Chips->SetBuffs({}, 2, 0);
    TestTrue(TEXT("It goes away"), Chips->GetLabels().IsEmpty());

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

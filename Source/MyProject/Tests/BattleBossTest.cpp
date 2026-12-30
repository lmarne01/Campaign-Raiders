#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Grid/HexGridActor.h"
#include "Items/Weapon.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleBossTest, "MyProject.Battle.Boss",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

// The last battle: the boss alone, its slam, and its anger at half health.
bool FBattleBossTest::RunTest(const FString& Parameters)
{
    // Like the Goblin King's in Docs/Characters.md.
    USkill* Slam = NewObject<USkill>();
    Slam->DamagePercent = 75;
    Slam->Range = 1;
    Slam->bAroundUser = true;
    Slam->Push = 1;
    Slam->Cooldown = 3;
    UWeapon* Club = NewObject<UWeapon>();
    Club->Attack = 10;
    Club->Skills = { Slam };

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager))
    {
        FBattleUnitSpawn Warrior;
        FBattleUnitSpawn Ranger;
        Ranger.UnitClass = EUnitClass::Ranger;
        FBattleUnitSpawn Goblin;
        Goblin.UnitClass = EUnitClass::GoblinWarrior;
        FBattleUnitSpawn KingEntry;
        KingEntry.UnitClass = EUnitClass::GoblinKing;
        KingEntry.Weapon = Club;
        Manager->Grid = Grid;
        Manager->Lineup = { Warrior, Warrior, Warrior };
        Manager->RandomEnemies = { Ranger };
        Manager->EarlyEnemies = { Goblin };
        Manager->Bosses = { KingEntry };

        // Only in the last place.
        FRandomStream Random(1);
        Manager->Campaign = FCampaign::Generate(Random);
        Manager->SetupRandomBattle(1);
        TestTrue(TEXT("Other battles have no boss"), !Manager->Boss && Manager->GetUnits(EBattleTeam::Enemy).Num() == 3);
        while (!Manager->Campaign.IsAtEnd())
        {
            Manager->Campaign.GoTo(Manager->Campaign.GetChoices()[0]);
        }
        Manager->SetupRandomBattle(2);
        ABattleUnit* King = Manager->Boss;
        const TArray<ABattleUnit*> Party = Manager->GetUnits(EBattleTeam::Ally);
        if (TestTrue(TEXT("The last battle has a boss"), King && Party.Num() == 3))
        {
            TestEqual(TEXT("It starts alone"), Manager->GetUnits(EBattleTeam::Enemy).Num(), 1);
            TestTrue(TEXT("It is the king"), King->GetUnitClass() == EUnitClass::GoblinKing);

            // The king between two Warriors, and the third far away.
            const FHexCoord Far = AHexGridActor::ColRowToHex(0, 0);
            Grid->SetLayout(9, 7, {});
            King->MoveTo(FHexCoord(4, 3), 0);
            Party[0]->MoveTo(FHexCoord(3, 3), 0);
            Party[1]->MoveTo(FHexCoord(5, 3), 0);
            Party[2]->MoveTo(Far, 0);

            // 75% of 10 is 7, minus 3 defense.
            King->StartTurn();
            Manager->TakeMonsterTurn(*King);
            TestTrue(TEXT("It slams the two next to it"), Party[0]->GetHealth() == 26 && Party[1]->GetHealth() == 26);
            TestTrue(TEXT("and pushes them away"),
                     Party[0]->GetCoord() == FHexCoord(2, 3) && Party[1]->GetCoord() == FHexCoord(6, 3));
            TestTrue(TEXT("but not the one far away"), Party[2]->GetHealth() == 30 && Party[2]->GetCoord() == Far);
            TestTrue(TEXT("It stays where it is"), King->GetCoord() == FHexCoord(4, 3));

            // On cooldown: it attacks one of the two, 10 - 3 defense.
            Party[0]->MoveTo(FHexCoord(3, 3), 0);
            Party[1]->MoveTo(FHexCoord(5, 3), 0);
            King->StartTurn();
            Manager->TakeMonsterTurn(*King);
            TestTrue(TEXT("Without the slam it attacks one"), Party[0]->GetHealth() == 19 && Party[1]->GetHealth() == 26);

            // Ready again, but only one is next to it.
            Party[1]->MoveTo(FHexCoord(8, 3), 0);
            King->StartTurn();
            King->StartTurn();
            King->StartTurn();
            TestTrue(TEXT("The slam is ready"), King->CanUseSkill(0));
            Manager->TakeMonsterTurn(*King);
            TestTrue(TEXT("One unit is attacked, not slammed"),
                     Party[0]->GetHealth() == 12 && Party[0]->GetCoord() == FHexCoord(3, 3));

            // Half of 70 is 35.
            King->LoseHealth(34);
            Manager->AngerBoss(*King);
            TestTrue(TEXT("It is calm above half health"),
                     King->GetAttack() == 10 && Manager->GetUnits(EBattleTeam::Enemy).Num() == 1);
            King->LoseHealth(1);
            Manager->AngerBoss(*Party[0]);
            TestEqual(TEXT("Only its own turn makes it angry"), King->GetAttack(), 10);
            Manager->WaitingUnits = { King };
            Manager->StartNextTurn();
            TestEqual(TEXT("At half health it hits harder"), King->GetAttack(), 12);
            TestTrue(TEXT("also in the same turn"), Party[0]->GetHealth() == 3);
            const TArray<ABattleUnit*> Enemies = Manager->GetUnits(EBattleTeam::Enemy);
            if (TestEqual(TEXT("and calls two goblins"), Enemies.Num(), 3))
            {
                TestTrue(TEXT("They are the early enemies"), Enemies[1]->GetUnitClass() == EUnitClass::GoblinWarrior);
                for (const ABattleUnit* Helper : { Enemies[1], Enemies[2] })
                {
                    TestEqual(TEXT("They come next to the king"), FHexCoord::Distance(Helper->GetCoord(), King->GetCoord()), 1);
                    TestFalse(TEXT("They can be seen"), Helper->IsHidden());
                }
                TestFalse(TEXT("They do not share a hex"), Enemies[1]->GetCoord() == Enemies[2]->GetCoord());
                TestTrue(TEXT("They act in the new round"), Manager->WaitingUnits.Contains(Enemies[1]) && Manager->WaitingUnits.Contains(Enemies[2]));

                Manager->AngerBoss(*King);
                TestTrue(TEXT("It happens only once"),
                         King->GetAttack() == 12 && Manager->GetUnits(EBattleTeam::Enemy).Num() == 3);

                King->LoseHealth(100);
                Manager->CheckBattleEnd();
                TestTrue(TEXT("The goblins fight on without it"), Manager->GetResult() == EBattleResult::Ongoing);
                Enemies[1]->LoseHealth(100);
                Enemies[2]->LoseHealth(100);
                Manager->CheckBattleEnd();
                TestTrue(TEXT("Then the battle is won"), Manager->GetResult() == EBattleResult::Victory);
            }
        }

        // A new battle starts afresh.
        Manager->SetupRandomBattle(3);
        TestTrue(TEXT("The next boss is calm and has helpers to call"), !Manager->bBossAngry && Manager->BossCalls.Num() == 2);
        Manager->Bosses.Reset();
        Manager->SetupRandomBattle(4);
        TestTrue(TEXT("Without a boss in the list it is a normal battle"),
                 !Manager->Boss && Manager->GetUnits(EBattleTeam::Enemy).Num() == 3);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

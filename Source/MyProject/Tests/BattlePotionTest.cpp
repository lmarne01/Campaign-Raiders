#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Campaign/CampaignEvent.h"
#include "Campaign/CampaignMapWidget.h"
#include "Campaign/CampaignSettings.h"
#include "Grid/HexGridActor.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattlePotionTest, "MyProject.Battle.Potions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePotionTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager))
    {
        FBattleUnitSpawn Ally;
        FBattleUnitSpawn Enemy;
        Enemy.Team = EBattleTeam::Enemy;
        Manager->Grid = Grid;
        Manager->Lineup = { Enemy, Ally, Ally };
        Manager->SetupRandomBattle(5);
        Manager->bStartOnCampaignMap = true;

        // In battle.
        Manager->StartNextTurn();
        ABattleUnit* Unit = Manager->GetActiveUnit();
        if (TestNotNull(TEXT("It is the player's turn"), Unit))
        {
            const int32 Full = Unit->GetStats().MaxHealth;
            const int32 Potion = Full * 30 / 100;
            Manager->SelectUnit(Unit);
            Unit->LoseHealth(Potion + 1);
            TestFalse(TEXT("Without a potion nothing happens"), Manager->DrinkPotion());
            Manager->Potions = 3;
            TestTrue(TEXT("It drinks a potion"), Manager->DrinkPotion());
            TestEqual(TEXT("which heals 30%"), Unit->GetHealth(), Full - 1);
            TestEqual(TEXT("and is gone"), Manager->Potions, 2);
            TestTrue(TEXT("That was its action"), Unit->IsActionUsed());
            TestFalse(TEXT("so it cannot drink another"), Manager->DrinkPotion());
            TestEqual(TEXT("which is kept"), Manager->Potions, 2);
            Unit->StartTurn();
            TestTrue(TEXT("In its next turn it can"), Manager->DrinkPotion());
            TestEqual(TEXT("but not above the maximum"), Unit->GetHealth(), Full);
            Unit->StartTurn();
            TestFalse(TEXT("A healthy unit does not waste one"), Manager->DrinkPotion());
            Manager->SelectUnit(nullptr);
            TestFalse(TEXT("Somebody has to drink it"), Manager->DrinkPotion());
            TestEqual(TEXT("One is left"), Manager->Potions, 1);

            // A cleanse flask removes the debuffs, but not the buffs.
            Manager->SelectUnit(Unit);
            Unit->StartTurn();
            Unit->AddBonus({ EUnitStat::Defense, 3, 2 });
            const int32 Defense = Unit->GetDefense();
            Manager->CleanseFlasks = 2;
            TestFalse(TEXT("Without a debuff no flask is wasted"), Manager->DrinkCleanseFlask());
            Unit->AddBonus({ EUnitStat::Defense, -2, 0 });
            Unit->AddBonus({ EUnitStat::Poison, 0, 3 });
            Unit->AddBonus({ EUnitStat::Bleed, 0, 3 });
            Unit->AddBonus({ EUnitStat::Silence, 0, 3 });
            Unit->AddBonus({ EUnitStat::Vulnerability, 0, 3 });
            Unit->LoseHealth(1);
            TestFalse(TEXT("Poison stops potions"), Manager->CanDrinkPotion());
            TestTrue(TEXT("but not a cleanse flask, also when silenced"), Manager->DrinkCleanseFlask());
            TestFalse(TEXT("Every debuff is gone"), Unit->HasDebuffs() || Unit->IsPoisoned() || Unit->IsSilenced());
            TestEqual(TEXT("The buff is still there"), Unit->GetDefense(), Defense);
            TestEqual(TEXT("It does not heal"), Unit->GetHealth(), Full - 1);
            TestEqual(TEXT("One flask is gone"), Manager->CleanseFlasks, 1);
            TestTrue(TEXT("That was its action too"), Unit->IsActionUsed());
            Unit->AddBonus({ EUnitStat::Poison, 0, 1 });
            TestFalse(TEXT("so it cannot drink another flask"), Manager->DrinkCleanseFlask());
            Unit->StartTurn();
            TestTrue(TEXT("until its next turn"), Manager->DrinkCleanseFlask());
            TestTrue(TEXT("Then it can be healed again"), !Unit->IsPoisoned() && Unit->Heal(1) == 1);
            Unit->StartTurn();
            Unit->AddBonus({ EUnitStat::Poison, 0, 1 });
            TestFalse(TEXT("Without a flask nothing is removed"), Manager->DrinkCleanseFlask());
            TestTrue(TEXT("It is still poisoned"), Unit->IsPoisoned());

            // Found after a victory. The real chances are put back at the end.
            UCampaignSettings* Settings = GetMutableDefault<UCampaignSettings>();
            const int32 RealChance = Settings->PotionChancePercent;
            const int32 RealShare = Settings->CleanseSharePercent;
            ON_SCOPE_EXIT
            {
                Settings->PotionChancePercent = RealChance;
                Settings->CleanseSharePercent = RealShare;
            };
            Settings->CleanseSharePercent = 0;
            auto Win = [Manager, World, Settings](int32 Chance)
            {
                Manager->SetupRandomBattle(6);
                Settings->PotionChancePercent = Chance;
                for (ABattleUnit* Other : Manager->GetUnits(EBattleTeam::Enemy))
                {
                    Other->LoseHealth(100);
                }
                Manager->CheckBattleEnd();
                World->GetTimerManager().ClearTimer(Manager->MapTimer);
            };
            Win(0);
            TestEqual(TEXT("No luck, no potion"), Manager->Potions, 1);
            Win(100);
            TestEqual(TEXT("A victory can give one"), Manager->Potions, 2);
            TestEqual(TEXT("and then no cleanse flask"), Manager->CleanseFlasks, 0);
            Settings->CleanseSharePercent = 100;
            Win(100);
            TestEqual(TEXT("Or a cleanse flask"), Manager->CleanseFlasks, 1);
            TestEqual(TEXT("instead of a potion"), Manager->Potions, 2);
            Win(0);
            TestEqual(TEXT("They share the chance"), Manager->CleanseFlasks, 1);

            // On the map. A battle puts the party first in the lineup.
            Manager->Lineup[0].Health = -1; // full
            Manager->Lineup[1].Health = 0;
            const TArray<FMapCharacter> Party = Manager->GetPartyOnMap();
            if (TestEqual(TEXT("The map shows the party"), Party.Num(), 2))
            {
                TestTrue(TEXT("The fallen one can drink"), Party[1].bCanDrink && Party[1].Entry == 1);
                TestFalse(TEXT("The healthy one cannot"), Party[0].bCanDrink);
            }
            Manager->GivePotion(2);
            Manager->GivePotion(0);
            Manager->GivePotion(7);
            TestEqual(TEXT("Nobody else gets one"), Manager->Potions, 2);
            Manager->CurrentEvent = NewObject<UCampaignEvent>(Manager);
            Manager->GivePotion(1);
            TestEqual(TEXT("Not during an event"), Manager->Potions, 2);
            Manager->CurrentEvent = nullptr;
            Manager->GivePotion(1);
            TestEqual(TEXT("The fallen one is back"), Manager->Lineup[1].Health, Potion);
            Manager->GivePotion(1);
            TestEqual(TEXT("On the map one can drink several"), Manager->Lineup[1].Health, 2 * Potion);
            Manager->GivePotion(1);
            TestEqual(TEXT("until they are gone"), Manager->Lineup[1].Health, 2 * Potion);
            TestEqual(TEXT("None are left"), Manager->Potions, 0);
            TestFalse(TEXT("The map knows that"), Manager->GetPartyOnMap()[1].bCanDrink);
        }
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

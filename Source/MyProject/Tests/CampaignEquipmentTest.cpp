#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Campaign/CampaignSettings.h"
#include "Grid/HexGridActor.h"
#include "Items/Attunement.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignEquipmentTest, "MyProject.Campaign.EquipmentFinds",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCampaignEquipmentTest::RunTest(const FString& Parameters)
{
    // The test uses its own chances, and puts the real ones back at the end.
    UCampaignSettings* Settings = GetMutableDefault<UCampaignSettings>();
    const int32 RealChance = Settings->EquipmentChancePercent;
    const TArray<FEventRarityChance> RealRarities = Settings->EquipmentRarities;
    ON_SCOPE_EXIT
    {
        Settings->EquipmentChancePercent = RealChance;
        Settings->EquipmentRarities = RealRarities;
    };
    // The other numbers in the config file can change.
    TestFalse(TEXT("The config file has rarities for finds"), RealRarities.IsEmpty());
    TestTrue(TEXT("Basic is a rarity that is never rolled"), RealRarities.ContainsByPredicate(
        [](const FEventRarityChance& Entry) { return Entry.Name == TEXT("Basic") && Entry.Chance == 0; }));
    const FName Common = TEXT("Common");
    const FName Rare = TEXT("Rare");
    auto SetOnlyRarity = [Settings](FName Name)
    {
        FEventRarityChance Only;
        Only.Name = Name;
        Only.Chance = 100;
        Settings->EquipmentRarities = { Only };
    };

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager))
    {
        auto Make = [Manager](const TCHAR* Name, FName Rarity)
        {
            UAttunement* Result = NewObject<UAttunement>(Manager);
            Result->DisplayName = Name;
            Result->Rarity = Rarity;
            return Result;
        };
        UAttunement* Cloak = Make(TEXT("Cloak"), Common);
        UAttunement* Worn = Make(TEXT("Worn"), Common);
        UAttunement* InBag = Make(TEXT("In Bag"), Common);
        UAttunement* Bow = Make(TEXT("Bow"), Common);
        Bow->AllowedClasses = { EUnitClass::Ranger };
        UAttunement* Ring = Make(TEXT("Ring"), Rare);
        Ring->AllowedClasses = { EUnitClass::Wizard };

        FBattleUnitSpawn Warrior;
        Warrior.Attunements = { Worn };
        FBattleUnitSpawn Wizard;
        Wizard.UnitClass = EUnitClass::Wizard;
        FBattleUnitSpawn Enemy; // what it could wear does not count
        Enemy.Team = EBattleTeam::Enemy;
        Enemy.UnitClass = EUnitClass::Ranger;
        Manager->Grid = Grid;
        Manager->Lineup = { Warrior, Wizard, Enemy };
        Manager->AttunementBag = { InBag };
        Manager->EquipmentFinds = { nullptr, Cloak, Worn, InBag, Bow, Ring };

        // The chance.
        SetOnlyRarity(Common);
        Settings->EquipmentChancePercent = 0;
        TestTrue(TEXT("No luck, nothing is found"), Manager->FindEquipment().IsEmpty());
        TestEqual(TEXT("and the bag stays the same"), Manager->AttunementBag.Num(), 1);

        // The rarity, and only what is useful.
        Settings->EquipmentChancePercent = 100;
        for (int32 Try = 0; Try < 30; ++Try)
        {
            Manager->AttunementBag = { InBag };
            Manager->FindEquipment();
            TestTrue(TEXT("The only new common one that can be worn"),
                     Manager->AttunementBag == TArray<TObjectPtr<UAttunement>>{ InBag, Cloak });
        }
        Manager->AttunementBag = { InBag };
        SetOnlyRarity(Rare);
        TestEqual(TEXT("A rare one, with the text to show"), Manager->FindEquipment(), FString(TEXT("Found: Ring (Rare)")));
        TestTrue(TEXT("It is in the bag"), Manager->AttunementBag.Last() == Ring);
        TestEqual(TEXT("Without another rare one, any other"), Manager->FindEquipment(), FString(TEXT("Found: Cloak (Common)")));
        TestTrue(TEXT("When the party has everything, nothing"), Manager->FindEquipment().IsEmpty());
        TestEqual(TEXT("There are no doubles"), Manager->AttunementBag.Num(), 3);

        // After a victory in a battle from the map.
        Manager->AttunementBag.Reset();
        Manager->bStartOnCampaignMap = true;
        FRandomStream Random(1);
        Manager->Campaign = FCampaign::Generate(Random);
        Manager->Campaign.GoTo(0);
        Manager->SetupRandomBattle(6);
        for (ABattleUnit* Other : Manager->GetUnits(EBattleTeam::Enemy))
        {
            Other->LoseHealth(100);
        }
        Manager->CheckBattleEnd();
        World->GetTimerManager().ClearTimer(Manager->MapTimer);
        TestEqual(TEXT("A victory gives one"), Manager->AttunementBag.Num(), 1);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

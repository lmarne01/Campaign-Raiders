#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Campaign/AttunementWidget.h"
#include "Campaign/CampaignEvent.h"
#include "Campaign/CampaignSettings.h"
#include "Grid/HexGridActor.h"
#include "Items/Attunement.h"
#include "Items/Weapon.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignWeaponTest, "MyProject.Campaign.Weapons",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCampaignWeaponTest::RunTest(const FString& Parameters)
{
    UCampaignSettings* Settings = GetMutableDefault<UCampaignSettings>();
    const int32 RealChance = Settings->EquipmentChancePercent;
    ON_SCOPE_EXIT { Settings->EquipmentChancePercent = RealChance; };

    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager))
    {
        auto Make = [Manager](const TCHAR* Name, int32 Attack, TArray<EUnitClass> Classes)
        {
            UWeapon* Result = NewObject<UWeapon>(Manager);
            Result->DisplayName = Name;
            Result->Attack = Attack;
            Result->AllowedClasses = Classes;
            return Result;
        };
        const TArray<EUnitClass> Melee = { EUnitClass::Warrior, EUnitClass::Paladin };
        UWeapon* Sword = Make(TEXT("Sword"), 8, Melee);
        UWeapon* Axe = Make(TEXT("Axe"), 9, Melee);
        UWeapon* Staff = Make(TEXT("Staff"), 5, { EUnitClass::Wizard });
        UWeapon* Bow = Make(TEXT("Bow"), 6, { EUnitClass::Ranger });
        Bow->Reach = 4;
        Bow->Element = EElement::Fire;
        Bow->ElementalDamage = 3;
        Bow->HitDebuffs = { { EUnitStat::Bleed, 0, 2 } };
        TestEqual(TEXT("It says what it does"), Bow->GetEffectText(),
                  FString(TEXT("Attack 6, reach 4, +3 Fire damage, hits give BLEED for 2 turns")));
        UAttunement* Ring = NewObject<UAttunement>(Manager);

        FBattleUnitSpawn Warrior;
        Warrior.Weapon = Sword;
        FBattleUnitSpawn Wizard; // unarmed
        Wizard.UnitClass = EUnitClass::Wizard;
        FBattleUnitSpawn Enemy;
        Enemy.Team = EBattleTeam::Enemy;
        Manager->Grid = Grid;
        Manager->Lineup = { Warrior, Wizard, Enemy };
        Manager->AttunementBag = { Ring };
        Manager->WeaponBag = { Bow, Axe, Staff };

        // Swapping.
        TestFalse(TEXT("The Warrior cannot use a bow"), Manager->SwapWeapon(0, 0));
        TestFalse(TEXT("There has to be one"), Manager->SwapWeapon(0, 9));
        TestFalse(TEXT("Enemies keep theirs"), Manager->SwapWeapon(2, 1));
        TestTrue(TEXT("The Warrior takes the axe"), Manager->SwapWeapon(0, 1));
        TestTrue(TEXT("The sword is in its place"), Manager->Lineup[0].Weapon == Axe && Manager->WeaponBag[1] == Sword);
        TestTrue(TEXT("The unarmed Wizard takes the staff"), Manager->SwapWeapon(1, 2));
        TestTrue(TEXT("which leaves no empty place"), Manager->Lineup[1].Weapon == Staff && Manager->WeaponBag.Num() == 2);
        Manager->CurrentEvent = NewObject<UCampaignEvent>(Manager);
        TestFalse(TEXT("Not during an event"), Manager->SwapWeapon(0, 1));
        Manager->CurrentEvent = nullptr;

        // The screen. In the bag: the ring, the bow and the sword.
        UAttunementWidget* Screen = NewObject<UAttunementWidget>(World);
        Screen->Initialize();
        TArray<FIntPoint> Swapped;
        int32 Others = 0;
        Screen->OnSwapWeapon.BindLambda([&Swapped](int32 Entry, int32 Index) { Swapped.Add({ Entry, Index }); });
        Screen->OnPutOn.BindLambda([&Others](int32, int32) { ++Others; });
        Screen->OnTakeOff.BindLambda([&Others](int32, int32) { ++Others; });
        Screen->Show(Manager->GetPartyAttunements(), Manager->AttunementBag, Manager->WeaponBag);
        Screen->TakeWidget(); // builds what is on it
        Screen->ChooseFromBag(1);
        TestTrue(TEXT("The bow is not for the Warrior"), Swapped.IsEmpty());
        TestTrue(TEXT("and the tooltip says so"), Screen->GetItemTooltip(INDEX_NONE, 1).Text.Contains(TEXT("Only for Ranger")));
        Screen->ChooseFromBag(2);
        TestTrue(TEXT("The sword is"), Swapped == TArray<FIntPoint>{ FIntPoint(0, 1) });
        Screen->ChooseSlot(1, UAttunementWidget::WeaponSlot);
        TestTrue(TEXT("Clicking a weapon only chooses its character"), Screen->GetChosen() == 1 && Others == 0);
        TestEqual(TEXT("It has a tooltip"), Screen->GetItemTooltip(1, UAttunementWidget::WeaponSlot).Title, FString(TEXT("Staff")));

        // Finding one: not what is held or in the bag, or what nobody can use.
        UWeapon* Hammer = Make(TEXT("Hammer"), 7, Melee);
        UWeapon* Wand = Make(TEXT("Wand"), 1, { EUnitClass::Cleric });
        Manager->EquipmentFinds = { Axe, Sword, Staff, Bow, Wand, Ring, Hammer };
        Settings->EquipmentChancePercent = 100;
        TestEqual(TEXT("The only useful one is found"), Manager->FindEquipment(), FString(TEXT("Found: Hammer (Common)")));
        TestTrue(TEXT("It is with the weapons"), Manager->WeaponBag.Last() == Hammer && Manager->AttunementBag.Num() == 1);
        TestTrue(TEXT("and is not found twice"), Manager->FindEquipment().IsEmpty());

        // In battle.
        Manager->SetupRandomBattle(5);
        const ABattleUnit* Hero = Manager->LineupUnits[0];
        if (TestNotNull(TEXT("The Warrior was placed"), Hero))
        {
            TestEqual(TEXT("It fights with the axe"), Hero->GetAttack(), 9);
            Manager->StartNextTurn();
            TestFalse(TEXT("Nothing is swapped in battle"), Manager->SwapWeapon(0, 1));
        }
        Manager->Lineup[0].Weapon = Bow;
        AddExpectedError(TEXT("Bow left out"), EAutomationExpectedErrorFlags::Contains, 1);
        Manager->SetupRandomBattle(6);
        TestNull(TEXT("A weapon of another class is left out"), Manager->LineupUnits[0]->GetWeapon());
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

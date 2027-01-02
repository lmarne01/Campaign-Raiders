#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Campaign/AttunementWidget.h"
#include "Campaign/CampaignEvent.h"
#include "Grid/HexGridActor.h"
#include "Items/Attunement.h"
#include "Items/Weapon.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignAttunementTest, "MyProject.Campaign.Attunements",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCampaignAttunementTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager))
    {
        USkill* Skill = NewObject<USkill>(Manager);
        Skill->DisplayName = TEXT("Test Skill");
        auto Make = [Manager](const TCHAR* Name)
        {
            UAttunement* Result = NewObject<UAttunement>(Manager);
            Result->DisplayName = Name;
            return Result;
        };
        UAttunement* Shield = Make(TEXT("Shield"));
        Shield->Buffs = { { EUnitStat::Defense, 2, 0 }, { EUnitStat::Attack, -1, 0 } };
        UAttunement* Claw = Make(TEXT("Claw"));
        Claw->HitDebuffs = { { EUnitStat::Bleed, 0, 2 } };
        UAttunement* Book = Make(TEXT("Book"));
        Book->Skills = { Skill };
        UAttunement* Hat = Make(TEXT("Hat"));
        Hat->AllowedClasses = { EUnitClass::Wizard };
        UAttunement* Spare = Make(TEXT("Spare"));
        TestEqual(TEXT("It says what it does"), Shield->GetEffectText(), FString(TEXT("DEF +2, ATK -1")));
        TestEqual(TEXT("also for hits"), Claw->GetEffectText(), FString(TEXT("hits give BLEED for 2 turns")));
        TestEqual(TEXT("and skills"), Book->GetEffectText(), FString(TEXT("skill Test Skill")));

        FBattleUnitSpawn Warrior;
        Warrior.Weapon = NewObject<UWeapon>(Manager);
        Warrior.Weapon->Attack = 8;
        FBattleUnitSpawn Wizard;
        Wizard.UnitClass = EUnitClass::Wizard;
        FBattleUnitSpawn Enemy;
        Enemy.Team = EBattleTeam::Enemy;
        Manager->Grid = Grid;
        Manager->Lineup = { Warrior, Wizard, Enemy };
        Manager->AttunementBag = { Shield, Claw, Book, Hat, Spare, Shield };

        // The rules.
        TestFalse(TEXT("The Warrior cannot wear the Wizard's hat"), Manager->PutOnAttunement(0, 3));
        TestTrue(TEXT("The Wizard can"), Manager->PutOnAttunement(1, 3));
        TestFalse(TEXT("Enemies are not dressed"), Manager->PutOnAttunement(2, 0));
        TestFalse(TEXT("There has to be one"), Manager->PutOnAttunement(0, 9));
        TestTrue(TEXT("The Warrior takes the shield"), Manager->PutOnAttunement(0, 0));
        TestFalse(TEXT("but not a second one"), Manager->PutOnAttunement(0, 3));
        TestTrue(TEXT("Two more fit"), Manager->PutOnAttunement(0, 0) && Manager->PutOnAttunement(0, 0));
        TestFalse(TEXT("but not a fourth"), Manager->PutOnAttunement(0, 0));
        TestTrue(TEXT("The rest stays in the bag"), Manager->AttunementBag == TArray<TObjectPtr<UAttunement>>{ Spare, Shield });
        TestTrue(TEXT("One can be taken off"), Manager->TakeOffAttunement(0, 1));
        TestTrue(TEXT("and is back in the bag"), Manager->AttunementBag.Last() == Claw);
        TestFalse(TEXT("That slot is empty now"), Manager->TakeOffAttunement(0, 2));
        Manager->CurrentEvent = NewObject<UCampaignEvent>(Manager);
        TestFalse(TEXT("Not during an event"), Manager->PutOnAttunement(0, 2));
        Manager->CurrentEvent = nullptr;
        TestTrue(TEXT("It can be put back on"), Manager->PutOnAttunement(0, 2));

        // An attunement with extra slots, which takes one itself.
        UAttunement* Pack = Make(TEXT("Pack"));
        Pack->ExtraSlots = 2;
        UAttunement* Extra = Make(TEXT("Extra"));
        TestEqual(TEXT("It says how many slots"), Pack->GetEffectText(), FString(TEXT("+2 attunement slots")));
        const TArray<TObjectPtr<UAttunement>> WornBefore = Manager->Lineup[0].Attunements;
        const TArray<TObjectPtr<UAttunement>> BagBefore = Manager->AttunementBag;
        Manager->AttunementBag = { Pack, Spare, Extra };
        TestFalse(TEXT("The pack needs a free slot too"), Manager->PutOnAttunement(0, 0));
        Manager->TakeOffAttunement(0, 2);
        TestTrue(TEXT("Now it fits"), Manager->PutOnAttunement(0, 0));
        TestEqual(TEXT("and there are 5 slots"), UAttunement::GetNumSlots(Manager->Lineup[0].Attunements), 5);
        TestTrue(TEXT("so two more fit"), Manager->PutOnAttunement(0, 0) && Manager->PutOnAttunement(0, 0));
        TestFalse(TEXT("but not a sixth"), Manager->PutOnAttunement(0, 0));
        TestTrue(TEXT("The pack can be taken off"), Manager->TakeOffAttunement(0, 2));
        TestTrue(TEXT("Three stay on"), Manager->Lineup[0].Attunements == TArray<TObjectPtr<UAttunement>>{ Shield, Book, Spare });
        TestTrue(TEXT("and the last one goes in the bag"), Manager->AttunementBag == TArray<TObjectPtr<UAttunement>>{ Claw, Pack, Extra });
        Manager->Lineup[0].Attunements = WornBefore;
        Manager->AttunementBag = BagBefore;

        // The screen only tells what was chosen.
        UAttunementWidget* Screen = NewObject<UAttunementWidget>(World);
        Screen->Initialize();
        TArray<FIntPoint> PutOn;
        TArray<FIntPoint> TakenOff;
        Screen->OnPutOn.BindLambda([&PutOn](int32 Entry, int32 Index) { PutOn.Add({ Entry, Index }); });
        Screen->OnTakeOff.BindLambda([&TakenOff](int32 Entry, int32 Index) { TakenOff.Add({ Entry, Index }); });
        Screen->Show(Manager->GetPartyAttunements(), Manager->AttunementBag);
        Screen->TakeWidget(); // builds what is on it
        TestEqual(TEXT("The first character is chosen"), Screen->GetChosen(), 0);
        Screen->ChooseFromBag(0);
        TestTrue(TEXT("It has no free slot"), PutOn.IsEmpty());
        TestTrue(TEXT("and the tooltip says so"), Screen->GetItemTooltip(INDEX_NONE, 0).Text.Contains(TEXT("No free slot")));
        const FTooltipText Worn = Screen->GetItemTooltip(0, 0);
        TestTrue(TEXT("What is worn has a tooltip too"), Worn == FTooltipText{ TEXT("Shield"), TEXT("Common"), TEXT("DEF +2, ATK -1") });
        TestTrue(TEXT("but an empty slot has not"), Screen->GetItemTooltip(1, 2).Title.IsEmpty());
        Screen->ChooseSlot(1, 2);
        TestTrue(TEXT("An empty slot chooses its character"), Screen->GetChosen() == 1 && TakenOff.IsEmpty());
        Screen->ChooseFromBag(1);
        TestTrue(TEXT("which gets what is clicked"), PutOn == TArray<FIntPoint>{ FIntPoint(1, 1) });
        Screen->ChooseSlot(0, 2);
        TestTrue(TEXT("A filled slot is emptied"), TakenOff == TArray<FIntPoint>{ FIntPoint(0, 2) });

        // In battle.
        Manager->SetupRandomBattle(5);
        ABattleUnit* Hero = Manager->LineupUnits[0];
        ABattleUnit* Mage = Manager->LineupUnits[1];
        const TArray<ABattleUnit*> Enemies = Manager->GetUnits(EBattleTeam::Enemy);
        if (TestTrue(TEXT("Everybody was placed"), Hero && Mage && !Enemies.IsEmpty()))
        {
            TestEqual(TEXT("The shield protects"), Hero->GetDefense(), Hero->GetStats().Defense + 2);
            TestEqual(TEXT("and gets in the way"), Hero->GetAttack(), 7);
            TestEqual(TEXT("The Wizard has no shield"), Mage->GetDefense(), Mage->GetStats().Defense);
            TestTrue(TEXT("The book teaches"), Hero->GetSkills().Num() == 1 && Hero->GetSkills()[0].Skill == Skill);
            Hero->AttackUnit(*Enemies[0]);
            TestEqual(TEXT("The claw makes it bleed"), Enemies[0]->GetBuffTurns(EUnitStat::Bleed), 2);

            Manager->StartNextTurn();
            TestNotNull(TEXT("Somebody has a turn"), Manager->GetActiveUnit());
            TestFalse(TEXT("Nothing is taken off in battle"), Manager->TakeOffAttunement(0, 0));

            // The lineup can be filled in wrongly in the editor.
            TestEqual(TEXT("Only what fits is worn"), Hero->SetAttunements({ Shield, Shield, Hat, nullptr, Claw, Book, Spare }), 3);
        }
        Manager->SetupRandomBattle(6);
        TestEqual(TEXT("They are still worn in the next battle"), Manager->Lineup[0].Attunements.Num(), 3);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

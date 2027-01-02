#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Campaign/CampaignEvent.h"
#include "Campaign/CampaignSettings.h"
#include "Campaign/CampaignEventWidget.h"
#include "Grid/HexGridActor.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignEventTest, "MyProject.Campaign.Events",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCampaignEventTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager))
    {
        // The test uses its own chances, and puts the real ones back at the end.
        UCampaignSettings* Settings = GetMutableDefault<UCampaignSettings>();
        TestFalse(TEXT("The config file has rarities"), Settings->EventRarities.IsEmpty());
        const TArray<FEventRarityChance> RealRarities = Settings->EventRarities;
        ON_SCOPE_EXIT { Settings->EventRarities = RealRarities; };
        auto SetChances = [Settings](std::initializer_list<TPair<FName, int32>> Chances)
        {
            Settings->EventRarities.Reset();
            for (const TPair<FName, int32>& Chance : Chances)
            {
                FEventRarityChance& Entry = Settings->EventRarities.AddDefaulted_GetRef();
                Entry.Name = Chance.Key;
                Entry.Chance = Chance.Value;
            }
        };

        // The chances, with every roll once. A 4th rarity needs no code.
        const FName Common = TEXT("Common");
        const FName Uncommon = TEXT("Uncommon");
        SetChances({ { Common, 55 }, { Uncommon, 30 }, { TEXT("Rare"), 10 }, { TEXT("Epic"), 5 } });
        TMap<FName, int32> Counts;
        for (int32 Roll = 0; Roll < 100; ++Roll)
        {
            ++Counts.FindOrAdd(UCampaignSettings::GetRarity(Settings->EventRarities, Roll));
        }
        TestTrue(TEXT("The total is 100"), UCampaignSettings::GetRarity(Settings->EventRarities, 100).IsNone());
        TestEqual(TEXT("55% is common"), Counts.FindRef(Common), 55);
        TestEqual(TEXT("30% is uncommon"), Counts.FindRef(Uncommon), 30);
        TestEqual(TEXT("10% is rare"), Counts.FindRef(TEXT("Rare")), 10);
        TestEqual(TEXT("5% is epic"), Counts.FindRef(TEXT("Epic")), 5);

        // An event with three choices: it hurts, it heals, or nothing happens.
        auto MakeEvent = [Manager](std::initializer_list<int32> Percents)
        {
            UCampaignEvent* Event = NewObject<UCampaignEvent>(Manager);
            for (const int32 Percent : Percents)
            {
                UEventHealthEffect* Effect = NewObject<UEventHealthEffect>(Event);
                Effect->Percent = Percent;
                Event->Choices.AddDefaulted_GetRef().Effects = { Effect };
            }
            return Event;
        };
        UCampaignEvent* Bad = MakeEvent({ -50, 50 });
        Bad->Choices.AddDefaulted_GetRef().Effects = { nullptr };
        UCampaignEvent* Good = MakeEvent({ 10 });

        FBattleUnitSpawn Ally;
        FBattleUnitSpawn Enemy;
        Enemy.Team = EBattleTeam::Enemy;
        Manager->Grid = Grid;
        Manager->Lineup = { Ally, Ally, Ally, Enemy };
        Manager->Lineup[1].Health = 2;
        Manager->Lineup[2].Health = 0;
        Bad->Rarity = Uncommon;
        Manager->Events = { nullptr, Good, Bad };
        const int32 Full = ABattleUnit::GetClassStats(Ally.UnitClass).MaxHealth;
        const int32 Half = Full * 50 / 100;

        // Every place is a question mark, and always an uncommon one.
        FRandomStream Random(1);
        Manager->Campaign = FCampaign::Generate(Random);
        for (FCampaignPlace& Place : Manager->Campaign.Places)
        {
            Place.Type = ECampaignPlace::Event;
        }
        SetChances({ { Common, 0 }, { Uncommon, 100 } });
        Manager->GoToPlace(0);
        TestTrue(TEXT("The uncommon event starts"), Manager->CurrentEvent == Bad);
        TestEqual(TEXT("Nothing happens before the choice"), Manager->Lineup[1].Health, 2);
        const int32 Next = Manager->Campaign.GetChoices()[0];
        Manager->GoToPlace(Next);
        TestEqual(TEXT("The party cannot go on during an event"), Manager->Campaign.Visited.Num(), 1);

        Manager->FinishEvent(0);
        TestNull(TEXT("The event is over"), Manager->CurrentEvent.Get());
        TestEqual(TEXT("It hurts a healthy character"), Manager->Lineup[0].Health, Full - Half);
        TestEqual(TEXT("but leaves everyone 1 health"), Manager->Lineup[1].Health, 1);
        TestEqual(TEXT("A fallen character stays fallen"), Manager->Lineup[2].Health, 0);
        TestEqual(TEXT("Enemies are left out"), Manager->Lineup[3].Health, Enemy.Health);
        Manager->FinishEvent(0);
        TestEqual(TEXT("A choice counts once"), Manager->Lineup[0].Health, Full - Half);

        Manager->StartEvent(Bad);
        Manager->FinishEvent(1);
        TestEqual(TEXT("The other choice heals"), Manager->Lineup[1].Health, 1 + Half);
        TestEqual(TEXT("also a fallen character"), Manager->Lineup[2].Health, Half);
        Manager->StartEvent(Bad);
        Manager->FinishEvent(2);
        TestEqual(TEXT("A choice can do nothing"), Manager->Lineup[2].Health, Half);

        // 5 damage to everyone, before the button is pressed.
        const TArray<FBattleUnitSpawn> Before = Manager->Lineup;
        UCampaignEvent* Damage = NewObject<UCampaignEvent>(Manager);
        Damage->StartEffects = { nullptr, NewObject<UEventDamageEffect>(Damage) };
        Manager->Lineup[0].Health = -1; // full
        Manager->Lineup[1].Health = 4;
        Manager->Lineup[2].Health = 0;
        Manager->StartEvent(Damage);
        TestTrue(TEXT("The event waits for the button"), Manager->CurrentEvent == Damage);
        TestEqual(TEXT("5 damage"), Manager->Lineup[0].Health, Full - 5);
        TestEqual(TEXT("but at least 1 health is left"), Manager->Lineup[1].Health, 1);
        TestEqual(TEXT("Fallen characters are left out"), Manager->Lineup[2].Health, 0);
        TestEqual(TEXT("and enemies"), Manager->Lineup[3].Health, Enemy.Health);
        Manager->FinishEvent(INDEX_NONE);
        TestNull(TEXT("Continue closes it"), Manager->CurrentEvent.Get());
        TestEqual(TEXT("and does nothing else"), Manager->Lineup[0].Health, Full - 5);

        // The most damaged character is healed to full, one each time.
        UCampaignEvent* HealWorst = NewObject<UCampaignEvent>(Manager);
        HealWorst->StartEffects = { NewObject<UEventHealMostDamagedEffect>(HealWorst) };
        Manager->Lineup[3].Health = 0; // an enemy never counts
        auto HealOne = [Manager, HealWorst]()
        {
            Manager->StartEvent(HealWorst);
            Manager->FinishEvent(INDEX_NONE);
        };
        HealOne();
        TestEqual(TEXT("The fallen one has lost the most"), Manager->Lineup[2].Health, Full);
        TestEqual(TEXT("Only one is healed"), Manager->Lineup[1].Health, 1);
        HealOne();
        TestEqual(TEXT("Then the next"), Manager->Lineup[1].Health, Full);
        TestEqual(TEXT("not the one with less damage"), Manager->Lineup[0].Health, Full - 5);
        HealOne();
        HealOne(); // nobody is left to heal
        TestEqual(TEXT("At last everyone is healthy"), Manager->Lineup[0].Health, Full);
        TestEqual(TEXT("except the enemy"), Manager->Lineup[3].Health, 0);
        Manager->Lineup = Before;

        // Common ones, and none at all.
        SetChances({ { Common, 100 }, { Uncommon, 0 } });
        Manager->GoToPlace(Next);
        TestTrue(TEXT("The common event starts"), Manager->CurrentEvent == Good);
        Manager->FinishEvent(0);

        // Of two with the same rarity, both can come.
        UCampaignEvent* Other = MakeEvent({ 0 });
        Manager->Events = { Good, Other, Bad };
        TSet<UCampaignEvent*> Seen;
        for (int32 Try = 0; Try < 100; ++Try)
        {
            Manager->MeetUnknown();
            Seen.Add(Manager->CurrentEvent);
            Manager->FinishEvent(INDEX_NONE);
        }
        TestTrue(TEXT("Both common events happen"), Seen.Contains(Good) && Seen.Contains(Other));
        TestEqual(TEXT("and no others"), Seen.Num(), 2);

        Manager->Events = { Bad };
        Manager->MeetUnknown();
        TestTrue(TEXT("Without a common event, another one comes"), Manager->CurrentEvent == Bad);
        Manager->FinishEvent(INDEX_NONE);
        Manager->Events.Reset();
        Manager->GoToPlace(Manager->Campaign.GetChoices()[0]);
        TestNull(TEXT("Without events nothing happens"), Manager->CurrentEvent.Get());
        TestEqual(TEXT("but the party moves"), Manager->Campaign.Visited.Num(), 3);
        TestTrue(TEXT("and there was no battle so far"), Manager->Units.IsEmpty());

        // A book that teaches the Wizard a skill.
        USkill* Skill = NewObject<USkill>(Manager);
        Skill->AllowedClasses = { EUnitClass::Wizard };
        UCampaignEvent* Book = NewObject<UCampaignEvent>(Manager);
        UEventLearnSkillEffect* Learn = NewObject<UEventLearnSkillEffect>(Book);
        Learn->Skill = Skill;
        Book->StartEffects = { Learn };
        Manager->Events = { Book, Good };
        SetChances({ { Common, 100 } }); // both are common
        TestFalse(TEXT("Without a Wizard the book does not come"), Book->CanHappen(*Manager));
        Manager->Lineup[1].UnitClass = EUnitClass::Wizard;
        TestTrue(TEXT("With a Wizard it can"), Book->CanHappen(*Manager));
        Manager->StartEvent(Book);
        TestTrue(TEXT("The Wizard learns the skill"), Manager->Lineup[1].Skills == TArray<TObjectPtr<USkill>>{ Skill });
        TestTrue(TEXT("Nobody else does"), Manager->Lineup[0].Skills.IsEmpty() && Manager->Lineup[2].Skills.IsEmpty());
        Manager->FinishEvent(INDEX_NONE);
        for (int32 Try = 0; Try < 30; ++Try)
        {
            Manager->MeetUnknown();
            TestTrue(TEXT("The book does not come again"), Manager->CurrentEvent == Good);
            Manager->FinishEvent(INDEX_NONE);
        }
        Manager->Lineup = Before;

        // A dialogue: the first choice hurts, and opens a page that teaches a skill.
        USkill* PageSkill = NewObject<USkill>(Manager);
        PageSkill->AllowedClasses = { EUnitClass::Wizard };
        UCampaignEvent* Page = NewObject<UCampaignEvent>(Manager);
        UEventLearnSkillEffect* Teach = NewObject<UEventLearnSkillEffect>(Page);
        Teach->Skill = PageSkill;
        Page->StartEffects = { Teach };
        UCampaignEvent* Dialogue = NewObject<UCampaignEvent>(Manager);
        Dialogue->Choices.AddDefaulted(2);
        Dialogue->Choices[0].Effects = { NewObject<UEventDamageEffect>(Dialogue) };
        Dialogue->Choices[0].Next = Page;
        UCampaignEvent* Useless = NewObject<UCampaignEvent>(Manager);
        Useless->Choices.AddDefaulted_GetRef().Effects = { Teach };
        TestFalse(TEXT("Without a Wizard a useless page keeps the event away"), Dialogue->CanHappen(*Manager));
        TestFalse(TEXT("and so does a useless choice without a page"), Useless->CanHappen(*Manager));
        Manager->Lineup[1].UnitClass = EUnitClass::Wizard;
        TestTrue(TEXT("With a Wizard both can happen"), Dialogue->CanHappen(*Manager) && Useless->CanHappen(*Manager));

        Manager->Lineup[0].Health = -1; // full
        Manager->StartEvent(Dialogue);
        TestTrue(TEXT("The page waits for its choice"), Manager->Lineup[1].Skills.IsEmpty());
        Manager->FinishEvent(0);
        TestEqual(TEXT("The choice does something"), Manager->Lineup[0].Health, Full - 5);
        TestTrue(TEXT("and opens its page"), Manager->CurrentEvent == Page);
        TestTrue(TEXT("which has effects of its own"), Manager->Lineup[1].Skills.Contains(PageSkill));
        Manager->FinishEvent(INDEX_NONE);
        TestNull(TEXT("The last page closes the event"), Manager->CurrentEvent.Get());
        Manager->StartEvent(Dialogue);
        Manager->FinishEvent(1);
        TestNull(TEXT("A choice without a page closes it too"), Manager->CurrentEvent.Get());
        Manager->Lineup = Before;

        // A battle, which starts when the player confirms it.
        UCampaignEvent* Encounter = NewObject<UCampaignEvent>(Manager);
        Encounter->Choices.AddDefaulted_GetRef().Effects = { NewObject<UEventBattleEffect>(Encounter) };
        Manager->Events = { Encounter };
        Manager->GoToPlace(Manager->Campaign.GetChoices()[0]);
        TestTrue(TEXT("An encounter is announced"), Manager->CurrentEvent == Encounter);
        TestTrue(TEXT("There is no battle before the player confirms"), Manager->Units.IsEmpty());
        Manager->FinishEvent(0);
        TestNull(TEXT("Then the event is over"), Manager->CurrentEvent.Get());
        TestEqual(TEXT("The party fights"), Manager->GetUnits(EBattleTeam::Ally).Num(), 3);

        // A battle in a dialogue: its page waits until the battle is won.
        UCampaignEvent* After = NewObject<UCampaignEvent>(Manager);
        TestFalse(TEXT("Other choices start no battle"), Bad->Choices[0].StartsBattle() || Bad->Choices[2].StartsBattle());
        TestTrue(TEXT("The encounter's does"), Encounter->Choices[0].StartsBattle());
        Encounter->Choices[0].Next = After;
        Manager->StartEvent(Encounter);
        Manager->FinishEvent(0);
        TestNull(TEXT("The page does not open during the battle"), Manager->CurrentEvent.Get());
        for (ABattleUnit* Unit : Manager->GetUnits(EBattleTeam::Enemy))
        {
            Unit->LoseHealth(1000);
        }
        Manager->CheckBattleEnd();
        TestTrue(TEXT("The battle is won"), Manager->GetResult() == EBattleResult::Victory);
        TestNull(TEXT("The page waits for the map"), Manager->CurrentEvent.Get());
        World->GetTimerManager().ClearTimer(Manager->MapTimer);
        Manager->ReturnToMap(); // what the timer does
        TestTrue(TEXT("Then it opens"), Manager->CurrentEvent == After);
        Manager->FinishEvent(INDEX_NONE);
        Manager->ReturnToMap();
        TestNull(TEXT("It does not open after the next battle"), Manager->CurrentEvent.Get());

        // The screen.
        auto MakeScreen = [World](const UCampaignEvent* Event)
        {
            UCampaignEventWidget* Screen = CreateWidget<UCampaignEventWidget>(World);
            Screen->Setup(Event);
            Screen->TakeWidget(); // builds what is on it
            return Screen;
        };
        UCampaignEventWidget* Screen = MakeScreen(Bad);
        TArray<int32> Chosen;
        Screen->OnChosen.BindLambda([&Chosen](int32 Choice) { Chosen.Add(Choice); });
        TestEqual(TEXT("There is a button for each choice"), Screen->GetNumButtons(), 3);
        Screen->Choose(1);
        Screen->Choose(2);
        TestTrue(TEXT("Only the first choice counts"), Chosen == TArray<int32>{ 1 });
        TestEqual(TEXT("An event without choices has a button to go on"),
                  MakeScreen(NewObject<UCampaignEvent>(Manager))->GetNumButtons(), 1);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

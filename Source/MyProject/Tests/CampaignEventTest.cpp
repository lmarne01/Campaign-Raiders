#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Campaign/CampaignEvent.h"
#include "Campaign/CampaignEventWidget.h"
#include "Grid/HexGridActor.h"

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
        // The chances, with every roll once.
        int32 Counts[3] = {};
        for (int32 Roll = 0; Roll < 100; ++Roll)
        {
            ++Counts[static_cast<int32>(UCampaignEvent::GetOutcome(Roll, Manager->EventBattlePercent, Manager->EventBadPercent))];
        }
        TestEqual(TEXT("10% is a battle"), Counts[static_cast<int32>(EEventOutcome::Battle)], 10);
        TestEqual(TEXT("30% is bad"), Counts[static_cast<int32>(EEventOutcome::Bad)], 30);
        TestEqual(TEXT("60% is good"), Counts[static_cast<int32>(EEventOutcome::Good)], 60);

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
        Manager->BadEvents = { Bad };
        Manager->GoodEvents = { Good };
        const int32 Full = ABattleUnit::GetClassStats(Ally.UnitClass).MaxHealth;
        const int32 Half = Full * 50 / 100;

        // Every place is a question mark, and always a bad one.
        FRandomStream Random(1);
        Manager->Campaign = FCampaign::Generate(Random);
        for (FCampaignPlace& Place : Manager->Campaign.Places)
        {
            Place.Type = ECampaignPlace::Event;
        }
        Manager->EventBattlePercent = 0;
        Manager->EventBadPercent = 100;
        Manager->GoToPlace(0);
        TestTrue(TEXT("A bad event starts"), Manager->CurrentEvent == Bad);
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

        // Good ones, and none at all.
        Manager->EventBadPercent = 0;
        Manager->GoToPlace(Next);
        TestTrue(TEXT("A good event starts"), Manager->CurrentEvent == Good);
        Manager->FinishEvent(0);
        Manager->GoodEvents.Reset();
        Manager->GoToPlace(Manager->Campaign.GetChoices()[0]);
        TestNull(TEXT("Without events nothing happens"), Manager->CurrentEvent.Get());
        TestEqual(TEXT("but the party moves"), Manager->Campaign.Visited.Num(), 3);
        TestTrue(TEXT("and there was no battle so far"), Manager->Units.IsEmpty());

        // A battle.
        Manager->EventBattlePercent = 100;
        Manager->GoToPlace(Manager->Campaign.GetChoices()[0]);
        TestNull(TEXT("A battle is not an event"), Manager->CurrentEvent.Get());
        TestEqual(TEXT("The party fights"), Manager->GetUnits(EBattleTeam::Ally).Num(), 3);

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

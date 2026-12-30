#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Battle/BattlefieldGenerator.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Campaign/CampaignMapWidget.h"
#include "Grid/HexGridActor.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattlefieldGeneratorTest, "MyProject.Battle.RandomBattlefield",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlefieldGeneratorTest::RunTest(const FString& Parameters)
{
    // More obstacles than the game uses, so that cutting the field in two is likely.
    FBattlefieldSettings Settings;
    Settings.MaxBlockedPercent = 45;

    TSet<FIntPoint> Sizes;
    int32 NumTall = 0;
    int32 NumLow = 0;
    for (int32 Seed = 0; Seed < 200; ++Seed)
    {
        const FString Name = FString::Printf(TEXT("Seed %d: "), Seed);
        FRandomStream Random(Seed);
        const FBattlefield Field = BattlefieldGenerator::Generate(Settings, 3, 4, Random);
        Sizes.Add(FIntPoint(Field.Columns, Field.Rows));

        TestTrue(Name + TEXT("the size is within the limits"),
                 Field.Columns >= Settings.MinColumns && Field.Columns <= Settings.MaxColumns
                 && Field.Rows >= Settings.MinRows && Field.Rows <= Settings.MaxRows);
        TestTrue(Name + TEXT("everyone has a start"), Field.AllyStarts.Num() == 3 && Field.EnemyStarts.Num() == 4);

        TSet<FHexCoord> Free;
        for (int32 Row = 0; Row < Field.Rows; ++Row)
        {
            for (int32 Column = 0; Column < Field.Columns; ++Column)
            {
                Free.Add(AHexGridActor::ColRowToHex(Column, Row));
            }
        }
        for (const TPair<FHexCoord, EObstacleType>& Obstacle : Field.Blocked)
        {
            TestEqual(Name + TEXT("obstacles are on the grid"), Free.Remove(Obstacle.Key), 1);
            ++(Obstacle.Value == EObstacleType::Tall ? NumTall : NumLow);
        }
        TestTrue(Name + TEXT("there is a way everywhere"), BattlefieldGenerator::IsConnected(Free));

        TSet<FIntPoint> Starts;
        for (const FIntPoint& Start : Field.AllyStarts)
        {
            Starts.Add(Start);
            TestTrue(Name + TEXT("allies start on the left"), Start.X < Field.Columns / 2);
        }
        for (const FIntPoint& Start : Field.EnemyStarts)
        {
            Starts.Add(Start);
            TestTrue(Name + TEXT("enemies start on the right"), Start.X >= Field.Columns - Field.Columns / 2);
        }
        TestEqual(Name + TEXT("nobody shares a hex"), Starts.Num(), 7);
        for (const FIntPoint& Start : Starts)
        {
            TestTrue(Name + TEXT("starts are free"), Free.Contains(AHexGridActor::ColRowToHex(Start.X, Start.Y)));
        }

        FRandomStream Again(Seed);
        const FBattlefield Same = BattlefieldGenerator::Generate(Settings, 3, 4, Again);
        TestTrue(Name + TEXT("the same seed gives the same battlefield"),
                 Same.Columns == Field.Columns && Same.Rows == Field.Rows && Same.Blocked.OrderIndependentCompareEqual(Field.Blocked)
                 && Same.AllyStarts == Field.AllyStarts && Same.EnemyStarts == Field.EnemyStarts);
    }
    TestTrue(TEXT("Sizes vary"), Sizes.Num() > 10);
    TestTrue(TEXT("About half of the obstacles are tall"),
             FMath::IsNearlyEqual(static_cast<float>(NumTall) / (NumTall + NumLow), 0.5f, 0.05f));

    // Hexes (0, 0) and (2, 0) are only connected through (1, 0).
    TestTrue(TEXT("A row is connected"),
             BattlefieldGenerator::IsConnected({ FHexCoord(0, 0), FHexCoord(1, 0), FHexCoord(2, 0) }));
    TestFalse(TEXT("A row with a gap is not"),
              BattlefieldGenerator::IsConnected({ FHexCoord(0, 0), FHexCoord(2, 0) }));

    // A tiny battlefield grows until everyone fits.
    Settings.MinColumns = Settings.MaxColumns = 2;
    Settings.MinRows = Settings.MaxRows = 1;
    FRandomStream Random(1);
    TestEqual(TEXT("Rows are added for 3 units a side"),
              BattlefieldGenerator::Generate(Settings, 3, 3, Random).Rows, 3);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleRandomTest, "MyProject.Battle.RandomBattle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleRandomTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager))
    {
        // Two allies and one enemy in the lineup, but only Rangers can be random enemies.
        FBattleUnitSpawn Ally;
        FBattleUnitSpawn Enemy;
        Enemy.Team = EBattleTeam::Enemy;
        FBattleUnitSpawn Ranger;
        Ranger.UnitClass = EUnitClass::Ranger;
        Ranger.bSmart = true;
        Manager->Grid = Grid;
        Manager->Lineup = { Ally, Ally, Enemy };
        Manager->RandomEnemies = { Ranger };
        Manager->SetupRandomBattle(5);

        const TArray<ABattleUnit*> Enemies = Manager->GetUnits(EBattleTeam::Enemy);
        TestEqual(TEXT("The party takes part"), Manager->GetUnits(EBattleTeam::Ally).Num(), 2);
        TestEqual(TEXT("with as many enemies"), Enemies.Num(), 2);
        for (const ABattleUnit* Unit : Enemies)
        {
            TestTrue(TEXT("Enemies come from the list"), Unit->GetUnitClass() == EUnitClass::Ranger);
            TestTrue(TEXT("and are smart if the list says so"), Unit->IsSmart());
        }
        TestTrue(TEXT("The grid has the random size"), Grid->GetGridWidth() >= 8 && Grid->GetGridHeight() >= 6);
        TestNull(TEXT("No turn has started yet"), Manager->GetActiveUnit());

        // Win it: the map comes back, and the next battle starts afresh.
        Manager->bStartOnCampaignMap = true;
        Manager->StartNextTurn();
        const TArray<TObjectPtr<ABattleUnit>> OldUnits = Manager->Units;
        const int32 FullHealth = OldUnits[0]->GetStats().MaxHealth;
        OldUnits[0]->LoseHealth(5);   // wounded
        OldUnits[1]->LoseHealth(100); // fallen
        for (ABattleUnit* Unit : Manager->GetUnits(EBattleTeam::Enemy))
        {
            Unit->LoseHealth(100);
        }
        Manager->CheckBattleEnd();
        TestTrue(TEXT("The battle is won"), Manager->GetResult() == EBattleResult::Victory);
        TestTrue(TEXT("The map will come back"), World->GetTimerManager().IsTimerActive(Manager->MapTimer));
        World->GetTimerManager().ClearTimer(Manager->MapTimer);

        Manager->SetupRandomBattle(6);
        TestTrue(TEXT("The next battle can go on"), Manager->GetResult() == EBattleResult::Ongoing);
        TestEqual(TEXT("with as many enemies as before"), Manager->GetUnits(EBattleTeam::Enemy).Num(), 2);
        for (const ABattleUnit* Unit : OldUnits)
        {
            TestFalse(TEXT("The old units are gone"), IsValid(Unit));
        }
        for (const ABattleUnit* Unit : Manager->GetUnits(EBattleTeam::Enemy))
        {
            TestEqual(TEXT("The new enemies are healthy"), Unit->GetHealth(), Unit->GetStats().MaxHealth);
        }
        const TArray<ABattleUnit*> Party = Manager->GetUnits(EBattleTeam::Ally, /*bAliveOnly*/ false);
        if (TestEqual(TEXT("The fallen one does not take part"), Party.Num(), 1))
        {
            TestEqual(TEXT("The wounded one keeps its wounds"), Party[0]->GetHealth(), FullHealth - 5);
        }
        Manager->StartNextTurn();
        TestEqual(TEXT("The rounds start again"), Manager->Round, 1);

        // Wounds add up. The fallen one gets some health back, so it returns.
        Manager->GetUnits(EBattleTeam::Ally)[0]->LoseHealth(2);
        Manager->KeepWounds();
        TestEqual(TEXT("Still fallen after sitting out a battle"), Manager->Lineup[1].Health, 0);
        Manager->Lineup[1].Health = 3;
        Manager->SetupRandomBattle(7);
        const TArray<ABattleUnit*> Healed = Manager->GetUnits(EBattleTeam::Ally);
        if (TestEqual(TEXT("With health it takes part again"), Healed.Num(), 2))
        {
            TestEqual(TEXT("The first has the wounds of both battles"), Healed[0]->GetHealth(), FullHealth - 7);
            TestEqual(TEXT("The second has what it got back"), Healed[1]->GetHealth(), 3);
        }

        // Resting heals 30% of the maximum, rounded down, also who has fallen.
        const int32 Rest = FullHealth * 30 / 100;
        Manager->Lineup[0].Health = 0;
        Manager->Lineup[1].Health = FullHealth - 1;
        FRandomStream Random(1);
        Manager->Campaign = FCampaign::Generate(Random);
        Manager->Campaign.Places[0].Type = ECampaignPlace::Rest;
        Manager->GoToPlace(3); // in the second step
        TestEqual(TEXT("Nothing happens in a place without a path"), Manager->Lineup[0].Health, 0);
        Manager->GoToPlace(0);
        TestEqual(TEXT("A rest heals the fallen one"), Manager->Lineup[0].Health, Rest);
        TestEqual(TEXT("but nobody above the maximum"), Manager->Lineup[1].Health, FullHealth);
        TestEqual(TEXT("The map shows it"), Manager->GetPartyOnMap()[0].Text,
                  FString::Printf(TEXT("Warrior %d/%d"), Rest, FullHealth));

        // Easy enemies in the first 3 places, half of them in the next 3, then the normal ones.
        FBattleUnitSpawn Goblin;
        Goblin.UnitClass = EUnitClass::GoblinWarrior;
        Manager->EarlyEnemies = { Goblin };
        TestEqual(TEXT("3 places are early"), Manager->EarlySteps, 3);
        TestEqual(TEXT("then 3 are mixed"), Manager->MixedSteps, 3);
        for (int32 Step = 0; Step < 8; ++Step)
        {
            if (Step > 0)
            {
                Manager->Campaign.GoTo(Manager->Campaign.GetChoices()[0]);
            }
            Manager->SetupRandomBattle(Step);
            int32 NumGoblins = 0;
            for (const ABattleUnit* Unit : Manager->GetUnits(EBattleTeam::Enemy))
            {
                NumGoblins += Unit->GetUnitClass() == EUnitClass::GoblinWarrior ? 1 : 0;
            }
            TestEqual(FString::Printf(TEXT("Enemies in place %d"), Step + 1), Manager->GetUnits(EBattleTeam::Enemy).Num(), 2);
            TestEqual(FString::Printf(TEXT("Goblins in place %d"), Step + 1), NumGoblins, Step < 3 ? 2 : Step < 6 ? 1 : 0);
            if (Step == 3)
            {
                TestEqual(TEXT("Of 3 enemies, 2 are goblins"), Manager->GetNumEarlyEnemies(3), 2);
            }
        }

        // In the last place a victory ends the campaign.
        while (!Manager->Campaign.IsAtEnd())
        {
            Manager->Campaign.GoTo(Manager->Campaign.GetChoices()[0]);
        }
        for (ABattleUnit* Unit : Manager->GetUnits(EBattleTeam::Enemy))
        {
            Unit->LoseHealth(100);
        }
        Manager->CheckBattleEnd();
        TestTrue(TEXT("The last battle is won"), Manager->GetResult() == EBattleResult::Victory);
        TestFalse(TEXT("The campaign is over"), World->GetTimerManager().IsTimerActive(Manager->MapTimer));
        Manager->SetupRandomBattle(8);

        // After a defeat it does not.
        for (ABattleUnit* Unit : Manager->GetUnits(EBattleTeam::Ally))
        {
            Unit->LoseHealth(100);
        }
        Manager->CheckBattleEnd();
        TestTrue(TEXT("The battle is lost"), Manager->GetResult() == EBattleResult::Defeat);
        TestFalse(TEXT("The map stays away"), World->GetTimerManager().IsTimerActive(Manager->MapTimer));

        // Moving: a wall across the second column of a 5 x 3 grid, with a gap at the bottom.
        for (ABattleUnit* Unit : Manager->Units)
        {
            Unit->Destroy();
        }
        Manager->Units.Reset();
        const FHexCoord Wall = AHexGridActor::ColRowToHex(1, 0);
        const FHexCoord Behind = AHexGridActor::ColRowToHex(2, 0);
        Grid->SetLayout(5, 3, { { Wall, EObstacleType::Low }, { AHexGridActor::ColRowToHex(1, 1), EObstacleType::Tall } });
        TestTrue(TEXT("The wall is blocked"), Grid->IsBlocked(Wall));
        TestTrue(TEXT("but still part of the grid"), Grid->Contains(Wall));
        TestFalse(TEXT("Behind it is free"), Grid->IsBlocked(Behind));

        FBattleUnitSpawn OnWall = Ally;
        OnWall.Column = 1;
        Enemy.Column = 4;
        Manager->Lineup = { Ally, OnWall, Enemy };
        Manager->SpawnLineup();
        TestEqual(TEXT("Nobody can start on an obstacle"), Manager->GetUnits(EBattleTeam::Ally).Num(), 1);

        const TMap<FHexCoord, int32> Paths = Manager->FindPaths(*Manager->Units[0], 100);
        TestFalse(TEXT("Nobody can stand on an obstacle"), Paths.Contains(Wall));
        const int32* Steps = Paths.Find(Behind);
        TestTrue(TEXT("The way around is longer than 2 steps"), Steps && *Steps > 2);
        TestEqual(TEXT("It goes around every obstacle"), Paths.Num(), 15 - 2 - 2); // walls, and both units
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignMapTest, "MyProject.Campaign.Map",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCampaignMapTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    UCampaignMapWidget* Map = CreateWidget<UCampaignMapWidget>(World);
    if (TestNotNull(TEXT("The map was created"), Map))
    {
        int32 Chosen = 0;
        FRandomStream Random(3);
        FCampaign Campaign = FCampaign::Generate(Random);
        int32 Folded = 0;
        Map->Setup(nullptr, nullptr, nullptr, nullptr, nullptr);
        FMapCharacter Healthy;
        Healthy.Entry = 0;
        FMapCharacter Hurt;
        Hurt.Entry = 2;
        Hurt.bCanDrink = true;
        TArray<int32> Drinkers;
        Map->ShowCampaign(Campaign, { Healthy, Hurt }, 1, 0);
        Map->OnCharacterChosen.BindLambda([&Drinkers](int32 Entry) { Drinkers.Add(Entry); });
        Map->OnPlaceChosen.BindLambda([&Chosen](int32) { ++Chosen; });
        Map->OnFolded.BindLambda([&Folded]() { ++Folded; });
        Map->TakeWidget(); // builds what is on it

        TestTrue(TEXT("It starts folded"), UCampaignMapWidget::GetFold(0).Open < 0.5f && UCampaignMapWidget::GetFold(0).Down == 0.f);
        const FMapFold Flat = UCampaignMapWidget::GetFold(UCampaignMapWidget::GetUnfoldLength());
        TestTrue(TEXT("It ends flat"), Flat.Open == 1.f && Flat.Down == 1.f);

        Map->ChoosePlace(0);
        Map->ChooseCharacter(2);
        TestTrue(TEXT("Nothing can be chosen while it unfolds"), Chosen == 0 && Drinkers.IsEmpty());
        for (int32 Frame = 0; Frame < 60 && !Map->IsOpen(); ++Frame)
        {
            Map->AdvanceFrame();
        }
        TestTrue(TEXT("It opens"), Map->IsOpen());
        Map->ChooseCharacter(0);
        Map->ChooseCharacter(1);
        Map->ChooseCharacter(2);
        TestTrue(TEXT("Only who can drink a potion can be chosen"), Drinkers == TArray<int32>{ 2 });

        Map->ChoosePlace(3); // in the second step
        TestEqual(TEXT("A place without a path cannot be chosen"), Chosen, 0);
        Map->ChoosePlace(2);
        TestEqual(TEXT("All 3 places of the first step can"), Chosen, 1);
        Campaign.GoTo(0);
        Map->ShowCampaign(Campaign, {}, 0, 0);
        TestTrue(TEXT("The map can stay open"), Map->IsOpen());
        Map->ChoosePlace(1);
        TestEqual(TEXT("The other first places cannot any more"), Chosen, 1);
        Map->ChoosePlace(3);
        TestEqual(TEXT("Then the next one can"), Chosen, 2);

        Map->FoldUp();
        Map->ChoosePlace(3);
        TestEqual(TEXT("Nothing can be chosen while it folds"), Chosen, 2);
        TestEqual(TEXT("The map is still there"), Folded, 0);
        for (int32 Frame = 0; Frame < 60 && Folded == 0; ++Frame)
        {
            Map->AdvanceFrame();
        }
        TestEqual(TEXT("Then it folds up"), Folded, 1);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

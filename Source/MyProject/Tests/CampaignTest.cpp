#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Campaign/Campaign.h"
#include "Campaign/CampaignSettings.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCampaignPathsTest, "MyProject.Campaign.Paths",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCampaignPathsTest::RunTest(const FString& Parameters)
{
    UCampaignSettings* Settings = GetMutableDefault<UCampaignSettings>();
    int32 NumEvents = 0;
    int32 NumOthers = 0;
    int32 NumSidePaths = 0;
    for (int32 Seed = 0; Seed < 200; ++Seed)
    {
        FRandomStream Random(Seed);
        FCampaign Campaign = FCampaign::Generate(Random);
        const TArray<FCampaignPlace>& Places = Campaign.Places;

        // Each problem is reported once per seed.
        int32 Rests[FCampaign::NumLanes] = {};
        int32 Events[FCampaign::NumLanes] = {};
        bool bRestsApart = true, bPathsForward = true, bNoCrossing = true, bWidth = true, bLeadOn = true, bFirstBattles = true, bStraightOn = true;
        TestTrue(TEXT("The first choice is between 3 places"), Campaign.GetChoices() == TArray<int32>{ 0, 1, 2 });
        TSet<int32> Reached(Campaign.GetChoices());
        for (int32 Index = 0; Index < Places.Num(); ++Index)
        {
            const FCampaignPlace& Place = Places[Index];
            const bool bFirst = Place.Step == 0;
            const bool bLast = Place.Step == FCampaign::NumSteps - 1;
            bWidth &= Place.LanesInStep == (bLast ? 1 : 3);
            bFirstBattles &= !bFirst || Place.Type == ECampaignPlace::Battle;
            if (Place.Step < FCampaign::NumSteps - 2)
            {
                bStraightOn &= Place.Next.Contains(Index + 3);
                NumSidePaths += Place.Next.Num() - 1;
            }
            bLeadOn &= Place.Next.IsEmpty() == (Index == Places.Num() - 1);
            if (!bFirst && !bLast && Place.Type != ECampaignPlace::Rest)
            {
                ++(Place.Type == ECampaignPlace::Event ? NumEvents : NumOthers);
            }
            Rests[Place.Lane] += Place.Type == ECampaignPlace::Rest ? 1 : 0;
            Events[Place.Lane] += Place.Type == ECampaignPlace::Event ? 1 : 0;
            for (const int32 Next : Place.Next)
            {
                Reached.Add(Next);
                bRestsApart &= Place.Type != ECampaignPlace::Rest || Places[Next].Type != ECampaignPlace::Rest;
                bPathsForward &= Places[Next].Step == Place.Step + 1;
                // A place below this one must not lead further up.
                for (const FCampaignPlace& Below : Places)
                {
                    if (Below.Step == Place.Step && Below.Lane > Place.Lane)
                    {
                        for (const int32 Other : Below.Next)
                        {
                            bNoCrossing &= Places[Other].Lane >= Places[Next].Lane;
                        }
                    }
                }
            }
        }

        const FString Which = FString::Printf(TEXT(" (seed %d)"), Seed);
        for (int32 Lane = 0; Lane < FCampaign::NumLanes; ++Lane)
        {
            TestTrue(TEXT("Every path has its rests") + Which,
                     Rests[Lane] >= Settings->MinRestsPerPath && Rests[Lane] <= Settings->MaxRestsPerPath);
            TestTrue(TEXT("and its question marks") + Which,
                     Events[Lane] >= Settings->MinQuestionMarksPerPath && Events[Lane] <= Settings->MaxQuestionMarksPerPath);
        }
        TestTrue(TEXT("No path leads from a rest to a rest") + Which, bRestsApart);
        TestTrue(TEXT("It starts and ends with a battle") + Which, bFirstBattles && Places.Last().Type == ECampaignPlace::Battle);
        TestTrue(TEXT("Every path goes straight on") + Which, bStraightOn);
        TestTrue(TEXT("Paths go to the next step") + Which, bPathsForward);
        TestTrue(TEXT("Paths do not cross") + Which, bNoCrossing);
        TestTrue(TEXT("There are 3 places in every step but the last") + Which, bWidth);
        TestTrue(TEXT("Only the last place leads nowhere") + Which, bLeadOn);
        TestEqual(TEXT("Every place can be reached") + Which, Reached.Num(), Places.Num());

        // Walk it.
        int32 Steps = 0;
        while (!Campaign.IsAtEnd() && Steps < 100)
        {
            const TArray<int32> Choices = Campaign.GetChoices();
            Campaign.GoTo(Choices[Random.RandRange(0, Choices.Num() - 1)]);
            ++Steps;
        }
        TestEqual(TEXT("The party goes through 10 places") + Which, Steps, 10);
        TestFalse(TEXT("Nobody can go back") + Which, Campaign.GoTo(0));
    }

    // The minimum makes it a little more than the chance.
    TestTrue(TEXT("The share of question marks is about as set"),
             FMath::IsNearlyEqual(100.f * NumEvents / (NumEvents + NumOthers), static_cast<float>(Settings->QuestionMarkPercent), 5.f));

    // The limits count, whatever the chance is.
    const int32 OldPercent = Settings->QuestionMarkPercent;
    for (const int32 Percent : { 0, 100 })
    {
        Settings->QuestionMarkPercent = Percent;
        FRandomStream Random(7);
        int32 Num = 0;
        for (const FCampaignPlace& Place : FCampaign::Generate(Random).Places)
        {
            Num += Place.Type == ECampaignPlace::Event ? 1 : 0;
        }
        TestEqual(FString::Printf(TEXT("Question marks with a chance of %d%%"), Percent), Num,
                  3 * (Percent == 0 ? Settings->MinQuestionMarksPerPath : Settings->MaxQuestionMarksPerPath));
    }
    Settings->QuestionMarkPercent = OldPercent;

    // 200 maps, with 2 pairs of neighbours in 8 steps.
    TestTrue(TEXT("The share of side paths is as set"),
             FMath::IsNearlyEqual(100.f * NumSidePaths / (200 * 2 * 8), static_cast<float>(GetDefault<UCampaignSettings>()->SidePathPercent), 4.f));

    FRandomStream A(5);
    FRandomStream B(5);
    const FCampaign First = FCampaign::Generate(A);
    const FCampaign Second = FCampaign::Generate(B);
    bool bSame = First.Places.Num() == Second.Places.Num();
    for (int32 Index = 0; bSame && Index < First.Places.Num(); ++Index)
    {
        bSame = First.Places[Index].Next == Second.Places[Index].Next && First.Places[Index].Type == Second.Places[Index].Type;
    }
    TestTrue(TEXT("The same seed gives the same campaign"), bSame);
    TestTrue(TEXT("Without places there is nowhere to go"), FCampaign().GetChoices().IsEmpty() && !FCampaign().IsAtEnd());
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

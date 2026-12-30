#include "Campaign/Campaign.h"
#include "Campaign/CampaignSettings.h"
#include "Math/RandomStream.h"

FCampaign FCampaign::Generate(FRandomStream& Random)
{
    FCampaign Result;

    // The places of each step.
    TArray<TArray<int32>> Steps;
    for (int32 Step = 0; Step < NumSteps; ++Step)
    {
        const int32 Lanes = Step == NumSteps - 1 ? 1 : NumLanes;
        TArray<int32>& Indices = Steps.AddDefaulted_GetRef();
        for (int32 Lane = 0; Lane < Lanes; ++Lane)
        {
            FCampaignPlace Place;
            Place.Step = Step;
            Place.Lane = Lane;
            Place.LanesInStep = Lanes;
            Indices.Add(Result.Places.Add(Place));
        }
    }

    // The paths go straight on, and all of them meet in the last place.
    for (int32 Step = 0; Step + 1 < NumSteps; ++Step)
    {
        const TArray<int32>& To = Steps[Step + 1];
        for (int32 Lane = 0; Lane < NumLanes; ++Lane)
        {
            Result.Places[Steps[Step][Lane]].Next.Add(To[FMath::Min(Lane, To.Num() - 1)]);
        }
    }

    // The side paths. Between two neighbours there is only one in a step, up or
    // down, so that they cannot cross.
    const int32 SidePercent = GetDefault<UCampaignSettings>()->SidePathPercent;
    for (int32 Step = 0; Step + 2 < NumSteps; ++Step)
    {
        for (int32 Lane = 0; Lane + 1 < NumLanes; ++Lane)
        {
            if (Random.RandRange(0, 99) < SidePercent)
            {
                const int32 Down = Random.RandRange(0, 1);
                Result.Places[Steps[Step][Lane + 1 - Down]].Next.Add(Steps[Step + 1][Lane + Down]);
            }
        }
    }

    // The rests: early, halfway, and just before the last battle. One in a
    // step, and never in two steps in a row.
    const int32 RestSteps[NumRests] = { Random.RandRange(2, 3), Random.RandRange(5, 6), NumSteps - 2 };
    for (const int32 Step : RestSteps)
    {
        const TArray<int32>& Indices = Steps[Step];
        Result.Places[Indices[Random.RandRange(0, Indices.Num() - 1)]].Type = ECampaignPlace::Rest;
    }

    // The question marks.
    const int32 EventPercent = GetDefault<UCampaignSettings>()->QuestionMarkPercent;
    for (FCampaignPlace& Place : Result.Places)
    {
        const bool bMiddle = Place.Step > 0 && Place.Step < NumSteps - 1;
        if (bMiddle && Place.Type == ECampaignPlace::Battle && Random.RandRange(0, 99) < EventPercent)
        {
            Place.Type = ECampaignPlace::Event;
        }
    }
    return Result;
}

TArray<int32> FCampaign::GetChoices() const
{
    if (!Visited.IsEmpty())
    {
        return Places[Visited.Last()].Next;
    }
    TArray<int32> Result;
    for (int32 Index = 0; Index < Places.Num() && Places[Index].Step == 0; ++Index)
    {
        Result.Add(Index);
    }
    return Result;
}

bool FCampaign::GoTo(int32 Place)
{
    if (!GetChoices().Contains(Place))
    {
        return false;
    }
    Visited.Add(Place);
    return true;
}

bool FCampaign::IsAtEnd() const
{
    return !Visited.IsEmpty() && Places[Visited.Last()].Next.IsEmpty();
}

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
        const bool bSingle = Step == 0 || Step == NumSteps - 1;
        const int32 Lanes = bSingle ? 1 : Random.RandRange(2, 3);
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

    // The paths. Go down both steps together from the top, and join the two
    // places at every stop. Nothing is left out, and no two paths can cross.
    for (int32 Step = 0; Step + 1 < NumSteps; ++Step)
    {
        const TArray<int32>& From = Steps[Step];
        const TArray<int32>& To = Steps[Step + 1];
        int32 A = 0;
        int32 B = 0;
        Result.Places[From[A]].Next.Add(To[B]);
        while (A + 1 < From.Num() || B + 1 < To.Num())
        {
            const bool bCanA = A + 1 < From.Num();
            const bool bCanB = B + 1 < To.Num();
            const int32 Move = (bCanA && bCanB) ? Random.RandRange(0, 2) : (bCanA ? 0 : 1);
            A += (Move != 1) ? 1 : 0;
            B += (Move != 0) ? 1 : 0;
            Result.Places[From[A]].Next.Add(To[B]);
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
    if (Places.IsEmpty())
    {
        return {};
    }
    return Visited.IsEmpty() ? TArray<int32>{ 0 } : Places[Visited.Last()].Next;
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

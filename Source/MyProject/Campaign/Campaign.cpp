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

    // The rests. A path never leads from one rest straight to another, also not a
    // side path, and there is none in the first two steps.
    const UCampaignSettings& Settings = *GetDefault<UCampaignSettings>();
    auto IsNextToRest = [&Result](int32 Index)
    {
        for (int32 Other = 0; Other < Result.Places.Num(); ++Other)
        {
            const FCampaignPlace& Place = Result.Places[Other];
            if (Place.Type == ECampaignPlace::Rest
                && (Place.Next.Contains(Index) || Result.Places[Index].Next.Contains(Other)))
            {
                return true;
            }
        }
        return false;
    };
    const int32 MaxRests = FMath::Max(Settings.MinRestsPerPath, Settings.MaxRestsPerPath);
    int32 NumRests[NumLanes];
    for (int32& Num : NumRests)
    {
        Num = Random.RandRange(Settings.MinRestsPerPath, MaxRests);
    }
    // Each path gets its first rest before any path gets its second, so that
    // there is always room for the minimum.
    for (int32 Round = 0; Round < MaxRests; ++Round)
    {
        for (int32 Lane = 0; Lane < NumLanes; ++Lane)
        {
            TArray<int32> Free;
            for (int32 Step = 2; Step < NumSteps - 1; ++Step)
            {
                const int32 Index = Steps[Step][Lane];
                if (Result.Places[Index].Type == ECampaignPlace::Battle && !IsNextToRest(Index))
                {
                    Free.Add(Index);
                }
            }
            if (Round < NumRests[Lane] && !Free.IsEmpty())
            {
                Result.Places[Free[Random.RandRange(0, Free.Num() - 1)]].Type = ECampaignPlace::Rest;
            }
        }
    }

    // The question marks. Each other place has a chance to be one, but every
    // path has at least the minimum and at most the maximum.
    for (int32 Lane = 0; Lane < NumLanes; ++Lane)
    {
        TArray<int32> Free;
        int32 NumEvents = 0;
        for (int32 Step = 1; Step < NumSteps - 1; ++Step)
        {
            const int32 Index = Steps[Step][Lane];
            if (Result.Places[Index].Type == ECampaignPlace::Battle)
            {
                Free.Add(Index);
                NumEvents += Random.RandRange(0, 99) < Settings.QuestionMarkPercent ? 1 : 0;
            }
        }
        NumEvents = FMath::Max(Settings.MinQuestionMarksPerPath, FMath::Min(NumEvents, Settings.MaxQuestionMarksPerPath));
        for (; NumEvents > 0 && !Free.IsEmpty(); --NumEvents)
        {
            const int32 Pick = Random.RandRange(0, Free.Num() - 1);
            Result.Places[Free[Pick]].Type = ECampaignPlace::Event;
            Free.RemoveAt(Pick);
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

#pragma once

#include "CoreMinimal.h"

struct FRandomStream;

// What the party meets in a place on the campaign map.
enum class ECampaignPlace : uint8
{
    Battle,
    Rest,
    Event   // a question mark: see UCampaignEvent
};

// A place on the map. The party goes from step to step, one place in each.
struct FCampaignPlace
{
    ECampaignPlace Type = ECampaignPlace::Battle;
    int32 Step = 0;
    int32 Lane = 0;         // from the top, among the places of its step
    int32 LanesInStep = 1;
    TArray<int32> Next;     // the places its paths lead to
};

// One campaign: its places, and where the party is. Rules only: how it looks
// is up to UCampaignMapWidget.
struct MYPROJECT_API FCampaign
{
    static constexpr int32 NumSteps = 10;
    static constexpr int32 NumRests = 3;

    // The chance that a place between the first and the last, other than a
    // rest, is a question mark. A placeholder.
    static constexpr int32 EventPercent = 30;

    TArray<FCampaignPlace> Places;

    // The places the party has been to. The last one is where it is now.
    TArray<int32> Visited;

    // The same stream always gives the same campaign. The first and last step
    // are a single battle, and the steps between have 2 or 3 places. Paths
    // never cross, and every place can be reached and leads to the end.
    static FCampaign Generate(FRandomStream& Random);

    // Where the party can go next: the first place at the start of a campaign.
    TArray<int32> GetChoices() const;

    // Moves the party. Returns false, and changes nothing, if it cannot go there.
    bool GoTo(int32 Place);

    // True if the party is in the last place.
    bool IsAtEnd() const;
};

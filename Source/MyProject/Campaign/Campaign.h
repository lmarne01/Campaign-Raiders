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
    static constexpr int32 NumLanes = 3;    // the paths next to each other

    TArray<FCampaignPlace> Places;

    // The places the party has been to. The last one is where it is now.
    TArray<int32> Visited;

    // The same stream always gives the same campaign. Every step has
    // a place on each of the 3 paths, except the last, which is a single battle.
    // The first step is always a battle. Side paths lead to the path next to it.
    // They never cross, and every place can be reached and leads to the end.
    // How many rests and question marks each path has is in UCampaignSettings.
    static FCampaign Generate(FRandomStream& Random);

    // Where the party can go next: the whole first step at the start of a campaign.
    TArray<int32> GetChoices() const;

    // Moves the party. Returns false, and changes nothing, if it cannot go there.
    bool GoTo(int32 Place);

    // True if the party is in the last place.
    bool IsAtEnd() const;
};

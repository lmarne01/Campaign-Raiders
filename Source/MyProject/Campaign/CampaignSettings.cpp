#include "Campaign/CampaignSettings.h"

int32 UCampaignSettings::GetTotalChance() const
{
    int32 Total = 0;
    for (const FEventRarityChance& Rarity : EventRarities)
    {
        Total += FMath::Max(0, Rarity.Chance);
    }
    return Total;
}

FName UCampaignSettings::GetRarity(int32 Roll) const
{
    // Each rarity takes the next part of the numbers: 0-59, 60-89, 90-99.
    for (const FEventRarityChance& Rarity : EventRarities)
    {
        Roll -= FMath::Max(0, Rarity.Chance);
        if (Roll < 0)
        {
            return Rarity.Name;
        }
    }
    return NAME_None;
}

#include "Campaign/CampaignSettings.h"

FName UCampaignSettings::RollRarity(const TArray<FEventRarityChance>& Rarities)
{
    int32 Total = 0; // 100 if the chances are percentages
    for (const FEventRarityChance& Rarity : Rarities)
    {
        Total += FMath::Max(0, Rarity.Chance);
    }
    return GetRarity(Rarities, FMath::RandRange(0, FMath::Max(1, Total) - 1));
}

FName UCampaignSettings::GetRarity(const TArray<FEventRarityChance>& Rarities, int32 Roll)
{
    // Each rarity takes the next part of the numbers: 0-59, 60-89, 90-99.
    for (const FEventRarityChance& Rarity : Rarities)
    {
        Roll -= FMath::Max(0, Rarity.Chance);
        if (Roll < 0)
        {
            return Rarity.Name;
        }
    }
    return NAME_None;
}

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CampaignSettings.generated.h"

// How often events of one rarity happen.
USTRUCT()
struct FEventRarityChance
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Rarity")
    FName Name;

    // In percent, if all of them together are 100. If they are not, it is its
    // share of the total.
    UPROPERTY(EditAnywhere, Category = "Rarity", meta = (ClampMin = "0"))
    int32 Chance = 0;
};

// The chances of the campaign. The values are in Config/DefaultGame.ini, and
// can also be changed in the editor: Project Settings > Game > Campaign.
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Campaign"))
class MYPROJECT_API UCampaignSettings : public UDeveloperSettings
{
    GENERATED_BODY()

public:
    // The chance to find a potion or a cleanse flask after a victory, in percent.
    UPROPERTY(config, EditAnywhere, Category = "Potions", meta = (ClampMin = "0", ClampMax = "100"))
    int32 PotionChancePercent = 50;

    // How many of those finds are a cleanse flask instead of a potion, in percent.
    UPROPERTY(config, EditAnywhere, Category = "Potions", meta = (ClampMin = "0", ClampMax = "100"))
    int32 CleanseSharePercent = 50;

    // The chance to find a piece of equipment after a victory, in percent. That
    // is a weapon or an attunement. Its rarity is one of EventRarities.
    UPROPERTY(config, EditAnywhere, Category = "Equipment", meta = (ClampMin = "0", ClampMax = "100"))
    int32 EquipmentChancePercent = 30;

    // The chance of a side path between two places next to each other, to the
    // next step, in percent. A placeholder.
    UPROPERTY(config, EditAnywhere, Category = "Map", meta = (ClampMin = "0", ClampMax = "100"))
    int32 SidePathPercent = 50;

    // How many rests each of the 3 paths on the map has. Every number in between
    // is equally likely.
    UPROPERTY(config, EditAnywhere, Category = "Map", meta = (ClampMin = "0", ClampMax = "3"))
    int32 MinRestsPerPath = 1;

    UPROPERTY(config, EditAnywhere, Category = "Map", meta = (ClampMin = "0", ClampMax = "3"))
    int32 MaxRestsPerPath = 3;

    // The chance that a place between the first step and the last, other than a
    // rest, is a question mark, in percent. A placeholder.
    UPROPERTY(config, EditAnywhere, Category = "Events", meta = (ClampMin = "0", ClampMax = "100"))
    int32 QuestionMarkPercent = 30;

    // How many question marks each of the 3 paths has at least and at most,
    // whatever the chance above gives.
    UPROPERTY(config, EditAnywhere, Category = "Events", meta = (ClampMin = "0", ClampMax = "5"))
    int32 MinQuestionMarksPerPath = 1;

    UPROPERTY(config, EditAnywhere, Category = "Events", meta = (ClampMin = "0", ClampMax = "5"))
    int32 MaxQuestionMarksPerPath = 5;

    // The rarities that events and equipment can have. A new one only has to be added here.
    UPROPERTY(config, EditAnywhere, Category = "Events", meta = (TitleProperty = "Name"))
    TArray<FEventRarityChance> EventRarities;

    // All the chances together, which is 100 if they are percentages.
    int32 GetTotalChance() const;

    // What a roll from 0 to the total - 1 means. None if there are no rarities.
    FName GetRarity(int32 Roll) const;

    // Rolls a rarity.
    FName RollRarity() const { return GetRarity(FMath::RandRange(0, FMath::Max(1, GetTotalChance()) - 1)); }

    virtual FName GetCategoryName() const override { return TEXT("Game"); }
};

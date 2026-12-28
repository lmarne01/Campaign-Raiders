#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CampaignEvent.generated.h"

class ABattleManager;
class UTexture2D;

// What a question mark on the map turns out to be.
enum class EEventOutcome : uint8
{
    Battle,
    Bad,
    Good
};

// Something that a choice in an event does. To add a new kind, such as coins,
// make a class that inherits from this one and write its Apply. It can then be
// picked in every event.
UCLASS(Abstract, EditInlineNew, DefaultToInstanced, CollapseCategories)
class MYPROJECT_API UEventEffect : public UObject
{
    GENERATED_BODY()

public:
    // The manager holds the party and the campaign.
    virtual void Apply(ABattleManager& Manager) const PURE_VIRTUAL(UEventEffect::Apply, );
};

// Heals or hurts the whole party.
UCLASS(meta = (DisplayName = "Change Health"))
class MYPROJECT_API UEventHealthEffect : public UEventEffect
{
    GENERATED_BODY()

public:
    // In percent of each character's maximum health. Below 0 it hurts.
    UPROPERTY(EditAnywhere, Category = "Effect", meta = (ClampMin = "-100", ClampMax = "100"))
    int32 Percent = 0;

    virtual void Apply(ABattleManager& Manager) const override;
};

// One button in an event.
USTRUCT(BlueprintType)
struct FEventChoice
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Choice")
    FText Label;

    // What happens when it is chosen, in this order. Empty: nothing.
    UPROPERTY(EditAnywhere, Instanced, Category = "Choice")
    TArray<TObjectPtr<UEventEffect>> Effects;
};

// An event on the campaign map: a picture, a text and choices. Whether it is
// good or bad depends on the list of the ABattleManager it is in.
UCLASS(BlueprintType)
class MYPROJECT_API UCampaignEvent : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Event")
    FText Title;

    UPROPERTY(EditAnywhere, Category = "Event", meta = (MultiLine = "true"))
    FText Text;

    // Fills the screen behind the text.
    UPROPERTY(EditAnywhere, Category = "Event")
    TObjectPtr<UTexture2D> Background;

    // Empty: there is only a Continue button, which does nothing.
    UPROPERTY(EditAnywhere, Category = "Event")
    TArray<FEventChoice> Choices;

    // Carries out a choice.
    void Choose(int32 Choice, ABattleManager& Manager) const;

    // What a roll from 0 to 99 means. What is left after the two chances is good.
    static EEventOutcome GetOutcome(int32 Roll, int32 BattlePercent, int32 BadPercent);
};

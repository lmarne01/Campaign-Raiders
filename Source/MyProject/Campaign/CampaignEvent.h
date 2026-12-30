#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CampaignEvent.generated.h"

class ABattleManager;
class UCampaignEvent;
class USkill;
class UTexture2D;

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

    // False if it would do nothing now. Its event is then not picked.
    virtual bool CanApply(const ABattleManager& Manager) const { return true; }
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

// Does the same damage to every character.
UCLASS(meta = (DisplayName = "Damage Everyone"))
class MYPROJECT_API UEventDamageEffect : public UEventEffect
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Effect", meta = (ClampMin = "0"))
    int32 Damage = 5;

    virtual void Apply(ABattleManager& Manager) const override;
};

// Heals the character that has lost the most health to full.
UCLASS(meta = (DisplayName = "Heal Most Damaged"))
class MYPROJECT_API UEventHealMostDamagedEffect : public UEventEffect
{
    GENERATED_BODY()

public:
    virtual void Apply(ABattleManager& Manager) const override;
};

// Teaches a skill to the first character that can use it and does not have it.
UCLASS(meta = (DisplayName = "Learn Skill"))
class MYPROJECT_API UEventLearnSkillEffect : public UEventEffect
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Effect")
    TObjectPtr<USkill> Skill;

    virtual void Apply(ABattleManager& Manager) const override;
    virtual bool CanApply(const ABattleManager& Manager) const override;
};

// Starts a random battle, like one from the map.
UCLASS(meta = (DisplayName = "Start Battle"))
class MYPROJECT_API UEventBattleEffect : public UEventEffect
{
    GENERATED_BODY()

public:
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

    // The page that opens after this choice. Empty: the event closes. After a
    // choice that starts a battle, it opens once the battle is won.
    UPROPERTY(EditAnywhere, Category = "Choice")
    TObjectPtr<UCampaignEvent> Next;

    // True if one of its effects is a battle.
    bool StartsBattle() const
    {
        for (const UEventEffect* Effect : Effects)
        {
            if (Effect && Effect->IsA<UEventBattleEffect>()) // an entry can be left empty in the editor
            {
                return true;
            }
        }
        return false;
    }
};

// An event on the campaign map: a picture, a text and choices.
UCLASS(BlueprintType)
class MYPROJECT_API UCampaignEvent : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    // How often it happens. The rarities and their chances are in UCampaignSettings.
    UPROPERTY(EditAnywhere, Category = "Event", meta = (GetOptions = "GetRarityOptions"))
    FName Rarity = TEXT("Common");

    UPROPERTY(EditAnywhere, Category = "Event")
    FText Title;

    UPROPERTY(EditAnywhere, Category = "Event", meta = (MultiLine = "true"))
    FText Text;

    // Fills the screen behind the text.
    UPROPERTY(EditAnywhere, Category = "Event")
    TObjectPtr<UTexture2D> Background;

    // What happens as soon as the event appears, before any button is pressed.
    // Not for Start Battle: that belongs to a choice.
    UPROPERTY(EditAnywhere, Instanced, Category = "Event")
    TArray<TObjectPtr<UEventEffect>> StartEffects;

    // Empty: there is only a Continue button, which closes the event.
    UPROPERTY(EditAnywhere, Category = "Event")
    TArray<FEventChoice> Choices;

    // False if one of its effects would do nothing now, e.g. because the skill
    // it teaches is already known.
    bool CanHappen(const ABattleManager& Manager) const;

    // Carries out the StartEffects.
    void Start(ABattleManager& Manager) const;

    // Carries out a choice.
    void Choose(int32 Choice, ABattleManager& Manager) const;

private:
    // The choices for Rarity in the editor.
    UFUNCTION()
    TArray<FString> GetRarityOptions() const;
};

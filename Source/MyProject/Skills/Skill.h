#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Battle/BattleTypes.h"
#include "Skill.generated.h"

// Who a skill can be used on.
UENUM(BlueprintType)
enum class ESkillTarget : uint8
{
    Enemy,
    Ally,  // includes the user
    Self
};

// What a skill does to its target.
UENUM(BlueprintType)
enum class ESkillEffect : uint8
{
    Damage,  // a share of the weapon's attack, minus the target's defense, at least 1
    Heal     // gives back Power health, up to the maximum
};

// A skill or spell. Using one takes the unit's action for the turn.
UCLASS(BlueprintType)
class MYPROJECT_API USkill : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    // Shown on the skill's button.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
    FString DisplayName;

    // The classes that can use it. Leave empty for every class.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
    TArray<EUnitClass> AllowedClasses;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
    ESkillTarget Target = ESkillTarget::Enemy;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
    ESkillEffect Effect = ESkillEffect::Damage;

    // Damage skills: the skill's attack, in percent of the weapon's attack.
    // 150 with an 8-attack weapon gives 12, before the target's defense.
    // Halves are rounded down. Every damage skill uses 150 for now.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (ClampMin = "0", EditCondition = "Effect == ESkillEffect::Damage", EditConditionHides))
    int32 DamagePercent = 150;

    // Heal skills: the health given back.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (ClampMin = "0", EditCondition = "Effect == ESkillEffect::Heal", EditConditionHides))
    int32 Power = 0;

    // How far away the target can be, in hexes. Not used when the target is Self.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (ClampMin = "0"))
    int32 Range = 1;

    // How many of the unit's own turns it must wait before using it again.
    // 0: it can be used every turn.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (ClampMin = "0"))
    int32 Cooldown = 0;

    // How many times it can be used in one battle. 0: no limit.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (ClampMin = "0"))
    int32 UsesPerBattle = 0;

    bool CanBeUsedBy(EUnitClass Class) const
    {
        return AllowedClasses.IsEmpty() || AllowedClasses.Contains(Class);
    }

    // DisplayName, or the asset's name if it has none.
    FString GetLabel() const { return DisplayName.IsEmpty() ? GetName() : DisplayName; }
};

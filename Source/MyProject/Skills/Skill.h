#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Battle/ActionVisuals.h"
#include "Battle/BattleTypes.h"
#include "Tooltips/TooltipText.h"
#include "Skill.generated.h"

class UTexture2D;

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
    Damage,  // the skill's attack (see GetSkillAttack) minus the target's defense, at least 1
    Heal,    // gives back Power health, up to the maximum
    Buff     // changes one of the target's numbers, for some turns or the whole battle
};

// Which skills an item counts, e.g. for "DEF +1 per spell".
UENUM(BlueprintType)
enum class ESkillGroup : uint8
{
    Any,
    Spell,
    Fire,       // skills that do damage of this element
    Ice,
    Lightning,
    Damage,     // skills with this effect
    Heal,
    Buff        // also a debuff on an enemy, such as Mark Prey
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

    // The description in its tooltip. The numbers are added below it by
    // themselves, so they do not have to be in the text.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (MultiLine = true))
    FText Text;

    // The classes that can use it. Leave empty for every class.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
    TArray<EUnitClass> AllowedClasses;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
    ESkillTarget Target = ESkillTarget::Enemy;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
    ESkillEffect Effect = ESkillEffect::Damage;

    // A spell does not use the weapon: a damage spell's attack is its Power.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
    bool bIsSpell = false;

    // Damage skills: the type of the damage, such as Fire for Fireball.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (EditCondition = "Effect == ESkillEffect::Damage", EditConditionHides))
    EElement Element = EElement::None;

    // Damage skills that are not spells: the skill's attack, in percent of the weapon's attack.
    // 150 with an 8-attack weapon gives 12, before the target's defense.
    // Halves are rounded down. Every damage skill uses 150 for now.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (ClampMin = "0", EditCondition = "Effect == ESkillEffect::Damage && !bIsSpell", EditConditionHides))
    int32 DamagePercent = 150;

    // Heal skills: the health given back.
    // Damage spells: the spell's attack, before the target's defense.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (ClampMin = "0", EditCondition = "Effect == ESkillEffect::Heal || bIsSpell", EditConditionHides))
    int32 Power = 0;

    // Buff skills: the number it changes.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (EditCondition = "Effect == ESkillEffect::Buff", EditConditionHides))
    EUnitStat BuffStat = EUnitStat::Defense;

    // Buff skills: how much it changes it. Negative for a debuff. Not used from
    // Fortify on: their strength is fixed.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (EditCondition = "Effect == ESkillEffect::Buff", EditConditionHides))
    int32 BuffAmount = 0;

    // Buff skills: how many of the target's own turns it lasts. It ends at
    // the start of the target's turn after that many turns. 0: the whole battle.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (ClampMin = "0", EditCondition = "Effect == ESkillEffect::Buff", EditConditionHides))
    int32 BuffTurns = 0;

    // Buff skills: what the target gets besides the buff above, e.g. thorns next
    // to temporary health. Each has its own number of turns.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (EditCondition = "Effect == ESkillEffect::Buff", EditConditionHides))
    TArray<FStatBonus> ExtraBuffs;

    // Damage skills: what every unit gets that it hurts, e.g. slowness.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (EditCondition = "Effect == ESkillEffect::Damage", EditConditionHides))
    TArray<FStatBonus> HitDebuffs;

    // Damage skills: how many hexes every unit that it hurts is pushed away
    // from the user. It stops in front of an obstacle, a unit or the edge.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (ClampMin = "0", EditCondition = "Effect == ESkillEffect::Damage", EditConditionHides))
    int32 Push = 0;

    // How far away the target can be, in hexes. Not used when the target is Self.
    // For a cone or a line: how long it is.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (ClampMin = "0"))
    int32 Range = 1;

    // 0: the skill hits one unit. 1 or more: it hits every enemy (or every
    // ally, for an Ally skill) within this many hexes of the chosen hex.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (ClampMin = "0", EditCondition = "Target != ESkillTarget::Self && !bCone && !bLine && !bAroundUser", EditConditionHides))
    int32 Radius = 0;

    // The skill hits every enemy (or ally) in a cone in front of the user: the 3
    // hexes next to it, the 5 behind those, and so on, as many rows as Range.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (EditCondition = "Target != ESkillTarget::Self", EditConditionHides))
    bool bCone = false;

    // The skill hits every enemy (or ally) in a straight line from the user, as
    // many hexes as Range. It goes in one of the 6 directions.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (EditCondition = "Target != ESkillTarget::Self && !bCone", EditConditionHides))
    bool bLine = false;

    // The skill hits every enemy (or other ally) within Range of the user.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (EditCondition = "Target != ESkillTarget::Self && !bCone && !bLine", EditConditionHides))
    bool bAroundUser = false;

    // After the chosen unit, the skill also hits this many others near it, with
    // the same strength. Not for an area skill.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (ClampMin = "0", EditCondition = "Target != ESkillTarget::Self && !bCone && !bLine && !bAroundUser && Radius == 0", EditConditionHides))
    int32 Jumps = 0;

    // How far those can be from the chosen unit, in hexes.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill",
              meta = (ClampMin = "1", EditCondition = "Target != ESkillTarget::Self && !bCone && !bLine && !bAroundUser && Radius == 0 && Jumps > 0", EditConditionHides))
    int32 JumpRange = 1;

    // How many of the unit's own turns it must wait before using it again.
    // 0: it can be used every turn.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (ClampMin = "0"))
    int32 Cooldown = 0;

    // How many times it can be used in one battle. 0: no limit.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (ClampMin = "0"))
    int32 UsesPerBattle = 0;

    // Shown on the skill's button. Empty: the button shows the name.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
    TObjectPtr<UTexture2D> Icon;

    // What using it looks like, e.g. a ball of fire and an explosion.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
    FActionVisuals Visuals;

    bool CanBeUsedBy(EUnitClass Class) const
    {
        return AllowedClasses.IsEmpty() || AllowedClasses.Contains(Class);
    }

    // True if an item that counts this group counts this skill.
    bool IsInGroup(ESkillGroup Group) const;

    // True if it is aimed at a hex and can hit several units.
    bool IsArea() const { return Target != ESkillTarget::Self && (StartsAtUser() || Radius > 0); }

    // True for a cone or a line: it starts at the user and only needs a direction.
    bool HasDirection() const { return Target != ESkillTarget::Self && (bCone || bLine); }

    // True for a line. A skill with both settings is a cone.
    bool IsLine() const { return HasDirection() && !bCone; }

    // True if it hits everyone around the user, so there is nothing to aim.
    bool IsAroundUser() const { return Target != ESkillTarget::Self && bAroundUser && !HasDirection(); }

    // True for an area that begins at the user, not at a chosen hex.
    bool StartsAtUser() const { return HasDirection() || IsAroundUser(); }

    // True if it is aimed at one unit and goes on to others.
    bool DoesJump() const { return Target != ESkillTarget::Self && !IsArea() && Jumps > 0; }

    // DisplayName, or the asset's name if it has none.
    FString GetLabel() const { return DisplayName.IsEmpty() ? GetName() : DisplayName; }

    // Its name, e.g. "Wizard spell", and the description with the numbers.
    FTooltipText GetTooltip() const;
};

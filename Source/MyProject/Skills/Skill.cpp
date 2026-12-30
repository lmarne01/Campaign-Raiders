#include "Skills/Skill.h"

bool USkill::IsInGroup(ESkillGroup Group) const
{
    const bool bDamage = Effect == ESkillEffect::Damage; // only then the element is used
    switch (Group)
    {
    case ESkillGroup::Any:       return true;
    case ESkillGroup::Spell:     return bIsSpell;
    case ESkillGroup::Fire:      return bDamage && Element == EElement::Fire;
    case ESkillGroup::Ice:       return bDamage && Element == EElement::Ice;
    case ESkillGroup::Lightning: return bDamage && Element == EElement::Lightning;
    case ESkillGroup::Damage:    return bDamage;
    case ESkillGroup::Heal:      return Effect == ESkillEffect::Heal;
    case ESkillGroup::Buff:      return Effect == ESkillEffect::Buff;
    }
    return false;
}

FTooltipText USkill::GetTooltip() const
{
    TArray<FString> Classes;
    for (const EUnitClass Class : AllowedClasses)
    {
        Classes.Add(UEnum::GetDisplayValueAsText(Class).ToString());
    }
    FTooltipText Result;
    Result.Title = GetLabel();
    Result.Kind = Classes.IsEmpty() ? (bIsSpell ? TEXT("Spell") : TEXT("Skill"))
                                    : FString::Join(Classes, TEXT(", ")) + (bIsSpell ? TEXT(" spell") : TEXT(" skill"));

    // What it does, e.g. "Damage 8, radius 1".
    FString Line;
    switch (Effect)
    {
    case ESkillEffect::Damage:
        // e.g. "Fire damage 8", or "Damage 8" without an element.
        Line = Element == EElement::None ? TEXT("Damage ")
            : UEnum::GetDisplayValueAsText(Element).ToString() + TEXT(" damage ");
        Line += bIsSpell ? FString::FromInt(Power) : FString::Printf(TEXT("%d%% of the weapon"), DamagePercent);
        break;
    case ESkillEffect::Heal:
        Line = FString::Printf(TEXT("Heals %d"), Power);
        break;
    case ESkillEffect::Buff:
        Line = GetBonusText({ BuffStat, BuffAmount, BuffTurns });
        break;
    }
    if (bCone && Target != ESkillTarget::Self)
    {
        Line += TEXT(", in a cone");
    }
    else if (IsLine())
    {
        Line += TEXT(", in a line");
    }
    else if (IsAroundUser())
    {
        Line += TEXT(", around the user");
    }
    else if (Radius > 0 && Target != ESkillTarget::Self)
    {
        Line += FString::Printf(TEXT(", radius %d"), Radius);
    }

    TArray<FString> Lines = { Line };
    if (Effect == ESkillEffect::Buff)
    {
        for (const FStatBonus& Extra : ExtraBuffs)
        {
            Lines.Add(GetBonusText(Extra));
        }
    }
    if (Effect == ESkillEffect::Damage)
    {
        for (const FStatBonus& Debuff : HitDebuffs)
        {
            Lines.Add(TEXT("Gives ") + GetBonusText(Debuff));
        }
        if (Push > 0)
        {
            Lines.Add(FString::Printf(TEXT("Pushes %d hex%s away"), Push, Push == 1 ? TEXT("") : TEXT("es")));
        }
    }
    if (Target == ESkillTarget::Self)
    {
        Lines.Add(TEXT("Only on itself"));
    }
    else
    {
        Lines.Add(FString::Printf(TEXT("%s %d%s"), HasDirection() ? TEXT("Length") : TEXT("Range"), Range, Target == ESkillTarget::Ally ? TEXT(", on allies") : TEXT("")));
    }
    if (DoesJump())
    {
        Lines.Add(FString::Printf(TEXT("Jumps to %d other%s within %d hex%s"), Jumps, Jumps == 1 ? TEXT("") : TEXT("s"),
                                  JumpRange, JumpRange == 1 ? TEXT("") : TEXT("es")));
    }
    if (Cooldown > 0)
    {
        Lines.Add(FString::Printf(TEXT("Cooldown %d turn%s"), Cooldown, Cooldown == 1 ? TEXT("") : TEXT("s")));
    }
    if (UsesPerBattle > 0)
    {
        Lines.Add(FString::Printf(TEXT("%d use%s per battle"), UsesPerBattle, UsesPerBattle == 1 ? TEXT("") : TEXT("s")));
    }

    Result.Text = Text.IsEmpty() ? FString() : Text.ToString() + TEXT("\n\n");
    Result.Text += FString::Join(Lines, TEXT("\n"));
    return Result;
}

#include "Items/Equipment.h"
#include "Campaign/CampaignSettings.h"
#include "Skills/Skill.h"

// e.g. "DEF +1 per spell (max +3)".
static FString GetSkillBonusText(const FSkillBonus& SkillBonus)
{
    const TCHAR* Skill = TEXT("skill");
    switch (SkillBonus.Group)
    {
    case ESkillGroup::Any:       break;
    case ESkillGroup::Spell:     Skill = TEXT("spell"); break;
    case ESkillGroup::Fire:      Skill = TEXT("Fire skill"); break;
    case ESkillGroup::Ice:       Skill = TEXT("Ice skill"); break;
    case ESkillGroup::Lightning: Skill = TEXT("Lightning skill"); break;
    case ESkillGroup::Damage:    Skill = TEXT("damage skill"); break;
    case ESkillGroup::Heal:      Skill = TEXT("healing skill"); break;
    case ESkillGroup::Buff:      Skill = TEXT("buff skill"); break;
    }
    FString Extra = FString::Printf(TEXT(" per %s"), Skill);
    if (SkillBonus.MaxSkills > 0)
    {
        // Less cooldown is shown with a minus, like in GetBuffText.
        const int32 Most = SkillBonus.Bonus.Amount * SkillBonus.MaxSkills;
        Extra += FString::Printf(TEXT(" (max %+d)"),
                                 SkillBonus.Bonus.Stat == EUnitStat::CooldownReduction ? -Most : Most);
    }
    return GetBonusText(SkillBonus.Bonus, Extra);
}

FString UEquipment::GetClassProblem(EUnitClass Class) const
{
    if (AllowedClasses.IsEmpty() || AllowedClasses.Contains(Class))
    {
        return FString();
    }
    TArray<FString> Names;
    for (const EUnitClass Allowed : AllowedClasses)
    {
        Names.Add(UEnum::GetDisplayValueAsText(Allowed).ToString());
    }
    return FString::Printf(TEXT("Only for %s"), *FString::Join(Names, TEXT(", ")));
}

FString UEquipment::GetEffectText() const
{
    TArray<FString> Parts;
    for (const FStatBonus& Bonus : Buffs)
    {
        Parts.Add(GetBonusText(Bonus));
    }
    for (const FSkillBonus& SkillBonus : SkillBuffs)
    {
        Parts.Add(GetSkillBonusText(SkillBonus));
    }
    for (const FAttunementBonus& AttunementBonus : AttunementBuffs)
    {
        const FString Kind = AttunementBonus.Element == EElement::None ? FString()
            : UEnum::GetDisplayValueAsText(AttunementBonus.Element).ToString() + TEXT(" ");
        Parts.Add(GetBonusText(AttunementBonus.Bonus, TEXT(" per ") + Kind + GetCountedName()));
    }
    for (const FStatBonus& Debuff : HitDebuffs)
    {
        Parts.Add(TEXT("hits give ") + GetBonusText(Debuff));
    }
    for (const USkill* Skill : Skills)
    {
        if (Skill) // an entry can be left empty in the editor
        {
            Parts.Add(TEXT("skill ") + Skill->GetLabel());
        }
    }
    return FString::Join(Parts, TEXT(", "));
}

FTooltipText UEquipment::GetTooltip() const
{
    FTooltipText Result{ GetLabel(), Rarity.ToString(), Text.ToString() };
    const FString Effects = GetEffectText();
    if (!Result.Text.IsEmpty() && !Effects.IsEmpty())
    {
        Result.Text += TEXT("\n\n");
    }
    Result.Text += Effects;
    return Result;
}

TArray<FString> UEquipment::GetRarityOptions() const
{
    TArray<FString> Result;
    for (const FEventRarityChance& Entry : GetDefault<UCampaignSettings>()->EquipmentRarities)
    {
        Result.Add(Entry.Name.ToString());
    }
    return Result;
}

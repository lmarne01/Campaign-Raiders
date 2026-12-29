#include "Items/Attunement.h"
#include "Campaign/CampaignSettings.h"
#include "Skills/Skill.h"

FString UAttunement::GetProblem(EUnitClass Class, const TArray<TObjectPtr<UAttunement>>& Worn) const
{
    if (!AllowedClasses.IsEmpty() && !AllowedClasses.Contains(Class))
    {
        TArray<FString> Names;
        for (const EUnitClass Allowed : AllowedClasses)
        {
            Names.Add(UEnum::GetDisplayValueAsText(Allowed).ToString());
        }
        return FString::Printf(TEXT("Only for %s"), *FString::Join(Names, TEXT(", ")));
    }
    if (Worn.Contains(this))
    {
        return TEXT("Already worn");
    }
    return Worn.Num() >= NumSlots ? TEXT("No free slot") : TEXT("");
}

FString UAttunement::GetEffectText() const
{
    TArray<FString> Parts;
    for (const FStatBonus& Bonus : Buffs)
    {
        Parts.Add(GetBonusText(Bonus));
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

FTooltipText UAttunement::GetTooltip() const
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

TArray<FString> UAttunement::GetRarityOptions() const
{
    TArray<FString> Result;
    for (const FEventRarityChance& Entry : GetDefault<UCampaignSettings>()->EventRarities)
    {
        Result.Add(Entry.Name.ToString());
    }
    return Result;
}

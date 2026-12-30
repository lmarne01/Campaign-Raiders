#include "Items/Attunement.h"

FString UAttunement::GetEffectText() const
{
    TArray<FString> Parts;
    const FString Rest = Super::GetEffectText();
    if (!Rest.IsEmpty())
    {
        Parts.Add(Rest);
    }
    for (const FAttunementBonus& AttunementBonus : AttunementBuffs)
    {
        const FString Kind = AttunementBonus.Element == EElement::None ? FString()
            : UEnum::GetDisplayValueAsText(AttunementBonus.Element).ToString() + TEXT(" ");
        Parts.Add(GetBonusText(AttunementBonus.Bonus, TEXT(" per ") + Kind + TEXT("attunement")));
    }
    return FString::Join(Parts, TEXT(", "));
}

FString UAttunement::GetProblem(EUnitClass Class, const TArray<TObjectPtr<UAttunement>>& Worn) const
{
    const FString ClassProblem = GetClassProblem(Class);
    if (!ClassProblem.IsEmpty())
    {
        return ClassProblem;
    }
    if (Worn.Contains(this))
    {
        return TEXT("Already worn");
    }
    return Worn.Num() >= NumSlots ? TEXT("No free slot") : TEXT("");
}

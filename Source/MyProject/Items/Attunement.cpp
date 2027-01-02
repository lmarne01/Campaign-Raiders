#include "Items/Attunement.h"

int32 UAttunement::GetNumSlots(const TArray<TObjectPtr<UAttunement>>& Worn)
{
    int32 Result = NumSlots;
    for (const UAttunement* Attunement : Worn)
    {
        if (Attunement) // an entry can be left empty in the editor
        {
            Result += FMath::Max(0, Attunement->ExtraSlots);
        }
    }
    return Result;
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
    return Worn.Num() >= GetNumSlots(Worn) ? TEXT("No free slot") : TEXT("");
}

FString UAttunement::GetEffectText() const
{
    FString Result = Super::GetEffectText();
    if (ExtraSlots > 0)
    {
        Result += FString::Printf(TEXT("%s+%d attunement %s"), Result.IsEmpty() ? TEXT("") : TEXT(", "),
                                  ExtraSlots, ExtraSlots == 1 ? TEXT("slot") : TEXT("slots"));
    }
    return Result;
}

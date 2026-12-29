#include "Items/Attunement.h"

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

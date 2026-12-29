#pragma once

#include "CoreMinimal.h"
#include "Items/Equipment.h"
#include "Attunement.generated.h"

// Equipment that a character wears in one of its slots. It works in every
// battle while it is worn. See Docs/Attunements.md.
UCLASS(BlueprintType)
class MYPROJECT_API UAttunement : public UEquipment
{
    GENERATED_BODY()

public:
    // How many a character can wear at the same time.
    static constexpr int32 NumSlots = 3;

    // Why a character of this class, which already wears these, cannot wear
    // this one too, e.g. "Only for Wizard". Empty if it can.
    FString GetProblem(EUnitClass Class, const TArray<TObjectPtr<UAttunement>>& Worn) const;
};

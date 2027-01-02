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
    // How many a character can wear at the same time, without ExtraSlots.
    static constexpr int32 NumSlots = 3;

    // How many a character that wears these can wear: NumSlots and their ExtraSlots.
    static int32 GetNumSlots(const TArray<TObjectPtr<UAttunement>>& Worn);

    // Slots that its wearer gets, e.g. 2 for the Artificer's Bag. It takes one itself.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment", meta = (ClampMin = "0"))
    int32 ExtraSlots = 0;

    // Marks it as e.g. a Lightning attunement, for those that count them. It
    // does nothing else.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
    EElement Element = EElement::None;

    // Why a character of this class, which already wears these, cannot wear
    // this one too, e.g. "Only for Wizard". Empty if it can.
    FString GetProblem(EUnitClass Class, const TArray<TObjectPtr<UAttunement>>& Worn) const;

    virtual FString GetEffectText() const override;
};

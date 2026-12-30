#pragma once

#include "CoreMinimal.h"
#include "Items/Equipment.h"
#include "Attunement.generated.h"

// A buff that is given once for every attunement of an element that the user
// wears, e.g. "LIGHTNING +1 per Lightning attunement".
USTRUCT(BlueprintType)
struct FAttunementBonus
{
    GENERATED_BODY()

    // What one attunement gives. Not for buffs with a fixed strength, such as Fortify.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff")
    FStatBonus Bonus;

    // Which attunements count. None: all of them.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff")
    EElement Element = EElement::None;
};

// Equipment that a character wears in one of its slots. It works in every
// battle while it is worn. See Docs/Attunements.md.
UCLASS(BlueprintType)
class MYPROJECT_API UAttunement : public UEquipment
{
    GENERATED_BODY()

public:
    // How many a character can wear at the same time.
    static constexpr int32 NumSlots = 3;

    // Marks it as e.g. a Lightning attunement, for those that count them. It
    // does nothing else.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
    EElement Element = EElement::None;

    // Buffs that get stronger with the attunements its user wears. It counts itself too.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
    TArray<FAttunementBonus> AttunementBuffs;

    // The effects of all equipment, and then its AttunementBuffs.
    virtual FString GetEffectText() const override;

    // Why a character of this class, which already wears these, cannot wear
    // this one too, e.g. "Only for Wizard". Empty if it can.
    FString GetProblem(EUnitClass Class, const TArray<TObjectPtr<UAttunement>>& Worn) const;
};

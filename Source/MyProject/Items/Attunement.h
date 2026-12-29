#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Battle/BattleTypes.h"
#include "Tooltips/TooltipText.h"
#include "Attunement.generated.h"

class USkill;
class UTexture2D;

// Equipment that a character wears in one of its slots. It works in every
// battle while it is worn. See Docs/Attunements.md.
UCLASS(BlueprintType)
class MYPROJECT_API UAttunement : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    // How many a character can wear at the same time.
    static constexpr int32 NumSlots = 3;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attunement")
    FString DisplayName;

    // The same rarities as the events have.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attunement", meta = (GetOptions = "GetRarityOptions"))
    FName Rarity = TEXT("Common");

    // The classes that can wear it. Leave empty for every class.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attunement")
    TArray<EUnitClass> AllowedClasses;

    // A description for the player. What it does is added by itself.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attunement", meta = (MultiLine = "true"))
    FText Text;

    // Shown in its slot, next to the name. Can be left empty.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attunement")
    TObjectPtr<UTexture2D> Icon;

    // Buffs, or debuffs, that the wearer has from the start of the battle.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attunement")
    TArray<FStatBonus> Buffs;

    // What a unit gets when the wearer's weapon attack hurts it.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attunement")
    TArray<FStatBonus> HitDebuffs;

    // Skills that the wearer gets, after those of its weapon.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attunement")
    TArray<TObjectPtr<USkill>> Skills;

    // Why a character of this class, which already wears these, cannot wear
    // this one too, e.g. "Only for Wizard". Empty if it can.
    FString GetProblem(EUnitClass Class, const TArray<TObjectPtr<UAttunement>>& Worn) const;

    // What it does, e.g. "DEF +1, hits give BLEED for 2 turns".
    FString GetEffectText() const;

    // Its name, rarity, text and effects.
    FTooltipText GetTooltip() const;

    // DisplayName, or the asset's name if it has none.
    FString GetLabel() const { return DisplayName.IsEmpty() ? GetName() : DisplayName; }

private:
    // The choices for Rarity in the editor.
    UFUNCTION()
    TArray<FString> GetRarityOptions() const;
};

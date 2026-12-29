#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Battle/BattleTypes.h"
#include "Tooltips/TooltipText.h"
#include "Equipment.generated.h"

class USkill;
class UTexture2D;

// What weapons and attunements have in common: a name, a rarity, who can use
// it, and what it gives its user. Both inherit from it.
UCLASS(Abstract, BlueprintType)
class MYPROJECT_API UEquipment : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
    FString DisplayName;

    // The same rarities as the events have.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment", meta = (GetOptions = "GetRarityOptions"))
    FName Rarity = TEXT("Common");

    // The classes that can use it. Leave empty for every class.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
    TArray<EUnitClass> AllowedClasses;

    // A description for the player. What it does is added by itself.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment", meta = (MultiLine = "true"))
    FText Text;

    // Shown next to the name. Can be left empty.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
    TObjectPtr<UTexture2D> Icon;

    // Buffs, or debuffs, that its user has from the start of the battle.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
    TArray<FStatBonus> Buffs;

    // What a unit gets when its user's weapon attack hurts it, e.g. poison.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
    TArray<FStatBonus> HitDebuffs;

    // Skills that its user gets, e.g. the Staff's Firebolt. Those of the weapon
    // come first, then those of the attunements, then those of the lineup.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
    TArray<TObjectPtr<USkill>> Skills;

    // Why this class cannot use it, e.g. "Only for Wizard". Empty if it can.
    FString GetClassProblem(EUnitClass Class) const;

    // What it does, e.g. "DEF +1, hits give BLEED for 2 turns".
    virtual FString GetEffectText() const;

    // Its name, rarity, text and effects.
    FTooltipText GetTooltip() const;

    // DisplayName, or the asset's name if it has none.
    FString GetLabel() const { return DisplayName.IsEmpty() ? GetName() : DisplayName; }

private:
    // The choices for Rarity in the editor.
    UFUNCTION()
    TArray<FString> GetRarityOptions() const;
};

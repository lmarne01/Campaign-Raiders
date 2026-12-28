#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Battle/BattleTypes.h"
#include "StatusChipsWidget.generated.h"

class UHorizontalBox;

// The row of chips below a unit, one for each buff or debuff, e.g. "DEF +3 (2)",
// and one if it is poisoned.
// Placeholder look: later these become icons with tooltips.
UCLASS()
class MYPROJECT_API UStatusChipsWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void SetBuffs(const TArray<FUnitBuff>& Buffs, int32 PoisonDamage = 0, int32 PoisonTurns = 0);

    // The text of each chip, in order. Used by tests.
    const TArray<FString>& GetLabels() const { return Labels; }

    // e.g. "DEF +3 (2)": stat, amount, and turns left.
    static FString GetChipLabel(const FUnitBuff& Buff);

protected:
    // Unreal calls this when the widget is about to be shown.
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    void RebuildChips();

    UPROPERTY(Transient)
    TObjectPtr<UHorizontalBox> Row;

    TArray<FString> Labels;
    TArray<FLinearColor> Colours; // of each chip
};

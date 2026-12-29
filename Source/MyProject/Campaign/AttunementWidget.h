#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleTypes.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Tooltips/TooltipText.h"
#include "AttunementWidget.generated.h"

class UAttunement;
class UAttunementWidget;
class UVerticalBox;
class UWrapBox;

// One character, as shown on the attunement screen.
struct FAttunementCharacter
{
    int32 Entry = INDEX_NONE; // in the ABattleManager's lineup
    EUnitClass UnitClass = EUnitClass::Warrior;
    FString Text;             // e.g. "Warrior 21/30"
    TArray<TObjectPtr<UAttunement>> Worn;
};

// Any button on the screen. It knows what it is for.
UCLASS()
class MYPROJECT_API UAttunementButton : public UButton
{
    GENERATED_BODY()

public:
    // A slot has both. A character has no index, one in the bag no entry, and
    // the Close button neither.
    void Setup(UAttunementWidget* InScreen, int32 InEntry, int32 InIndex);

private:
    UFUNCTION()
    void HandleClicked();

    TWeakObjectPtr<UAttunementWidget> Screen;
    int32 Entry = INDEX_NONE;
    int32 Index = INDEX_NONE;
};

// The attunement screen, on top of the campaign map: every character with its
// slots, and the bag that the party shares. Made entirely in C++, without a
// widget Blueprint. It only tells what was chosen: ABattleManager changes it.
UCLASS()
class MYPROJECT_API UAttunementWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // Shows the party and the bag. Call again when something has changed.
    void Show(const TArray<FAttunementCharacter>& InParty, const TArray<TObjectPtr<UAttunement>>& InBag);

    // Called with the character's entry and the place in the bag.
    TDelegate<void(int32, int32)> OnPutOn;

    // Called with the character's entry and its slot.
    TDelegate<void(int32, int32)> OnTakeOff;

    // What the buttons do. The chosen character gets what is clicked in the bag.
    void ChooseCharacter(int32 Entry);
    void ChooseSlot(int32 Entry, int32 SlotIndex);
    void ChooseFromBag(int32 Index);
    void Close();

    int32 GetChosen() const { return Chosen; }

    // What the tooltip of a slot or of one in the bag says. An attunement in the
    // bag has no entry. Empty for an empty slot.
    FTooltipText GetItemTooltip(int32 Entry, int32 Index) const;

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    void BuildTree();

    // Makes the buttons of the party and the bag.
    void Refresh();

    // A slot, or one in the bag. Null is an empty slot.
    UAttunementButton* MakeItem(const UAttunement* Attunement, int32 Entry, int32 Index, bool bFaded);

    const FAttunementCharacter* FindCharacter(int32 Entry) const;

    UPROPERTY(Transient)
    TObjectPtr<UVerticalBox> PartyBox;

    UPROPERTY(Transient)
    TObjectPtr<UWrapBox> BagBox;

    // The ABattleManager keeps these attunements in memory.
    TArray<FAttunementCharacter> Party;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UAttunement>> Bag;

    int32 Chosen = INDEX_NONE; // entry of the chosen character
};

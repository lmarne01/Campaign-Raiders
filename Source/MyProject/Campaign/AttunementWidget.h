#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleTypes.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Tooltips/TooltipText.h"
#include "AttunementWidget.generated.h"

class UAttunement;
class UAttunementWidget;
class UEquipment;
class UVerticalBox;
class UWeapon;
class UWrapBox;

// One character, as shown on the equipment screen.
struct FAttunementCharacter
{
    int32 Entry = INDEX_NONE; // in the ABattleManager's lineup
    EUnitClass UnitClass = EUnitClass::Warrior;
    FString Text;             // e.g. "Warrior 21/30"
    TObjectPtr<UWeapon> Weapon;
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

// The equipment screen, on top of the campaign map: every character with its
// weapon and its slots for attunements, and the bag that the party shares. Made entirely in C++, without a
// widget Blueprint. It only tells what was chosen: ABattleManager changes it.
UCLASS()
class MYPROJECT_API UAttunementWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // The index of a character's weapon. Its attunements are 0 to 2.
    static constexpr int32 WeaponSlot = 100;

    // Shows the party and the bag. Call again when something has changed. In the
    // bag, the weapons come after the attunements.
    void Show(const TArray<FAttunementCharacter>& InParty, const TArray<TObjectPtr<UAttunement>>& InBag,
              const TArray<TObjectPtr<UWeapon>>& InWeapons = {});

    // Called with the character's entry and the place in the bag.
    TDelegate<void(int32, int32)> OnPutOn;

    // Called with the character's entry and its slot.
    TDelegate<void(int32, int32)> OnTakeOff;

    // Called with the character's entry and the place among the bag's weapons.
    TDelegate<void(int32, int32)> OnSwapWeapon;

    // What the buttons do. The chosen character gets what is clicked in the bag.
    void ChooseCharacter(int32 Entry);
    void ChooseSlot(int32 Entry, int32 SlotIndex);
    void ChooseFromBag(int32 Index);
    void Close();

    int32 GetChosen() const { return Chosen; }

    // What the tooltip of a slot or of something in the bag says. What is in the
    // bag has no entry. Empty for an empty slot.
    FTooltipText GetItemTooltip(int32 Entry, int32 Index) const;

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    void BuildTree();

    // Makes the buttons of the party and the bag.
    void Refresh();

    // What is at this place in the bag. Null if there is nothing.
    const UEquipment* GetInBag(int32 Index) const;

    // Why a character cannot use what is at this place in the bag. Empty if it can.
    FString GetBagProblem(const FAttunementCharacter& Character, int32 Index) const;

    // A slot, or something in the bag. Null is an empty slot.
    UAttunementButton* MakeItem(const UEquipment* Equipment, int32 Entry, int32 Index, bool bFaded);

    const FAttunementCharacter* FindCharacter(int32 Entry) const;

    UPROPERTY(Transient)
    TObjectPtr<UVerticalBox> PartyBox;

    UPROPERTY(Transient)
    TObjectPtr<UWrapBox> BagBox;

    // The ABattleManager keeps this equipment in memory.
    TArray<FAttunementCharacter> Party;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UAttunement>> Bag;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UWeapon>> Weapons;

    int32 Chosen = INDEX_NONE; // entry of the chosen character
};

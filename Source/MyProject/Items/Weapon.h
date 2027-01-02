#pragma once

#include "CoreMinimal.h"
#include "Battle/ActionVisuals.h"
#include "Items/Equipment.h"
#include "Weapon.generated.h"

class UStaticMesh;

// A weapon. A character holds one, and always has it in battle. It decides the attack value and reach of the unit holding it.
UCLASS(BlueprintType)
class MYPROJECT_API UWeapon : public UEquipment
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
    int32 Attack = 0;

    // The type of its damage: bonuses to it count for every hit. It also marks it
    // as e.g. Lightning equipment, for its own AttunementBuffs.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
    EElement Element = EElement::None;

    // Added to every hit with the weapon, before the target's defense.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon",
              meta = (ClampMin = "0", EditCondition = "Element != EElement::None", EditConditionHides))
    int32 ElementalDamage = 0;

    // How far it can hit, in hexes. 1 means only the hexes next to the unit.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "1"))
    int32 Reach = 1;

    // What an attack with it looks like, e.g. the Longbow's arrow.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
    FActionVisuals Visuals;

    // The model in the hand of whoever holds it, with the hand at its origin.
    // Empty: the character keeps the weapon of its class's model.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
    TObjectPtr<UStaticMesh> HeldModel;

    // e.g. "Attack 6, reach 4", and then the rest of what it does.
    virtual FString GetEffectText() const override;

protected:
    // The weapon itself counts too, and it is not an attunement.
    virtual const TCHAR* GetCountedName() const override { return TEXT("equipment"); }
};

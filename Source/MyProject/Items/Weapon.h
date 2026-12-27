#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Battle/ActionVisuals.h"
#include "Weapon.generated.h"

class USkill;

// A weapon. It decides the attack value and reach of the unit holding it.
UCLASS(BlueprintType)
class MYPROJECT_API UWeapon : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
    int32 Attack = 0;

    // How far it can hit, in hexes. 1 means only the hexes next to the unit.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "1"))
    int32 Reach = 1;

    // Skills that come with the weapon, e.g. the Staff's Firebolt. The unit
    // holding it gets them before the skills chosen in the lineup.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
    TArray<TObjectPtr<USkill>> Skills;

    // What an attack with it looks like, e.g. the Longbow's arrow.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
    FActionVisuals Visuals;
};

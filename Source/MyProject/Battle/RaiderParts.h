#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RaiderParts.generated.h"

class UMaterialInterface;
class UStaticMesh;

// A class's model, cut into the parts that are moved to animate it. The parts
// come from Tools/MakeRaiderModels.py. Empty parts are left out: the Wizard's
// robe has no legs.
UCLASS(BlueprintType)
class MYPROJECT_API URaiderParts : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    // Includes the head.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
    TObjectPtr<UStaticMesh> Body;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
    TObjectPtr<UStaticMesh> ArmLeft;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
    TObjectPtr<UStaticMesh> ArmRight;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
    TObjectPtr<UStaticMesh> LegLeft;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
    TObjectPtr<UStaticMesh> LegRight;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
    TObjectPtr<UStaticMesh> Weapon;

    // Where the weapon is held, measured from the feet: WEAPON_HAND in the
    // script. A negative Y puts it in the left hand.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
    FVector WeaponHand = FVector(12.f, 27.f, 56.f);

    // The size of the whole figure. Goblins are smaller than raiders.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts", meta = (ClampMin = "0.1"))
    float Scale = 1.f;

    // The arc shown behind a swung weapon.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
    TObjectPtr<UStaticMesh> Smear;

    // Plain white. Used for the hit flash and the smear.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
    TObjectPtr<UMaterialInterface> FlashMaterial;
};

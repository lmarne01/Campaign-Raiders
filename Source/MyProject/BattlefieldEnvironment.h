#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BattlefieldEnvironment.generated.h"

class UMaterialInterface;

// Reusable look for a battlefield: floor now, props around it later.
UCLASS(BlueprintType)
class MYPROJECT_API UBattlefieldEnvironment : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    // Material for the floor. If it has a vector parameter named
    // "FloorColor", it will be set to FloorColor below.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Floor")
    TObjectPtr<UMaterialInterface> FloorMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Floor")
    FLinearColor FloorColor = FLinearColor(0.10f, 0.35f, 0.10f);

    // Extra floor beyond the grid edge, in cm (room for props later).
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Floor", meta = (ClampMin = "0"))
    float FloorMargin = 200.f;
};
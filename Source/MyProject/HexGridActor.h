#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HexCoord.h"
#include "HexGridActor.generated.h"

class UStaticMeshComponent;
class UBattlefieldEnvironment;
class ACameraActor;

UCLASS()
class MYPROJECT_API AHexGridActor : public AActor
{
    GENERATED_BODY()

public:
    AHexGridActor();

    virtual void OnConstruction(const FTransform& Transform) override;

protected:
    virtual void BeginPlay() override;

    // Look of the battlefield (floor now, props later).
    UPROPERTY(EditAnywhere, Category = "Hex Grid|Environment")
    TObjectPtr<UBattlefieldEnvironment> Environment;

    UPROPERTY(EditAnywhere, Category = "Hex Grid", meta = (ClampMin = "1"))
    int32 Width = 5;

    UPROPERTY(EditAnywhere, Category = "Hex Grid", meta = (ClampMin = "1"))
    int32 Height = 5;

    // Centre-to-corner distance in cm (presentation only).
    UPROPERTY(EditAnywhere, Category = "Hex Grid|Display", meta = (ClampMin = "10.0"))
    float HexSize = 100.f;

    // Camera that views the battlefield.
    UPROPERTY(EditAnywhere, Category = "Hex Grid|Camera")
    TObjectPtr<ACameraActor> BattleCamera;

    // When ticked, the camera is moved so the whole grid fits on screen.
    UPROPERTY(EditAnywhere, Category = "Hex Grid|Camera")
    bool bAutoFrameCamera = true;

    // Looking down: -90 is straight down, -10 is almost flat.
    UPROPERTY(EditAnywhere, Category = "Hex Grid|Camera", meta = (ClampMin = "-89.0", ClampMax = "-10.0"))
    float CameraPitch = -50.f;

    UPROPERTY(EditAnywhere, Category = "Hex Grid|Camera")
    float CameraYaw = 45.f;

    // Extra space around the grid on screen, in cm.
    UPROPERTY(EditAnywhere, Category = "Hex Grid|Camera", meta = (ClampMin = "0.0"))
    float CameraPadding = 100.f;

    // The logical grid. Visible in the Details panel.
    UPROPERTY(VisibleAnywhere, Category = "Hex Grid")
    TArray<FHexCoord> Cells;

    UPROPERTY(VisibleAnywhere, Category = "Hex Grid|Components")
    TObjectPtr<UStaticMeshComponent> Floor;

private:
    // Shifts the drawn grid so it is centred on the actor.
    FVector CenterOffset = FVector::ZeroVector;

    // Half-size of the grid area including hex edges, in local cm.
    FVector2D GridExtent = FVector2D::ZeroVector;

    void BuildGrid();                                   // gameplay data
    void FrameCamera();                                 // presentation
    void UpdateFloor();                                 // presentation
    FVector HexToLocal(const FHexCoord& Coord) const;   // presentation
    void DrawGrid() const;                              // presentation
};
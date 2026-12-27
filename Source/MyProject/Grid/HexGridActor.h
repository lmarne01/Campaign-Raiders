#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Grid/HexCoord.h"
#include "Grid/ObstacleType.h"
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

     // Builds Cells and layout data. Safe to call more than once.
    void BuildGrid();

    // Changes the size of the grid and which hexes are blocked, and shows it.
    void SetLayout(int32 InWidth, int32 InHeight, const TMap<FHexCoord, EObstacleType>& InBlocked);

    // True if an obstacle stands on the hex, so that no unit can.
    bool IsBlocked(const FHexCoord& Coord) const { return Blocked.Contains(Coord); }

    // True if nothing between two hexes stops a shot. Only tall obstacles do,
    // and the two hexes themselves do not count. A shot along the edge between
    // two hexes gets through if one of them is free. The same in both directions.
    bool HasClearShot(const FHexCoord& From, const FHexCoord& To) const;

    // The obstacle on a hex. Returns false if there is none.
    bool GetObstacle(const FHexCoord& Coord, EObstacleType& OutType) const;

    // Finds the obstacle on a line into the level, by its model or its hex.
    // Returns false if there is none. For the mouse (presentation).
    bool FindObstacleOnLine(const FVector& Start, const FVector& Direction, FHexCoord& OutCoord) const;

    // Hexes in one column of the rectangular layout, top row first.
    TArray<FHexCoord> GetColumn(int32 Col) const;

    // Converts a column/row of the rectangular layout to a hex coordinate.
    static FHexCoord ColRowToHex(int32 Col, int32 Row);

    // World position of a hex centre (on the floor surface).
    FVector HexToWorld(const FHexCoord& Coord) const;

    // Hex at a world position (the reverse of HexToWorld). May be outside the grid.
    FHexCoord WorldToHex(const FVector& WorldLocation) const;

    // True if the hex is part of the grid.
    bool Contains(const FHexCoord& Coord) const;

    // Draws the hex outlines, with some highlighted in another colour (presentation).
    void DrawGrid(const TArray<FHexCoord>& Highlighted = TArray<FHexCoord>(),
                  const FColor& HighlightColor = FColor::Green) const;

    // Fills one hex with a colour, such as the hex of the unit whose turn it
    // is (presentation). Kept until changed, and redrawn by DrawGrid. Both
    // functions redraw the grid without highlights.
    void SetFilledHex(const FHexCoord& Coord, const FColor& Color);
    void ClearFilledHex();

    // An arrow on the ground from one hex to another, for aiming (presentation).
    // Drawn by the next DrawGrid, and kept until cleared.
    void SetAimArrow(const FHexCoord& From, const FHexCoord& To, const FColor& Color);
    void ClearAimArrow() { bHasAimArrow = false; }

    // False if there is no arrow.
    bool GetAimArrow(FHexCoord& OutTo, FColor& OutColor) const;

    // Moves the view away from where the camera stands, for a screen shake
    // (presentation). Zero puts it back.
    void SetCameraOffset(const FVector& Offset);

    // False if no hex is filled.
    bool GetFilledHex(FHexCoord& OutCoord) const;

    const TArray<FHexCoord>& GetCells() const { return Cells; }
    int32 GetGridWidth() const { return Width; }
    int32 GetGridHeight() const { return Height; }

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

    // -90 puts the first column (allies) on the left and the first row at the top.
    UPROPERTY(EditAnywhere, Category = "Hex Grid|Camera")
    float CameraYaw = -90.f;

    // Extra space around the grid on screen, in cm.
    UPROPERTY(EditAnywhere, Category = "Hex Grid|Camera", meta = (ClampMin = "0.0"))
    float CameraPadding = 100.f;

    // The logical grid. Visible in the Details panel.
    UPROPERTY(VisibleAnywhere, Category = "Hex Grid")
    TArray<FHexCoord> Cells;

    UPROPERTY(VisibleAnywhere, Category = "Hex Grid|Components")
    TObjectPtr<UStaticMeshComponent> Floor;

    // The models on the blocked hexes.
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Obstacles;

private:
    TMap<FHexCoord, EObstacleType> Blocked;

    bool bHasFilledHex = false;
    FHexCoord FilledHex;
    FColor FilledColor;

    bool bHasAimArrow = false;
    FHexCoord AimFrom;
    FHexCoord AimTo;
    FColor AimColor;

    void DrawAimArrow() const;                          // presentation

    // Shifts the drawn grid so it is centred on the actor.
    FVector CenterOffset = FVector::ZeroVector;

    // Half-size of the grid area including hex edges, in local cm.
    FVector2D GridExtent = FVector2D::ZeroVector;

    void FrameCamera();                                 // presentation
    void UpdateFloor();                                 // presentation
    void UpdateObstacles();                             // presentation
    FVector HexToLocal(const FHexCoord& Coord) const;   // presentation
};
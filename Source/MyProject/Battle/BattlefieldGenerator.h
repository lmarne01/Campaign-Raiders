#pragma once

#include "CoreMinimal.h"
#include "Grid/HexCoord.h"
#include "Grid/ObstacleType.h"
#include "BattlefieldGenerator.generated.h"

struct FRandomStream;

// The limits of a random battlefield. All of them are included.
USTRUCT(BlueprintType)
struct FBattlefieldSettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battlefield", meta = (ClampMin = "2"))
    int32 MinColumns = 8;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battlefield", meta = (ClampMin = "2"))
    int32 MaxColumns = 12;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battlefield", meta = (ClampMin = "1"))
    int32 MinRows = 6;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battlefield", meta = (ClampMin = "1"))
    int32 MaxRows = 10;

    // How many of the hexes are blocked by obstacles, in percent.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battlefield", meta = (ClampMin = "0", ClampMax = "50"))
    int32 MinBlockedPercent = 8;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battlefield", meta = (ClampMin = "0", ClampMax = "50"))
    int32 MaxBlockedPercent = 18;

    // The chance that an obstacle is a tall one, which stops shots.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battlefield", meta = (ClampMin = "0", ClampMax = "100"))
    int32 TallPercent = 50;
};

// A generated battlefield. Starts are (column, row).
struct FBattlefield
{
    int32 Columns = 0;
    int32 Rows = 0;
    TMap<FHexCoord, EObstacleType> Blocked;
    TArray<FIntPoint> AllyStarts;
    TArray<FIntPoint> EnemyStarts;
};

// Rules only: nothing here knows about the level or 3D positions.
namespace BattlefieldGenerator
{
    // The same stream always gives the same battlefield. Allies start in the
    // left half and enemies in the right half, never on an obstacle, and there
    // is always a way between any two free hexes.
    FBattlefield Generate(const FBattlefieldSettings& Settings, int32 NumAllies, int32 NumEnemies,
                          FRandomStream& Random);

    // True if every hex of Free can be walked to from every other one.
    bool IsConnected(const TSet<FHexCoord>& Free);
}

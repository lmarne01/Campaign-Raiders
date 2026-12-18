#pragma once

#include "CoreMinimal.h"
#include "HexCoord.generated.h"

// Axial hex coordinate. Pure gameplay data: no knowledge of world positions.
USTRUCT(BlueprintType)
struct MYPROJECT_API FHexCoord
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hex")
    int32 Q = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hex")
    int32 R = 0;

    FHexCoord() = default;
    FHexCoord(int32 InQ, int32 InR) : Q(InQ), R(InR) {}

    // Third cube coordinate, derived (Q + R + S == 0).
    int32 S() const { return -Q - R; }

    bool operator==(const FHexCoord& Other) const
    {
        return Q == Other.Q && R == Other.R;
    }

    FHexCoord operator+(const FHexCoord& Other) const
    {
        return FHexCoord(Q + Other.Q, R + Other.R);
    }

    // Neighbour in one of the 6 directions (0..5, wraps around).
    FHexCoord Neighbor(int32 Direction) const
    {
        static const FHexCoord Directions[6] = {
            FHexCoord(+1,  0), FHexCoord(+1, -1), FHexCoord( 0, -1),
            FHexCoord(-1,  0), FHexCoord(-1, +1), FHexCoord( 0, +1)
        };
        return *this + Directions[((Direction % 6) + 6) % 6];
    }

    // Number of steps between two hexes.
    static int32 Distance(const FHexCoord& A, const FHexCoord& B)
    {
        return (FMath::Abs(A.Q - B.Q)
              + FMath::Abs(A.R - B.R)
              + FMath::Abs(A.S() - B.S())) / 2;
    }
};

// Lets FHexCoord be used as a TMap / TSet key.
FORCEINLINE uint32 GetTypeHash(const FHexCoord& Coord)
{
    return HashCombine(::GetTypeHash(Coord.Q), ::GetTypeHash(Coord.R));
}
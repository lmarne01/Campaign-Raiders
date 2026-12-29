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

    bool operator!=(const FHexCoord& Other) const { return !(*this == Other); }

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

    // The direction (0..5) that points best from one hex to another. Halfway
    // between two directions it is the lower one.
    static int32 GetDirection(const FHexCoord& From, const FHexCoord& To)
    {
        int32 Best = 0;
        int32 BestMatch = MIN_int32;
        for (int32 Direction = 0; Direction < 6; ++Direction)
        {
            // The more the two point the same way, the higher this is.
            const FHexCoord Step = FHexCoord().Neighbor(Direction);
            const int32 Match = Step.Q * (To.Q - From.Q) + Step.R * (To.R - From.R) + Step.S() * (To.S() - From.S());
            if (Match > BestMatch)
            {
                BestMatch = Match;
                Best = Direction;
            }
        }
        return Best;
    }

    // The hexes in a straight line from a hex, the nearest first.
    static TArray<FHexCoord> GetLine(const FHexCoord& From, int32 Direction, int32 Length)
    {
        TArray<FHexCoord> Result;
        FHexCoord Hex = From;
        for (int32 Step = 0; Step < Length; ++Step)
        {
            Hex = Hex.Neighbor(Direction);
            Result.Add(Hex);
        }
        return Result;
    }

    // The hexes of a cone in front of a hex: 3 next to it, 5 behind those, then
    // 7, and so on. Length is the number of these rows.
    static TArray<FHexCoord> GetCone(const FHexCoord& From, int32 Direction, int32 Length)
    {
        TArray<FHexCoord> Result;
        FHexCoord Start = From;
        for (int32 Row = 1; Row <= Length; ++Row)
        {
            // Each row starts at one side, goes to the middle, bends there, and
            // goes on to the other side.
            Start = Start.Neighbor(Direction - 1);
            FHexCoord Hex = Start;
            Result.Add(Hex);
            for (int32 Step = 0; Step < Row * 2; ++Step)
            {
                Hex = Hex.Neighbor(Step < Row ? Direction + 1 : Direction + 2);
                Result.Add(Hex);
            }
        }
        return Result;
    }

    // The hex that contains a point given with decimals, e.g. (0.9, 2.1).
    static FHexCoord Round(double InQ, double InR)
    {
        const double InS = -InQ - InR;
        int32 RoundQ = FMath::RoundToInt32(InQ);
        int32 RoundR = FMath::RoundToInt32(InR);
        const int32 RoundS = FMath::RoundToInt32(InS);

        // Q + R + S must be 0, but rounding can break that. Recalculate
        // whichever value was changed the most by rounding.
        const double ErrorQ = FMath::Abs(RoundQ - InQ);
        const double ErrorR = FMath::Abs(RoundR - InR);
        const double ErrorS = FMath::Abs(RoundS - InS);
        if (ErrorQ > ErrorR && ErrorQ > ErrorS)
        {
            RoundQ = -RoundR - RoundS;
        }
        else if (ErrorR > ErrorS)
        {
            RoundR = -RoundQ - RoundS;
        }
        return FHexCoord(RoundQ, RoundR);
    }
};

// Lets FHexCoord be used as a TMap / TSet key.
FORCEINLINE uint32 GetTypeHash(const FHexCoord& Coord)
{
    return HashCombine(::GetTypeHash(Coord.Q), ::GetTypeHash(Coord.R));
}
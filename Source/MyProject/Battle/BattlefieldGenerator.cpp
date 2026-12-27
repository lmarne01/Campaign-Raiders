#include "Battle/BattlefieldGenerator.h"
#include "Grid/HexGridActor.h"
#include "Math/RandomStream.h"

namespace
{
    // Puts a list in a random order.
    template <typename T>
    void Shuffle(TArray<T>& List, FRandomStream& Random)
    {
        for (int32 Index = List.Num() - 1; Index > 0; --Index)
        {
            List.Swap(Index, Random.RandRange(0, Index));
        }
    }
}

bool BattlefieldGenerator::IsConnected(const TSet<FHexCoord>& Free)
{
    if (Free.IsEmpty())
    {
        return true;
    }

    // Walk everywhere from one hex, then see if anything was missed.
    TArray<FHexCoord> ToVisit = { *Free.CreateConstIterator() };
    TSet<FHexCoord> Found;
    Found.Add(ToVisit[0]);
    while (!ToVisit.IsEmpty())
    {
        const FHexCoord Hex = ToVisit.Pop();
        for (int32 Direction = 0; Direction < 6; ++Direction)
        {
            const FHexCoord Next = Hex.Neighbor(Direction);
            if (Free.Contains(Next) && !Found.Contains(Next))
            {
                Found.Add(Next);
                ToVisit.Add(Next);
            }
        }
    }
    return Found.Num() == Free.Num();
}

FBattlefield BattlefieldGenerator::Generate(const FBattlefieldSettings& Settings, int32 NumAllies,
                                            int32 NumEnemies, FRandomStream& Random)
{
    FBattlefield Result;

    // 1. The size. Never less than what the units need to fit in their halves.
    Result.Columns = FMath::Max(2, Random.RandRange(Settings.MinColumns, FMath::Max(Settings.MinColumns, Settings.MaxColumns)));
    Result.Rows = FMath::Max(1, Random.RandRange(Settings.MinRows, FMath::Max(Settings.MinRows, Settings.MaxRows)));
    const int32 HalfWidth = Result.Columns / 2;
    Result.Rows = FMath::Max(Result.Rows, FMath::DivideAndRoundUp(FMath::Max(NumAllies, NumEnemies), HalfWidth));

    // 2. Starting hexes, picked from each side's half in a random order.
    TArray<FIntPoint> Left;
    TArray<FIntPoint> Right;
    TArray<FHexCoord> Cells;
    for (int32 Row = 0; Row < Result.Rows; ++Row)
    {
        for (int32 Column = 0; Column < Result.Columns; ++Column)
        {
            Cells.Add(AHexGridActor::ColRowToHex(Column, Row));
            if (Column < HalfWidth)
            {
                Left.Add(FIntPoint(Column, Row));
            }
            else if (Column >= Result.Columns - HalfWidth)
            {
                Right.Add(FIntPoint(Column, Row));
            }
        }
    }
    Shuffle(Left, Random);
    Shuffle(Right, Random);
    Result.AllyStarts.Append(Left.GetData(), NumAllies);
    Result.EnemyStarts.Append(Right.GetData(), NumEnemies);

    TSet<FHexCoord> Starts;
    for (const TArray<FIntPoint>* Side : { &Result.AllyStarts, &Result.EnemyStarts })
    {
        for (const FIntPoint& Start : *Side)
        {
            Starts.Add(AHexGridActor::ColRowToHex(Start.X, Start.Y));
        }
    }

    // 3. Obstacles, one at a time in random places. One that would cut the
    // battlefield in two is left out.
    const int32 Percent = Random.RandRange(Settings.MinBlockedPercent,
                                           FMath::Max(Settings.MinBlockedPercent, Settings.MaxBlockedPercent));
    const int32 NumBlocked = Cells.Num() * Percent / 100;
    TSet<FHexCoord> Free(Cells);
    Shuffle(Cells, Random);
    for (const FHexCoord& Hex : Cells)
    {
        if (Result.Blocked.Num() >= NumBlocked)
        {
            break;
        }
        if (Starts.Contains(Hex))
        {
            continue;
        }
        Free.Remove(Hex);
        if (IsConnected(Free))
        {
            const bool bTall = Random.RandRange(1, 100) <= Settings.TallPercent;
            Result.Blocked.Add(Hex, bTall ? EObstacleType::Tall : EObstacleType::Low);
        }
        else
        {
            Free.Add(Hex);
        }
    }
    return Result;
}

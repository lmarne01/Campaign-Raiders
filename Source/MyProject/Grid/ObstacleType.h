#pragma once

#include "CoreMinimal.h"

// What stands on a blocked hex. No unit can walk on either type.
enum class EObstacleType : uint8
{
    Low,    // shots go over it: rocks, stumps
    Tall    // also stops shots: trees
};

// What the player should know about an obstacle, one line for each attribute.
// New attributes, such as being flammable, are added here.
inline TArray<FString> GetObstacleAttributes(EObstacleType Type)
{
    TArray<FString> Result;
    Result.Add(Type == EObstacleType::Tall ? TEXT("Tall: blocks shots") : TEXT("Low: shots pass over"));
    return Result;
}

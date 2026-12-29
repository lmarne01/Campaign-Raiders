#pragma once

#include "CoreMinimal.h"

// What one tooltip box says.
struct FTooltipText
{
    FString Title; // e.g. "Fireball"
    FString Kind;  // the small line under it, e.g. "Wizard spell"
    FString Text;  // the rest. Keywords in it become bold

    bool operator==(const FTooltipText& Other) const
    {
        return Title == Other.Title && Kind == Other.Kind && Text == Other.Text;
    }
};

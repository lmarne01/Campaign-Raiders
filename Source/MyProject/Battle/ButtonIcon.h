#pragma once

#include "CoreMinimal.h"

class UButton;
class UTextBlock;
class UTexture2D;
class UWidgetTree;

namespace ButtonIcon
{
    // Shows an icon on a button instead of what was on it. Badge is a small text
    // in the corner of the icon, for a number such as the steps left. It may be
    // null, or a text that was on the button before.
    void Set(UWidgetTree& Tree, UButton& Button, UTexture2D& Icon, UTextBlock* Badge = nullptr);
}

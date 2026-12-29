#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Tooltips/TooltipText.h"
#include "TooltipWidget.generated.h"

class UDataTable;
struct FKeyword;

// The game's tooltip: a box with a title and a text, and beside it a smaller
// box for each keyword in the text. Made entirely in C++, without a widget
// Blueprint. Give it to any widget with SetOn: Unreal then shows it while the
// mouse is on that widget, next to the mouse and inside the screen.
UCLASS()
class MYPROJECT_API UTooltipWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    static UTooltipWidget* SetOn(UWidget& Target, const FTooltipText& Tooltip);

    // Call before it is shown for the first time.
    void Setup(const FTooltipText& InTooltip, const TArray<FKeyword>& All);

    // The box itself, and then the ones beside it. Their texts have <Keyword></>
    // around each keyword.
    const TArray<FTooltipText>& GetBoxes() const { return Boxes; }

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    UWidget* MakeBox(const FTooltipText& Box, float Width);

    // How normal text and keywords look.
    void MakeStyles();

    UPROPERTY(Transient)
    TObjectPtr<UDataTable> Styles;

    TArray<FTooltipText> Boxes;
};

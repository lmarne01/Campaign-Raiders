#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ObstacleTooltipWidget.generated.h"

class ABattleManager;
class UBorder;
class UTextBlock;

// A small box next to the mouse with the attributes of the obstacle under it.
// Made entirely in C++, without a widget Blueprint. It cannot be clicked.
UCLASS()
class MYPROJECT_API UObstacleTooltipWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // Asked every frame for the obstacle under the mouse.
    void Setup(ABattleManager* InManager);

    // One line for each attribute. No attributes: the box is hidden.
    void SetAttributes(const TArray<FString>& InAttributes);

    // The text in the box, or empty if it is hidden.
    FString GetShownText() const;

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
    TWeakObjectPtr<ABattleManager> Manager;
    TArray<FString> Attributes;

    UPROPERTY(Transient)
    TObjectPtr<UBorder> Box;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> Text;

    void UpdateBox();

    // Puts the box beside the mouse, inside the screen.
    void FollowMouse(const FGeometry& Screen);
};

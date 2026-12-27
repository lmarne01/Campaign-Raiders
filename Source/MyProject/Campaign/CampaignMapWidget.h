#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CampaignMapWidget.generated.h"

class UButton;
class UImage;
class UTexture2D;

// How far the map is unfolded in one frame of the animation.
struct FMapFold
{
    float Open = 1.f;   // width: 0 is folded like an accordion, 1 is flat
    float Down = 1.f;   // height of the lower half: 0 is folded behind the upper one
};

// The campaign map: an old map that unfolds, with a button for a battle on it.
// Covers the whole screen. Made entirely in C++, without a widget Blueprint.
UCLASS()
class MYPROJECT_API UCampaignMapWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // Call before showing it.
    void Setup(UTexture2D* InMap, UTexture2D* InBattleIcon);

    // Called when the battle's button is pressed, while the map still covers the screen.
    FSimpleDelegate OnBattleChosen;

    // Called when the map has folded up and is gone.
    FSimpleDelegate OnFolded;

    // Shows the next pose. Called 12 times per second, like the raiders' animations.
    void AdvanceFrame();

    // True when the map is flat and the button can be pressed.
    bool IsOpen() const;

    // What the button does.
    UFUNCTION()
    void ChooseBattle();

    // The pose of a frame while unfolding. Later frames are flat.
    static FMapFold GetFold(int32 Frame);
    static int32 GetUnfoldLength();

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
    void BuildTree();
    void ApplyPose();

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> Map;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> BattleIcon;

    // The map cut along its folds: the upper row from left to right, then the lower one.
    UPROPERTY(Transient)
    TArray<TObjectPtr<UImage>> Pieces;

    UPROPERTY(Transient)
    TObjectPtr<UButton> BattleButton;

    int32 Frame = 0;
    bool bFolding = false;
    float TimeInFrame = 0.f;
};

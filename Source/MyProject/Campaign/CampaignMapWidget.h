#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Campaign/Campaign.h"
#include "Components/Button.h"
#include "CampaignMapWidget.generated.h"

class UCampaignMapWidget;
class UImage;
class UTextBlock;
class UTexture2D;

// How far the map is unfolded in one frame of the animation.
struct FMapFold
{
    float Open = 1.f;   // width: 0 is folded like an accordion, 1 is flat
    float Down = 1.f;   // height of the lower half: 0 is folded behind the upper one
};

// The button of one place on the map. It knows which place it is.
UCLASS()
class MYPROJECT_API UCampaignPlaceButton : public UButton
{
    GENERATED_BODY()

public:
    void Setup(UCampaignMapWidget* InMap, int32 InPlace);

private:
    UFUNCTION()
    void HandleClicked();

    TWeakObjectPtr<UCampaignMapWidget> Map;
    int32 Place = INDEX_NONE;
};

// The campaign map: an old map that unfolds, with the places of a campaign and
// the paths between them. The places that can be chosen are buttons.
// Covers the whole screen. Made entirely in C++, without a widget Blueprint.
UCLASS()
class MYPROJECT_API UCampaignMapWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // Call before showing it.
    void Setup(UTexture2D* InMap, UTexture2D* InBattleIcon, UTexture2D* InRestIcon, UTexture2D* InEventIcon);

    // Shows a campaign, and a line about each character. Can be called again
    // when something has changed, but always with the same places.
    void ShowCampaign(const FCampaign& InCampaign, const TArray<FString>& PartyLines);

    // Called when a place is chosen, while the map covers the screen.
    TDelegate<void(int32)> OnPlaceChosen;

    // Folds the map up. Nothing can be chosen any more.
    void FoldUp();

    // Called when the map has folded up and is gone.
    FSimpleDelegate OnFolded;

    // Shows the next pose. Called 12 times per second, like the raiders' animations.
    void AdvanceFrame();

    // True when the map is flat and a place can be chosen.
    bool IsOpen() const;

    // What a place's button does. Nothing if the party cannot go there.
    void ChoosePlace(int32 Place);

    // The pose of a frame while unfolding. Later frames are flat.
    static FMapFold GetFold(int32 Frame);
    static int32 GetUnfoldLength();

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
    void BuildTree();
    void ApplyPose();

    // Adds the dashes of a path between two places.
    void AddPath(class UCanvasPanel& Area, int32 From, int32 To);

    // Shows where the party has been, is, and can go.
    void UpdatePlaces();

    // The middle of a place, from the map's top left corner.
    FVector2D GetPosition(int32 Place) const;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> Map;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> BattleIcon;

    // The map cut along its folds: the upper row from left to right, then the lower one.
    UPROPERTY(Transient)
    TArray<TObjectPtr<UImage>> Pieces;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> RestIcon;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> EventIcon;

    // One for each place.
    UPROPERTY(Transient)
    TArray<TObjectPtr<UCampaignPlaceButton>> PlaceButtons;

    // The dashes of all paths, and the path (from, to) each belongs to.
    UPROPERTY(Transient)
    TArray<TObjectPtr<UImage>> Dashes;
    TArray<FIntPoint> DashPaths;

    // A ring around the place where the party is.
    UPROPERTY(Transient)
    TObjectPtr<UImage> PartyRing;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> PartyText;

    FCampaign Campaign;
    FString Party;

    int32 Frame = 0;
    bool bFolding = false;
    float TimeInFrame = 0.f;
};

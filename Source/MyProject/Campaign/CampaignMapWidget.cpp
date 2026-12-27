#include "Campaign/CampaignMapWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"

namespace
{
    constexpr float FrameTime = 1.f / 12.f;

    // Four times the 320 x 180 pixels the map is drawn with.
    const FVector2D MapSize(1280.0, 720.0);

    // The folds. Tools/MakeCampaignMap.py draws the creases in the same places.
    constexpr int32 Columns = 4;
    constexpr int32 Rows = 2;
    const FVector2D PieceSize(MapSize.X / Columns, MapSize.Y / Rows);

    // How far the folds go up and down while the map is folded.
    constexpr float FoldDepth = 60.f;

    // Where the battle is, from the map's top left corner: the empty clearing
    // that Tools/MakeCampaignMap.py leaves (pixel 124, 62).
    const FVector2D BattlePlace(496.0, 248.0);
    const FVector2D BattleIconSize(80.0, 80.0);

    // The folded map lies there, opens sideways, then its lower half drops down.
    const FMapFold Unfold[] = {
        { 0.12f, 0.f }, { 0.12f, 0.f }, { 0.12f, 0.f }, { 0.25f, 0.f }, { 0.5f, 0.f }, { 0.75f, 0.f }, { 0.92f, 0.f },
        { 1.f, 0.f }, { 1.f, 0.f }, { 1.f, 0.2f }, { 1.f, 0.55f }, { 1.f, 0.9f }, { 1.f, 1.04f }, { 1.f, 1.f } };

    // Then the button pops up.
    const float ButtonSize[] = { 0.5f, 1.25f, 1.f };
}

int32 UCampaignMapWidget::GetUnfoldLength()
{
    return UE_ARRAY_COUNT(Unfold);
}

FMapFold UCampaignMapWidget::GetFold(int32 InFrame)
{
    return Unfold[FMath::Clamp(InFrame, 0, GetUnfoldLength() - 1)];
}

void UCampaignMapWidget::Setup(UTexture2D* InMap, UTexture2D* InBattleIcon)
{
    Map = InMap;
    BattleIcon = InBattleIcon;
}

bool UCampaignMapWidget::IsOpen() const
{
    return !bFolding && Frame >= GetUnfoldLength() + UE_ARRAY_COUNT(ButtonSize) - 1;
}

void UCampaignMapWidget::ChooseBattle()
{
    if (IsOpen())
    {
        bFolding = true;
        Frame = GetUnfoldLength() - 1;
        TimeInFrame = 0.f;
        ApplyPose();
        OnBattleChosen.ExecuteIfBound();
    }
}

void UCampaignMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // At most one pose per tick, so that a slow start does not skip the unfolding.
    TimeInFrame += InDeltaTime;
    if (TimeInFrame >= FrameTime)
    {
        TimeInFrame = FMath::Min(TimeInFrame - FrameTime, FrameTime);
        AdvanceFrame();
    }
}

void UCampaignMapWidget::AdvanceFrame()
{
    if (!bFolding)
    {
        if (!IsOpen())
        {
            ++Frame;
            ApplyPose();
        }
        return;
    }

    // Folding is unfolding backwards, twice as fast.
    Frame -= 2;
    if (Frame >= 0)
    {
        ApplyPose();
    }
    else
    {
        bFolding = false;
        Frame = 0;
        RemoveFromParent();
        OnFolded.ExecuteIfBound();
    }
}

void UCampaignMapWidget::ApplyPose()
{
    const FMapFold Fold = GetFold(Frame);
    const float Folded = FMath::Sqrt(FMath::Max(0.f, 1.f - Fold.Open * Fold.Open));
    const float Depth = FoldDepth * Folded;
    const float Width = PieceSize.X * Fold.Open;
    const float Left = (MapSize.X - Width * Columns) / 2.f;
    const float Top = PieceSize.Y / 2.f * (1.f - FMath::Min(1.f, Fold.Down)); // keeps it in the middle

    for (int32 Index = 0; Index < Pieces.Num(); ++Index)
    {
        const int32 Column = Index % Columns;
        const bool bLower = Index >= Columns;
        const bool bSlopesUp = Column % 2 == 1;

        // Every second piece leans the other way, so that their edges meet.
        FWidgetTransform Place;
        Place.Translation = FVector2D(Left + Width * Column, Top + (bLower ? PieceSize.Y : 0.0) + (bSlopesUp ? Depth : 0.0));
        Place.Scale = FVector2D(Fold.Open, bLower ? Fold.Down : 1.f);
        Place.Shear.Y = FMath::RadiansToDegrees(FMath::Atan2(bSlopesUp ? -Depth : Depth, Width));
        Pieces[Index]->SetRenderTransform(Place);

        // Turned away from the light, a piece is darker.
        const float Light = (bSlopesUp ? 1.f - 0.45f * Folded : 1.f)
            * (bLower ? 0.5f + 0.5f * FMath::Min(1.f, Fold.Down) : 1.f);
        Pieces[Index]->SetColorAndOpacity(FLinearColor(Light, Light, Light));
        Pieces[Index]->SetVisibility(bLower && Fold.Down <= 0.f ? ESlateVisibility::Hidden
                                                                : ESlateVisibility::HitTestInvisible);
    }

    if (BattleButton)
    {
        const int32 ButtonFrame = Frame - GetUnfoldLength();
        const bool bShown = !bFolding && ButtonFrame >= 0;
        BattleButton->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
        if (bShown)
        {
            const float Size = ButtonSize[FMath::Min<int32>(ButtonFrame, UE_ARRAY_COUNT(ButtonSize) - 1)];
            BattleButton->SetRenderScale(FVector2D(Size, Size));
        }
    }
}

TSharedRef<SWidget> UCampaignMapWidget::RebuildWidget()
{
    if (WidgetTree && !WidgetTree->RootWidget)
    {
        BuildTree();
        ApplyPose();
    }
    return Super::RebuildWidget();
}

void UCampaignMapWidget::BuildTree()
{
    UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget = Root;

    // A dark table, which hides the battlefield and catches the clicks.
    UBorder* Table = WidgetTree->ConstructWidget<UBorder>();
    Table->SetBrushColor(FLinearColor(0.022f, 0.013f, 0.008f));
    UCanvasPanelSlot* TableSlot = Root->AddChildToCanvas(Table);
    TableSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
    TableSlot->SetOffsets(FMargin(0.f));

    UCanvasPanel* Area = WidgetTree->ConstructWidget<UCanvasPanel>();
    UCanvasPanelSlot* AreaSlot = Root->AddChildToCanvas(Area);
    AreaSlot->SetAnchors(FAnchors(0.5f, 0.5f));
    AreaSlot->SetAlignment(FVector2D(0.5, 0.5));
    AreaSlot->SetPosition(FVector2D::ZeroVector);
    AreaSlot->SetSize(MapSize);

    for (int32 Index = 0; Index < Columns * Rows; ++Index)
    {
        // Each piece shows its own part of the picture.
        const FVector2f Corner(static_cast<float>(Index % Columns) / Columns, static_cast<float>(Index / Columns) / Rows);
        FSlateBrush Brush;
        Brush.SetResourceObject(Map);
        Brush.ImageSize = PieceSize;
        Brush.SetUVRegion(FBox2f(Corner, Corner + FVector2f(1.f / Columns, 1.f / Rows)));

        UImage* Piece = WidgetTree->ConstructWidget<UImage>();
        Piece->SetBrush(Brush);
        Piece->SetRenderTransformPivot(FVector2D::ZeroVector);
        UCanvasPanelSlot* PieceSlot = Area->AddChildToCanvas(Piece);
        PieceSlot->SetPosition(FVector2D::ZeroVector);
        PieceSlot->SetSize(PieceSize);
        Pieces.Add(Piece);
    }

    // The icon is the whole button. It lights up under the mouse.
    auto MakeBrush = [this](float Light)
    {
        FSlateBrush Brush;
        Brush.SetResourceObject(BattleIcon);
        Brush.ImageSize = BattleIconSize;
        Brush.TintColor = FLinearColor(Light, Light, Light);
        return Brush;
    };
    FButtonStyle Style;
    Style.SetNormal(MakeBrush(0.7f));
    Style.SetHovered(MakeBrush(1.f));
    Style.SetPressed(MakeBrush(0.45f));
    Style.SetDisabled(MakeBrush(0.3f));

    BattleButton = WidgetTree->ConstructWidget<UButton>();
    BattleButton->SetStyle(Style);
    BattleButton->SetToolTipText(NSLOCTEXT("CampaignMap", "Battle", "Battle"));
    BattleButton->OnClicked.AddDynamic(this, &UCampaignMapWidget::ChooseBattle);
    UCanvasPanelSlot* ButtonSlot = Area->AddChildToCanvas(BattleButton);
    ButtonSlot->SetAlignment(FVector2D(0.5, 0.5));
    ButtonSlot->SetPosition(BattlePlace);
    ButtonSlot->SetSize(BattleIconSize);
}

#include "Battle/ObstacleTooltipWidget.h"
#include "Battle/BattleManager.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"

void UObstacleTooltipWidget::Setup(ABattleManager* InManager)
{
    Manager = InManager;
}

void UObstacleTooltipWidget::SetAttributes(const TArray<FString>& InAttributes)
{
    if (Attributes != InAttributes)
    {
        Attributes = InAttributes;
        UpdateBox();
    }
}

FString UObstacleTooltipWidget::GetShownText() const
{
    return Box && Text && Box->GetVisibility() != ESlateVisibility::Collapsed ? Text->GetText().ToString() : FString();
}

TSharedRef<SWidget> UObstacleTooltipWidget::RebuildWidget()
{
    // There is no Blueprint for this widget, so its parts are made here.
    if (WidgetTree && !Box)
    {
        UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
        WidgetTree->RootWidget = Root;

        Box = WidgetTree->ConstructWidget<UBorder>();
        Box->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.025f, 0.92f));
        Box->SetPadding(FMargin(8.f, 5.f));
        Root->AddChildToCanvas(Box)->SetAutoSize(true);

        Text = WidgetTree->ConstructWidget<UTextBlock>();
        FSlateFontInfo Font = Text->GetFont();
        Font.Size = 12;
        Text->SetFont(Font);
        Text->SetColorAndOpacity(FSlateColor(FLinearColor::White));
        Box->SetContent(Text);
        UpdateBox();
    }
    return Super::RebuildWidget();
}

void UObstacleTooltipWidget::UpdateBox()
{
    if (Box && Text)
    {
        Text->SetText(FText::FromString(FString::Join(Attributes, TEXT("\n"))));
        // It must not catch clicks meant for the battlefield.
        Box->SetVisibility(Attributes.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }
}

void UObstacleTooltipWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    EObstacleType Type = EObstacleType::Low;
    const bool bFound = Manager.IsValid() && Manager->GetObstacleUnderMouse(Type);
    SetAttributes(bFound ? GetObstacleAttributes(Type) : TArray<FString>());
    if (bFound)
    {
        FollowMouse(MyGeometry);
    }
}

void UObstacleTooltipWidget::FollowMouse(const FGeometry& Screen)
{
    UCanvasPanelSlot* BoxSlot = Box ? Cast<UCanvasPanelSlot>(Box->Slot) : nullptr;
    if (!BoxSlot)
    {
        return;
    }

    // Right of and below the cursor. Where there is no room, on its other side.
    const FVector2D Mouse = Screen.AbsoluteToLocal(UWidgetLayoutLibrary::GetMousePositionOnPlatform());
    const FVector2D Size = Box->GetDesiredSize();
    const FVector2D Area = Screen.GetLocalSize();
    FVector2D Position = Mouse + FVector2D(18.0, 18.0);
    if (Position.X + Size.X > Area.X)
    {
        Position.X = Mouse.X - Size.X - 6.0;
    }
    if (Position.Y + Size.Y > Area.Y)
    {
        Position.Y = Mouse.Y - Size.Y - 6.0;
    }
    BoxSlot->SetPosition(Position);
}

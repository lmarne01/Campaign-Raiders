#include "Campaign/CampaignEventWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Campaign/CampaignEvent.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"

namespace
{
    const FVector2D EventPictureSize(1280.0, 720.0);
    constexpr float EventTextWidth = 700.f;

    const FLinearColor EventPanelColour(0.012f, 0.009f, 0.014f, 0.88f);
    const FLinearColor EventTextColour(0.85f, 0.78f, 0.62f);

    UTextBlock* MakeEventText(UWidgetTree& Tree, const FText& Text, int32 Size)
    {
        UTextBlock* Block = Tree.ConstructWidget<UTextBlock>();
        FSlateFontInfo Font = Block->GetFont();
        Font.Size = Size;
        Block->SetFont(Font);
        Block->SetColorAndOpacity(FSlateColor(EventTextColour));
        Block->SetJustification(ETextJustify::Center);
        Block->SetWrapTextAt(EventTextWidth);
        Block->SetText(Text);
        return Block;
    }

    FSlateBrush MakeEventBrush(const FLinearColor& Colour)
    {
        FSlateBrush Brush;
        Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
        Brush.TintColor = Colour;
        Brush.OutlineSettings = FSlateBrushOutlineSettings(FVector4(4.0, 4.0, 4.0, 4.0), EventTextColour * 0.5f, 2.f);
        return Brush;
    }
}

void UEventChoiceButton::Setup(UCampaignEventWidget* InScreen, int32 InChoice)
{
    Screen = InScreen;
    Choice = InChoice;
    OnClicked.AddDynamic(this, &UEventChoiceButton::HandleClicked);
}

void UEventChoiceButton::HandleClicked()
{
    if (Screen.IsValid())
    {
        Screen->Choose(Choice);
    }
}

void UCampaignEventWidget::Setup(const UCampaignEvent* InEvent)
{
    Event = InEvent;
}

void UCampaignEventWidget::Choose(int32 Choice)
{
    if (!bChosen)
    {
        bChosen = true;
        RemoveFromParent();
        OnChosen.ExecuteIfBound(Choice);
    }
}

TSharedRef<SWidget> UCampaignEventWidget::RebuildWidget()
{
    if (WidgetTree && !WidgetTree->RootWidget && Event)
    {
        BuildTree();
    }
    return Super::RebuildWidget();
}

void UCampaignEventWidget::BuildTree()
{
    UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget = Root;

    // Hides the map and catches the clicks, also without a picture.
    UBorder* Back = WidgetTree->ConstructWidget<UBorder>();
    Back->SetBrushColor(FLinearColor(0.02f, 0.016f, 0.024f));
    Back->SetPadding(FMargin(0.f));
    Back->SetHorizontalAlignment(HAlign_Fill);
    Back->SetVerticalAlignment(VAlign_Fill);
    UCanvasPanelSlot* BackSlot = Root->AddChildToCanvas(Back);
    BackSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
    BackSlot->SetOffsets(FMargin(0.f));

    if (Event->Background)
    {
        // Fills any screen without stretching the picture.
        FSlateBrush Brush;
        Brush.SetResourceObject(Event->Background);
        Brush.ImageSize = EventPictureSize;
        UImage* Picture = WidgetTree->ConstructWidget<UImage>();
        Picture->SetBrush(Brush);
        UScaleBox* Fill = WidgetTree->ConstructWidget<UScaleBox>();
        Fill->SetStretch(EStretch::ScaleToFill);
        Fill->AddChild(Picture);
        Back->SetContent(Fill);
    }

    // The panel grows with its text, upwards from the bottom.
    UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
    Panel->SetBrush(MakeEventBrush(EventPanelColour));
    Panel->SetPadding(FMargin(40.f, 24.f));
    UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(Panel);
    PanelSlot->SetAnchors(FAnchors(0.5f, 1.f));
    PanelSlot->SetAlignment(FVector2D(0.5, 1.0));
    PanelSlot->SetPosition(FVector2D(0.0, -60.0));
    PanelSlot->SetAutoSize(true);

    UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>();
    Panel->SetContent(Lines);
    auto Add = [Lines](UWidget* Line, float Space)
    {
        UVerticalBoxSlot* LineSlot = Lines->AddChildToVerticalBox(Line);
        LineSlot->SetPadding(FMargin(0.f, 0.f, 0.f, Space));
        LineSlot->SetHorizontalAlignment(HAlign_Fill);
    };
    Add(MakeEventText(*WidgetTree, Event->Title, 30), 12.f);
    Add(MakeEventText(*WidgetTree, Event->Text, 18), 20.f);

    auto AddButton = [this, &Add](int32 Choice, const FText& Label)
    {
        FButtonStyle Style;
        Style.SetNormal(MakeEventBrush(FLinearColor(0.05f, 0.035f, 0.03f)));
        Style.SetHovered(MakeEventBrush(FLinearColor(0.13f, 0.08f, 0.05f)));
        Style.SetPressed(MakeEventBrush(FLinearColor(0.02f, 0.015f, 0.012f)));
        Style.SetNormalPadding(FMargin(16.f, 8.f));
        Style.SetPressedPadding(FMargin(16.f, 8.f));
        UEventChoiceButton* Button = WidgetTree->ConstructWidget<UEventChoiceButton>();
        Button->Setup(this, Choice);
        Button->SetStyle(Style);
        Button->AddChild(MakeEventText(*WidgetTree, Label, 18));
        Buttons.Add(Button);
        Add(Button, 8.f);
    };
    for (int32 Choice = 0; Choice < Event->Choices.Num(); ++Choice)
    {
        AddButton(Choice, Event->Choices[Choice].Label);
    }
    if (Buttons.IsEmpty())
    {
        AddButton(INDEX_NONE, NSLOCTEXT("CampaignEvent", "Continue", "Continue"));
    }
}
